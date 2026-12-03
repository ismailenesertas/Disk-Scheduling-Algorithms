#include "algorithms.h"
#include "sim_common.h"
#include "test_framework.h"
#include "test_suites.h"

static const int std_req[] = {98, 183, 37, 122, 14, 124, 65, 67};

static void test_standard(void) {
    DiskConfig cfg = {0, 199, 53, DIR_RIGHT, std_req, LEN(std_req)};
    SimulationResult r;
    CHECK_INT(SIM_OK, run_sstf(&cfg, &r));

    int order[] = {65, 67, 37, 14, 98, 122, 124, 183};
    PathPoint path[] = {
        {53, PT_START, false},
        {65, PT_REQUEST, false}, {67, PT_REQUEST, false}, {37, PT_REQUEST, false},
        {14, PT_REQUEST, false}, {98, PT_REQUEST, false}, {122, PT_REQUEST, false},
        {124, PT_REQUEST, false}, {183, PT_REQUEST, false}
    };
    int steps[] = {12, 2, 30, 23, 84, 24, 2, 59};

    CHECK_INT(ALG_SSTF, r.algorithm);
    CHECK_ORDER(&r, order);
    CHECK_PATH(&r, path);
    CHECK_STEPS(&r, steps);
    CHECK_INT(236, r.total_head_movement);
    CHECK_DOUBLE(29.5, r.average_head_movement);
    result_free(&r);
}

static void test_empty_queue(void) {
    DiskConfig cfg = {0, 199, 53, DIR_RIGHT, NULL, 0};
    SimulationResult r;
    CHECK_INT(SIM_OK, run_sstf(&cfg, &r));

    PathPoint path[] = {{53, PT_START, false}};
    CHECK_PATH(&r, path);
    CHECK_INT(0, r.total_head_movement);
    CHECK_DOUBLE(0.0, r.average_head_movement);
    result_free(&r);
}

static void test_single_request(void) {
    int req[] = {100};
    DiskConfig cfg = {0, 199, 53, DIR_RIGHT, req, 1};
    SimulationResult r;
    CHECK_INT(SIM_OK, run_sstf(&cfg, &r));

    int steps[] = {47};
    CHECK_STEPS(&r, steps);
    CHECK_DOUBLE(47.0, r.average_head_movement);
    result_free(&r);
}

static void test_tie_picks_smaller(void) {
    // 40 ve 60 kafaya eşit uzaklıkta (10), küçük olan 40 seçilmeli.
    // Girdi sırası ters olsa da sonuç aynı olmalı.
    int req1[] = {40, 60};
    int req2[] = {60, 40};
    DiskConfig c1 = {0, 199, 50, DIR_RIGHT, req1, 2};
    DiskConfig c2 = {0, 199, 50, DIR_RIGHT, req2, 2};
    SimulationResult a, b;
    CHECK_INT(SIM_OK, run_sstf(&c1, &a));
    CHECK_INT(SIM_OK, run_sstf(&c2, &b));

    int order[] = {40, 60};
    int steps[] = {10, 20};
    CHECK_ORDER(&a, order);
    CHECK_ORDER(&b, order);
    CHECK_STEPS(&a, steps);
    CHECK_INT(30, b.total_head_movement);
    result_free(&a);
    result_free(&b);
}

static void test_duplicate_requests(void) {
    int req[] = {67, 10, 67};
    DiskConfig cfg = {0, 199, 53, DIR_RIGHT, req, 3};
    SimulationResult r;
    CHECK_INT(SIM_OK, run_sstf(&cfg, &r));

    int order[] = {67, 67, 10};
    int steps[] = {14, 0, 57};
    CHECK_ORDER(&r, order);
    CHECK_STEPS(&r, steps);
    CHECK_INT(71, r.total_head_movement);
    result_free(&r);
}

static void test_request_at_head(void) {
    int req[] = {60, 53};
    DiskConfig cfg = {0, 199, 53, DIR_RIGHT, req, 2};
    SimulationResult r;
    CHECK_INT(SIM_OK, run_sstf(&cfg, &r));

    // mesafe 0 olduğu için 53 hemen servis edilir
    PathPoint path[] = {{53, PT_START, false}, {53, PT_REQUEST, false}, {60, PT_REQUEST, false}};
    int steps[] = {0, 7};
    CHECK_PATH(&r, path);
    CHECK_STEPS(&r, steps);
    CHECK_DOUBLE(3.5, r.average_head_movement);
    result_free(&r);
}

