/*
 * sim_alloc.h — Sayaçlı bellek ayırma sarmalayıcıları.
 *
 * Windows/MinGW ortamında AddressSanitizer ve valgrind bulunmadığı için
 * bellek sızıntısını kendimiz ölçüyoruz: her başarılı ayırma sayacı 1
 * artırır, her free 1 azaltır. Testler her senaryodan sonra sayacın
 * başlangıç değerine döndüğünü doğrular.
 *
 * Motorun tüm dinamik bellek işlemleri bu fonksiyonlardan geçmelidir.
 */
#ifndef SIM_ALLOC_H
#define SIM_ALLOC_H

#include <stddef.h>

void *sim_malloc(size_t size);
void *sim_calloc(size_t count, size_t size);
void sim_free(void *ptr);

/* Şu anda serbest bırakılmamış blok sayısı. */
long sim_alloc_live_count(void);

#endif /* SIM_ALLOC_H */
