#include "test_framework.h"

#include <math.h>
#include <stdio.h>

#include "metrics.h"
#include "sim_alloc.h"

static int check_count = 0;
static int error_count = 0;
static int test_count = 0;
static int failed_tests = 0;
static int errors_in_test = 0;

static const char *type_name(PathPointType t) {
    if (t == PT_START)
        return "START";
    if (t == PT_REQUEST)
        return "REQUEST";
    return "BOUNDARY";
}

static void report_error(const char *file, int line) {
    error_count++;
    errors_in_test++;
    printf("      HATA %s:%d: ", file, line);
}

void check_true(int ok, const char *text, const char *file, int line) {
    check_count++;
    if (!ok) {
        report_error(file, line);
        printf("%s\n", text);
    }
}

void check_int(long long expected, long long actual, const char *file, int line) {
    check_count++;
    if (expected != actual) {
        report_error(file, line);
        printf("beklenen %lld, gelen %lld\n", expected, actual);
    }
}

void check_double(double expected, double actual, const char *file, int line) {
    check_count++;
    if (fabs(expected - actual) > 1e-9) {
        report_error(file, line);
        printf("beklenen %.4f, gelen %.4f\n", expected, actual);
    }
}

void check_order(const SimulationResult *r, const int *expected, size_t n, const char *file, int line) {
    check_count++;
    if (r->service_count != n) {
        report_error(file, line);
        printf("service_count beklenen %zu, gelen %zu\n", n, r->service_count);
        return;
    }
    for (size_t i = 0; i < n; i++) {
        if (r->service_order[i] != expected[i]) {
            report_error(file, line);
            printf("service_order[%zu] beklenen %d, gelen %d\n", i, expected[i], r->service_order[i]);
            return;
        }
    }
}

void check_path(const SimulationResult *r, const PathPoint *expected, size_t n, const char *file, int line) {
    check_count++;
    if (r->path_count != n) {
        report_error(file, line);
        printf("path_count beklenen %zu, gelen %zu\n", n, r->path_count);
        return;
    }
    for (size_t i = 0; i < n; i++) {
        PathPoint a = r->head_path[i];
        PathPoint e = expected[i];
        if (a.cylinder != e.cylinder || a.type != e.type || a.jump != e.jump) {
            report_error(file, line);
            printf("head_path[%zu] beklenen (%d %s jump=%d), gelen (%d %s jump=%d)\n",
                   i, e.cylinder, type_name(e.type), e.jump,
                   a.cylinder, type_name(a.type), a.jump);
            return;
        }
    }
}

void check_steps(const SimulationResult *r, const int *expected, size_t n, const char *file, int line) {
    check_count++;
    if (r->path_count != n + 1) {
        report_error(file, line);
        printf("adım sayısı beklenen %zu, gelen %zu\n", n, r->path_count - 1);
        return;
    }
    for (size_t i = 0; i < n; i++) {
        long long d = metrics_step_distance(r, i + 1);
        if (d != expected[i]) {
            report_error(file, line);
            printf("%zu. adım beklenen %d, gelen %lld\n", i + 1, expected[i], d);
            return;
        }
    }
}

void print_suite(const char *name) {
    printf("\n[%s]\n", name);
}

void run_test(const char *name, void (*fn)(void)) {
    long before = sim_alloc_live_count();
    errors_in_test = 0;
    test_count++;

    fn();

    // test bittiğinde açık blok kalmamalı
    long leaked = sim_alloc_live_count() - before;
    if (leaked != 0) {
        error_count++;
        errors_in_test++;
        printf("      HATA bellek sızıntısı: %ld blok free edilmedi\n", leaked);
    }

    if (errors_in_test == 0) {
        printf("  OK    %s\n", name);
    } else {
        failed_tests++;
        printf("  FAIL  %s\n", name);
    }
}

int print_summary(void) {
    printf("\n%d test, %d başarılı, %d başarısız (%d kontrol, %d hata)\n",
           test_count, test_count - failed_tests, failed_tests, check_count, error_count);
    return failed_tests == 0 ? 0 : 1;
}
