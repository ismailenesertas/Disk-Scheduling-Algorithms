#include "algorithms.h"
#include "sim_common.h"
#include "test_framework.h"
#include "test_suites.h"

static const int std_req[] = {98, 183, 37, 122, 14, 124, 65, 67};

static int count_boundary(const SimulationResult *r) {
    int count = 0;
    for (size_t i = 0; i < r->path_count; i++)
        if (r->head_path[i].type == PT_BOUNDARY)
            count++;
    return count;
}

static void test_standard_right(void) {
    DiskConfig cfg = {0, 199, 53, DIR_RIGHT, std_req, LEN(std_req)};
    SimulationResult r;
    CHECK_INT(SIM_OK, run_look(&cfg, &r));

    int order[] = {65, 67, 98, 122, 124, 183, 37, 14};
    PathPoint path[] = {
        {53, PT_START, false},
        {65, PT_REQUEST, false}, {67, PT_REQUEST, false}, {98, PT_REQUEST, false},
        {122, PT_REQUEST, false}, {124, PT_REQUEST, false}, {183, PT_REQUEST, false},
        {37, PT_REQUEST, false}, {14, PT_REQUEST, false}
    };
    int steps[] = {12, 2, 31, 24, 2, 59, 146, 23};

    CHECK_INT(ALG_LOOK, r.algorithm);
    CHECK_ORDER(&r, order);
    CHECK_PATH(&r, path);
    CHECK_STEPS(&r, steps);
    CHECK_INT(0, count_boundary(&r));
    CHECK_INT(299, r.total_head_movement);
    CHECK_DOUBLE(299.0 / 8, r.average_head_movement);
    result_free(&r);
}

static void test_standard_left(void) {
    DiskConfig cfg = {0, 199, 53, DIR_LEFT, std_req, LEN(std_req)};
    SimulationResult r;
    CHECK_INT(SIM_OK, run_look(&cfg, &r));

    int order[] = {37, 14, 65, 67, 98, 122, 124, 183};
    PathPoint path[] = {
        {53, PT_START, false},
        {37, PT_REQUEST, false}, {14, PT_REQUEST, false},
        {65, PT_REQUEST, false}, {67, PT_REQUEST, false}, {98, PT_REQUEST, false},
        {122, PT_REQUEST, false}, {124, PT_REQUEST, false}, {183, PT_REQUEST, false}
    };
    int steps[] = {16, 23, 51, 2, 31, 24, 2, 59};

    CHECK_ORDER(&r, order);
    CHECK_PATH(&r, path);
    CHECK_STEPS(&r, steps);
    CHECK_INT(0, count_boundary(&r));
    CHECK_INT(208, r.total_head_movement);
    CHECK_DOUBLE(26.0, r.average_head_movement);
    result_free(&r);
}

static void test_empty_queue(void) {
    DiskConfig right = {0, 199, 53, DIR_RIGHT, NULL, 0};
    DiskConfig left = {0, 199, 53, DIR_LEFT, NULL, 0};
    SimulationResult a, b;
    CHECK_INT(SIM_OK, run_look(&right, &a));
    CHECK_INT(SIM_OK, run_look(&left, &b));

    PathPoint path[] = {{53, PT_START, false}};
    CHECK_PATH(&a, path);
    CHECK_PATH(&b, path);
    CHECK_INT(0, a.total_head_movement);
    CHECK_DOUBLE(0.0, b.average_head_movement);
    result_free(&a);
    result_free(&b);
}

static void test_single_request(void) {
    int req1[] = {100};
    int req2[] = {10};
    DiskConfig same = {0, 199, 53, DIR_RIGHT, req1, 1};
    DiskConfig other = {0, 199, 53, DIR_RIGHT, req2, 1};
    SimulationResult a, b;
    CHECK_INT(SIM_OK, run_look(&same, &a));
    CHECK_INT(SIM_OK, run_look(&other, &b));

    CHECK_INT(47, a.total_head_movement);

    // SCAN burada 199'a gidip 335 yapıyordu, LOOK direkt döner
    PathPoint path[] = {{53, PT_START, false}, {10, PT_REQUEST, false}};
    CHECK_PATH(&b, path);
    CHECK_INT(43, b.total_head_movement);
    result_free(&a);
    result_free(&b);
}

