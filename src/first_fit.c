#include <stdlib.h>
#include "memory.h"

typedef struct Block {
    size_t size;
    struct Block *next;
} Block;
_Static_assert(sizeof(Block) % _Alignof(max_align_t) == 0, "alignment");

typedef struct {
    Allocator api;
    Block *head;
    size_t capacity;
} FirstFit;

static void *ff_alloc(Allocator *api, size_t size){
    FirstFit *ff = (FirstFit *)api;
    if (size > ff->capacity) return NULL;
    size_t a = _Alignof(max_align_t);
    size = (size + a - 1) / a * a;

    Block **link = &ff->head;
    while (*link && (*link)->size < size){
        link = &(*link)->next;
    }
    Block *block = *link;
    if (!block) return NULL;

    if (block->size - size >= sizeof(Block) + a){
        Block *rest = (Block *)((char *)(block + 1) + size);
        rest->size = block->size - size - sizeof(Block);
        rest->next = block->next;
        block->size = size;
        *link = rest;
    } else {
        *link = block->next;
    }
    return block + 1;
}

static void merge(Block *block){
    Block *next = block->next;
    if (next && (char *)(block + 1) + block->size == (char *)next){
        block->size += sizeof(Block) + next->size;
        block->next = next->next;
    }
}

static void ff_free(Allocator *api, void *ptr){
    FirstFit *ff = (FirstFit *)api;
    Block *block = (Block *)ptr - 1;
    Block *prev = NULL;
    Block **link = &ff->head;
    while (*link && (char *)*link < (char *)block){
        prev = *link;
        link = &prev->next;
    }
    block->next = *link;
    *link = block;
    merge(block);
    if (prev) merge(prev);
}

Allocator *ff_create(void *memory, size_t size){
    FirstFit *ff = malloc(sizeof(*ff));
    if (!ff) return NULL;
    ff->api = (Allocator){sizeof(*ff), ff_alloc, ff_free};
    ff->capacity = size - sizeof(Block);
    ff->head = memory;
    ff->head->size = ff->capacity;
    ff->head->next = NULL;
    return (Allocator *)ff;
}

