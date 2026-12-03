/*
 * algorithms.h — Disk zamanlama algoritmalarının ortak arayüzü.
 *
 * Her algoritma aynı imzaya sahiptir:
 *     SimStatus run_xxx(const DiskConfig *cfg, SimulationResult *out);
 *
 * Sözleşme:
 *  - cfg değiştirilmez (const).
 *  - Başarıda (SIM_OK) out doldurulur; çağıran result_free(out) çağırmalıdır.
 *  - Hatada out sıfırlanmış durumdadır (bellek tutmaz); result_free
 *    yine de güvenle çağrılabilir.
 *
 * Diğer algoritmalar ilgili geliştirme aşamalarında eklenecektir.
 */
#ifndef ALGORITHMS_H
#define ALGORITHMS_H

#include "disk_types.h"

SimStatus run_fcfs(const DiskConfig *cfg, SimulationResult *out);

#endif /* ALGORITHMS_H */
