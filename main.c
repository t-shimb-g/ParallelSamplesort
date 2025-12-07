#include "samplesort.h"
#include "random.h"
#include <stdio.h>

#define ARRAY_SIZE 1000000 // 1 million
#define NUM_THREADS 16
#define VERBOSE 0

int main() {
    int array[ARRAY_SIZE];
    randinit(); // seed random
    generate_random_numbers(array, ARRAY_SIZE);

    if (VERBOSE) {
        printf("Unsorted array: ");
        for (int i = 0; i < ARRAY_SIZE - 1; ++i) {
            printf("%d, ", array[i]);
        }
        printf("%d\n", array[ARRAY_SIZE - 1]);
    }

    // timing start
    clock_t start = clock();

    samplesort(array, ARRAY_SIZE, NUM_THREADS, VERBOSE);

    clock_t end = clock();
    double elapsed = (double)(end - start) / CLOCKS_PER_SEC;
    // timing end

    if (VERBOSE) {
        printf("\nSorted array: ");
        for (int i = 0; i < ARRAY_SIZE - 1; ++i) {
            printf("%d, ", array[i]);
        }
        printf("%d\n", array[ARRAY_SIZE - 1]);
    }

    printf("\nRuntime: %.6f seconds\n", elapsed);

    return 0;
}