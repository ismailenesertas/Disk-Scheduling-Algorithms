// SCAN (asansör algoritması)
// Kafa seçilen yönde ilerleyip o taraftaki istekleri sırayla işler.
// Karşı tarafta bekleyen istek varsa önce disk sınırına kadar gider,
// sonra yön değiştirip kalanları işler. Karşı tarafta istek yoksa
// sınıra gitmez (ADR-0001).
// Zaman: O(n log n) (sıralama), Alan: O(n)

#include "algorithms.h"
#include "metrics.h"
#include "sim_alloc.h"
#include "sim_common.h"
#include "validation.h"

SimStatus run_scan(const DiskConfig *cfg, SimulationResult *out) {
    if (out == NULL)
        return SIM_ERR_INPUT;
    result_reset(out);

    SimStatus st = validate_config(cfg);
    if (st != SIM_OK)
        return st;

    st = result_init(out, ALG_SCAN, cfg);
    if (st != SIM_OK)
        return st;

    size_t n = cfg->request_count;
    int *sorted = sorted_requests(cfg);
    if (sorted == NULL) {
        result_free(out);
        return SIM_ERR_MEMORY;
    }

    if (cfg->direction == DIR_RIGHT) {
        // k: kafaya eşit veya büyük ilk istek. Sağ taraf k..n-1, sol taraf 0..k-1
        size_t k = first_at_least(sorted, n, cfg->initial_head);

        for (size_t i = k; i < n && st == SIM_OK; i++)
            st = result_serve(out, sorted[i], false);

        if (st == SIM_OK && k > 0) {
            st = result_move_to_boundary(out, cfg->max_cylinder, false);
            // geri dönerken büyükten küçüğe (i-1 kullanıyoruz, size_t negatif olamaz)
            for (size_t i = k; i > 0 && st == SIM_OK; i--)
                st = result_serve(out, sorted[i - 1], false);
        }
    } else {
        // k: kafadan büyük ilk istek. Sol taraf (<= kafa) 0..k-1, sağ taraf k..n-1
        size_t k = first_at_least(sorted, n, cfg->initial_head + 1);

        for (size_t i = k; i > 0 && st == SIM_OK; i--)
            st = result_serve(out, sorted[i - 1], false);

        if (st == SIM_OK && k < n) {
            st = result_move_to_boundary(out, cfg->min_cylinder, false);
            for (size_t i = k; i < n && st == SIM_OK; i++)
                st = result_serve(out, sorted[i], false);
        }
    }

    sim_free(sorted);

    if (st != SIM_OK) {
        result_free(out);
        return st;
    }

    metrics_finalize(out);
    return SIM_OK;
}
