#pragma once

#define _POSIX_C_SOURCE 200112L
#include <pthread.h>

struct vector {
    int capacity; // max number of elements
    int size; // current number of elements
    int* elements;
};
int vector_init(struct vector* v, int initial_capacity);
void vector_free(struct vector* v);
int vector_push_back(struct vector* v, int value);
void vector_print(struct vector* v);

// section of numbers that a thread works on
struct partition {
    int* array;
    int begin, end; // [begin, end)
    int array_size;
};
void partition_init(struct partition* p, int* array, int begin, int end, int array_size);
void partition_free(struct partition* p);

// bins containing numbers that belong to each thread after sorting
struct bins {
    int num_vectors;
    struct vector* vectors;
};
int bins_init(struct bins* b, int num_vectors);
void bins_free(struct bins* b);

// all the data and metadata that threads need in order to sort
struct workspace {
    int num_threads;
    struct partition* partitions;
    struct vector samples;
    struct vector pivots;
    struct bins* bins;
    pthread_barrier_t barrier;
    pthread_mutex_t lock;
};
int workspace_init(struct workspace* w, int num_threads, int* array, int array_size);
void workspace_free(struct workspace* w);

// to be passed to each thread
struct arg {
    int thread_id, verbose;
    struct workspace* workspace;
};
void arg_init(struct arg* a, int thread_id, struct workspace* workspace, int verbose);
void arg_free(struct arg* a);

int compare_ints(const void *a, const void *b);

void* thread_sort(void* args);

void samplesort(int array[], int size, int num_threads, int verbose);

