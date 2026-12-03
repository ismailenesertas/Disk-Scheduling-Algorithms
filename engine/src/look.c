// LOOK
// SCAN gibi çalışır ama disk sınırına kadar gitmez. Gidilen yöndeki
// son istekte yön değiştirir.
// Zaman: O(n log n), Alan: O(n)

#include "algorithms.h"
#include "metrics.h"
#include "sim_alloc.h"
#include "sim_common.h"
#include "validation.h"

SimStatus run_look(const DiskConfig *cfg, SimulationResult *out) {
    if (out == NULL)
        return SIM_ERR_INPUT;
    result_reset(out);

    SimStatus st = validate_config(cfg);
    if (st != SIM_OK)
        return st;

    st = result_init(out, ALG_LOOK, cfg);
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

        // önce sağdakiler, sonra soldakiler büyükten küçüğe
        for (size_t i = k; i < n && st == SIM_OK; i++)
            st = result_serve(out, sorted[i], false);
        for (size_t i = k; i > 0 && st == SIM_OK; i--)
            st = result_serve(out, sorted[i - 1], false);
    } else {
        size_t k = first_at_least(sorted, n, cfg->initial_head + 1);

        // önce soldakiler büyükten küçüğe, sonra sağdakiler
        for (size_t i = k; i > 0 && st == SIM_OK; i--)
            st = result_serve(out, sorted[i - 1], false);
        for (size_t i = k; i < n && st == SIM_OK; i++)
            st = result_serve(out, sorted[i], false);
    }

    sim_free(sorted);

    if (st != SIM_OK) {
        result_free(out);
        return st;
    }

    metrics_finalize(out);
    return SIM_OK;
}
