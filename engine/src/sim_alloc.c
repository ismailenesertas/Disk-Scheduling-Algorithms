/*
 * sim_alloc.c — Sayaçlı malloc/calloc/free.
 * Not: Motor tek iş parçacıklıdır (single-threaded); sayaç için
 * senkronizasyon gerekmez.
 */
#include "sim_alloc.h"

#include <stdlib.h>

static long live_blocks = 0;

void *sim_malloc(size_t size)
{
    /* malloc(0) standartta NULL veya benzersiz bir işaretçi döndürebilir.
     * Bu belirsizliği yok etmek için en az 1 bayt istiyoruz; böylece
     * NULL her zaman "bellek yetersiz" anlamına gelir. */
    void *p = malloc(size == 0 ? 1 : size);
    if (p != NULL) {
        live_blocks++;
    }
    return p;
}

void *sim_calloc(size_t count, size_t size)
{
    /* calloc, count*size çarpımındaki taşmayı kendisi kontrol eder
     * (taşma varsa NULL döner) — malloc(count*size)'a göre güvenlidir. */
    void *p = calloc(count == 0 ? 1 : count, size == 0 ? 1 : size);
    if (p != NULL) {
        live_blocks++;
    }
    return p;
}

void sim_free(void *ptr)
{
    /* free(NULL) zararsızdır ama sayacı bozmamak için atlıyoruz. */
    if (ptr == NULL) {
        return;
    }
    live_blocks--;
    free(ptr);
}

long sim_alloc_live_count(void)
{
    return live_blocks;
}
