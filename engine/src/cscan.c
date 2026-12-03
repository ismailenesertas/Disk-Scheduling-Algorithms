// C-SCAN (Circular SCAN)
// Kafa istekleri sadece bir yönde işler. O yöndeki istekler bitince,
// geride bekleyen istek varsa sınıra gider, diğer uca atlar (jump)
// ve aynı yönde devam eder. Atlama mesafesi toplama dahil.
// Geride istek yoksa sınıra gitmez (ADR-0001).
// Zaman: O(n log n), Alan: O(n)

#include "algorithms.h"
#include "metrics.h"
#include "sim_alloc.h"
#include "sim_common.h"
#include "validation.h"

// Diğer uca atlama. O uçta zaten bir istek varsa ayrı bir sınır noktası
// eklemeden doğrudan o isteğe atlıyoruz. Kaç istek servis edildiğini
// (0 veya 1) served'a yazar.
static SimStatus jump_to(SimulationResult *out, int edge, int first_request, size_t *served) {
    *served = 0;
    if (first_request == edge) {
        *served = 1;
        return result_serve(out, first_request, true);
    }
    return result_move_to_boundary(out, edge, true);
}

SimStatus run_cscan(const DiskConfig *cfg, SimulationResult *out) {
    if (out == NULL)
        return SIM_ERR_INPUT;
    result_reset(out);

    SimStatus st = validate_config(cfg);
    if (st != SIM_OK)
        return st;

    st = result_init(out, ALG_CSCAN, cfg);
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

        // kafanın sağındakiler (küçükten büyüğe)
        for (size_t i = k; i < n && st == SIM_OK; i++)
            st = result_serve(out, sorted[i], false);

        // solda kalanlar varsa: max'a git, min'e atla, yine sağa doğru işle
        if (st == SIM_OK && k > 0) {
            size_t skip = 0;
            st = result_move_to_boundary(out, cfg->max_cylinder, false);
            if (st == SIM_OK)
                st = jump_to(out, cfg->min_cylinder, sorted[0], &skip);

            for (size_t i = skip; i < k && st == SIM_OK; i++)
                st = result_serve(out, sorted[i], false);
        }
    } else {
        size_t k = first_at_least(sorted, n, cfg->initial_head + 1);

        // kafanın solundakiler (büyükten küçüğe)
        for (size_t i = k; i > 0 && st == SIM_OK; i--)
            st = result_serve(out, sorted[i - 1], false);

        // sağda kalanlar varsa: min'e git, max'a atla, yine sola doğru işle
        if (st == SIM_OK && k < n) {
            size_t skip = 0;
            st = result_move_to_boundary(out, cfg->min_cylinder, false);
            if (st == SIM_OK)
                st = jump_to(out, cfg->max_cylinder, sorted[n - 1], &skip);

            for (size_t i = n - skip; i > k && st == SIM_OK; i--)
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
