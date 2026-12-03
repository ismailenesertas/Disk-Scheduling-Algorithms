#include "sim_common.h"

#include <stdlib.h>

#include "sim_alloc.h"

static SimStatus add_point(SimulationResult *r, int cylinder, PathPointType type, bool jump) {
    // Kapasite dolduysa algoritmada hata var demektir, dizinin dışına yazmıyoruz
    if (r->path_count >= r->path_capacity)
        return SIM_ERR_INTERNAL;

    PathPoint *p = &r->head_path[r->path_count];
    p->cylinder = cylinder;
    p->type = type;
    p->jump = jump;
    r->path_count++;
    return SIM_OK;
}

void result_reset(SimulationResult *r) {
    if (r != NULL)
        *r = (SimulationResult){0};
}

SimStatus result_init(SimulationResult *r, AlgorithmId alg, const DiskConfig *cfg) {
    if (r == NULL || cfg == NULL)
        return SIM_ERR_INPUT;

    result_reset(r);
    r->algorithm = alg;

    // yol en fazla: başlangıç + her istek + 2 sınır noktası
    r->service_capacity = cfg->request_count;
    r->path_capacity = cfg->request_count + 3;

    r->service_order = sim_calloc(r->service_capacity, sizeof(int));
    r->head_path = sim_calloc(r->path_capacity, sizeof(PathPoint));

    if (r->service_order == NULL || r->head_path == NULL) {
        result_free(r);   // biri ayrıldıysa onu da bırak
        return SIM_ERR_MEMORY;
    }

    return add_point(r, cfg->initial_head, PT_START, false);
}

void result_free(SimulationResult *r) {
    if (r == NULL)
        return;
    sim_free(r->service_order);
    sim_free(r->head_path);
    result_reset(r);   // işaretçiler NULL olsun, iki kez free edilmesin
}

SimStatus result_serve(SimulationResult *r, int cylinder, bool jump) {
    if (r == NULL || r->service_count >= r->service_capacity)
        return SIM_ERR_INTERNAL;

    SimStatus st = add_point(r, cylinder, PT_REQUEST, jump);
    if (st != SIM_OK)
        return st;

    r->service_order[r->service_count] = cylinder;
    r->service_count++;
    return SIM_OK;
}

SimStatus result_move_to_boundary(SimulationResult *r, int cylinder, bool jump) {
    if (r == NULL)
        return SIM_ERR_INTERNAL;

    // son istek zaten sınırdaysa aynı noktayı tekrar ekleme
    if (!jump && result_current_head(r) == cylinder)
        return SIM_OK;

    return add_point(r, cylinder, PT_BOUNDARY, jump);
}

int result_current_head(const SimulationResult *r) {
    // result_init başlangıç noktasını eklediği için path_count en az 1
    return r->head_path[r->path_count - 1].cylinder;
}

static int compare_int(const void *a, const void *b) {
    int x = *(const int *)a;
    int y = *(const int *)b;
    // x - y yazmadık çünkü büyük sayılarda taşabilir
    return (x > y) - (x < y);
}

int *sorted_requests(const DiskConfig *cfg) {
    int *arr = sim_calloc(cfg->request_count, sizeof(int));
    if (arr == NULL)
        return NULL;

    for (size_t i = 0; i < cfg->request_count; i++)
        arr[i] = cfg->requests[i];

    qsort(arr, cfg->request_count, sizeof(int), compare_int);
    return arr;
}

size_t first_at_least(const int *arr, size_t n, int value) {
    size_t i = 0;
    while (i < n && arr[i] < value)
        i++;
    return i;
}
