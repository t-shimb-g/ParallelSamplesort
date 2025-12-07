#define _GNU_SOURCE
#include "samplesort.h"

#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include "random.h"

int vector_init(struct vector* v, int initial_capacity) {
    v->size = 0;
    v->capacity = initial_capacity;

    v->elements = calloc(initial_capacity, sizeof(int));
    if (v->elements == NULL) {
        perror("could not calloc inside vector_init");
        return -1;
    }
    return 0;
}
void vector_free(struct vector* v) {
    v->capacity = v->size = -1;
    free(v->elements);
    v->elements = NULL;
}
int vector_push_back(struct vector* v, int value) {
    if (v->size == v->capacity) {
        // reallocate
        v->capacity *= 2;
        v->elements = reallocarray(v->elements, v->capacity, sizeof(int));
        if (v->elements == NULL) {
            perror("could not reallocarray in vector_push_back");
            return -1;
        }
    }
    v->elements[v->size] = value;
    ++v->size;
    return 0;
}
void vector_print(struct vector* v) {
    for (size_t i = 0; i < v->size; ++i) {
        printf("%d, ", v->elements[i]);
    }
    for (size_t i = v->size; i < v->capacity; ++i) {
        printf("_,  ");
    }
    puts(""); // new line
}


void partition_init(struct partition* p, int* array, int begin, int end, int array_size) {
    p->array = array;
    p->begin = begin;
    p->end = end;
    p->array_size = array_size;
}
void partition_free(struct partition* p) {
    p->array = NULL;
    p->begin = p->end = p->array_size = -1;
}


int bins_init(struct bins* b, int num_vectors) {
    b->num_vectors = num_vectors;
    b->vectors = calloc(b->num_vectors, sizeof(struct vector));
    if (b->vectors == NULL) {
        perror("could not calloc in bins_init");
        return -1;
    }
    for (int i = 0; i < num_vectors; ++i) {
        vector_init(&b->vectors[i], 1);
    }
    return 0;
}
void bins_free(struct bins* b) {
    for (int i = 0; i < b->num_vectors; ++i) {
        vector_free(&b->vectors[i]);
    }
    free(b->vectors);
    b->vectors = NULL;
    b->num_vectors = -1;
}


int workspace_init(struct workspace* w, int num_threads, int* array, int array_size) {
    pthread_barrier_init(&w->barrier, NULL, num_threads);
    pthread_mutex_init(&w->lock, NULL);

    w->num_threads = num_threads;
    w->partitions = calloc(w->num_threads, sizeof(struct partition));
    if (w->partitions == NULL) {
        perror("could not calloc partitions in workspace_init");
        return -1;
    }

    // initialize partitions
    int slice_size = array_size / num_threads;

    for (int i = 0; i < num_threads; ++i) {
        int begin = i * slice_size;
        // if last thread, take rest of array, otherwise take equal slice
        int size = (i == num_threads - 1) ? array_size - (i * slice_size) : slice_size;
        int end = begin + size;
        partition_init(&w->partitions[i], array, begin, end, array_size);
    }

    // initialize samples and pivots
    if (vector_init(&w->samples, 1) == -1 ||
        vector_init(&w->pivots,  1) == -1) {
        return -1;
    }

    // initialize bins
    w->bins = calloc(num_threads, sizeof(struct bins));
    if (w->bins == NULL) {
        perror("could not calloc bins in workspace_init");
        return -1;
    }
    for (int i = 0; i < num_threads; ++i) {
        bins_init(&w->bins[i], num_threads);
    }

    return 0;
}
void workspace_free(struct workspace* w) {
    for (int i = 0; i < w->num_threads; ++i) {
        partition_free(&w->partitions[i]);
        bins_free(&w->bins[i]);
    }
    free(w->partitions);
    free(w->bins);
    w->partitions = NULL;
    w->bins = NULL;

    vector_free(&w->samples);
    vector_free(&w->pivots);
    w->num_threads = -1;
    pthread_mutex_destroy(&w->lock);
    pthread_barrier_destroy(&w->barrier);
}


void arg_init(struct arg* a, int thread_id, struct workspace* workspace, int verbose) {
    a->thread_id = thread_id;
    a->workspace = workspace;
    a->verbose = verbose;
}
void arg_free(struct arg* a) {
    a->thread_id, a->verbose = -1;
    a->workspace = NULL;
}

int compare_ints(const void* a, const void* b) {
    int x = *(const int*)a;
    int y = *(const int*)b;
    return (x > y) - (x < y);
}

