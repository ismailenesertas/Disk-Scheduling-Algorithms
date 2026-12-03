#ifndef METRICS_H
#define METRICS_H

#include "disk_types.h"

// head_path[i-1] ile head_path[i] arasındaki mesafe
long long metrics_step_distance(const SimulationResult *r, size_t i);

// Toplam ve ortalama kafa hareketini hesaplar
void metrics_finalize(SimulationResult *r);

#endif
