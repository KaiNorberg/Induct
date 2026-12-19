#pragma once

#include <reduct/reduct.h>

#include <stdbool.h>
#include <stdint.h>

/**
 * @file cache.h
 * @brief Internal byte keyed cache
 */

/**
 * @brief Callback invoked to release the value of an entry.
 *
 * @param user The user pointer of the cache.
 * @param key The NUL-terminated copy of the key of the entry being released.
 * @param value The value of the entry being released.
 */
typedef void (*induct_cache_destroy_t)(void* user, const char* key, void* value);

typedef struct induct_cache induct_cache_t;

/**
 * @brief Create a new cache.
 *
 * @param reduct The Reduct context used to report allocation failures, can be `NULL`.
 * @param capacity The maximum number of entries, or zero for an unbounded cache.
 * @param destroy The callback used to release values, can be `NULL`.
 * @param user The user pointer passed to the destroy callback.
 * @return The new cache.
 */
induct_cache_t* induct_cache_new(reduct_t* reduct, uint32_t capacity, induct_cache_destroy_t destroy, void* user);

/**
 * @brief Free a cache and all of its entries.
 *
 * @param cache The cache to free, can be `NULL`.
 */
void induct_cache_free(induct_cache_t* cache);

/**
 * @brief Look up an entry and mark it as recently used.
 *
 * @param cache The cache.
 * @param key The key bytes to look up.
 * @param keyLength Length of `key` in bytes.
 * @param now The current monotonic time in nanoseconds, used to order entries by recency.
 * @return The value of the entry, or `NULL` if no entry matches the key.
 */
void* induct_cache_get(induct_cache_t* cache, const char* key, size_t keyLength, uint64_t now);

/**
 * @brief Insert or replace an entry.
 *
 * @param cache The cache.
 * @param key The key bytes of the entry, copied by the cache.
 * @param keyLength Length of `key` in bytes.
 * @param value The value of the entry.
 * @param now The current monotonic time in nanoseconds.
 * @return `true` on success, `false` if the key or value is unusable.
 */
bool induct_cache_put(induct_cache_t* cache, const char* key, size_t keyLength, void* value, uint64_t now);

/**
 * @brief Remove an entry, releasing its value.
 *
 * @param cache The cache.
 * @param key The key bytes of the entry to remove.
 * @param keyLength Length of `key` in bytes.
 */
void induct_cache_remove(induct_cache_t* cache, const char* key, size_t keyLength);

/**
 * @brief Remove every entry, releasing all values.
 *
 * @param cache The cache.
 */
void induct_cache_clear(induct_cache_t* cache);

/**
 * @brief Get the number of entries in the cache.
 *
 * @param cache The cache.
 * @return The number of entries.
 */
uint32_t induct_cache_count(const induct_cache_t* cache);