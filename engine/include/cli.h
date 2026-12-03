#ifndef CLI_H
#define CLI_H

#include <stdbool.h>
#include <stdio.h>

#include "disk_types.h"

typedef struct {
    bool show_help;
    bool run_all;
    AlgorithmId algorithm;
    DiskConfig config;
    int *requests;   // parse_request_list'in ayırdığı dizi, cli_free bırakır
} CliOptions;

// argv'yi okuyup opt'u doldurur. Hata olursa error'a açıklama yazar.
// Her durumda sonunda cli_free çağrılmalı.
SimStatus cli_parse(int argc, char **argv, CliOptions *opt, char *error, size_t error_size);

void cli_free(CliOptions *opt);
void cli_print_usage(FILE *out);

#endif
