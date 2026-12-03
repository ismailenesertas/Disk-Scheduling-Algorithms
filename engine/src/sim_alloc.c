#include "sim_alloc.h"

#include <stdlib.h>

static long live_blocks = 0;

void *sim_malloc(size_t size) {
    // malloc(0) NULL dönebiliyor, hata ile karışmasın diye en az 1 byte
    if (size == 0)
        size = 1;

    void *p = malloc(size);
    if (p != NULL)
        live_blocks++;
    return p;
}

void *sim_calloc(size_t count, size_t size) {
    if (count == 0)
        count = 1;
    if (size == 0)
        size = 1;

    void *p = calloc(count, size);
    if (p != NULL)
        live_blocks++;
    return p;
}

void sim_free(void *ptr) {
    if (ptr == NULL)
        return;
    live_blocks--;
    free(ptr);
}

long sim_alloc_live_count(void) {
    return live_blocks;
}