static void test_duplicate_requests(void) {
    int req[] = {67, 10, 67};
    DiskConfig cfg = {0, 199, 53, DIR_RIGHT, req, 3};
    SimulationResult r;
    CHECK_INT(SIM_OK, run_look(&cfg, &r));

    int order[] = {67, 67, 10};
    int steps[] = {14, 0, 57};
    CHECK_ORDER(&r, order);
    CHECK_STEPS(&r, steps);
    CHECK_INT(71, r.total_head_movement);
    result_free(&r);
}

static void test_request_at_head(void) {
    int req1[] = {40, 53};
    int req2[] = {60, 53};
    DiskConfig right = {0, 199, 53, DIR_RIGHT, req1, 2};
    DiskConfig left = {0, 199, 53, DIR_LEFT, req2, 2};
    SimulationResult a, b;
    CHECK_INT(SIM_OK, run_look(&right, &a));
    CHECK_INT(SIM_OK, run_look(&left, &b));

    int steps_a[] = {0, 13};
    int steps_b[] = {0, 7};
    CHECK_STEPS(&a, steps_a);
    CHECK_STEPS(&b, steps_b);
    CHECK_INT(53, a.service_order[0]);
    CHECK_INT(53, b.service_order[0]);
    result_free(&a);
    result_free(&b);
}

static void test_request_at_max(void) {
    int req[] = {199, 10};
    DiskConfig cfg = {0, 199, 53, DIR_RIGHT, req, 2};
    SimulationResult r;
    CHECK_INT(SIM_OK, run_look(&cfg, &r));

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
    CHECK_INT(SIM_OK, run_look(&cfg, &r));

    PathPoint path[] = {{53, PT_START, false}, {0, PT_REQUEST, false}, {100, PT_REQUEST, false}};
    CHECK_PATH(&r, path);
    CHECK_INT(153, r.total_head_movement);
    result_free(&r);
}

static void test_head_at_boundary(void) {
    int req[] = {50};
    DiskConfig cfg = {0, 199, 199, DIR_RIGHT, req, 1};
    SimulationResult r;
    CHECK_INT(SIM_OK, run_look(&cfg, &r));

    PathPoint path[] = {{199, PT_START, false}, {50, PT_REQUEST, false}};
    CHECK_PATH(&r, path);
    CHECK_INT(149, r.total_head_movement);
    result_free(&r);
}

static void test_input_not_changed(void) {
    int req[] = {98, 183, 37};
    DiskConfig cfg = {0, 199, 53, DIR_RIGHT, req, 3};
    SimulationResult r;
    CHECK_INT(SIM_OK, run_look(&cfg, &r));

    CHECK_INT(98, req[0]);
    CHECK_INT(183, req[1]);
    CHECK_INT(37, req[2]);
    result_free(&r);
}

static void test_invalid_input(void) {
    int ok[] = {10, 20};
    int too_big[] = {10, 500};
    DiskConfig req_big = {0, 199, 53, DIR_RIGHT, too_big, 2};
    DiskConfig head_neg = {0, 199, -1, DIR_LEFT, ok, 2};
    DiskConfig cfg = {0, 199, 53, DIR_RIGHT, ok, 2};
    SimulationResult r;

    CHECK_INT(SIM_ERR_INPUT, run_look(NULL, &r));
    CHECK(r.head_path == NULL);
    CHECK_INT(SIM_ERR_INPUT, run_look(&req_big, &r));
    CHECK(r.head_path == NULL);
    CHECK_INT(SIM_ERR_INPUT, run_look(&head_neg, &r));
    CHECK(r.head_path == NULL);
    CHECK_INT(SIM_ERR_INPUT, run_look(&cfg, NULL));
}

void test_look_suite(void) {
    print_suite("LOOK");
    RUN_TEST(test_standard_right);
    RUN_TEST(test_standard_left);
    RUN_TEST(test_empty_queue);
    RUN_TEST(test_single_request);
    RUN_TEST(test_duplicate_requests);
    RUN_TEST(test_request_at_head);
    RUN_TEST(test_request_at_max);
    RUN_TEST(test_request_at_min);
    RUN_TEST(test_head_at_boundary);
    RUN_TEST(test_input_not_changed);
    RUN_TEST(test_invalid_input);
}
