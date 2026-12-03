#include "json_output.h"

#include "algorithms.h"
#include "metrics.h"

// JSON string içinde " \ ve kontrol karakterleri kaçışlanmalı
static void print_string(FILE *out, const char *s) {
    fputc('"', out);
    for (const unsigned char *p = (const unsigned char *)s; *p != '\0'; p++) {
        if (*p == '"' || *p == '\\')
            fprintf(out, "\\%c", *p);
        else if (*p == '\n')
            fputs("\\n", out);
        else if (*p < 0x20)
            fprintf(out, "\\u%04x", *p);
        else
            fputc(*p, out);   // UTF-8 baytları olduğu gibi yazılır
    }
    fputc('"', out);
}

static const char *type_text(PathPointType t) {
    if (t == PT_START)
        return "START";
    if (t == PT_REQUEST)
        return "REQUEST";
    return "BOUNDARY";
}

static void print_int_array(FILE *out, const int *arr, size_t n) {
    fputc('[', out);
    for (size_t i = 0; i < n; i++)
        fprintf(out, "%s%d", i > 0 ? ", " : "", arr[i]);
    fputc(']', out);
}

static void print_result(FILE *out, const SimulationResult *r) {
    fprintf(out, "    {\n");
    fprintf(out, "      \"algorithm\": \"%s\",\n", algorithm_name(r->algorithm));

    fprintf(out, "      \"service_order\": ");
    print_int_array(out, r->service_order, r->service_count);
    fprintf(out, ",\n      \"service_count\": %zu,\n", r->service_count);

    fprintf(out, "      \"head_path\": [");
    for (size_t i = 0; i < r->path_count; i++) {
        const PathPoint *p = &r->head_path[i];
        fprintf(out, "%s{\"cylinder\": %d, \"type\": \"%s\", \"jump\": %s}",
                i > 0 ? ", " : "", p->cylinder, type_text(p->type), p->jump ? "true" : "false");
    }
    fprintf(out, "],\n      \"path_count\": %zu,\n", r->path_count);

    fprintf(out, "      \"total_head_movement\": %lld,\n", r->total_head_movement);
    // %.10g: 80 -> 80, 41.375 -> 41.375, 71/3 -> 23.66666667
    fprintf(out, "      \"average_head_movement\": %.10g,\n", r->average_head_movement);

    // steps C'de saklanmıyor, head_path'ten türetiliyor
    fprintf(out, "      \"steps\": [");
    for (size_t i = 1; i < r->path_count; i++) {
        fprintf(out, "%s{\"from\": %d, \"to\": %d, \"distance\": %lld, \"jump\": %s}",
                i > 1 ? ", " : "",
                r->head_path[i - 1].cylinder, r->head_path[i].cylinder,
                metrics_step_distance(r, i), r->head_path[i].jump ? "true" : "false");
    }
    fprintf(out, "]\n    }");
}

void json_print_results(FILE *out, const DiskConfig *cfg,
                        const SimulationResult *results, size_t count) {
    fprintf(out, "{\n  \"status\": \"ok\",\n");

    fprintf(out, "  \"input\": {\"min_cylinder\": %d, \"max_cylinder\": %d, "
                 "\"initial_head\": %d, \"direction\": \"%s\", \"requests\": ",
            cfg->min_cylinder, cfg->max_cylinder, cfg->initial_head,
            cfg->direction == DIR_LEFT ? "LEFT" : "RIGHT");
    print_int_array(out, cfg->requests, cfg->request_count);
    fprintf(out, "},\n");

    fprintf(out, "  \"results\": [\n");
    for (size_t i = 0; i < count; i++) {
        print_result(out, &results[i]);
        fprintf(out, i + 1 < count ? ",\n" : "\n");
    }
    fprintf(out, "  ]\n}\n");
}

void json_print_error(FILE *out, SimStatus status, const char *message) {
    const char *code = "INTERNAL_ERROR";
    if (status == SIM_ERR_INPUT)
        code = "INVALID_INPUT";
    else if (status == SIM_ERR_MEMORY)
        code = "OUT_OF_MEMORY";

    fprintf(out, "{\n  \"status\": \"error\",\n  \"code\": \"%s\",\n  \"message\": ", code);
    print_string(out, message != NULL ? message : "");
    fprintf(out, "\n}\n");
}
