#ifndef JSON_OUTPUT_H
#define JSON_OUTPUT_H

#include <stdio.h>

#include "disk_types.h"

// Başarılı sonuçları {"status":"ok", "input":..., "results":[...]} olarak yazar
void json_print_results(FILE *out, const DiskConfig *cfg,
                        const SimulationResult *results, size_t count);

// {"status":"error", "code":..., "message":...}
void json_print_error(FILE *out, SimStatus status, const char *message);

#endif
