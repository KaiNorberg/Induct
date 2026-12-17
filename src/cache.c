#include "cache.h"

#include <assert.h>
#include <stdlib.h>
#include <string.h>

#define INDUCT_CACHE_INITIAL_BUCKETS 16

typedef struct induct_cache_entry
{
    char* key;
    void* value;
    uint64_t hash;
    uint64_t used;
    bool tombstone;
} induct_cache_entry_t;

struct induct_cache
{
    reduct_t* reduct;
    induct_cache_destroy_t destroy;
    void* user;
    uint32_t capacity;
    uint32_t count;
    uint32_t occupied;
    uint32_t buckets;
    induct_cache_entry_t* entries;
};

static uint64_t induct_cache_hash(const char* key)
{
    return reduct_hash(key, strlen(key));
}

static char* induct_cache_key_new(reduct_t* reduct, const char* key)
{
    const size_t length = strlen(key) + 1;
    char* copy = malloc(length);
    if (copy == NULL)
    {
        REDUCT_ERROR_THROW(reduct, "out of memory");
    }

    memcpy(copy, key, length);
    return copy;
}

static void induct_cache_entry_release(induct_cache_t* cache, induct_cache_entry_t* entry)
{
    assert(entry->key != NULL);

    if (cache->destroy != NULL)
    {
        cache->destroy(cache->user, entry->key, entry->value);
    }

    free(entry->key);
    entry->key = NULL;
    entry->value = NULL;
    entry->tombstone = true;
}

static void induct_cache_insert(induct_cache_t* cache, char* key, void* value, uint64_t hash, uint64_t used)
{
    const uint32_t mask = cache->buckets - 1;
    uint32_t index = (uint32_t)hash & mask;

    while (cache->entries[index].key != NULL)
    {
        index = (index + 1) & mask;
    }

    if (!cache->entries[index].tombstone)
    {
        cache->occupied++;
    }

    cache->entries[index].key = key;
    cache->entries[index].value = value;
    cache->entries[index].hash = hash;
    cache->entries[index].used = used;
    cache->entries[index].tombstone = false;
    cache->count++;
}

static void induct_cache_grow(induct_cache_t* cache)
{
    induct_cache_entry_t* previous = cache->entries;
    const uint32_t previousBuckets = cache->buckets;

    cache->buckets = (previousBuckets == 0) ? INDUCT_CACHE_INITIAL_BUCKETS : previousBuckets * 2;
    cache->entries = calloc(cache->buckets, sizeof(induct_cache_entry_t));
    if (cache->entries == NULL)
    {
        REDUCT_ERROR_THROW(cache->reduct, "out of memory");
    }
    cache->count = 0;
    cache->occupied = 0;

    for (uint32_t i = 0; i < previousBuckets; i++)
    {
        if (previous[i].key != NULL)
        {
            induct_cache_insert(cache, previous[i].key, previous[i].value, previous[i].hash, previous[i].used);
        }
    }

    free(previous);
}

static induct_cache_entry_t* induct_cache_find(const induct_cache_t* cache, const char* key, uint64_t hash)
{
    if (cache->buckets == 0)
    {
        return NULL;
    }

    const uint32_t mask = cache->buckets - 1;
    uint32_t index = (uint32_t)hash & mask;

    while (cache->entries[index].key != NULL || cache->entries[index].tombstone)
    {
        induct_cache_entry_t* entry = &cache->entries[index];
        if (entry->key != NULL && entry->hash == hash && strcmp(entry->key, key) == 0)
        {
            return entry;
        }
        index = (index + 1) & mask;
    }

    return NULL;
}

static void induct_cache_evict(induct_cache_t* cache)
{
    induct_cache_entry_t* oldest = NULL;
    for (uint32_t i = 0; i < cache->buckets; i++)
    {
        induct_cache_entry_t* entry = &cache->entries[i];
        if (entry->key == NULL)
        {
            continue;
        }

        if (oldest == NULL || entry->used < oldest->used)
        {
            oldest = entry;
        }
    }

    if (oldest != NULL)
    {
        induct_cache_entry_release(cache, oldest);
        cache->count--;
    }
}

induct_cache_t* induct_cache_new(reduct_t* reduct, uint32_t capacity, induct_cache_destroy_t destroy, void* user)
{
    induct_cache_t* cache = calloc(1, sizeof(induct_cache_t));
    if (cache == NULL)
    {
        REDUCT_ERROR_THROW(reduct, "out of memory");
    }

    cache->reduct = reduct;
    cache->capacity = capacity;
    cache->destroy = destroy;
    cache->user = user;
    induct_cache_grow(cache);

    return cache;
}

void induct_cache_free(induct_cache_t* cache)
{
    if (cache == NULL)
    {
        return;
    }

    induct_cache_clear(cache);
    free(cache);
}

void induct_cache_clear(induct_cache_t* cache)
{
    assert(cache != NULL);

    for (uint32_t i = 0; i < cache->buckets; i++)
    {
        if (cache->entries[i].key != NULL)
        {
            induct_cache_entry_release(cache, &cache->entries[i]);
        }
    }

    free(cache->entries);
    cache->entries = NULL;
    cache->buckets = 0;
    cache->count = 0;
    cache->occupied = 0;
}

void* induct_cache_get(induct_cache_t* cache, const char* key, uint64_t now)
{
    assert(cache != NULL);
    assert(key != NULL);

    induct_cache_entry_t* entry = induct_cache_find(cache, key, induct_cache_hash(key));
    if (entry == NULL)
    {
        return NULL;
    }

    entry->used = now;
    return entry->value;
}

bool induct_cache_put(induct_cache_t* cache, const char* key, void* value, uint64_t now)
{
    assert(cache != NULL);

    if (key == NULL || value == NULL)
    {
        return false;
    }

    const uint64_t hash = induct_cache_hash(key);

    induct_cache_entry_t* existing = induct_cache_find(cache, key, hash);
    if (existing != NULL)
    {
        if (cache->destroy != NULL && existing->value != value)
        {
            cache->destroy(cache->user, existing->key, existing->value);
        }

        existing->value = value;
        existing->used = now;
        return true;
    }

    if (cache->capacity != 0 && cache->count >= cache->capacity)
    {
        induct_cache_evict(cache);
    }

    if ((cache->occupied + 1) * 4 >= cache->buckets * 3)
    {
        induct_cache_grow(cache);
    }

    induct_cache_insert(cache, induct_cache_key_new(cache->reduct, key), value, hash, now);
    return true;
}

void induct_cache_remove(induct_cache_t* cache, const char* key)
{
    assert(cache != NULL);

    if (key == NULL)
    {
        return;
    }

    induct_cache_entry_t* entry = induct_cache_find(cache, key, induct_cache_hash(key));
    if (entry == NULL)
    {
        return;
    }

    induct_cache_entry_release(cache, entry);
    cache->count--;
}

uint32_t induct_cache_count(const induct_cache_t* cache)
{
    assert(cache != NULL);

    return cache->count;
}
