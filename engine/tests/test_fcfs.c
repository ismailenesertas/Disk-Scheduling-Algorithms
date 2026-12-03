/*
 * test_fcfs.c — FCFS birim testleri.
 *
 * Standart senaryo (Silberschatz): disk 0–199, kafa 53,
 * kuyruk 98, 183, 37, 122, 14, 124, 65, 67.
 */
#include "test_suites.h"

#include "algorithms.h"
#include "sim_common.h"
#include "test_framework.h"

static const int STD_REQ[] = {98, 183, 37, 122, 14, 124, 65, 67};
#define STD_N (sizeof STD_REQ / sizeof STD_REQ[0])

static DiskConfig make_cfg(int min, int max, int head, Direction dir,
                           const int *req, size_t n)
{
    DiskConfig c = {min, max, head, dir, req, n};
    return c;
}

/* 1) Standart örnek: tam yol, sıra, adımlar, toplam ve ortalama. */
static void test_fcfs_standard(void)
{
    DiskConfig cfg = make_cfg(0, 199, 53, DIR_RIGHT, STD_REQ, STD_N);
    SimulationResult r;
    CHECK_EQ_INT(SIM_OK, run_fcfs(&cfg, &r));

    CHECK_EQ_INT(ALG_FCFS, r.algorithm);
    CHECK_ORDER(&r, 98, 183, 37, 122, 14, 124, 65, 67);
    CHECK_PATH(&r, P_START(53), P_REQ(98), P_REQ(183), P_REQ(37), P_REQ(122),
               P_REQ(14), P_REQ(124), P_REQ(65), P_REQ(67));
    CHECK_STEPS(&r, 45, 85, 146, 85, 108, 110, 59, 2);
    CHECK_EQ_INT(640, r.total_head_movement);
    CHECK_EQ_DBL(80.0, r.average_head_movement);

    result_free(&r);
}

/* 2) Boş kuyruk: yalnızca START noktası, sıfıra bölme yok. */
static void test_fcfs_empty_queue(void)
{
    DiskConfig cfg = make_cfg(0, 199, 53, DIR_RIGHT, NULL, 0);
    SimulationResult r;
    CHECK_EQ_INT(SIM_OK, run_fcfs(&cfg, &r));

    CHECK_EQ_INT(0, r.service_count);
    CHECK_PATH(&r, P_START(53));
    CHECK_EQ_INT(0, r.total_head_movement);
    CHECK_EQ_DBL(0.0, r.average_head_movement);

    result_free(&r);
}

/* 3) Tek istek. */
static void test_fcfs_single_request(void)
{
    const int req[] = {100};
    DiskConfig cfg = make_cfg(0, 199, 53, DIR_RIGHT, req, 1);
    SimulationResult r;
    CHECK_EQ_INT(SIM_OK, run_fcfs(&cfg, &r));

    CHECK_ORDER(&r, 100);
    CHECK_PATH(&r, P_START(53), P_REQ(100));
    CHECK_STEPS(&r, 47);
    CHECK_EQ_INT(47, r.total_head_movement);
    CHECK_EQ_DBL(47.0, r.average_head_movement);

    result_free(&r);
}

/* 4) Tekrarlanan istek: 67 iki kez servis edilir, ikinci hareket 0. */
static void test_fcfs_duplicate_requests(void)
{
    const int req[] = {67, 67, 10};
    DiskConfig cfg = make_cfg(0, 199, 53, DIR_RIGHT, req, 3);
    SimulationResult r;
    CHECK_EQ_INT(SIM_OK, run_fcfs(&cfg, &r));

    CHECK_ORDER(&r, 67, 67, 10);
    CHECK_PATH(&r, P_START(53), P_REQ(67), P_REQ(67), P_REQ(10));
    CHECK_STEPS(&r, 14, 0, 57);
    CHECK_EQ_INT(71, r.total_head_movement);
    CHECK_EQ_DBL(71.0 / 3.0, r.average_head_movement);

    result_free(&r);
}

/* 5) Başlangıç konumuyla aynı silindir: 0 mesafeli servis sayılır. */
static void test_fcfs_request_at_head(void)
{
    const int req[] = {53, 60};
    DiskConfig cfg = make_cfg(0, 199, 53, DIR_RIGHT, req, 2);
    SimulationResult r;
    CHECK_EQ_INT(SIM_OK, run_fcfs(&cfg, &r));

    CHECK_ORDER(&r, 53, 60);
    CHECK_PATH(&r, P_START(53), P_REQ(53), P_REQ(60));
    CHECK_STEPS(&r, 0, 7);
    CHECK_EQ_INT(7, r.total_head_movement);
    CHECK_EQ_DBL(3.5, r.average_head_movement);

    result_free(&r);
}

/* 6) Minimum sınırdaki istek: BOUNDARY değil REQUEST olarak işaretlenir. */
static void test_fcfs_min_boundary_request(void)
{
    const int req[] = {0};
    DiskConfig cfg = make_cfg(0, 199, 53, DIR_RIGHT, req, 1);
    SimulationResult r;
    CHECK_EQ_INT(SIM_OK, run_fcfs(&cfg, &r));

    CHECK_PATH(&r, P_START(53), P_REQ(0));
    CHECK_EQ_INT(53, r.total_head_movement);

    result_free(&r);
}

