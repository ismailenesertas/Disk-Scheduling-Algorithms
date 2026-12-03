// FCFS - First Come First Served
// İstekler geldiği sırayla işlenir, kafanın konumu ve yönü önemli değil.
// Zaman: O(n), Alan: O(n)

#include "algorithms.h"
#include "metrics.h"
#include "sim_common.h"
#include "validation.h"

SimStatus run_fcfs(const DiskConfig *cfg, SimulationResult *out) {
    if (out == NULL)
        return SIM_ERR_INPUT;
    result_reset(out);   // hata durumunda da out temiz kalsın

    SimStatus st = validate_config(cfg);
    if (st != SIM_OK)
        return st;

    st = result_init(out, ALG_FCFS, cfg);
    if (st != SIM_OK)
        return st;

    for (size_t i = 0; i < cfg->request_count; i++) {
        st = result_serve(out, cfg->requests[i], false);
        if (st != SIM_OK) {
            result_free(out);
            return st;
        }
    }

    metrics_finalize(out);
    return SIM_OK;
}
