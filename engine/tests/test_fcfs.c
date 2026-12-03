#include "algorithms.h"
#include "sim_common.h"
#include "test_framework.h"
#include "test_suites.h"

// Kitaptaki örnek: disk 0-199, kafa 53
static const int std_req[] = {98, 183, 37, 122, 14, 124, 65, 67};

static void test_standard(void) {
    DiskConfig cfg = {0, 199, 53, DIR_RIGHT, std_req, LEN(std_req)};
    SimulationResult r;
    CHECK_INT(SIM_OK, run_fcfs(&cfg, &r));

    int order[] = {98, 183, 37, 122, 14, 124, 65, 67};
    PathPoint path[] = {
        {53, PT_START, false},
        {98, PT_REQUEST, false}, {183, PT_REQUEST, false}, {37, PT_REQUEST, false},
        {122, PT_REQUEST, false}, {14, PT_REQUEST, false}, {124, PT_REQUEST, false},
        {65, PT_REQUEST, false}, {67, PT_REQUEST, false}
    };
    int steps[] = {45, 85, 146, 85, 108, 110, 59, 2};

    CHECK_INT(ALG_FCFS, r.algorithm);
    CHECK_ORDER(&r, order);
    CHECK_PATH(&r, path);
    CHECK_STEPS(&r, steps);
    CHECK_INT(640, r.total_head_movement);
    CHECK_DOUBLE(80.0, r.average_head_movement);
    result_free(&r);
}

static void test_empty_queue(void) {
    DiskConfig cfg = {0, 199, 53, DIR_RIGHT, NULL, 0};
    SimulationResult r;
    CHECK_INT(SIM_OK, run_fcfs(&cfg, &r));

    PathPoint path[] = {{53, PT_START, false}};
    CHECK_INT(0, r.service_count);
    CHECK_PATH(&r, path);
    CHECK_INT(0, r.total_head_movement);
    CHECK_DOUBLE(0.0, r.average_head_movement);
    result_free(&r);
}

static void test_single_request(void) {
    int req[] = {100};
    DiskConfig cfg = {0, 199, 53, DIR_RIGHT, req, 1};
    SimulationResult r;
    CHECK_INT(SIM_OK, run_fcfs(&cfg, &r));

    PathPoint path[] = {{53, PT_START, false}, {100, PT_REQUEST, false}};
    int steps[] = {47};
    CHECK_PATH(&r, path);
    CHECK_STEPS(&r, steps);
    CHECK_INT(47, r.total_head_movement);
    CHECK_DOUBLE(47.0, r.average_head_movement);
    result_free(&r);
}

static void test_duplicate_requests(void) {
    int req[] = {67, 67, 10};
    DiskConfig cfg = {0, 199, 53, DIR_RIGHT, req, 3};
    SimulationResult r;
    CHECK_INT(SIM_OK, run_fcfs(&cfg, &r));

    int order[] = {67, 67, 10};
    int steps[] = {14, 0, 57};   // ikinci 67 için hareket 0
    CHECK_ORDER(&r, order);
    CHECK_STEPS(&r, steps);
    CHECK_INT(71, r.total_head_movement);
    CHECK_DOUBLE(71.0 / 3.0, r.average_head_movement);
    result_free(&r);
}

static void test_request_at_head(void) {
    int req[] = {53, 60};
    DiskConfig cfg = {0, 199, 53, DIR_RIGHT, req, 2};
    SimulationResult r;
    CHECK_INT(SIM_OK, run_fcfs(&cfg, &r));

    PathPoint path[] = {{53, PT_START, false}, {53, PT_REQUEST, false}, {60, PT_REQUEST, false}};
    int steps[] = {0, 7};
    CHECK_PATH(&r, path);
    CHECK_STEPS(&r, steps);
    CHECK_DOUBLE(3.5, r.average_head_movement);
    result_free(&r);
}

