#include <stdio.h>
#include <string.h>

#include "algorithms.h"
#include "parse.h"
#include "sim_alloc.h"
#include "sim_common.h"
#include "test_framework.h"
#include "test_suites.h"
#include "validation.h"

static void test_parse_int_valid(void) {
    int v = 0;
    CHECK(parse_int("53", &v));
    CHECK_INT(53, v);
    CHECK(parse_int("0", &v));
    CHECK_INT(0, v);
    CHECK(parse_int("-5", &v));
    CHECK_INT(-5, v);
    CHECK(parse_int("+7", &v));
    CHECK_INT(7, v);
    CHECK(parse_int("2147483647", &v));
    CHECK_INT(2147483647, v);
}

static void test_parse_int_invalid(void) {
    int v = 99;
    CHECK(!parse_int("", &v));
    CHECK(!parse_int("abc", &v));
    CHECK(!parse_int("12a", &v));
    CHECK(!parse_int("1.5", &v));
    CHECK(!parse_int(" 5", &v));
    CHECK(!parse_int("5 ", &v));
    CHECK(!parse_int("-", &v));
    CHECK(!parse_int("2147483648", &v));            // int'e sığmaz
    CHECK(!parse_int("99999999999999999999", &v));  // long long'a da sığmaz
    CHECK(!parse_int(NULL, &v));
    CHECK_INT(99, v);   // başarısız olunca değer değişmemeli
}

static void test_request_list_valid(void) {
    int *list;
    size_t n;

    CHECK_INT(SIM_OK, parse_request_list("98,183,37,122,14,124,65,67", &list, &n));
    CHECK_INT(8, n);
    CHECK_INT(98, list[0]);
    CHECK_INT(67, list[7]);
    sim_free(list);

    CHECK_INT(SIM_OK, parse_request_list(" 98 , 183 ,37", &list, &n));
    CHECK_INT(3, n);
    CHECK_INT(183, list[1]);
    sim_free(list);

    CHECK_INT(SIM_OK, parse_request_list("42", &list, &n));
    CHECK_INT(1, n);
    CHECK_INT(42, list[0]);
    sim_free(list);
}

static void test_request_list_empty(void) {
    int *list;
    size_t n;
    CHECK_INT(SIM_OK, parse_request_list("", &list, &n));
    CHECK_INT(0, n);
    CHECK(list == NULL);
    CHECK_INT(SIM_OK, parse_request_list("   ", &list, &n));
    CHECK_INT(0, n);
}

static void test_request_list_invalid(void) {
    int *list;
    size_t n;
    CHECK_INT(SIM_ERR_INPUT, parse_request_list("1,,2", &list, &n));
    CHECK_INT(SIM_ERR_INPUT, parse_request_list("1,2,", &list, &n));
    CHECK_INT(SIM_ERR_INPUT, parse_request_list(",1", &list, &n));
    CHECK_INT(SIM_ERR_INPUT, parse_request_list("1;2", &list, &n));
    CHECK_INT(SIM_ERR_INPUT, parse_request_list("1,x", &list, &n));
    CHECK_INT(SIM_ERR_INPUT, parse_request_list("1,99999999999999999", &list, &n));
    CHECK_INT(SIM_ERR_INPUT, parse_request_list(NULL, &list, &n));
    CHECK(list == NULL);
    CHECK_INT(0, n);
}

static void test_request_list_limit(void) {
    // 1000 eleman kabul, 1001 eleman red
    static char text[MAX_REQUESTS * 2 + 4];
    int *list;
    size_t n;

    size_t pos = 0;
    for (int i = 0; i < MAX_REQUESTS; i++) {
        text[pos++] = '1';
        text[pos++] = ',';
    }
    text[pos - 1] = '\0';   // son virgülü sil
    CHECK_INT(SIM_OK, parse_request_list(text, &list, &n));
    CHECK_INT(MAX_REQUESTS, n);
    sim_free(list);

    text[pos - 1] = ',';
    text[pos] = '1';
    text[pos + 1] = '\0';
    CHECK_INT(SIM_ERR_INPUT, parse_request_list(text, &list, &n));
}

