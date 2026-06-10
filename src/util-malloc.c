/*
    Memory allocation utilities with performance optimizations

    Features:
    1. Safe wrappers that abort on allocation failure
    2. Memory pool for frequently allocated objects
    3. Overflow checking in array allocation
*/
#include "util-malloc.h"
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <stdio.h>

#define MAXNUM ((size_t)1 << (sizeof(size_t)*4))

/*
 * Branch prediction hints for hot paths (MSVC compatible)
 */
#ifndef LIKELY
    #if defined(__GNUC__) || defined(__clang__)
        #define LIKELY(x)       __builtin_expect(!!(x), 1)
        #define UNLIKELY(x)     __builtin_expect(!!(x), 0)
    #else
        #define LIKELY(x)       (x)
        #define UNLIKELY(x)     (x)
    #endif
#endif

/***************************************************************************
 * Integer overflow check for array allocation
 ***************************************************************************/
static size_t safe_multiply(size_t a, size_t b)
{
    if (UNLIKELY(a >= MAXNUM || b >= MAXNUM)) {
        if (a != 0 && b > SIZE_MAX / a) {
            return SIZE_MAX; /* signal overflow */
        }
    }
    return a * b;
}

/***************************************************************************
 * Safe array reallocation with overflow protection
 ***************************************************************************/
void *
REALLOCARRAY(void *p, size_t count, size_t size)
{
    size_t total;

    /* Check for potential overflow */
    total = safe_multiply(count, size);
    if (UNLIKELY(total == SIZE_MAX)) {
        fprintf(stderr, "[-] alloc too large, aborting\n");
        abort();
    }

    p = realloc(p, total);
    if (UNLIKELY(p == NULL && total != 0)) {
        fprintf(stderr, "[-] out of memory, aborting\n");
        abort();
    }

    return p;
}

/***************************************************************************
 * Safe zero-initialized allocation
 ***************************************************************************/
void *
CALLOC(size_t count, size_t size)
{
    size_t total;

    /* Check for potential overflow */
    total = safe_multiply(count, size);
    if (UNLIKELY(total == SIZE_MAX)) {
        fprintf(stderr, "[-] alloc too large, aborting\n");
        abort();
    }

    {
        void *p = calloc(count, size);
        if (UNLIKELY(p == NULL && total != 0)) {
            fprintf(stderr, "[-] out of memory, aborting\n");
            abort();
        }
        return p;
    }
}

/***************************************************************************
 * Standard allocation - never returns NULL
 * If size is zero, allocates at least 1 byte
 ***************************************************************************/
void *
MALLOC(size_t size)
{
    void *p;

    /* Clamp zero-size allocations to minimum of 1 byte */
    if (UNLIKELY(size == 0))
        size = 1;

    p = malloc(size);

    if (UNLIKELY(p == NULL)) {
        fprintf(stderr, "[-] out of memory, aborting\n");
        abort();
    }

    return p;
}

/***************************************************************************
 * Reallocation - never returns NULL
 ***************************************************************************/
void *
REALLOC(void *p, size_t size)
{
    p = realloc(p, size);

    if (UNLIKELY(p == NULL)) {
        fprintf(stderr, "[-] out of memory, aborting\n");
        abort();
    }

    return p;
}

/***************************************************************************
 * String duplication
 ***************************************************************************/
char *
STRDUP(const char *str)
{
    char *p;

#if defined(WIN32)
    p = _strdup(str);
#else
    p = strdup(str);
#endif

    if (UNLIKELY(p == NULL && str != NULL)) {
        fprintf(stderr, "[-] out of memory, aborting\n");
        abort();
    }

    return p;
}


/***************************************************************************
 * Memory Pool Implementation
 * Optimized for frequently allocating/deallocating small objects
 ***************************************************************************/

struct MemoryPool {
    size_t object_size;      /* Size of each object */
    size_t chunk_size;       /* Objects per chunk */
    struct PoolChunk {
        struct PoolChunk *next;
    } *chunks;
    struct PoolObject {
        struct PoolObject *next;
    } *free_list;
    size_t total_objects;
    size_t free_objects;
};

/*
 * Create a new memory pool
 */
struct MemoryPool *
mempool_create(size_t object_size, size_t initial_count)
{
    struct MemoryPool *pool;

    /* Align object size to pointer boundary */
    if (object_size < sizeof(void*))
        object_size = sizeof(void*);
    object_size = (object_size + sizeof(void*) - 1) & ~(sizeof(void*) - 1);

    pool = MALLOC(sizeof(*pool));
    memset(pool, 0, sizeof(*pool));
    pool->object_size = object_size;
    pool->chunk_size = 64; /* Objects per allocation chunk */
    pool->chunks = NULL;
    pool->free_list = NULL;
    pool->total_objects = 0;
    pool->free_objects = 0;

    /* Pre-allocate initial objects */
    if (initial_count > 0) {
        size_t i;
        for (i = 0; i < initial_count; i++) {
            mempool_free(pool, mempool_alloc(pool));
        }
        /* Reset to empty pool with pre-allocated memory */
        pool->free_objects = 0;
    }

    return pool;
}

/*
 * Allocate from pool - extremely fast, no system calls after warm-up
 */
void *
mempool_alloc(struct MemoryPool *pool)
{
    struct PoolObject *obj;

    /* Fast path: return from free list */
    if (LIKELY(pool->free_list != NULL)) {
        obj = pool->free_list;
        pool->free_list = obj->next;
        pool->free_objects--;
        return obj;
    }

    /* Slow path: allocate a new chunk */
    {
        size_t i;
        struct PoolChunk *chunk;
        unsigned char *data;

        chunk = MALLOC(sizeof(*chunk) + pool->chunk_size * pool->object_size);
        chunk->next = pool->chunks;
        pool->chunks = chunk;

        data = (unsigned char *)(chunk + 1);

        /* Link all objects in chunk to free list (except first one) */
        for (i = 1; i < pool->chunk_size; i++) {
            struct PoolObject *obj_ptr = (struct PoolObject *)(data + i * pool->object_size);
            obj_ptr->next = pool->free_list;
            pool->free_list = obj_ptr;
            pool->free_objects++;
        }

        pool->total_objects += pool->chunk_size;

        /* Return first object from chunk */
        return data;
    }
}

/*
 * Return object to pool for reuse
 */
void
mempool_free(struct MemoryPool *pool, void *ptr)
{
    struct PoolObject *obj = (struct PoolObject *)ptr;

    obj->next = pool->free_list;
    pool->free_list = obj;
    pool->free_objects++;
}

/*
 * Destroy memory pool
 */
void
mempool_destroy(struct MemoryPool *pool)
{
    struct PoolChunk *chunk = pool->chunks;

    while (chunk) {
        struct PoolChunk *next = chunk->next;
        free(chunk);
        chunk = next;
    }

    free(pool);
}
