#include "cli.h"
#include "test_framework.h"
#include "test_suites.h"

static char error[256];

static void test_valid_single(void) {
    char *argv[] = {"disksim", "--algo", "c-scan", "--min", "0", "--max", "199",
                    "--head", "53", "--dir", "left", "--requests", "98,183,37"};
    CliOptions opt;
    CHECK_INT(SIM_OK, cli_parse(LEN(argv), argv, &opt, error, sizeof(error)));

    CHECK(!opt.run_all);
    CHECK_INT(ALG_CSCAN, opt.algorithm);
    CHECK_INT(0, opt.config.min_cylinder);
    CHECK_INT(199, opt.config.max_cylinder);
    CHECK_INT(53, opt.config.initial_head);
    CHECK_INT(DIR_LEFT, opt.config.direction);
    CHECK_INT(3, opt.config.request_count);
    CHECK_INT(183, opt.config.requests[1]);
    cli_free(&opt);
}

static void test_all_and_default_dir(void) {
    // argüman sırası önemli değil, --dir verilmezse RIGHT
    char *argv[] = {"disksim", "--requests", "10,20", "--head", "5",
                    "--max", "99", "--min", "0", "--algo", "ALL"};
    CliOptions opt;
    CHECK_INT(SIM_OK, cli_parse(LEN(argv), argv, &opt, error, sizeof(error)));
    CHECK(opt.run_all);
    CHECK_INT(DIR_RIGHT, opt.config.direction);
    cli_free(&opt);
}

static void test_empty_requests(void) {
    char *argv[] = {"disksim", "--algo", "FCFS", "--min", "0", "--max", "199",
                    "--head", "53", "--requests", ""};
    CliOptions opt;
    CHECK_INT(SIM_OK, cli_parse(LEN(argv), argv, &opt, error, sizeof(error)));
    CHECK_INT(0, opt.config.request_count);
    cli_free(&opt);
}

static void test_help(void) {
    char *argv[] = {"disksim", "--help"};
    CliOptions opt;
    CHECK_INT(SIM_OK, cli_parse(LEN(argv), argv, &opt, error, sizeof(error)));
    CHECK(opt.show_help);
    cli_free(&opt);
}

static void expect_error(int argc, char **argv) {
    CliOptions opt;
    CHECK_INT(SIM_ERR_INPUT, cli_parse(argc, argv, &opt, error, sizeof(error)));
    CHECK(error[0] != '\0');   // açıklama yazılmış olmalı
    cli_free(&opt);
}

static void test_errors(void) {
    char *no_args[] = {"disksim"};
    char *unknown[] = {"disksim", "--speed", "5"};
    char *no_value[] = {"disksim", "--algo"};
    char *bad_algo[] = {"disksim", "--algo", "XYZ", "--min", "0", "--max", "9",
                        "--head", "1", "--requests", "1"};
    char *bad_num[] = {"disksim", "--algo", "FCFS", "--min", "0", "--max", "1e3",
                       "--head", "1", "--requests", "1"};
    char *bad_dir[] = {"disksim", "--algo", "FCFS", "--min", "0", "--max", "9",
                       "--head", "1", "--dir", "UP", "--requests", "1"};
    char *twice[] = {"disksim", "--algo", "FCFS", "--algo", "SSTF", "--min", "0",
                     "--max", "9", "--head", "1", "--requests", "1"};
    char *missing[] = {"disksim", "--algo", "FCFS", "--min", "0", "--max", "9",
                       "--requests", "1"};
    char *bad_list[] = {"disksim", "--algo", "FCFS", "--min", "0", "--max", "9",
                        "--head", "1", "--requests", "1,,2"};
    char *out_range[] = {"disksim", "--algo", "FCFS", "--min", "0", "--max", "199",
                         "--head", "53", "--requests", "98,500"};
    // liste okunduktan sonra hata: ayrılan bellek cli_free ile bırakılmalı
    char *late_error[] = {"disksim", "--requests", "1,2,3", "--algo", "NOPE"};

    expect_error(LEN(no_args), no_args);
    expect_error(LEN(unknown), unknown);
    expect_error(LEN(no_value), no_value);
    expect_error(LEN(bad_algo), bad_algo);
    expect_error(LEN(bad_num), bad_num);
    expect_error(LEN(bad_dir), bad_dir);
    expect_error(LEN(twice), twice);
    expect_error(LEN(missing), missing);
    expect_error(LEN(bad_list), bad_list);
    expect_error(LEN(out_range), out_range);
    expect_error(LEN(late_error), late_error);
}

void test_cli_args_suite(void) {
    print_suite("CLI ARGUMANLARI");
    RUN_TEST(test_valid_single);
    RUN_TEST(test_all_and_default_dir);
    RUN_TEST(test_empty_requests);
    RUN_TEST(test_help);
    RUN_TEST(test_errors);
}
