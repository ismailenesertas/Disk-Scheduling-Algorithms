#include "cli.h"

#include <string.h>

#include "algorithms.h"
#include "parse.h"
#include "sim_alloc.h"
#include "validation.h"

void cli_print_usage(FILE *out) {
    fprintf(out,
            "Kullanim:\n"
            "  disksim --algo <ALGORITMA|ALL> --min <n> --max <n> --head <n>\n"
            "          [--dir LEFT|RIGHT] --requests <n,n,...>\n"
            "\n"
            "Algoritmalar: FCFS, SSTF, SCAN, C-SCAN, LOOK, C-LOOK, ALL\n"
            "--dir verilmezse RIGHT kabul edilir.\n"
            "\n"
            "Ornek:\n"
            "  disksim --algo SCAN --min 0 --max 199 --head 53 --dir RIGHT "
            "--requests 98,183,37,122,14,124,65,67\n"
            "\n"
            "Cikis kodlari: 0 basarili, 1 gecersiz girdi, 2 bellek hatasi, 3 dahili hata\n");
}

void cli_free(CliOptions *opt) {
    if (opt == NULL)
        return;
    sim_free(opt->requests);
    opt->requests = NULL;
    opt->config.requests = NULL;
    opt->config.request_count = 0;
}

static SimStatus fail(char *error, size_t size, const char *msg, const char *detail) {
    if (detail != NULL)
        snprintf(error, size, "%s: %s", msg, detail);
    else
        snprintf(error, size, "%s", msg);
    return SIM_ERR_INPUT;
}

SimStatus cli_parse(int argc, char **argv, CliOptions *opt, char *error, size_t error_size) {
    memset(opt, 0, sizeof(*opt));
    opt->config.direction = DIR_RIGHT;   // varsayılan yön
    error[0] = '\0';

    bool has_algo = false, has_min = false, has_max = false;
    bool has_head = false, has_dir = false, has_requests = false;

    for (int i = 1; i < argc; i++) {
        const char *arg = argv[i];

        if (strcmp(arg, "--help") == 0 || strcmp(arg, "-h") == 0) {
            opt->show_help = true;
            return SIM_OK;
        }

        bool known = strcmp(arg, "--algo") == 0 || strcmp(arg, "--min") == 0 ||
                     strcmp(arg, "--max") == 0 || strcmp(arg, "--head") == 0 ||
                     strcmp(arg, "--dir") == 0 || strcmp(arg, "--requests") == 0;
        if (!known)
            return fail(error, error_size, "bilinmeyen argüman", arg);

        if (i + 1 >= argc)
            return fail(error, error_size, "değer eksik", arg);
        const char *value = argv[++i];

        if (strcmp(arg, "--algo") == 0) {
            if (has_algo)
                return fail(error, error_size, "argüman iki kez verildi", arg);
            has_algo = true;
            if (text_equals_ignore_case(value, "ALL"))
                opt->run_all = true;
            else if (!algorithm_from_name(value, &opt->algorithm))
                return fail(error, error_size, "bilinmeyen algoritma", value);
        } else if (strcmp(arg, "--min") == 0) {
            if (has_min)
                return fail(error, error_size, "argüman iki kez verildi", arg);
            has_min = true;
            if (!parse_int(value, &opt->config.min_cylinder))
                return fail(error, error_size, "--min tam sayı olmalı", value);
        } else if (strcmp(arg, "--max") == 0) {
            if (has_max)
                return fail(error, error_size, "argüman iki kez verildi", arg);
            has_max = true;
            if (!parse_int(value, &opt->config.max_cylinder))
                return fail(error, error_size, "--max tam sayı olmalı", value);
        } else if (strcmp(arg, "--head") == 0) {
            if (has_head)
                return fail(error, error_size, "argüman iki kez verildi", arg);
            has_head = true;
            if (!parse_int(value, &opt->config.initial_head))
                return fail(error, error_size, "--head tam sayı olmalı", value);
        } else if (strcmp(arg, "--dir") == 0) {
            if (has_dir)
                return fail(error, error_size, "argüman iki kez verildi", arg);
            has_dir = true;
            if (!parse_direction(value, &opt->config.direction))
                return fail(error, error_size, "yön LEFT veya RIGHT olmalı", value);
        } else {   // --requests
            if (has_requests)
                return fail(error, error_size, "argüman iki kez verildi", arg);
            has_requests = true;
            SimStatus st = parse_request_list(value, &opt->requests, &opt->config.request_count);
            if (st == SIM_ERR_MEMORY) {
                snprintf(error, error_size, "bellek yetersiz");
                return st;
            }
            if (st != SIM_OK)
                return fail(error, error_size,
                            "istek listesi virgülle ayrılmış en fazla 1000 tam sayı olmalı", NULL);
            opt->config.requests = opt->requests;
        }
    }

    if (!has_algo)
        return fail(error, error_size, "eksik argüman", "--algo");
    if (!has_min)
        return fail(error, error_size, "eksik argüman", "--min");
    if (!has_max)
        return fail(error, error_size, "eksik argüman", "--max");
    if (!has_head)
        return fail(error, error_size, "eksik argüman", "--head");
    if (!has_requests)
        return fail(error, error_size, "eksik argüman", "--requests");

    // sayılar okundu, şimdi mantıksal kontrol
    const char *msg = validation_error(&opt->config);
    if (msg != NULL)
        return fail(error, error_size, msg, NULL);

    return SIM_OK;
}
