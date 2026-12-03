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
    CHECK_INT(SIM_OK, run_clook(&cfg, &r));

    int order[] = {65, 67, 98, 122, 124, 183, 14, 37};
    PathPoint path[] = {
        {53, PT_START, false},
        {65, PT_REQUEST, false}, {67, PT_REQUEST, false}, {98, PT_REQUEST, false},
        {122, PT_REQUEST, false}, {124, PT_REQUEST, false}, {183, PT_REQUEST, false},
        {14, PT_REQUEST, true},
        {37, PT_REQUEST, false}
    };
    int steps[] = {12, 2, 31, 24, 2, 59, 169, 23};

    CHECK_INT(ALG_CLOOK, r.algorithm);
    CHECK_ORDER(&r, order);
    CHECK_PATH(&r, path);
    CHECK_STEPS(&r, steps);
    CHECK_INT(1, count_jumps(&r));
    CHECK_INT(322, r.total_head_movement);
    CHECK_DOUBLE(322.0 / 8, r.average_head_movement);
    result_free(&r);
}

static void test_standard_left(void) {
    DiskConfig cfg = {0, 199, 53, DIR_LEFT, std_req, LEN(std_req)};
    SimulationResult r;
    CHECK_INT(SIM_OK, run_clook(&cfg, &r));

    int order[] = {37, 14, 183, 124, 122, 98, 67, 65};
    PathPoint path[] = {
        {53, PT_START, false},
        {37, PT_REQUEST, false}, {14, PT_REQUEST, false},
        {183, PT_REQUEST, true},
        {124, PT_REQUEST, false}, {122, PT_REQUEST, false}, {98, PT_REQUEST, false},
        {67, PT_REQUEST, false}, {65, PT_REQUEST, false}
    };
    int steps[] = {16, 23, 169, 59, 2, 24, 31, 2};

    CHECK_ORDER(&r, order);
    CHECK_PATH(&r, path);
    CHECK_STEPS(&r, steps);
    CHECK_INT(1, count_jumps(&r));
    CHECK_INT(326, r.total_head_movement);
    CHECK_DOUBLE(326.0 / 8, r.average_head_movement);
    result_free(&r);
}

static void test_empty_queue(void) {
    DiskConfig right = {0, 199, 53, DIR_RIGHT, NULL, 0};
    DiskConfig left = {0, 199, 53, DIR_LEFT, NULL, 0};
    SimulationResult a, b;
    CHECK_INT(SIM_OK, run_clook(&right, &a));
    CHECK_INT(SIM_OK, run_clook(&left, &b));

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
    CHECK_INT(SIM_OK, run_clook(&cfg, &r));

    PathPoint path[] = {{53, PT_START, false}, {60, PT_REQUEST, false}, {70, PT_REQUEST, false}};
    CHECK_PATH(&r, path);
    CHECK_INT(0, count_jumps(&r));
    CHECK_INT(17, r.total_head_movement);
    result_free(&r);
}

static void test_single_request_behind(void) {
    // önde hiç istek yok: kafa doğrudan arkadaki isteğe atlar
    int req[] = {10};
    DiskConfig cfg = {0, 199, 53, DIR_RIGHT, req, 1};
    SimulationResult r;
    CHECK_INT(SIM_OK, run_clook(&cfg, &r));

    PathPoint path[] = {{53, PT_START, false}, {10, PT_REQUEST, true}};
    CHECK_PATH(&r, path);
    CHECK_INT(43, r.total_head_movement);
    result_free(&r);
}

static void test_duplicate_requests(void) {
    int req[] = {10, 60, 10};
    DiskConfig cfg = {0, 199, 53, DIR_RIGHT, req, 3};
    SimulationResult r;
    CHECK_INT(SIM_OK, run_clook(&cfg, &r));

    // sadece ilk 10 jump olarak işaretlenmeli
    int order[] = {60, 10, 10};
    PathPoint path[] = {{53, PT_START, false}, {60, PT_REQUEST, false},
                        {10, PT_REQUEST, true}, {10, PT_REQUEST, false}};
    int steps[] = {7, 50, 0};
    CHECK_ORDER(&r, order);
    CHECK_PATH(&r, path);
    CHECK_STEPS(&r, steps);
    CHECK_INT(57, r.total_head_movement);
    result_free(&r);
}

