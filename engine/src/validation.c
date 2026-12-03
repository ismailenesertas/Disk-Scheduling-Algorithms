#include "validation.h"

SimStatus validate_config(const DiskConfig *cfg) {
    if (cfg == NULL)
        return SIM_ERR_INPUT;

    // silindir aralığı: 0 <= min < max <= MAX_CYLINDER
    if (cfg->min_cylinder < 0 || cfg->max_cylinder > MAX_CYLINDER)
        return SIM_ERR_INPUT;
    if (cfg->min_cylinder >= cfg->max_cylinder)
        return SIM_ERR_INPUT;

    if (cfg->initial_head < cfg->min_cylinder || cfg->initial_head > cfg->max_cylinder)
        return SIM_ERR_INPUT;

    // enum'a her int atanabildiği için yönü ayrıca kontrol ediyoruz
    if (cfg->direction != DIR_LEFT && cfg->direction != DIR_RIGHT)
        return SIM_ERR_INPUT;

    if (cfg->request_count > MAX_REQUESTS)
        return SIM_ERR_INPUT;
    if (cfg->request_count > 0 && cfg->requests == NULL)
        return SIM_ERR_INPUT;

    for (size_t i = 0; i < cfg->request_count; i++) {
        int c = cfg->requests[i];
        if (c < cfg->min_cylinder || c > cfg->max_cylinder)
            return SIM_ERR_INPUT;
    }

    return SIM_OK;
}
