/*
 * metrics.h — Performans ölçütlerinin hesaplanması.
 *
 * Algoritmalar yalnızca "kafa nereye gitti" bilgisini (head_path)
 * üretir; mesafe hesabı her algoritma için aynı olduğundan burada,
 * tek bir yerde yapılır. Böylece altı algoritma aynı formülle ölçülür.
 */
#ifndef METRICS_H
#define METRICS_H

#include "disk_types.h"

/* head_path[i-1] -> head_path[i] arasındaki mesafe (i >= 1). */
long long metrics_step_distance(const SimulationResult *r, size_t i);

/* total_head_movement  = Σ |path[i] - path[i-1]|  (jump dahil)
 * average_head_movement = total / service_count  (service_count 0 ise 0.0) */
void metrics_finalize(SimulationResult *r);

#endif /* METRICS_H */
