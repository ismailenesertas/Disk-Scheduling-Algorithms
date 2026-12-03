#include "algorithms.h"
#include "sim_common.h"
#include "test_framework.h"
#include "test_suites.h"

static const int std_req[] = {98, 183, 37, 122, 14, 124, 65, 67};

static int count_jumps(const SimulationResult *r) {
    int count = 0;
    for (size_t i = 0; i < r->path_count; i++)
        if (r->head_path[i].jump)
            count++;
    return count;
}

static void test_standard_right(void) {
    DiskConfig cfg = {0, 199, 53, DIR_RIGHT, std_req, LEN(std_req)};
    SimulationResult r;
    CHECK_INT(SIM_OK, run_cscan(&cfg, &r));

    int order[] = {65, 67, 98, 122, 124, 183, 14, 37};
    PathPoint path[] = {
        {53, PT_START, false},
        {65, PT_REQUEST, false}, {67, PT_REQUEST, false}, {98, PT_REQUEST, false},
        {122, PT_REQUEST, false}, {124, PT_REQUEST, false}, {183, PT_REQUEST, false},
        {199, PT_BOUNDARY, false},
        {0, PT_BOUNDARY, true},
        {14, PT_REQUEST, false}, {37, PT_REQUEST, false}
    };
    int steps[] = {12, 2, 31, 24, 2, 59, 16, 199, 14, 23};

    CHECK_INT(ALG_CSCAN, r.algorithm);
    CHECK_ORDER(&r, order);
    CHECK_PATH(&r, path);
    CHECK_STEPS(&r, steps);
    CHECK_INT(1, count_jumps(&r));
    CHECK_INT(382, r.total_head_movement);
    CHECK_DOUBLE(382.0 / 8, r.average_head_movement);
    result_free(&r);
}

static void test_standard_left(void) {
    DiskConfig cfg = {0, 199, 53, DIR_LEFT, std_req, LEN(std_req)};
    SimulationResult r;
    CHECK_INT(SIM_OK, run_cscan(&cfg, &r));

    int order[] = {37, 14, 183, 124, 122, 98, 67, 65};
    PathPoint path[] = {
        {53, PT_START, false},
        {37, PT_REQUEST, false}, {14, PT_REQUEST, false},
        {0, PT_BOUNDARY, false},
        {199, PT_BOUNDARY, true},
        {183, PT_REQUEST, false}, {124, PT_REQUEST, false}, {122, PT_REQUEST, false},
        {98, PT_REQUEST, false}, {67, PT_REQUEST, false}, {65, PT_REQUEST, false}
    };
    int steps[] = {16, 23, 14, 199, 16, 59, 2, 24, 31, 2};

    CHECK_ORDER(&r, order);
    CHECK_PATH(&r, path);
    CHECK_STEPS(&r, steps);
    CHECK_INT(1, count_jumps(&r));
    CHECK_INT(386, r.total_head_movement);
    CHECK_DOUBLE(386.0 / 8, r.average_head_movement);
    result_free(&r);
}

static void test_empty_queue(void) {
    DiskConfig right = {0, 199, 53, DIR_RIGHT, NULL, 0};
    DiskConfig left = {0, 199, 53, DIR_LEFT, NULL, 0};
    SimulationResult a, b;
    CHECK_INT(SIM_OK, run_cscan(&right, &a));
    CHECK_INT(SIM_OK, run_cscan(&left, &b));

    PathPoint path[] = {{53, PT_START, false}};
    CHECK_PATH(&a, path);
    CHECK_PATH(&b, path);
    CHECK_INT(0, a.total_head_movement);
    CHECK_DOUBLE(0.0, b.average_head_movement);
    result_free(&a);
    result_free(&b);
}

static void test_no_wrap_needed(void) {
    int req[] = {70, 60};
    DiskConfig cfg = {0, 199, 53, DIR_RIGHT, req, 2};
    SimulationResult r;
    CHECK_INT(SIM_OK, run_cscan(&cfg, &r));

    // geride istek yok: ne sınıra gidilir ne atlanır
    PathPoint path[] = {{53, PT_START, false}, {60, PT_REQUEST, false}, {70, PT_REQUEST, false}};
    CHECK_PATH(&r, path);
    CHECK_INT(0, count_jumps(&r));
    CHECK_INT(17, r.total_head_movement);
    result_free(&r);
}

static void test_single_request_behind(void) {
    int req[] = {10};
    DiskConfig cfg = {0, 199, 53, DIR_RIGHT, req, 1};
    SimulationResult r;
    CHECK_INT(SIM_OK, run_cscan(&cfg, &r));

    PathPoint path[] = {{53, PT_START, false}, {199, PT_BOUNDARY, false},
                        {0, PT_BOUNDARY, true}, {10, PT_REQUEST, false}};
    int steps[] = {146, 199, 10};
    CHECK_PATH(&r, path);
    CHECK_STEPS(&r, steps);
    CHECK_INT(355, r.total_head_movement);
    CHECK_DOUBLE(355.0, r.average_head_movement);
    result_free(&r);
}

static void test_duplicate_requests(void) {
    int req[] = {67, 10, 67};
    DiskConfig cfg = {0, 199, 53, DIR_RIGHT, req, 3};
    SimulationResult r;
    CHECK_INT(SIM_OK, run_cscan(&cfg, &r));

    int order[] = {67, 67, 10};
    int steps[] = {14, 0, 132, 199, 10};
    CHECK_ORDER(&r, order);
    CHECK_STEPS(&r, steps);
    CHECK_INT(355, r.total_head_movement);
    result_free(&r);
}

