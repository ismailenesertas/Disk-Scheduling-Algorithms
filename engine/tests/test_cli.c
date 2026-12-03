// disksim programını gerçekten çalıştırıp çıktısını ve exit kodunu kontrol eder.
// Makefile bunu engine/ klasöründen çalıştırır.

#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <string.h>

#include "test_framework.h"

#ifdef _WIN32
#define popen _popen
#define pclose _pclose
#define ENGINE "bin\\disksim.exe"
#else
#include <sys/wait.h>
#define ENGINE "./bin/disksim"
#endif

#define STD_ARGS "--min 0 --max 199 --head 53 --requests 98,183,37,122,14,124,65,67"

static char output[256 * 1024];

// programı çalıştırır, çıktıyı output'a yazar, exit kodunu döner
static int run_engine(const char *args) {
    char cmd[1024];
    snprintf(cmd, sizeof(cmd), "%s %s", ENGINE, args);

    output[0] = '\0';
    FILE *p = popen(cmd, "r");
    if (p == NULL)
        return -1;

    size_t total = 0, n;
    while ((n = fread(output + total, 1, sizeof(output) - 1 - total, p)) > 0)
        total += n;
    output[total] = '\0';

    int status = pclose(p);
#ifndef _WIN32
    if (WIFEXITED(status))
        status = WEXITSTATUS(status);
#endif
    return status;
}

static int contains(const char *text) {
    return strstr(output, text) != NULL;
}

static void test_scan_right(void) {
    CHECK_INT(0, run_engine("--algo SCAN --dir RIGHT " STD_ARGS));
    CHECK(contains("\"status\": \"ok\""));
    CHECK(contains("\"algorithm\": \"SCAN\""));
    CHECK(contains("\"service_order\": [65, 67, 98, 122, 124, 183, 37, 14]"));
    CHECK(contains("{\"cylinder\": 199, \"type\": \"BOUNDARY\", \"jump\": false}"));
    CHECK(contains("\"total_head_movement\": 331"));
    CHECK(contains("\"average_head_movement\": 41.375"));
    CHECK(contains("{\"from\": 183, \"to\": 199, \"distance\": 16, \"jump\": false}"));
}

static void test_fcfs_average(void) {
    CHECK_INT(0, run_engine("--algo FCFS " STD_ARGS));
    CHECK(contains("\"total_head_movement\": 640"));
    CHECK(contains("\"average_head_movement\": 80,"));
}

static void test_cscan_jump(void) {
    CHECK_INT(0, run_engine("--algo C-SCAN --dir RIGHT " STD_ARGS));
    CHECK(contains("{\"cylinder\": 0, \"type\": \"BOUNDARY\", \"jump\": true}"));
    CHECK(contains("{\"from\": 199, \"to\": 0, \"distance\": 199, \"jump\": true}"));
    CHECK(contains("\"total_head_movement\": 382"));
}

static void test_all(void) {
    CHECK_INT(0, run_engine("--algo ALL --dir RIGHT " STD_ARGS));
    CHECK(contains("\"algorithm\": \"FCFS\""));
    CHECK(contains("\"algorithm\": \"C-LOOK\""));
    CHECK(contains("\"total_head_movement\": 640"));
    CHECK(contains("\"total_head_movement\": 236"));
    CHECK(contains("\"total_head_movement\": 331"));
    CHECK(contains("\"total_head_movement\": 382"));
    CHECK(contains("\"total_head_movement\": 299"));
    CHECK(contains("\"total_head_movement\": 322"));
}

static void test_empty_queue(void) {
    CHECK_INT(0, run_engine("--algo LOOK --min 0 --max 199 --head 53 --requests \"\""));
    CHECK(contains("\"service_order\": []"));
    CHECK(contains("\"steps\": []"));
    CHECK(contains("\"average_head_movement\": 0,"));
}

static void test_invalid_input(void) {
    CHECK_INT(1, run_engine("--algo FCFS --min 0 --max 199 --head 500 --requests 1,2"));
    CHECK(contains("\"status\": \"error\""));
    CHECK(contains("\"code\": \"INVALID_INPUT\""));

    CHECK_INT(1, run_engine("--algo FCFS --speed 5"));
    CHECK(contains("INVALID_INPUT"));

    CHECK_INT(1, run_engine(""));
    CHECK(contains("INVALID_INPUT"));
}

static void test_error_message_escaped(void) {
    // kullanıcının yazdığı tırnak JSON'u bozmamalı
    CHECK_INT(1, run_engine("--algo \"A\\\"B\" " STD_ARGS));
    CHECK(contains("\"code\": \"INVALID_INPUT\""));
    CHECK(contains("A\\\"B"));
}

static void test_help(void) {
    CHECK_INT(0, run_engine("--help"));
    CHECK(contains("--algo"));
}

int main(void) {
    print_suite("DISKSIM CLI (uçtan uca)");
    RUN_TEST(test_scan_right);
    RUN_TEST(test_fcfs_average);
    RUN_TEST(test_cscan_jump);
    RUN_TEST(test_all);
    RUN_TEST(test_empty_queue);
    RUN_TEST(test_invalid_input);
    RUN_TEST(test_error_message_escaped);
    RUN_TEST(test_help);
    return print_summary();
}
