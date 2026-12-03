#include "algorithms.h"

#include "parse.h"

typedef SimStatus (*AlgorithmFunc)(const DiskConfig *, SimulationResult *);

// Sıra AlgorithmId enum'u ile aynı olmalı
static const AlgorithmFunc functions[ALG_COUNT] = {
    run_fcfs, run_sstf, run_scan, run_cscan, run_look, run_clook
};

static const char *names[ALG_COUNT] = {
    "FCFS", "SSTF", "SCAN", "C-SCAN", "LOOK", "C-LOOK"
};

// tiresiz yazımlar için
static const char *other_names[ALG_COUNT] = {
    "FCFS", "SSTF", "SCAN", "CSCAN", "LOOK", "CLOOK"
};

SimStatus run_algorithm(AlgorithmId alg, const DiskConfig *cfg, SimulationResult *out) {
    if ((int)alg < 0 || alg >= ALG_COUNT)
        return SIM_ERR_INPUT;
    return functions[alg](cfg, out);
}

const char *algorithm_name(AlgorithmId alg) {
    if ((int)alg < 0 || alg >= ALG_COUNT)
        return "UNKNOWN";
    return names[alg];
}

bool algorithm_from_name(const char *name, AlgorithmId *alg) {
    if (name == NULL || alg == NULL)
        return false;
    for (int i = 0; i < ALG_COUNT; i++) {
        if (text_equals_ignore_case(name, names[i]) ||
            text_equals_ignore_case(name, other_names[i])) {
            *alg = (AlgorithmId)i;
            return true;
        }
    }
    return false;
}
