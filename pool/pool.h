#ifndef POOL_H
#define POOL_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    uint32_t gen;
    bool     active;
} _Pool_Slot_Meta;

typedef struct {
    void **chunks;         /* Array of pointers, each holding chunk_size items */
    _Pool_Slot_Meta *meta; /* Parallel status and generation counter for each slot */
    size_t elem_size;      /* Size of one item in bytes */
    uint32_t chunk_size;   /* Number of items per chunk */
    uint32_t chunk_count;  /* Number of chunks allocated so far */
    uint32_t count;        /* Number of active slots */
    uint32_t capacity;     /* Total slots across all chunks */
} Pool;

static inline void pool_init(Pool *p, size_t elem_size, uint32_t chunk_size) {
    memset(p, 0, sizeof(*p));
    p->elem_size  = elem_size;
    p->chunk_size = chunk_size;
}

static inline void pool_destroy(Pool *p) {
    for (uint32_t i = 0; i < p->chunk_count; i++) {
        free(p->chunks[i]);
    }
    free(p->chunks);
    free(p->meta);
    memset(p, 0, sizeof(*p));
}

static inline void *pool_slot_ptr(const Pool *p, uint32_t index) {
    uint32_t chunk_idx = index / p->chunk_size;
    uint32_t local_idx = index % p->chunk_size;
    return (char *)p->chunks[chunk_idx] + ((size_t)local_idx * p->elem_size);
}

static inline bool pool_grow(Pool *p) {
    void *new_chunk = calloc(p->chunk_size, p->elem_size);
    if (!new_chunk) return false;

    void **new_chunks = (void **)realloc(p->chunks, (p->chunk_count + 1) * sizeof(void *));
    if (!new_chunks) {
        free(new_chunk);
        return false;
    }
    p->chunks = new_chunks;

    uint32_t new_capacity = p->capacity + p->chunk_size;
    _Pool_Slot_Meta *new_meta = (_Pool_Slot_Meta *)realloc(p->meta, new_capacity * sizeof(_Pool_Slot_Meta));
    if (!new_meta) {
        free(new_chunk);
        return false;
    }
    p->meta = new_meta;

    for (uint32_t i = p->capacity; i < new_capacity; i++) {
        p->meta[i].gen    = 1;
        p->meta[i].active = false;
    }

    p->chunks[p->chunk_count] = new_chunk;
    p->chunk_count++;
    p->capacity = new_capacity;
    return true;
}

static inline bool pool_alloc_raw(Pool *p, uint32_t *out_index, uint32_t *out_gen) {
    for (uint32_t i = 0; i < p->capacity; i++) {
        if (p->meta[i].active) continue;

        memset(pool_slot_ptr(p, i), 0, p->elem_size);
        p->meta[i].active = true;
        p->count++;
        *out_index = i;
        *out_gen   = p->meta[i].gen;
        return true;
    }

    uint32_t new_index = p->capacity;
    if (!pool_grow(p)) return false;

    p->meta[new_index].active = true;
    p->count++;
    *out_index = new_index;
    *out_gen   = p->meta[new_index].gen;
    return true;
}

static inline void *pool_restore_raw(Pool *p, uint32_t index, uint32_t gen) {
    if (gen == 0) return NULL;

    while (index >= p->capacity) {
        if (!pool_grow(p)) return NULL;
    }

    if (p->meta[index].active) return NULL;

    p->meta[index].active = true;
    p->meta[index].gen    = gen;
    p->count++;

    void *ptr = pool_slot_ptr(p, index);
    memset(ptr, 0, p->elem_size);
    return ptr;
}

static inline void *pool_get_raw(const Pool *p, uint32_t index, uint32_t gen) {
    if (gen == 0 || index >= p->capacity) return NULL;
    if (!p->meta[index].active)           return NULL;
    if (p->meta[index].gen != gen)        return NULL;

    return pool_slot_ptr(p, index);
}

static inline bool pool_free_raw(Pool *p, uint32_t index, uint32_t gen) {
    if (gen == 0 || index >= p->capacity) return false;
    if (!p->meta[index].active)           return false;
    if (p->meta[index].gen != gen)        return false;

    p->meta[index].active = false;
    p->meta[index].gen++;
    p->count--;
    if (p->meta[index].gen == 0) p->meta[index].gen = 1;
    return true;
}

/* Scans forward from `start_index` for the next active slot */
static inline bool pool_next_active(const Pool *p, uint32_t start_index,
                                    uint32_t *out_index, uint32_t *out_gen) {
    for (uint32_t i = start_index; i < p->capacity; i++) {
        if (p->meta[i].active) {
            *out_index = i;
            *out_gen   = p->meta[i].gen;
            return true;
        }
    }
    return false;
}

