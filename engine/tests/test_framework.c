/*
 * test_framework.c — Test çatısının uygulaması.
 */
#include "test_framework.h"

#include <math.h>
#include <stdio.h>

#include "metrics.h"
#include "sim_alloc.h"

static int total_checks = 0;
static int total_failures = 0;
static int tests_run = 0;
static int tests_failed = 0;
static int current_failures = 0;

static const char *type_name(PathPointType t)
{
    switch (t) {
    case PT_START:    return "START";
    case PT_REQUEST:  return "REQUEST";
    case PT_BOUNDARY: return "BOUNDARY";
    }
    return "?";
}

static void fail_header(const char *file, int line)
{
    total_failures++;
    current_failures++;
    printf("      FAIL %s:%d: ", file, line);
}

void tf_check(int ok, const char *expr, const char *file, int line)
{
    total_checks++;
    if (!ok) {
        fail_header(file, line);
        printf("%s\n", expr);
    }
}

void tf_check_int(long long expected, long long actual, const char *expr,
                  const char *file, int line)
{
    total_checks++;
    if (expected != actual) {
        fail_header(file, line);
        printf("%s: beklenen %lld, gerçek %lld\n", expr, expected, actual);
    }
}

void tf_check_dbl(double expected, double actual, const char *expr,
                  const char *file, int line)
{
    total_checks++;
    if (fabs(expected - actual) > 1e-9) {
        fail_header(file, line);
        printf("%s: beklenen %.6f, gerçek %.6f\n", expr, expected, actual);
    }
}

void tf_check_order(const SimulationResult *r, const int *expected, size_t n,
                    const char *file, int line)
{
    total_checks++;
    if (r->service_count != n) {
        fail_header(file, line);
        printf("service_count: beklenen %zu, gerçek %zu\n", n, r->service_count);
        return;
    }
    for (size_t i = 0; i < n; i++) {
        if (r->service_order[i] != expected[i]) {
            fail_header(file, line);
            printf("service_order[%zu]: beklenen %d, gerçek %d\n",
                   i, expected[i], r->service_order[i]);
            return;
        }
    }
}

void tf_check_path(const SimulationResult *r, const PathPoint *expected, size_t n,
                   const char *file, int line)
{
    total_checks++;
    if (r->path_count != n) {
        fail_header(file, line);
        printf("path_count: beklenen %zu, gerçek %zu\n", n, r->path_count);
        return;
    }
    for (size_t i = 0; i < n; i++) {
        const PathPoint *a = &r->head_path[i];
        const PathPoint *e = &expected[i];
        if (a->cylinder != e->cylinder || a->type != e->type || a->jump != e->jump) {
            fail_header(file, line);
            printf("head_path[%zu]: beklenen {%d,%s,jump=%d}, gerçek {%d,%s,jump=%d}\n",
                   i, e->cylinder, type_name(e->type), e->jump,
                   a->cylinder, type_name(a->type), a->jump);
            return;
        }
    }
}

void tf_check_steps(const SimulationResult *r, const long long *expected, size_t n,
                    const char *file, int line)
{
    total_checks++;
    size_t steps = r->path_count > 0 ? r->path_count - 1 : 0;
    if (steps != n) {
        fail_header(file, line);
        printf("adım sayısı: beklenen %zu, gerçek %zu\n", n, steps);
        return;
    }
    for (size_t i = 0; i < n; i++) {
        long long d = metrics_step_distance(r, i + 1);
        if (d != expected[i]) {
            fail_header(file, line);
            printf("adım %zu mesafesi: beklenen %lld, gerçek %lld\n",
                   i + 1, expected[i], d);
            return;
        }
    }
}

void tf_suite(const char *name)
{
    printf("\n[%s]\n", name);
}

void tf_run(const char *name, void (*fn)(void))
{
    long live_before = sim_alloc_live_count();
    current_failures = 0;
    tests_run++;

    fn();

    long leaked = sim_alloc_live_count() - live_before;
    if (leaked != 0) {
        total_failures++;
        current_failures++;
        printf("      FAIL bellek sızıntısı: %ld blok serbest bırakılmadı\n", leaked);
    }

    if (current_failures == 0) {
        printf("  PASS  %s\n", name);
    } else {
        tests_failed++;
        printf("  FAIL  %s\n", name);
    }
}

int tf_summary(void)
{
    printf("\n========================================\n");
    printf("Testler : %d çalıştı, %d geçti, %d başarısız\n",
           tests_run, tests_run - tests_failed, tests_failed);
    printf("Kontrol : %d doğrulama, %d hata\n", total_checks, total_failures);
    printf("Sonuç   : %s\n", tests_failed == 0 ? "TÜM TESTLER GEÇTİ" : "BAŞARISIZ");
    printf("========================================\n");
    return tests_failed == 0 ? 0 : 1;
}
