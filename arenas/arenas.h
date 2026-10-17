/* Arena allocators in C */

#ifndef INCLUDE_ARENAS_H
#define INCLUDE_ARENAS_H

#include <stdlib.h>
#include <assert.h>
#include <stdbool.h>

typedef struct
{
    void *data;
    size_t used;
    size_t allocated;
} Arena;

bool arena_init(Arena *a, size_t initial_size);
void arena_free(Arena *a);
void *arena_alloc(Arena *a, size_t size);
void *arena_alloc_array(Arena *a, size_t size, size_t count);

#endif // INCLUDE_ARENAS_H

#ifdef ARENAS_IMPLEMENTATION


bool arena_init(Arena *a, size_t initial_size)
{
    if (initial_size == 0) return false;

    a->data = malloc(initial_size);
    if (!a->data) return false;

    a->used = 0;
    a->allocated = initial_size;

    return true;
}

void *arena_alloc_array(Arena *a, size_t elt_size, size_t count)
{
    size_t size = elt_size * count;

    assert(size > 0);
    assert(a->allocated - a->used >= size);

    void *p = a->data + a->used;

    a->used += size;

    return p;
}

void *arena_alloc(Arena *a, size_t size) { return arena_alloc_array(a, size, 1); }


void arena_free(Arena *a)
{
    if (a->data) {
        free(a->data);
    }

    a->allocated = 0;
    a->used = 0;
}

#endif
