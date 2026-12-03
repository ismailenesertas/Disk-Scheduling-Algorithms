#include "algorithms.h"
#include "sim_common.h"
#include "test_framework.h"
#include "test_suites.h"

static const int std_req[] = {98, 183, 37, 122, 14, 124, 65, 67};

static void test_standard_right(void) {
    DiskConfig cfg = {0, 199, 53, DIR_RIGHT, std_req, LEN(std_req)};
    SimulationResult r;
    CHECK_INT(SIM_OK, run_scan(&cfg, &r));

    int order[] = {65, 67, 98, 122, 124, 183, 37, 14};
    PathPoint path[] = {
        {53, PT_START, false},
        {65, PT_REQUEST, false}, {67, PT_REQUEST, false}, {98, PT_REQUEST, false},
        {122, PT_REQUEST, false}, {124, PT_REQUEST, false}, {183, PT_REQUEST, false},
        {199, PT_BOUNDARY, false},
        {37, PT_REQUEST, false}, {14, PT_REQUEST, false}
    };
    int steps[] = {12, 2, 31, 24, 2, 59, 16, 162, 23};

    CHECK_INT(ALG_SCAN, r.algorithm);
    CHECK_ORDER(&r, order);
    CHECK_PATH(&r, path);
    CHECK_STEPS(&r, steps);
    CHECK_INT(331, r.total_head_movement);
    CHECK_DOUBLE(331.0 / 8, r.average_head_movement);
    result_free(&r);
}

static void test_standard_left(void) {
    DiskConfig cfg = {0, 199, 53, DIR_LEFT, std_req, LEN(std_req)};
    SimulationResult r;
    CHECK_INT(SIM_OK, run_scan(&cfg, &r));

    int order[] = {37, 14, 65, 67, 98, 122, 124, 183};
    PathPoint path[] = {
        {53, PT_START, false},
        {37, PT_REQUEST, false}, {14, PT_REQUEST, false},
        {0, PT_BOUNDARY, false},
        {65, PT_REQUEST, false}, {67, PT_REQUEST, false}, {98, PT_REQUEST, false},
        {122, PT_REQUEST, false}, {124, PT_REQUEST, false}, {183, PT_REQUEST, false}
    };
    int steps[] = {16, 23, 14, 65, 2, 31, 24, 2, 59};

    CHECK_ORDER(&r, order);
    CHECK_PATH(&r, path);
    CHECK_STEPS(&r, steps);
    CHECK_INT(236, r.total_head_movement);
    CHECK_DOUBLE(29.5, r.average_head_movement);
    result_free(&r);
}

static void test_empty_queue(void) {
    DiskConfig right = {0, 199, 53, DIR_RIGHT, NULL, 0};
    DiskConfig left = {0, 199, 53, DIR_LEFT, NULL, 0};
    SimulationResult a, b;
    CHECK_INT(SIM_OK, run_scan(&right, &a));
    CHECK_INT(SIM_OK, run_scan(&left, &b));

    // kuyruk boşsa kafa hiç hareket etmez, sınıra da gitmez
    PathPoint path[] = {{53, PT_START, false}};
    CHECK_PATH(&a, path);
    CHECK_PATH(&b, path);
    CHECK_INT(0, a.total_head_movement);
    CHECK_DOUBLE(0.0, b.average_head_movement);
    result_free(&a);
    result_free(&b);
}

static void test_single_request_same_side(void) {
    int req[] = {100};
    DiskConfig cfg = {0, 199, 53, DIR_RIGHT, req, 1};
    SimulationResult r;
    CHECK_INT(SIM_OK, run_scan(&cfg, &r));

    // karşı tarafta istek yok, sınıra gidilmez
    PathPoint path[] = {{53, PT_START, false}, {100, PT_REQUEST, false}};
    CHECK_PATH(&r, path);
    CHECK_INT(47, r.total_head_movement);
    result_free(&r);
}

static void test_single_request_other_side(void) {
    int req[] = {10};
    DiskConfig right = {0, 199, 53, DIR_RIGHT, req, 1};
    DiskConfig left = {0, 199, 53, DIR_LEFT, req, 1};
    SimulationResult a, b;
    CHECK_INT(SIM_OK, run_scan(&right, &a));
    CHECK_INT(SIM_OK, run_scan(&left, &b));

    // RIGHT: istek arkada kaldığı için önce 199'a gidip dönüyor
    PathPoint path_a[] = {{53, PT_START, false}, {199, PT_BOUNDARY, false}, {10, PT_REQUEST, false}};
    int steps_a[] = {146, 189};
    CHECK_PATH(&a, path_a);
    CHECK_STEPS(&a, steps_a);
    CHECK_INT(335, a.total_head_movement);

    // LEFT: istek zaten gidilen yönde
    PathPoint path_b[] = {{53, PT_START, false}, {10, PT_REQUEST, false}};
    CHECK_PATH(&b, path_b);
    CHECK_INT(43, b.total_head_movement);
    result_free(&a);
    result_free(&b);
}

static void test_no_boundary_needed(void) {
    // tüm istekler gidilen yönde: SCAN burada LOOK gibi davranır
    int req[] = {70, 60};
    DiskConfig cfg = {0, 199, 53, DIR_RIGHT, req, 2};
    SimulationResult r;
    CHECK_INT(SIM_OK, run_scan(&cfg, &r));

    PathPoint path[] = {{53, PT_START, false}, {60, PT_REQUEST, false}, {70, PT_REQUEST, false}};
    CHECK_PATH(&r, path);
    CHECK_INT(17, r.total_head_movement);
    result_free(&r);
}