/* Scans backward below `start_index` (from start_index - 1 down to 0) */
static inline bool pool_prev_active(const Pool *p, uint32_t start_index,
                                    uint32_t *out_index, uint32_t *out_gen) {
    if (start_index > p->capacity) start_index = p->capacity;
    for (uint32_t i = start_index; i-- > 0; ) {
        if (p->meta[i].active) {
            *out_index = i;
            *out_gen   = p->meta[i].gen;
            return true;
        }
    }
    return false;
}

#define DEFINE_POOL_ID(Type) \
    typedef struct { \
        uint32_t index; \
        uint32_t gen; \
    } Type##_ID; \
    static inline Type##_ID Type##_ID_null(void) { return (Type##_ID){0}; } \
    static inline bool Type##_ID_is_null(Type##_ID id) { return id.gen == 0; } \

#define DEFINE_POOL(Type) \
    typedef struct { \
        Type##_ID id; \
        Type    *ptr; \
    } Type##_Iter; \
    typedef struct { \
        Pool raw; \
    } Type##_Pool; \
    \
    static inline void Type##_Pool_init(Type##_Pool *p, uint32_t chunk_size) { \
        pool_init(&p->raw, sizeof(Type), chunk_size); \
    } \
    static inline void Type##_Pool_destroy(Type##_Pool *p) { \
        pool_destroy(&p->raw); \
    } \
    static inline Type##_ID Type##_Pool_alloc(Type##_Pool *p) { \
        Type##_ID id = {0, 0}; \
        pool_alloc_raw(&p->raw, &id.index, &id.gen); \
        return id; \
    } \
    static inline Type *Type##_Pool_restore(Type##_Pool *p, Type##_ID id) { \
        return (Type *)pool_restore_raw(&p->raw, id.index, id.gen); \
    } \
    static inline Type *Type##_Pool_get(const Type##_Pool *p, Type##_ID id) { \
        return (Type *)pool_get_raw(&p->raw, id.index, id.gen); \
    } \
    static inline bool Type##_Pool_free(Type##_Pool *p, Type##_ID id) { \
        return pool_free_raw(&p->raw, id.index, id.gen); \
    } \
    static inline uint32_t Type##_Pool_count(const Type##_Pool *p) { \
        return p->raw.count; \
    } \
    static inline Type##_ID Type##_Pool_first(const Type##_Pool *p) { \
        Type##_ID id = {0, 0}; \
        pool_next_active(&p->raw, 0, &id.index, &id.gen); \
        return id; \
    } \
    static inline Type##_ID Type##_Pool_next(const Type##_Pool *p, Type##_ID current) { \
        Type##_ID id = {0, 0}; \
        pool_next_active(&p->raw, current.index + 1, &id.index, &id.gen); \
        return id; \
    } \
    static inline Type##_ID Type##_Pool_last(const Type##_Pool *p) { \
        Type##_ID id = {0, 0}; \
        pool_prev_active(&p->raw, p->raw.capacity, &id.index, &id.gen); \
        return id; \
    } \
    static inline Type##_ID Type##_Pool_prev(const Type##_Pool *p, Type##_ID current) { \
        Type##_ID id = {0, 0}; \
        pool_prev_active(&p->raw, current.index, &id.index, &id.gen); \
        return id; \
    } \

/* Forward iteration (0 -> capacity - 1). Supports break and continue. */
#define POOL_FOREACH(pool_ptr, Type, item_var, id_var) \
    for (Type##_Iter it_ = { Type##_Pool_first(pool_ptr), NULL }; \
         it_.id.gen != 0 && (it_.ptr = Type##_Pool_get(pool_ptr, it_.id)) != NULL; \
         it_.id = (it_.ptr == NULL) ? Type##_Pool_next(pool_ptr, it_.id) : it_.id) \
        for (Type *item_var = it_.ptr; it_.id.gen != 0; it_.id.gen = 0) \
            for (Type##_ID id_var = it_.id; it_.ptr != NULL; it_.ptr = NULL)

/* Reverse iteration (capacity - 1 -> 0). Supports break and continue. */
#define POOL_FOREACH_REV(pool_ptr, Type, item_var, id_var) \
    for (Type##_Iter it_ = { Type##_Pool_last(pool_ptr), NULL }; \
         it_.id.gen != 0 && (it_.ptr = Type##_Pool_get(pool_ptr, it_.id)) != NULL; \
         it_.id = (it_.ptr == NULL) ? Type##_Pool_prev(pool_ptr, it_.id) : it_.id) \
        for (Type *item_var = it_.ptr; it_.id.gen != 0; it_.id.gen = 0) \
            for (Type##_ID id_var = it_.id; it_.ptr != NULL; it_.ptr = NULL)

/* String format */
#define POOL_ID_FMT "%u %u"
#define POOL_ID_ARG(id) (id).index, (id).gen
#define POOL_ID_ARG_PTR(id) &(id).index, &(id).gen

#endif /* POOL_H */
