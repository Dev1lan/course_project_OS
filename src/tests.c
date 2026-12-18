#define _DEFAULT_SOURCE
#include <sys/mman.h>
#include "memory.h"
#undef NDEBUG
#include <assert.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

static void check(void *pool, Algorithm type){
    Allocator *a = createMemoryAllocator(pool, POOL_SIZE, type);
    assert(a);
    freeBlock(a, NULL);
    assert(!alloc(a, 0) && !alloc(a, SIZE_MAX));
    unsigned char *ptr[128] = {0};
    size_t size[128];
    srand(11);
    for (int i = 0; i < 5000; i++){
        int s = rand() % 128;
        if (ptr[s]){
            for (size_t j = 0; j < size[s]; j++) assert(ptr[s][j] == s);
            freeBlock(a, ptr[s]);
            ptr[s] = NULL;
        }
        if (i >= 4872) continue;
        size[s] = 1 + rand() % 9000;
        ptr[s] = alloc(a, size[s]);
        assert(ptr[s] && (uintptr_t)ptr[s] % _Alignof(max_align_t) == 0);
        assert(ptr[s] >= (unsigned char *)pool);
        assert(ptr[s] + size[s] <= (unsigned char *)pool + POOL_SIZE);
        memset(ptr[s], s, size[s]);
    }
    for (int s = 0; s < 128; s++){
        if (!ptr[s]) continue;
        for (size_t j = 0; j < size[s]; j++) assert(ptr[s][j] == s);
        freeBlock(a, ptr[s]);
    }
    void *all = alloc(a, POOL_SIZE - 16);
    assert(all && !alloc(a, 1));
    freeBlock(a, all);
    destroyAllocator(a);
}

int main(void){
    char *pool = mmap(NULL, POOL_SIZE, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    assert(pool != MAP_FAILED);
    assert(!createMemoryAllocator(NULL, PAGE, MK));
    assert(!createMemoryAllocator(pool, PAGE - 1, FIRST_FIT));
    check(pool, FIRST_FIT);
    check(pool, MK);

    for (Algorithm type = FIRST_FIT; type <= MK; type++){
        Allocator *x = createMemoryAllocator(pool, PAGE, type);
        Allocator *y = createMemoryAllocator(pool + PAGE, PAGE, type);
        assert(x && y);
        void *one = alloc(x, PAGE - 16);
        void *two = alloc(y, PAGE - 16);
        assert(one && two && one != two && !alloc(x, 1));
        freeBlock(x, one);
        assert(!alloc(y, 1));
        freeBlock(y, two);
        destroyAllocator(x);
        destroyAllocator(y);
    }

    Allocator *ff = createMemoryAllocator(pool, POOL_SIZE, FIRST_FIT);
    assert(ff);
    void *a = alloc(ff, 64);
    void *b = alloc(ff, 128);
    void *c = alloc(ff, 64);
    freeBlock(ff, b);
    assert(alloc(ff, 96) == b);
    freeBlock(ff, a);
    freeBlock(ff, c);
    freeBlock(ff, b);
    assert(alloc(ff, POOL_SIZE - 16) == a);
    destroyAllocator(ff);

    Allocator *mk = createMemoryAllocator(pool, POOL_SIZE, MK);
    assert(mk);
    void *p[PAGES];
    for (int i = 0; i < PAGES; i++){
        p[i] = alloc(mk, PAGE);
        assert(p[i]);
    }
    assert(!alloc(mk, 16));
    for (int i = 0; i < PAGES; i += 2) freeBlock(mk, p[i]);
    assert(!alloc(mk, PAGE + 1));
    for (int i = 1; i < PAGES; i += 2) freeBlock(mk, p[i]);
    assert(alloc(mk, POOL_SIZE) == pool);
    destroyAllocator(mk);
    assert(munmap(pool, POOL_SIZE) == 0);
    puts("OK");
}
