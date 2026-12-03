#include "metrics.h"

long long metrics_step_distance(const SimulationResult *r, size_t i) {
    if (r == NULL || i == 0 || i >= r->path_count)
        return 0;

    long long d = (long long)r->head_path[i].cylinder - r->head_path[i - 1].cylinder;
    if (d < 0)
        d = -d;
    return d;
}

void metrics_finalize(SimulationResult *r) {
    if (r == NULL)
        return;

    // toplam = ardışık noktalar arasındaki farkların toplamı (jump dahil)
    long long total = 0;
    for (size_t i = 1; i < r->path_count; i++)
        total += metrics_step_distance(r, i);
    r->total_head_movement = total;

    // kuyruk boşsa sıfıra bölmemek için ortalamayı 0 alıyoruz
    if (r->service_count == 0)
        r->average_head_movement = 0.0;
    else
        r->average_head_movement = (double)total / r->service_count;
}
