#ifndef MEMORY_H
#define MEMORY_H

#include <stddef.h>

#define PAGE 4096
#define PAGES 1024
#define POOL_SIZE (PAGE * PAGES)

typedef enum { FIRST_FIT, MK } Algorithm;
typedef struct Allocator Allocator;

struct Allocator {
    size_t metadata;
    void *(*allocate)(Allocator *, size_t);
    void (*release)(Allocator *, void *);
};

Allocator *createMemoryAllocator(void *memory, size_t size, Algorithm type);
void *alloc(Allocator *a, size_t size);
void freeBlock(Allocator *a, void *ptr);
void destroyAllocator(Allocator *a);

Allocator *ff_create(void *memory, size_t size);
Allocator *mk_create(void *memory, size_t size);

#endif
