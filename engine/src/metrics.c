/*
 * metrics.c — Toplam ve ortalama kafa hareketi.
 */
#include "metrics.h"

long long metrics_step_distance(const SimulationResult *r, size_t i)
{
    if (r == NULL || i == 0 || i >= r->path_count) {
        return 0;
    }
    /* Çıkarmayı long long'da yapıyoruz: int - int taşabilir mi diye
     * düşünmek zorunda kalmamak için (limitlerimizde taşmaz ama
     * savunmacı programlama). llabs yerine elle mutlak değer. */
    long long d = (long long)r->head_path[i].cylinder -
                  (long long)r->head_path[i - 1].cylinder;
    return d < 0 ? -d : d;
}

void metrics_finalize(SimulationResult *r)
{
    if (r == NULL) {
        return;
    }
    long long total = 0;
    for (size_t i = 1; i < r->path_count; i++) {
        total += metrics_step_distance(r, i);
    }
    r->total_head_movement = total;

    /* Sıfıra bölme koruması: boş kuyrukta ortalama tanımsızdır,
     * sözleşme gereği 0.0 raporlanır. */
    r->average_head_movement =
        (r->service_count == 0) ? 0.0
                                : (double)total / (double)r->service_count;
}