static void test_duplicate_requests(void) {
    int req[] = {67, 10, 67};
    DiskConfig cfg = {0, 199, 53, DIR_RIGHT, req, 3};
    SimulationResult r;
    CHECK_INT(SIM_OK, run_scan(&cfg, &r));

    int order[] = {67, 67, 10};
    int steps[] = {14, 0, 132, 189};
    CHECK_ORDER(&r, order);
    CHECK_STEPS(&r, steps);
    CHECK_INT(335, r.total_head_movement);
    result_free(&r);
}

static void test_request_at_head(void) {
    int req1[] = {40, 53};
    int req2[] = {60, 53};
    DiskConfig right = {0, 199, 53, DIR_RIGHT, req1, 2};
    DiskConfig left = {0, 199, 53, DIR_LEFT, req2, 2};
    SimulationResult a, b;
    CHECK_INT(SIM_OK, run_scan(&right, &a));
    CHECK_INT(SIM_OK, run_scan(&left, &b));

    // kafadaki istek iki yönde de hemen (0 mesafe) servis edilir
    PathPoint path_a[] = {{53, PT_START, false}, {53, PT_REQUEST, false},
                          {199, PT_BOUNDARY, false}, {40, PT_REQUEST, false}};
    int steps_a[] = {0, 146, 159};
    CHECK_PATH(&a, path_a);
    CHECK_STEPS(&a, steps_a);
    CHECK_INT(305, a.total_head_movement);

    PathPoint path_b[] = {{53, PT_START, false}, {53, PT_REQUEST, false},
                          {0, PT_BOUNDARY, false}, {60, PT_REQUEST, false}};
    int steps_b[] = {0, 53, 60};
    CHECK_PATH(&b, path_b);
    CHECK_STEPS(&b, steps_b);
    CHECK_INT(113, b.total_head_movement);
    result_free(&a);
    result_free(&b);
}

static void test_request_at_max(void) {
    // son istek tam 199'da: ayrıca 199 sınır noktası eklenmemeli
    int req[] = {199, 10};
    DiskConfig cfg = {0, 199, 53, DIR_RIGHT, req, 2};
    SimulationResult r;
    CHECK_INT(SIM_OK, run_scan(&cfg, &r));

    PathPoint path[] = {{53, PT_START, false}, {199, PT_REQUEST, false}, {10, PT_REQUEST, false}};
    int steps[] = {146, 189};
    CHECK_PATH(&r, path);
    CHECK_STEPS(&r, steps);
    CHECK_INT(335, r.total_head_movement);
    result_free(&r);
}

static void test_request_at_min(void) {
    int req[] = {100, 0};
    DiskConfig cfg = {0, 199, 53, DIR_LEFT, req, 2};
    SimulationResult r;
    CHECK_INT(SIM_OK, run_scan(&cfg, &r));

    PathPoint path[] = {{53, PT_START, false}, {0, PT_REQUEST, false}, {100, PT_REQUEST, false}};
    int steps[] = {53, 100};
    CHECK_PATH(&r, path);
    CHECK_STEPS(&r, steps);
    CHECK_INT(153, r.total_head_movement);
    result_free(&r);
}

static void test_head_at_boundary(void) {
    // kafa zaten 199'da ve sağa bakıyor: tekrar 199 eklenmemeli
    int req[] = {50};
    DiskConfig cfg = {0, 199, 199, DIR_RIGHT, req, 1};
    SimulationResult r;
    CHECK_INT(SIM_OK, run_scan(&cfg, &r));

    PathPoint path[] = {{199, PT_START, false}, {50, PT_REQUEST, false}};
    CHECK_PATH(&r, path);
    CHECK_INT(149, r.total_head_movement);
    result_free(&r);
}

static void test_input_not_changed(void) {
    int req[] = {98, 183, 37};
    DiskConfig cfg = {0, 199, 53, DIR_RIGHT, req, 3};
    SimulationResult r;
    CHECK_INT(SIM_OK, run_scan(&cfg, &r));

    // sıralama kopya üzerinde yapılmalı
    CHECK_INT(98, req[0]);
    CHECK_INT(183, req[1]);
    CHECK_INT(37, req[2]);
    result_free(&r);
}

static void test_invalid_input(void) {
    int ok[] = {10, 20};
    int too_big[] = {10, 200};
    DiskConfig req_big = {0, 199, 53, DIR_RIGHT, too_big, 2};
    DiskConfig bad_dir = {0, 199, 53, (Direction)5, ok, 2};
    DiskConfig cfg = {0, 199, 53, DIR_RIGHT, ok, 2};
    SimulationResult r;

    CHECK_INT(SIM_ERR_INPUT, run_scan(NULL, &r));
    CHECK(r.head_path == NULL);
    CHECK_INT(SIM_ERR_INPUT, run_scan(&req_big, &r));
    CHECK(r.head_path == NULL);
    CHECK_INT(SIM_ERR_INPUT, run_scan(&bad_dir, &r));
    CHECK(r.head_path == NULL);
    CHECK_INT(SIM_ERR_INPUT, run_scan(&cfg, NULL));
}

void test_scan_suite(void) {
    print_suite("SCAN");
    RUN_TEST(test_standard_right);
    RUN_TEST(test_standard_left);
    RUN_TEST(test_empty_queue);
    RUN_TEST(test_single_request_same_side);
    RUN_TEST(test_single_request_other_side);
    RUN_TEST(test_no_boundary_needed);
    RUN_TEST(test_duplicate_requests);
    RUN_TEST(test_request_at_head);
    RUN_TEST(test_request_at_max);
    RUN_TEST(test_request_at_min);
    RUN_TEST(test_head_at_boundary);
    RUN_TEST(test_input_not_changed);
    RUN_TEST(test_invalid_input);
}