void* thread_sort(void* args) {
    struct arg* arg = args;
    struct workspace* w = arg->workspace;
    struct partition* p = &arg->workspace->partitions[arg->thread_id];
    pthread_barrier_t* barrier = &w->barrier;
    pthread_mutex_t* lock = &w->lock;
    int verbose = arg->verbose;

    // GRAB SAMPLES
    for (int i = 0; i < w->num_threads; ++i) {
        int rand_index = randint(p->begin, p->end);

        pthread_mutex_lock(lock);
        vector_push_back(&w->samples, p->array[rand_index]);
        pthread_mutex_unlock(lock);
    }

    // SORT SAMPLES
    if (pthread_barrier_wait(barrier) == PTHREAD_BARRIER_SERIAL_THREAD) {
        // only one thread runs this
        qsort(w->samples.elements, w->samples.size, sizeof(w->samples.elements[0]), compare_ints);
        if (verbose) {
            printf("\nSorted Samples: ");
            vector_print(&w->samples);
        }
    }
    pthread_barrier_wait(barrier); // wait for qsort to finish


    // SELECT PIVOTS
    if (arg->thread_id != w->num_threads - 1) { // bottom two threads select a pivot
        int slice_size = w->samples.size / w->num_threads; // this is always divisible | there's num_threads^2 samples
        int pivot_begin = arg->thread_id * slice_size;
        int pivot_end = pivot_begin + slice_size - 1; // since w->samples is sorted, just grab last one from thread's section

        pthread_mutex_lock(lock);
        vector_push_back(&w->pivots, w->samples.elements[pivot_end]);
        pthread_mutex_unlock(lock);
    }

    // SORT PIVOTS
    if (pthread_barrier_wait(barrier) == PTHREAD_BARRIER_SERIAL_THREAD) {
        // only one thread runs this
        qsort(w->pivots.elements, w->pivots.size, sizeof(w->pivots.elements[0]), compare_ints);
        if (verbose) {
            printf("\nSorted Pivots: ");
            vector_print(&w->pivots);
        }
    }
    pthread_barrier_wait(barrier); // wait for qsort to finish

    // SORT BINS
    int val = 0;
    struct bins* bin = &w->bins[arg->thread_id];

    for (int i = p->begin; i < p->end; ++i) {
        val = p->array[i];
        bool placed_val = false;
        for (int j = 0; j < w->pivots.size; ++j) { // j represents which thread bin to place val into
            if (val <= w->pivots.elements[j]) {
                // no lock needed, because each thread is dealing with its own bin
                vector_push_back(&bin->vectors[j], val);
                placed_val = true;
                break; // found where value goes, onto the next
            }
        }
        if (!placed_val) {
            vector_push_back(&bin->vectors[w->pivots.size], val);
        }
    }
    pthread_barrier_wait(barrier); // wait for all threads to finish filling bins

    if (verbose) {
        pthread_mutex_lock(lock);
        printf("\nThread ID: %d\n", arg->thread_id);
        for (int i = 0; i < w->num_threads; ++i) {
            printf("\tBin %d: ", i);
            vector_print(&bin->vectors[i]);
        }
        pthread_mutex_unlock(lock);
    }

    // GATHER NUMS FOR OWN BIN
    struct vector bin_nums;

    vector_init(&bin_nums, 1);
    for (int i = 0; i < w->num_threads; ++i) {
        struct vector* v = &w->bins[i].vectors[arg->thread_id];
        for (int j = 0; j < v->size; ++j) {
            vector_push_back(&bin_nums, v->elements[j]);
        }
    }
    qsort(bin_nums.elements, bin_nums.size, sizeof(bin_nums.elements[0]), compare_ints);
    pthread_barrier_wait(barrier); // wait for all threads to sort their bins

    struct vector* old_nums = &w->bins[arg->thread_id].vectors[arg->thread_id];
    vector_free(old_nums); // freeing old data, then assigning new sorted data

    if (verbose) {
        pthread_mutex_lock(lock);
        printf("\nThread ID: %d\n", arg->thread_id);
        printf("\tSorted Bin: ");
        vector_print(&bin_nums);
        pthread_mutex_unlock(lock);
    }

    *old_nums = bin_nums; // set global vector to sorted nums

    return NULL;
}

void samplesort(int array[], int size, int num_threads, int verbose) {
    struct workspace w;
    workspace_init(&w, num_threads, array, size);

    pthread_t threads[num_threads];
    struct arg args[num_threads];
    for (int i = 0; i < num_threads; ++i) {
        arg_init(&args[i], i, &w, verbose);
        pthread_create(&threads[i], NULL, thread_sort, &args[i]);
    }
    for (int i = 0; i < num_threads; ++i) {
        pthread_join(threads[i], NULL);
    }

    int array_index = 0;
    for (int i = 0; i < num_threads; ++i) {
        struct vector* v = &w.bins[i].vectors[i];
        for (int j = 0; j < v->size; ++j) {
            array[array_index] = v->elements[j];
            ++array_index;
        }
    }

    for (int i = 0; i < num_threads; ++i) {
        arg_free(&args[i]);
    }
    workspace_free(&w);
}