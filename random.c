#include "random.h"
#include <time.h>
#include <stdlib.h>

void randinit(void) {
    srand(time(NULL));
}

int randint(int min, int max) {
    int n = rand() % (max - min + 1);
    return n + min;
}

void random_shuffle(int array[], int size) {
    // Fisher-Yates shuffle
    for (int i = size-1; i > 0; --i) {
        int j = randint(0, i); // 0 <= j <= i
        // swap a[i] <-> a[j]
        int temp = array[i];
        array[i] = array[j];
        array[j] = temp;
    }
}

void generate_random_numbers(int array[], int size) {
    for (int i = 0; i < size; ++i) {
        array[i] = i;
    }
    random_shuffle(array, size);
}
