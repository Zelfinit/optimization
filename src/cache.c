#include "cache_project.h"

void cache_init(Cache *cache,
                int capacity,
                int replacement_policy,
                int write_policy,
                int allocation_policy) {
    int i;

    cache->capacity = capacity;
    cache->replacement_policy = replacement_policy;
    cache->write_policy = write_policy;
    cache->allocation_policy = allocation_policy;
    cache->clock = 0;
    cache->random_state = 1;

    cache->hits = 0;
    cache->misses = 0;
    cache->evictions = 0;
    cache->write_backs = 0;
    cache->lower_level_writes = 0;

    for (i = 0; i < MAX_CACHE_LINES; i++) {
        cache->lines[i].valid = 0;
        cache->lines[i].line_number = 0;
        cache->lines[i].dirty = 0;
        cache->lines[i].inserted_at = 0;
        cache->lines[i].last_used_at = 0;
    }
}

int cache_find_line(const Cache *cache, int line_number) {
    int i;

    for (i = 0; i < cache->capacity; i++) {
        if (cache->lines[i].valid &&
            cache->lines[i].line_number == line_number) {
            return i;
        }
    }
    return -1;
}

int choose_fifo(const Cache *cache) {
    int victim = 0;
    int i;

    for (i = 1; i < cache->capacity; i++) {
        if (cache->lines[i].inserted_at < cache->lines[victim].inserted_at) {
            victim = i;
        }
    }
    return victim;
}

int choose_lru(const Cache *cache) {
    int victim = 0;
    int i;

    for (i = 1; i < cache->capacity; i++) {
        if (cache->lines[i].last_used_at < cache->lines[victim].last_used_at) {
            victim = i;
        }
    }
    return victim;
}

int choose_random(Cache *cache) {
    return supplied_random_slot(cache);
}

static void write_back_if_dirty(Cache *cache, CacheLine *line) {
    if (line->valid && line->dirty) {
        cache->write_backs++;
        cache->lower_level_writes++;
        line->dirty = 0;
    }
}

static int choose_victim(Cache *cache) {
    if (cache->replacement_policy == REPLACEMENT_FIFO) {
        return choose_fifo(cache);
    }
    if (cache->replacement_policy == REPLACEMENT_LRU) {
        return choose_lru(cache);
    }
    return choose_random(cache);
}

static int load_line(Cache *cache, int line_number) {
    int slot = -1;
    int i;

    for (i = 0; i < cache->capacity; i++) {
        if (!cache->lines[i].valid) {
            slot = i;
            break;
        }
    }

    if (slot == -1) {
        slot = choose_victim(cache);
        write_back_if_dirty(cache, &cache->lines[slot]);
        cache->evictions++;
    }

    cache->lines[slot].valid = 1;
    cache->lines[slot].line_number = line_number;
    cache->lines[slot].dirty = 0;
    cache->lines[slot].inserted_at = cache->clock;
    return slot;
}

void cache_access(Cache *cache, int byte_address, int is_write) {
    int line_number = byte_address / CACHE_LINE_BYTES;
    int slot = cache_find_line(cache, line_number);

    if (slot != -1) {
        cache->hits++;
    } else {
        cache->misses++;
        if (!is_write || cache->allocation_policy == WRITE_ALLOCATE) {
            slot = load_line(cache, line_number);
        }
    }

    if (slot != -1) {
        cache->lines[slot].last_used_at = cache->clock;
    }

    if (is_write) {
        if (slot != -1 && cache->write_policy == WRITE_BACK) {
            cache->lines[slot].dirty = 1;
        } else {
            cache->lower_level_writes++;
        }
    }

    cache->clock++;
}

void cache_flush(Cache *cache) {
    int i;

    for (i = 0; i < cache->capacity; i++) {
        write_back_if_dirty(cache, &cache->lines[i]);
    }
}