static void test_min_boundary(void) {
    int req[] = {199, 0};
    DiskConfig cfg = {0, 199, 53, DIR_RIGHT, req, 2};
    SimulationResult r;
    CHECK_INT(SIM_OK, run_sstf(&cfg, &r));

    PathPoint path[] = {{53, PT_START, false}, {0, PT_REQUEST, false}, {199, PT_REQUEST, false}};
    int steps[] = {53, 199};
    CHECK_PATH(&r, path);
    CHECK_STEPS(&r, steps);
    CHECK_INT(252, r.total_head_movement);
    result_free(&r);
}

static void test_max_boundary(void) {
    int req[] = {0, 199};
    DiskConfig cfg = {0, 199, 150, DIR_RIGHT, req, 2};
    SimulationResult r;
    CHECK_INT(SIM_OK, run_sstf(&cfg, &r));

    PathPoint path[] = {{150, PT_START, false}, {199, PT_REQUEST, false}, {0, PT_REQUEST, false}};
    int steps[] = {49, 199};
    CHECK_PATH(&r, path);
    CHECK_STEPS(&r, steps);
    CHECK_INT(248, r.total_head_movement);
    result_free(&r);
}

static void test_direction_ignored(void) {
    DiskConfig left = {0, 199, 53, DIR_LEFT, std_req, LEN(std_req)};
    SimulationResult r;
    CHECK_INT(SIM_OK, run_sstf(&left, &r));

    int order[] = {65, 67, 37, 14, 98, 122, 124, 183};
    CHECK_ORDER(&r, order);
    CHECK_INT(236, r.total_head_movement);
    result_free(&r);
}

static void test_far_request_waits(void) {
    // Starvation örneği: 0 kuyruğa ilk gelen istek ama kafanın etrafında
    // yakın istekler olduğu için en sona kalıyor.
    int req[] = {0, 98, 102, 96, 104};
    DiskConfig cfg = {0, 199, 100, DIR_RIGHT, req, 5};
    SimulationResult r;
    CHECK_INT(SIM_OK, run_sstf(&cfg, &r));

    int order[] = {98, 96, 102, 104, 0};
    int steps[] = {2, 2, 6, 2, 104};
    CHECK_ORDER(&r, order);
    CHECK_STEPS(&r, steps);
    CHECK_INT(116, r.total_head_movement);
    result_free(&r);
}

static void test_input_not_changed(void) {
    int req[] = {98, 183, 37};
    DiskConfig cfg = {0, 199, 53, DIR_RIGHT, req, 3};
    SimulationResult r;
    CHECK_INT(SIM_OK, run_sstf(&cfg, &r));

    CHECK_INT(98, req[0]);
    CHECK_INT(183, req[1]);
    CHECK_INT(37, req[2]);
    result_free(&r);
}

static void test_invalid_input(void) {
    int ok[] = {10, 20};
    int too_big[] = {10, 200};
    DiskConfig req_big = {0, 199, 53, DIR_RIGHT, too_big, 2};
    DiskConfig head_big = {0, 199, 250, DIR_RIGHT, ok, 2};
    DiskConfig cfg = {0, 199, 53, DIR_RIGHT, ok, 2};
    SimulationResult r;

    CHECK_INT(SIM_ERR_INPUT, run_sstf(NULL, &r));
    CHECK(r.head_path == NULL);
    CHECK_INT(SIM_ERR_INPUT, run_sstf(&req_big, &r));
    CHECK(r.head_path == NULL);
    CHECK_INT(SIM_ERR_INPUT, run_sstf(&head_big, &r));
    CHECK(r.head_path == NULL);
    CHECK_INT(SIM_ERR_INPUT, run_sstf(&cfg, NULL));
}

void test_sstf_suite(void) {
    print_suite("SSTF");
    RUN_TEST(test_standard);
    RUN_TEST(test_empty_queue);
    RUN_TEST(test_single_request);
    RUN_TEST(test_tie_picks_smaller);
    RUN_TEST(test_duplicate_requests);
    RUN_TEST(test_request_at_head);
    RUN_TEST(test_min_boundary);
    RUN_TEST(test_max_boundary);
    RUN_TEST(test_direction_ignored);
    RUN_TEST(test_far_request_waits);
    RUN_TEST(test_input_not_changed);
    RUN_TEST(test_invalid_input);
}
