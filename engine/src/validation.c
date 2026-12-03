#include "validation.h"

const char *validation_error(const DiskConfig *cfg) {
    if (cfg == NULL)
        return "yapılandırma yok";

    if (cfg->min_cylinder < 0)
        return "min silindir negatif olamaz";
    if (cfg->max_cylinder > MAX_CYLINDER)
        return "max silindir çok büyük (en fazla 1000000)";
    if (cfg->min_cylinder >= cfg->max_cylinder)
        return "min silindir max silindirden küçük olmalı";

    if (cfg->initial_head < cfg->min_cylinder || cfg->initial_head > cfg->max_cylinder)
        return "başlangıç kafa konumu disk aralığının dışında";

    // enum'a her int atanabildiği için yönü ayrıca kontrol ediyoruz
    if (cfg->direction != DIR_LEFT && cfg->direction != DIR_RIGHT)
        return "geçersiz yön";

    if (cfg->request_count > MAX_REQUESTS)
        return "en fazla 1000 istek girilebilir";
    if (cfg->request_count > 0 && cfg->requests == NULL)
        return "istek listesi yok";

    for (size_t i = 0; i < cfg->request_count; i++) {
        int c = cfg->requests[i];
        if (c < cfg->min_cylinder || c > cfg->max_cylinder)
            return "istek disk aralığının dışında";
    }

    return NULL;
}

SimStatus validate_config(const DiskConfig *cfg) {
    return validation_error(cfg) == NULL ? SIM_OK : SIM_ERR_INPUT;
}
