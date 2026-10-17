#include <stdio.h>

#define ARENAS_IMPLEMENTATION
#include "./arenas.h"

#define ARENA_INITIAL_SIZE 4096

int main(void)
{
    Arena a;
    bool ok = arena_init(&a, ARENA_INITIAL_SIZE);
    if (!ok) {
        printf("Could not allocate arena of size %u\n", ARENA_INITIAL_SIZE);
        return 1;
    }

    int *x = arena_alloc(&a, sizeof(*x));
    *x = 69;

    printf("x = %d [%p]\n", *x, x);

    const size_t N = 10;
    float *F = arena_alloc_array(&a, sizeof(*F), N);

    for (size_t i = 0; i < N; i++)
        F[i] = (i + 1) / 2.0f;

    printf("\n");
    for (size_t i = 0; i < N; i++)
        printf("F[%zu] = %f\n", i, F[i]);

    return 0;
}
