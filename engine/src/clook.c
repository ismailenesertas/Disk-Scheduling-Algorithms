// C-LOOK
// C-SCAN gibi istekleri tek yönde işler ama sınıra gitmez.
// Gidilen yöndeki son istekten, diğer taraftaki en uç isteğe atlar
// (jump) ve aynı yönde devam eder. Atlama mesafesi toplama dahil.
// Zaman: O(n log n), Alan: O(n)

#include "algorithms.h"
#include "metrics.h"
#include "sim_alloc.h"
#include "sim_common.h"
#include "validation.h"

SimStatus run_clook(const DiskConfig *cfg, SimulationResult *out) {
    if (out == NULL)
        return SIM_ERR_INPUT;
    result_reset(out);

    SimStatus st = validate_config(cfg);
    if (st != SIM_OK)
        return st;

    st = result_init(out, ALG_CLOOK, cfg);
    if (st != SIM_OK)
        return st;

    size_t n = cfg->request_count;
    int *sorted = sorted_requests(cfg);
    if (sorted == NULL) {
        result_free(out);
        return SIM_ERR_MEMORY;
    }

    if (cfg->direction == DIR_RIGHT) {
        size_t k = first_at_least(sorted, n, cfg->initial_head);

        for (size_t i = k; i < n && st == SIM_OK; i++)
            st = result_serve(out, sorted[i], false);

        // solda kalan varsa en küçüğüne atla, sonra yine sağa doğru devam et
        if (st == SIM_OK && k > 0) {
            st = result_serve(out, sorted[0], true);
            for (size_t i = 1; i < k && st == SIM_OK; i++)
                st = result_serve(out, sorted[i], false);
        }
    } else {
        size_t k = first_at_least(sorted, n, cfg->initial_head + 1);

        for (size_t i = k; i > 0 && st == SIM_OK; i--)
            st = result_serve(out, sorted[i - 1], false);

        // sağda kalan varsa en büyüğüne atla, sonra yine sola doğru devam et
        if (st == SIM_OK && k < n) {
            st = result_serve(out, sorted[n - 1], true);
            for (size_t i = n - 1; i > k && st == SIM_OK; i--)
                st = result_serve(out, sorted[i - 1], false);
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