static void test_direction(void) {
    Direction d;
    CHECK(parse_direction("LEFT", &d));
    CHECK_INT(DIR_LEFT, d);
    CHECK(parse_direction("right", &d));
    CHECK_INT(DIR_RIGHT, d);
    CHECK(parse_direction("Left", &d));
    CHECK_INT(DIR_LEFT, d);
    CHECK(!parse_direction("UP", &d));
    CHECK(!parse_direction("", &d));
    CHECK(!parse_direction("RIGHTT", &d));
}

static void test_algorithm_names(void) {
    AlgorithmId a;
    CHECK(algorithm_from_name("FCFS", &a));
    CHECK_INT(ALG_FCFS, a);
    CHECK(algorithm_from_name("sstf", &a));
    CHECK_INT(ALG_SSTF, a);
    CHECK(algorithm_from_name("C-SCAN", &a));
    CHECK_INT(ALG_CSCAN, a);
    CHECK(algorithm_from_name("cscan", &a));
    CHECK_INT(ALG_CSCAN, a);
    CHECK(algorithm_from_name("c-look", &a));
    CHECK_INT(ALG_CLOOK, a);
    CHECK(!algorithm_from_name("ALL", &a));   // ALL bir algoritma değil, CLI ayrıca bakıyor
    CHECK(!algorithm_from_name("RANDOM", &a));

    CHECK(strcmp(algorithm_name(ALG_LOOK), "LOOK") == 0);
    CHECK(strcmp(algorithm_name(ALG_CLOOK), "C-LOOK") == 0);
}

static void test_run_algorithm_dispatch(void) {
    // tablodaki fonksiyon sırası enum ile aynı mı?
    int req[] = {98, 183, 37, 122, 14, 124, 65, 67};
    DiskConfig cfg = {0, 199, 53, DIR_RIGHT, req, 8};
    long long expected[ALG_COUNT] = {640, 236, 331, 382, 299, 322};

    for (int i = 0; i < ALG_COUNT; i++) {
        SimulationResult r;
        CHECK_INT(SIM_OK, run_algorithm((AlgorithmId)i, &cfg, &r));
        CHECK_INT(i, r.algorithm);
        CHECK_INT(expected[i], r.total_head_movement);
        result_free(&r);
    }

    SimulationResult r;
    CHECK_INT(SIM_ERR_INPUT, run_algorithm((AlgorithmId)42, &cfg, &r));
}

static void test_validation_messages(void) {
    int req[] = {10, 250};
    DiskConfig good = {0, 199, 53, DIR_RIGHT, req, 1};
    DiskConfig bad_req = {0, 199, 53, DIR_RIGHT, req, 2};
    DiskConfig bad_head = {0, 199, 500, DIR_RIGHT, req, 1};
    DiskConfig bad_range = {100, 50, 60, DIR_RIGHT, NULL, 0};

    CHECK(validation_error(&good) == NULL);
    CHECK(validation_error(&bad_req) != NULL);
    CHECK(validation_error(&bad_head) != NULL);
    CHECK(validation_error(&bad_range) != NULL);
    CHECK(validation_error(NULL) != NULL);
    CHECK_INT(SIM_OK, validate_config(&good));
    CHECK_INT(SIM_ERR_INPUT, validate_config(&bad_req));
}

void test_parse_suite(void) {
    print_suite("PARSE / VALIDATION");
    RUN_TEST(test_parse_int_valid);
    RUN_TEST(test_parse_int_invalid);
    RUN_TEST(test_request_list_valid);
    RUN_TEST(test_request_list_empty);
    RUN_TEST(test_request_list_invalid);
    RUN_TEST(test_request_list_limit);
    RUN_TEST(test_direction);
    RUN_TEST(test_algorithm_names);
    RUN_TEST(test_run_algorithm_dispatch);
    RUN_TEST(test_validation_messages);
}
