#include "arena.h"
#include <string.h>

void arena_init(MemoryArena *a, uint8_t *mem, size_t capacity) {
    a->base = mem;
    a->capacity = capacity;
    a->offset = 0U;
}

void *arena_alloc(MemoryArena *a, size_t bytes, size_t align) {
    if (a == NULL || a->base == NULL || bytes == 0U) {
        return NULL;
    }
    if (align == 0U) {
        align = 1U;
    }
    size_t aligned = (a->offset + (align - 1U)) & ~(align - 1U);
    if (aligned > a->capacity || bytes > (a->capacity - aligned)) {
        return NULL;
    }
    void *ptr = a->base + aligned;
    memset(ptr, 0, bytes);
    a->offset = aligned + bytes;
    return ptr;
}

void arena_reset(MemoryArena *a) {
    if (a != NULL) {
        a->offset = 0U;
    }
}