static void test_min_and_max_requests(void) {
    // sınırdaki istekler BOUNDARY değil REQUEST olarak görünmeli
    int req[] = {0, 199};
    DiskConfig cfg = {0, 199, 53, DIR_RIGHT, req, 2};
    SimulationResult r;
    CHECK_INT(SIM_OK, run_fcfs(&cfg, &r));

    PathPoint path[] = {{53, PT_START, false}, {0, PT_REQUEST, false}, {199, PT_REQUEST, false}};
    int steps[] = {53, 199};
    CHECK_PATH(&r, path);
    CHECK_STEPS(&r, steps);
    CHECK_INT(252, r.total_head_movement);
    result_free(&r);
}

static void test_direction_ignored(void) {
    DiskConfig left = {0, 199, 53, DIR_LEFT, std_req, LEN(std_req)};
    DiskConfig right = {0, 199, 53, DIR_RIGHT, std_req, LEN(std_req)};
    SimulationResult a, b;
    CHECK_INT(SIM_OK, run_fcfs(&left, &a));
    CHECK_INT(SIM_OK, run_fcfs(&right, &b));

    int order[] = {98, 183, 37, 122, 14, 124, 65, 67};
    CHECK_ORDER(&a, order);
    CHECK_ORDER(&b, order);
    CHECK_INT(640, a.total_head_movement);
    CHECK_INT(640, b.total_head_movement);
    result_free(&a);
    result_free(&b);
}

static void expect_invalid(const DiskConfig *cfg) {
    SimulationResult r;
    CHECK_INT(SIM_ERR_INPUT, run_fcfs(cfg, &r));
    CHECK(r.head_path == NULL);
    CHECK(r.service_order == NULL);
    result_free(&r);
}

static void test_invalid_input(void) {
    int ok[] = {10, 20};
    int too_big[] = {10, 200};
    int negative[] = {-1};

    DiskConfig head_big = {0, 199, 200, DIR_RIGHT, ok, 2};
    DiskConfig head_neg = {0, 199, -1, DIR_RIGHT, ok, 2};
    DiskConfig req_big = {0, 199, 53, DIR_RIGHT, too_big, 2};
    DiskConfig req_neg = {0, 199, 53, DIR_RIGHT, negative, 1};
    DiskConfig min_eq_max = {199, 199, 199, DIR_RIGHT, NULL, 0};
    DiskConfig min_gt_max = {200, 100, 150, DIR_RIGHT, NULL, 0};
    DiskConfig min_neg = {-5, 199, 53, DIR_RIGHT, NULL, 0};
    DiskConfig max_big = {0, MAX_CYLINDER + 1, 53, DIR_RIGHT, NULL, 0};
    DiskConfig null_req = {0, 199, 53, DIR_RIGHT, NULL, 3};
    DiskConfig bad_dir = {0, 199, 53, (Direction)7, ok, 2};
    DiskConfig too_many = {0, 199, 53, DIR_RIGHT, ok, MAX_REQUESTS + 1};

    expect_invalid(NULL);
    expect_invalid(&head_big);
    expect_invalid(&head_neg);
    expect_invalid(&req_big);
    expect_invalid(&req_neg);
    expect_invalid(&min_eq_max);
    expect_invalid(&min_gt_max);
    expect_invalid(&min_neg);
    expect_invalid(&max_big);
    expect_invalid(&null_req);
    expect_invalid(&bad_dir);
    expect_invalid(&too_many);

    DiskConfig cfg = {0, 199, 53, DIR_RIGHT, ok, 2};
    CHECK_INT(SIM_ERR_INPUT, run_fcfs(&cfg, NULL));
}

void test_fcfs_suite(void) {
    print_suite("FCFS");
    RUN_TEST(test_standard);
    RUN_TEST(test_empty_queue);
    RUN_TEST(test_single_request);
    RUN_TEST(test_duplicate_requests);
    RUN_TEST(test_request_at_head);
    RUN_TEST(test_min_and_max_requests);
    RUN_TEST(test_direction_ignored);
    RUN_TEST(test_invalid_input);
}
