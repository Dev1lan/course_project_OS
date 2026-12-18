#define _DEFAULT_SOURCE
#include "memory.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <time.h>

#define N 512
#define ROUNDS 200

static int order[ROUNDS][N];
static size_t sizes[ROUNDS][N];

static void prepare(void){
    srand(42);
    for (int r = 0; r < ROUNDS; r++){
        for (int i = 0; i < N; i++){
            sizes[r][i] = 1 + rand() % 2048;
            order[r][i] = i;
        }
        for (int i = N - 1; i > 0; i--){
            int j = rand() % (i + 1);
            int tmp = order[r][i];
            order[r][i] = order[r][j];
            order[r][j] = tmp;
        }
    }
}

static double now(void){
    struct timespec t;
    if (clock_gettime(CLOCK_MONOTONIC, &t) != 0){
        perror("clock_gettime");
        exit(EXIT_FAILURE);
    }
    return t.tv_sec * 1e9 + t.tv_nsec;
}

static int benchmark(Allocator *a, int mixed){
    void *blocks[N];
    double allocation = 0, release = 0;
    for (int r = 0; r <= ROUNDS; r++){
        int row = r ? r - 1 : 0;
        double start = now();
        for (int i = 0; i < N; i++){
            blocks[i] = alloc(a, mixed ? sizes[row][i] : 64);
        }
        double elapsed = now() - start;
        for (int i = 0; i < N; i++){
            if (!blocks[i]){
                fprintf(stderr, "Allocation failed in benchmark\n");
                return 1;
            }
        }
        start = now();
        for (int i = 0; i < N; i++){
            freeBlock(a, blocks[order[row][i]]);
        }
        double freed = now() - start;
        if (r){
            allocation += elapsed;
            release += freed;
        }
    }
    printf("%s %.2f %.2f\n", mixed ? "1-2048" : "64",
           allocation / (N * ROUNDS), release / (N * ROUNDS));
    return 0;
}

static int run(void *pool, Algorithm type){
    Allocator *a = createMemoryAllocator(pool, POOL_SIZE, type);
    if (!a) return 1;
    printf("\n%s metadata=%zu\n", type == MK ? "McKusick-Karels" : "First Fit", a->metadata);
    printf("bytes blocks payload/pool payload/total\n");
    int fixed[] = {16, 64, 65, 256, 257, 1000, 4097};
    static void *blocks[POOL_SIZE / 16];
    for (size_t j = 0; j < sizeof(fixed)/sizeof(fixed[0]); j++){
        int n = 0;
        void *ptr;
        while ((ptr = alloc(a, fixed[j]))) blocks[n++] = ptr;
        double payload = 100.0 * n * fixed[j];
        printf("%d %d %.2f%% %.2f%%\n", fixed[j], n, payload / POOL_SIZE,
               payload / (POOL_SIZE + a->metadata));
        while (n) freeBlock(a, blocks[--n]);
    }
    printf("bytes alloc_ns free_ns\n");
    int error = benchmark(a, 0) || benchmark(a, 1);
    destroyAllocator(a);
    return error;
}

int main(void){
    void *pool = mmap(NULL, POOL_SIZE, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (pool == MAP_FAILED){
        perror("mmap");
        return 1;
    }
    memset(pool, 0, POOL_SIZE);
    prepare();
    int error = run(pool, FIRST_FIT) || run(pool, MK);
    if (munmap(pool, POOL_SIZE) != 0){
        perror("munmap");
        return 1;
    }
    return error;
}
