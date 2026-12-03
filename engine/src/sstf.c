// SSTF - Shortest Seek Time First
// Her adımda kafaya en yakın bekleyen istek seçilir.
// Eşit mesafede küçük silindir numarası önce seçilir.
// Zaman: O(n^2) (her adımda kalan istekleri tarıyoruz), Alan: O(n)

#include <stdlib.h>

#include "algorithms.h"
#include "metrics.h"
#include "sim_alloc.h"
#include "sim_common.h"
#include "validation.h"

SimStatus run_sstf(const DiskConfig *cfg, SimulationResult *out) {
    if (out == NULL)
        return SIM_ERR_INPUT;
    result_reset(out);

    SimStatus st = validate_config(cfg);
    if (st != SIM_OK)
        return st;

    st = result_init(out, ALG_SSTF, cfg);
    if (st != SIM_OK)
        return st;

    // kullanıcının dizisi const, bu yüzden bekleyen istekleri kopyalıyoruz
    size_t remaining = cfg->request_count;
    int *pending = sim_calloc(remaining, sizeof(int));
    if (pending == NULL) {
        result_free(out);
        return SIM_ERR_MEMORY;
    }
    for (size_t i = 0; i < remaining; i++)
        pending[i] = cfg->requests[i];

    int head = cfg->initial_head;

    while (remaining > 0) {
        // en yakın isteği bul
        size_t best = 0;
        int best_dist = abs(pending[0] - head);

        for (size_t i = 1; i < remaining; i++) {
            int dist = abs(pending[i] - head);
            if (dist < best_dist || (dist == best_dist && pending[i] < pending[best])) {
                best = i;
                best_dist = dist;
            }
        }

        head = pending[best];
        st = result_serve(out, head, false);
        if (st != SIM_OK)
            break;

        // servis edilen isteği sona taşıyıp listeden çıkar
        pending[best] = pending[remaining - 1];
        remaining--;
    }

    sim_free(pending);

    if (st != SIM_OK) {
        result_free(out);
        return st;
    }

    metrics_finalize(out);
    return SIM_OK;
}
