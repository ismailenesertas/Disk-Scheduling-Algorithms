/*
 * sim_common.c — SimulationResult yaşam döngüsü ve güvenli ekleme.
 */
#include "sim_common.h"

#include "sim_alloc.h"

/* Yalnızca bu dosyada görünür (static): yola tek bir nokta ekler.
 * Kapasite aşımı programcı hatasıdır (algoritma beklenenden fazla nokta
 * üretmiş demektir); belleğin dışına yazmak yerine SIM_ERR_INTERNAL
 * döndürürüz. */
static SimStatus push_point(SimulationResult *r, int cylinder,
                            PathPointType type, bool jump)
{
    if (r->path_count >= r->path_capacity) {
        return SIM_ERR_INTERNAL;
    }
    r->head_path[r->path_count].cylinder = cylinder;
    r->head_path[r->path_count].type = type;
    r->head_path[r->path_count].jump = jump;
    r->path_count++;
    return SIM_OK;
}

void result_reset(SimulationResult *r)
{
    if (r == NULL) {
        return;
    }
    /* C11 bileşik sabit (compound literal): tüm alanlar 0 / NULL olur. */
    *r = (SimulationResult){0};
}

SimStatus result_init(SimulationResult *r, AlgorithmId alg, const DiskConfig *cfg)
{
    if (r == NULL || cfg == NULL) {
        return SIM_ERR_INPUT;
    }
    result_reset(r);
    r->algorithm = alg;

    r->service_capacity = cfg->request_count;
    r->path_capacity = cfg->request_count + 3;

    r->service_order = sim_calloc(r->service_capacity, sizeof *r->service_order);
    r->head_path = sim_calloc(r->path_capacity, sizeof *r->head_path);

    /* İki ayırmadan biri başarısızsa diğerini de bırakıp temiz bir
     * durumla dönüyoruz (kısmi ayırma sızıntısı olmasın). */
    if (r->service_order == NULL || r->head_path == NULL) {
        result_free(r);
        return SIM_ERR_MEMORY;
    }

    return push_point(r, cfg->initial_head, PT_START, false);
}

void result_free(SimulationResult *r)
{
    if (r == NULL) {
        return;
    }
    sim_free(r->service_order);
    sim_free(r->head_path);
    /* Sarkan (dangling) işaretçi bırakmamak için yapıyı sıfırla. */
    result_reset(r);
}

SimStatus result_serve(SimulationResult *r, int cylinder, bool jump)
{
    if (r == NULL || r->service_count >= r->service_capacity) {
        return SIM_ERR_INTERNAL;
    }
    SimStatus st = push_point(r, cylinder, PT_REQUEST, jump);
    if (st != SIM_OK) {
        return st;
    }
    r->service_order[r->service_count] = cylinder;
    r->service_count++;
    return SIM_OK;
}

SimStatus result_move_to_boundary(SimulationResult *r, int cylinder, bool jump)
{
    if (r == NULL) {
        return SIM_ERR_INTERNAL;
    }
    if (!jump && result_current_head(r) == cylinder) {
        return SIM_OK; /* zaten sınırdayız: tekrar eden nokta ekleme */
    }
    return push_point(r, cylinder, PT_BOUNDARY, jump);
}

int result_current_head(const SimulationResult *r)
{
    /* result_init her zaman START noktasını eklediği için path_count >= 1. */
    return r->head_path[r->path_count - 1].cylinder;
}
