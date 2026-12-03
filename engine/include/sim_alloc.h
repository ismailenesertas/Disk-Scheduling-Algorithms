#ifndef SIM_ALLOC_H
#define SIM_ALLOC_H

#include <stddef.h>

// malloc/calloc/free sarmalayıcıları. Kaç blok açık kaldığını sayıyorlar,
// testlerde bellek sızıntısını bununla kontrol ediyoruz (MinGW'de valgrind yok).
void *sim_malloc(size_t size);
void *sim_calloc(size_t count, size_t size);
void sim_free(void *ptr);
long sim_alloc_live_count(void);

#endif