static void test_request_at_head(void) {
    int req[] = {40, 53};
    DiskConfig cfg = {0, 199, 53, DIR_RIGHT, req, 2};
    SimulationResult r;
    CHECK_INT(SIM_OK, run_cscan(&cfg, &r));

    PathPoint path[] = {{53, PT_START, false}, {53, PT_REQUEST, false},
                        {199, PT_BOUNDARY, false}, {0, PT_BOUNDARY, true},
                        {40, PT_REQUEST, false}};
    int steps[] = {0, 146, 199, 40};
    CHECK_PATH(&r, path);
    CHECK_STEPS(&r, steps);
    CHECK_INT(385, r.total_head_movement);
    result_free(&r);
}

static void test_request_at_min_after_jump(void) {
    // atlanan uçta (0) istek var: ayrı bir 0 sınır noktası eklenmez,
    // doğrudan isteğe atlanır
    int req[] = {0, 100};
    DiskConfig cfg = {0, 199, 53, DIR_RIGHT, req, 2};
    SimulationResult r;
    CHECK_INT(SIM_OK, run_cscan(&cfg, &r));

    PathPoint path[] = {{53, PT_START, false}, {100, PT_REQUEST, false},
                        {199, PT_BOUNDARY, false}, {0, PT_REQUEST, true}};
    int steps[] = {47, 99, 199};
    CHECK_PATH(&r, path);
    CHECK_STEPS(&r, steps);
    CHECK_INT(345, r.total_head_movement);
    result_free(&r);
}

static void test_request_at_max(void) {
    // son istek 199'da: sınır noktası tekrar eklenmez, oradan 0'a atlanır
    int req[] = {199, 10};
    DiskConfig cfg = {0, 199, 53, DIR_RIGHT, req, 2};
    SimulationResult r;
    CHECK_INT(SIM_OK, run_cscan(&cfg, &r));

    PathPoint path[] = {{53, PT_START, false}, {199, PT_REQUEST, false},
                        {0, PT_BOUNDARY, true}, {10, PT_REQUEST, false}};
    int steps[] = {146, 199, 10};
    CHECK_PATH(&r, path);
    CHECK_STEPS(&r, steps);
    CHECK_INT(355, r.total_head_movement);
    result_free(&r);
}

static void test_left_jump_to_max_request(void) {
    int req[] = {199, 10};
    DiskConfig cfg = {0, 199, 53, DIR_LEFT, req, 2};
    SimulationResult r;
    CHECK_INT(SIM_OK, run_cscan(&cfg, &r));

    PathPoint path[] = {{53, PT_START, false}, {10, PT_REQUEST, false},
                        {0, PT_BOUNDARY, false}, {199, PT_REQUEST, true}};
    int steps[] = {43, 10, 199};
    CHECK_PATH(&r, path);
    CHECK_STEPS(&r, steps);
    CHECK_INT(252, r.total_head_movement);
    result_free(&r);
}

static void test_head_at_boundary(void) {
    int req[] = {50};
    DiskConfig cfg = {0, 199, 199, DIR_RIGHT, req, 1};
    SimulationResult r;
    CHECK_INT(SIM_OK, run_cscan(&cfg, &r));

    PathPoint path[] = {{199, PT_START, false}, {0, PT_BOUNDARY, true}, {50, PT_REQUEST, false}};
    int steps[] = {199, 50};
    CHECK_PATH(&r, path);
    CHECK_STEPS(&r, steps);
    CHECK_INT(249, r.total_head_movement);
    result_free(&r);
}

static void test_input_not_changed(void) {
    int req[] = {98, 183, 37};
    DiskConfig cfg = {0, 199, 53, DIR_LEFT, req, 3};
    SimulationResult r;
    CHECK_INT(SIM_OK, run_cscan(&cfg, &r));

    CHECK_INT(98, req[0]);
    CHECK_INT(183, req[1]);
    CHECK_INT(37, req[2]);
    result_free(&r);
}

static void test_invalid_input(void) {
    int ok[] = {10, 20};
    int negative[] = {-3};
    DiskConfig req_neg = {0, 199, 53, DIR_LEFT, negative, 1};
    DiskConfig min_gt_max = {300, 199, 53, DIR_RIGHT, ok, 2};
    DiskConfig cfg = {0, 199, 53, DIR_RIGHT, ok, 2};
    SimulationResult r;

    CHECK_INT(SIM_ERR_INPUT, run_cscan(NULL, &r));
    CHECK(r.head_path == NULL);
    CHECK_INT(SIM_ERR_INPUT, run_cscan(&req_neg, &r));
    CHECK(r.head_path == NULL);
    CHECK_INT(SIM_ERR_INPUT, run_cscan(&min_gt_max, &r));
    CHECK(r.head_path == NULL);
    CHECK_INT(SIM_ERR_INPUT, run_cscan(&cfg, NULL));
}

void test_cscan_suite(void) {
    print_suite("C-SCAN");
    RUN_TEST(test_standard_right);
    RUN_TEST(test_standard_left);
    RUN_TEST(test_empty_queue);
    RUN_TEST(test_no_wrap_needed);
    RUN_TEST(test_single_request_behind);
    RUN_TEST(test_duplicate_requests);
    RUN_TEST(test_request_at_head);
    RUN_TEST(test_request_at_min_after_jump);
    RUN_TEST(test_request_at_max);
    RUN_TEST(test_left_jump_to_max_request);
    RUN_TEST(test_head_at_boundary);
    RUN_TEST(test_input_not_changed);
    RUN_TEST(test_invalid_input);
}
