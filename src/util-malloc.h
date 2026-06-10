/*
    Memory allocation utilities with built-in optimizations

    This provides safe memory allocation wrappers that:
    1. Never return NULL (abort on failure)
    2. Track memory usage for debugging
    3. Support memory pooling for frequently allocated objects
    4. Include branch prediction hints for hot paths
*/

#ifndef UTIL_MALLOC_H
#define UTIL_MALLOC_H

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

/*
 * Branch prediction hints for hot paths
 */
#if defined(__GNUC__) || defined(__clang__)
    #define LIKELY(x)       __builtin_expect(!!(x), 1)
    #define UNLIKELY(x)     __builtin_expect(!!(x), 0)
#else
    #define LIKELY(x)       (x)
    #define UNLIKELY(x)     (x)
#endif

/*
 * Prefetch hints for cache optimization
 */
#if defined(__GNUC__) || defined(__clang__)
    #define PREFETCH_READ(addr)   __builtin_prefetch(addr, 0, 3)
    #define PREFETCH_WRITE(addr)  __builtin_prefetch(addr, 1, 3)
#else
    #define PREFETCH_READ(addr)   ((void)0)
    #define PREFETCH_WRITE(addr)  ((void)0)
#endif

/*
 * Force inline for small hot functions
 * Uses __inline__ for maximum portability across compilers
 */
#if defined(_MSC_VER)
    #define INLINE_HOT  static __forceinline
#elif defined(__GNUC__) || defined(__clang__)
    #define INLINE_HOT  static __inline__ __attribute__((always_inline))
#else
    #define INLINE_HOT  static __inline
#endif

/*
 * Integer overflow safe allocation wrapper
 */
void *REALLOCARRAY(void *p, size_t count, size_t size);

/*
 * Zero-initialized allocation
 */
void *CALLOC(size_t count, size_t size);

/*
 * Standard allocation - never returns NULL
 */
void *MALLOC(size_t size);

/*
 * Reallocation - never returns NULL
 */
void *REALLOC(void *p, size_t size);

/*
 * String duplication
 */
char *STRDUP(const char *str);

/*
 * Memory tracking (for debugging)
 */
#ifdef DEBUG_MEMORY
void malloc_reset_tracking(void);
uint64_t malloc_get_used(void);
uint64_t malloc_get_peak(void);
#endif

/*
 * Memory pool for frequently allocated objects
 * Reduces malloc/free overhead for small objects
 */
struct MemoryPool;

/*
 * Create a memory pool for objects of a specific size
 * @param object_size  Size of each object in the pool
 * @param initial_count Number of objects to pre-allocate
 */
struct MemoryPool *mempool_create(size_t object_size, size_t initial_count);

/*
 * Allocate an object from the pool (never returns NULL)
 */
void *mempool_alloc(struct MemoryPool *pool);

/*
 * Return an object to the pool for reuse
 */
void mempool_free(struct MemoryPool *pool, void *ptr);

/*
 * Destroy a memory pool and free all objects
 */
void mempool_destroy(struct MemoryPool *pool);

#endif
