// disksim - Disk zamanlama simülasyon motoru (komut satırı)
// Sonuçları stdout'a JSON olarak yazar. Exit kodu = SimStatus.

#include <stdio.h>

#include "algorithms.h"
#include "cli.h"
#include "json_output.h"
#include "sim_common.h"

int main(int argc, char **argv) {
    CliOptions opt;
    char error[256];

    SimStatus st = cli_parse(argc, argv, &opt, error, sizeof(error));
    if (st != SIM_OK) {
        json_print_error(stdout, st, error);
        cli_free(&opt);
        return st;
    }

    if (opt.show_help) {
        cli_print_usage(stdout);
        cli_free(&opt);
        return SIM_OK;
    }

    // ALL ise altı algoritma, değilse sadece seçilen
    AlgorithmId first = opt.run_all ? ALG_FCFS : opt.algorithm;
    AlgorithmId last = opt.run_all ? ALG_CLOOK : opt.algorithm;

    SimulationResult results[ALG_COUNT];
    size_t count = 0;

    for (int alg = first; alg <= (int)last; alg++) {
        st = run_algorithm((AlgorithmId)alg, &opt.config, &results[count]);
        if (st != SIM_OK)
            break;
        count++;
    }

    if (st == SIM_OK)
        json_print_results(stdout, &opt.config, results, count);
    else if (st == SIM_ERR_MEMORY)
        json_print_error(stdout, st, "bellek yetersiz");
    else
        json_print_error(stdout, st, "simülasyon sırasında hata oluştu");

    for (size_t i = 0; i < count; i++)
        result_free(&results[i]);
    cli_free(&opt);

    // çıktı yazılamadıysa (ör. pipe kapandı) dahili hata say
    if (fflush(stdout) != 0 || ferror(stdout))
        return SIM_ERR_INTERNAL;

    return st;
}
