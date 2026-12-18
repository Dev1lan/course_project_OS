#include "memory.h"
#include <stdint.h>
#include <stdlib.h>

Allocator *createMemoryAllocator(void *memory, size_t size, Algorithm type){
    if (!memory || (uintptr_t)memory % _Alignof(max_align_t) || size < PAGE || size % PAGE || size > PTRDIFF_MAX) return NULL;
    if (type == FIRST_FIT) return ff_create(memory, size);
    if (type == MK) return mk_create(memory, size);
    return NULL;
}

void *alloc(Allocator *a, size_t size){
    if (!a || !size) return NULL;
    return a->allocate(a, size);
}

void freeBlock(Allocator *a, void *ptr){
    if (a && ptr) a->release(a, ptr);
}

void destroyAllocator(Allocator *a){
    free(a);
}
