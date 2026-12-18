#include <stdlib.h>
#include <limits.h>
#include "memory.h"
#include <string.h>

#define CLASSES 9  // 16, 32, ..., 4096
_Static_assert(16 % _Alignof(max_align_t) == 0, "alignment");

typedef struct Node {
    struct Node *next;
} Node;

typedef struct Page {
    int size;
    int used;
    Node *free;
    struct Page *prev, *next;
} Page;

typedef struct {
    Allocator api;
    char *base;
    int count;
    Page *available[CLASSES];
    Page pages[];
} MKPool;

static int find_pages(MKPool *mk, int count){
    int run = 0;
    for (int i = 0; i < mk->count; i++){
        if (mk->pages[i].size == 0) run++;
        else run = 0;
        if (run == count) return i + 1 - count;
    }
    return -1;
}

static void add_page(MKPool *mk, Page *p, int k){
    p->next = mk->available[k];
    if (p->next) p->next->prev = p;
    mk->available[k] = p;
}

static void remove_page(MKPool *mk, Page *p, int k){
    if (p->prev) p->prev->next = p->next;
    else mk->available[k] = p->next;
    if (p->next) p->next->prev = p->prev;
    p->prev = p->next = NULL;
}

static void *mk_alloc(Allocator *api, size_t size){
    MKPool *mk = (MKPool *)api;
    if (!size || size > (size_t)mk->count * PAGE) return NULL;
    if (size > PAGE){
        int count = (size + PAGE - 1) / PAGE;
        int i = find_pages(mk, count);
        if (i < 0) return NULL;
        mk->pages[i].size = count * PAGE;
        for (int j = 1; j < count; j++) mk->pages[i+j].size = -1;
        return mk->base + i * PAGE;
    }

    int k = 0;
    while ((size_t)(16 << k) < size) k++;
    Page *p = mk->available[k];
    if (!p){
        int i = find_pages(mk, 1);
        if (i < 0) return NULL;
        p = &mk->pages[i];
        p->size = 16 << k;
        for (int offset = 0; offset < PAGE; offset += p->size){
            Node *node = (Node *)(mk->base + i * PAGE + offset);
            node->next = p->free;
            p->free = node;
        }
        add_page(mk, p, k);
    }
    Node *node = p->free;
    p->free = node->next;
    p->used++;
    if (!p->free) remove_page(mk, p, k);
    return node;
}

static void mk_free(Allocator *api, void *ptr){
    MKPool *mk = (MKPool *)api;
    Page *p = &mk->pages[((char *)ptr - mk->base) / PAGE];
    if (p->size > PAGE){
        int count = p->size / PAGE;
        memset(p, 0, count * sizeof(Page));
        return;
    }
    int k = 0;
    while ((16 << k) < p->size) k++;
    if (!p->free) add_page(mk, p, k);
    Node *node = ptr;
    node->next = p->free;
    p->free = node;
    if (--p->used == 0){
        remove_page(mk, p, k);
        *p = (Page){0};
    }
}

Allocator *mk_create(void *memory, size_t size){
    if (size > INT_MAX) return NULL;
    size_t bytes = sizeof(MKPool) + size / PAGE * sizeof(Page);
    MKPool *mk = calloc(1, bytes);
    if (!mk) return NULL;
    mk->api = (Allocator){bytes, mk_alloc, mk_free};
    mk->base = memory;
    mk->count = size / PAGE;
    return (Allocator *)mk;
}

