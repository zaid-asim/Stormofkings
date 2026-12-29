#ifndef RELIC_ARENA_H
#define RELIC_ARENA_H

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

typedef struct {
    uint8_t *base;
    size_t   capacity;
    size_t   offset;
} MemoryArena;

void  arena_init(MemoryArena *a, uint8_t *mem, size_t capacity);
void *arena_alloc(MemoryArena *a, size_t bytes, size_t align);
void  arena_reset(MemoryArena *a);

#endif /* RELIC_ARENA_H */
