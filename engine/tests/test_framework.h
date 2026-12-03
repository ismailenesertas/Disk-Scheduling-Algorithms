#ifndef TEST_FRAMEWORK_H
#define TEST_FRAMEWORK_H

#include "disk_types.h"

// Basit test çatısı. Hata olursa dosya ve satır numarasını yazdırır.

#define LEN(a) (sizeof(a) / sizeof((a)[0]))

#define CHECK(cond)            check_true((cond), #cond, __FILE__, __LINE__)
#define CHECK_INT(exp, act)    check_int((exp), (act), __FILE__, __LINE__)
#define CHECK_DOUBLE(exp, act) check_double((exp), (act), __FILE__, __LINE__)
#define CHECK_ORDER(r, exp)    check_order((r), (exp), LEN(exp), __FILE__, __LINE__)
#define CHECK_PATH(r, exp)     check_path((r), (exp), LEN(exp), __FILE__, __LINE__)
#define CHECK_STEPS(r, exp)    check_steps((r), (exp), LEN(exp), __FILE__, __LINE__)
#define RUN_TEST(fn)           run_test(#fn, fn)

void check_true(int ok, const char *text, const char *file, int line);
void check_int(long long expected, long long actual, const char *file, int line);
void check_double(double expected, double actual, const char *file, int line);
void check_order(const SimulationResult *r, const int *expected, size_t n, const char *file, int line);
void check_path(const SimulationResult *r, const PathPoint *expected, size_t n, const char *file, int line);
void check_steps(const SimulationResult *r, const int *expected, size_t n, const char *file, int line);

void print_suite(const char *name);
void run_test(const char *name, void (*fn)(void));
int print_summary(void);

#endif