/* 7) Maksimum sınırdaki istek. */
static void test_fcfs_max_boundary_request(void)
{
    const int req[] = {199};
    DiskConfig cfg = make_cfg(0, 199, 53, DIR_RIGHT, req, 1);
    SimulationResult r;
    CHECK_EQ_INT(SIM_OK, run_fcfs(&cfg, &r));

    CHECK_PATH(&r, P_START(53), P_REQ(199));
    CHECK_EQ_INT(146, r.total_head_movement);

    result_free(&r);
}

/* 8) LEFT ve RIGHT: FCFS yönü yok sayar, sonuçlar birebir aynı olmalı. */
static void test_fcfs_direction_ignored(void)
{
    DiskConfig left = make_cfg(0, 199, 53, DIR_LEFT, STD_REQ, STD_N);
    DiskConfig right = make_cfg(0, 199, 53, DIR_RIGHT, STD_REQ, STD_N);
    SimulationResult a, b;
    CHECK_EQ_INT(SIM_OK, run_fcfs(&left, &a));
    CHECK_EQ_INT(SIM_OK, run_fcfs(&right, &b));

    CHECK_EQ_INT(b.total_head_movement, a.total_head_movement);
    CHECK_EQ_INT(b.path_count, a.path_count);
    for (size_t i = 0; i < a.path_count && i < b.path_count; i++) {
        CHECK_EQ_INT(b.head_path[i].cylinder, a.head_path[i].cylinder);
    }

    result_free(&a);
    result_free(&b);
}

/* Geçersiz girdi senaryosu için yardımcı: SIM_ERR_INPUT dönmeli ve
 * out bellek tutmamalı (sıfırlanmış). */
static void expect_invalid(const DiskConfig *cfg)
{
    SimulationResult r;
    CHECK_EQ_INT(SIM_ERR_INPUT, run_fcfs(cfg, &r));
    CHECK(r.head_path == NULL);
    CHECK(r.service_order == NULL);
    CHECK_EQ_INT(0, r.path_count);
    result_free(&r);   /* sıfır yapıda güvenli olmalı */
}

/* 9) Geçersiz girdiler. */
static void test_fcfs_invalid_input(void)
{
    const int ok_req[] = {10, 20};
    const int out_of_range[] = {10, 200};
    const int negative[] = {-1};

    expect_invalid(NULL);                                                   /* cfg NULL */
    expect_invalid(&(DiskConfig){0, 199, 200, DIR_RIGHT, ok_req, 2});       /* head > max */
    expect_invalid(&(DiskConfig){0, 199, -1, DIR_RIGHT, ok_req, 2});        /* head < min */
    expect_invalid(&(DiskConfig){0, 199, 53, DIR_RIGHT, out_of_range, 2});  /* istek > max */
    expect_invalid(&(DiskConfig){0, 199, 53, DIR_RIGHT, negative, 1});      /* istek < min */
    expect_invalid(&(DiskConfig){199, 199, 199, DIR_RIGHT, NULL, 0});       /* min == max */
    expect_invalid(&(DiskConfig){200, 100, 150, DIR_RIGHT, NULL, 0});       /* min > max */
    expect_invalid(&(DiskConfig){-5, 199, 53, DIR_RIGHT, NULL, 0});         /* min < 0 */
    expect_invalid(&(DiskConfig){0, DISKSIM_MAX_CYLINDER + 1, 53, DIR_RIGHT, NULL, 0});
    expect_invalid(&(DiskConfig){0, 199, 53, DIR_RIGHT, NULL, 3});          /* NULL kuyruk, n>0 */
    expect_invalid(&(DiskConfig){0, 199, 53, (Direction)7, ok_req, 2});     /* geçersiz yön */
    expect_invalid(&(DiskConfig){0, 199, 53, DIR_RIGHT, ok_req,
                                 DISKSIM_MAX_REQUESTS + 1});                /* limit aşımı */

    /* out NULL */
    DiskConfig cfg = make_cfg(0, 199, 53, DIR_RIGHT, ok_req, 2);
    CHECK_EQ_INT(SIM_ERR_INPUT, run_fcfs(&cfg, NULL));
}

/* 10) Algoritma kullanıcının kuyruğunu değiştirmemeli (const sözleşmesi). */
static void test_fcfs_input_not_modified(void)
{
    int req[] = {98, 183, 37};
    DiskConfig cfg = make_cfg(0, 199, 53, DIR_RIGHT, req, 3);
    SimulationResult r;
    CHECK_EQ_INT(SIM_OK, run_fcfs(&cfg, &r));
    CHECK_EQ_INT(98, req[0]);
    CHECK_EQ_INT(183, req[1]);
    CHECK_EQ_INT(37, req[2]);
    result_free(&r);
}

void test_fcfs_suite(void)
{
    tf_suite("FCFS");
    RUN_TEST(test_fcfs_standard);
    RUN_TEST(test_fcfs_empty_queue);
    RUN_TEST(test_fcfs_single_request);
    RUN_TEST(test_fcfs_duplicate_requests);
    RUN_TEST(test_fcfs_request_at_head);
    RUN_TEST(test_fcfs_min_boundary_request);
    RUN_TEST(test_fcfs_max_boundary_request);
    RUN_TEST(test_fcfs_direction_ignored);
    RUN_TEST(test_fcfs_invalid_input);
    RUN_TEST(test_fcfs_input_not_modified);
}