static void test_request_at_head(void) {
    int req[] = {40, 53};
    DiskConfig cfg = {0, 199, 53, DIR_RIGHT, req, 2};
    SimulationResult r;
    CHECK_INT(SIM_OK, run_clook(&cfg, &r));

    PathPoint path[] = {{53, PT_START, false}, {53, PT_REQUEST, false}, {40, PT_REQUEST, true}};
    int steps[] = {0, 13};
    CHECK_PATH(&r, path);
    CHECK_STEPS(&r, steps);
    result_free(&r);
}

static void test_min_and_max_requests(void) {
    int req[] = {0, 199};
    DiskConfig right = {0, 199, 53, DIR_RIGHT, req, 2};
    SimulationResult r;
    CHECK_INT(SIM_OK, run_clook(&right, &r));

    // uçlardaki istekler REQUEST, hiç BOUNDARY noktası yok
    PathPoint path[] = {{53, PT_START, false}, {199, PT_REQUEST, false}, {0, PT_REQUEST, true}};
    int steps[] = {146, 199};
    CHECK_PATH(&r, path);
    CHECK_STEPS(&r, steps);
    CHECK_INT(345, r.total_head_movement);
    result_free(&r);
}

static void test_left_jump_to_largest(void) {
    int req[] = {199, 10};
    DiskConfig cfg = {0, 199, 53, DIR_LEFT, req, 2};
    SimulationResult r;
    CHECK_INT(SIM_OK, run_clook(&cfg, &r));

    PathPoint path[] = {{53, PT_START, false}, {10, PT_REQUEST, false}, {199, PT_REQUEST, true}};
    int steps[] = {43, 189};
    CHECK_PATH(&r, path);
    CHECK_STEPS(&r, steps);
    CHECK_INT(232, r.total_head_movement);
    result_free(&r);
}

static void test_head_at_boundary(void) {
    int req[] = {50};
    DiskConfig cfg = {0, 199, 199, DIR_RIGHT, req, 1};
    SimulationResult r;
    CHECK_INT(SIM_OK, run_clook(&cfg, &r));

    PathPoint path[] = {{199, PT_START, false}, {50, PT_REQUEST, true}};
    CHECK_PATH(&r, path);
    CHECK_INT(149, r.total_head_movement);
    result_free(&r);
}

static void test_input_not_changed(void) {
    int req[] = {98, 183, 37};
    DiskConfig cfg = {0, 199, 53, DIR_LEFT, req, 3};
    SimulationResult r;
    CHECK_INT(SIM_OK, run_clook(&cfg, &r));

    CHECK_INT(98, req[0]);
    CHECK_INT(183, req[1]);
    CHECK_INT(37, req[2]);
    result_free(&r);
}

static void test_invalid_input(void) {
    int ok[] = {10, 20};
    DiskConfig head_big = {0, 199, 300, DIR_RIGHT, ok, 2};
    DiskConfig null_req = {0, 199, 53, DIR_LEFT, NULL, 2};
    DiskConfig cfg = {0, 199, 53, DIR_RIGHT, ok, 2};
    SimulationResult r;

    CHECK_INT(SIM_ERR_INPUT, run_clook(NULL, &r));
    CHECK(r.head_path == NULL);
    CHECK_INT(SIM_ERR_INPUT, run_clook(&head_big, &r));
    CHECK(r.head_path == NULL);
    CHECK_INT(SIM_ERR_INPUT, run_clook(&null_req, &r));
    CHECK(r.head_path == NULL);
    CHECK_INT(SIM_ERR_INPUT, run_clook(&cfg, NULL));
}

void test_clook_suite(void) {
    print_suite("C-LOOK");
    RUN_TEST(test_standard_right);
    RUN_TEST(test_standard_left);
    RUN_TEST(test_empty_queue);
    RUN_TEST(test_no_wrap_needed);
    RUN_TEST(test_single_request_behind);
    RUN_TEST(test_duplicate_requests);
    RUN_TEST(test_request_at_head);
    RUN_TEST(test_min_and_max_requests);
    RUN_TEST(test_left_jump_to_largest);
    RUN_TEST(test_head_at_boundary);
    RUN_TEST(test_input_not_changed);
    RUN_TEST(test_invalid_input);
}
