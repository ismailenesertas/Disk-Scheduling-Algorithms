/*
 * test_framework.h — Standart C ile yazılmış minimal test çatısı.
 *
 * Kullanım:
 *   static void test_something(void) {
 *       CHECK_EQ_INT(640, r.total_head_movement);
 *       CHECK_ORDER(&r, 98, 183, 37);
 *   }
 *   RUN_TEST(test_something);
 *
 * RUN_TEST her testten sonra sim_alloc sayacını kontrol eder: test
 * sırasında ayrılan her blok serbest bırakılmamışsa test başarısız olur.
 */
#ifndef TEST_FRAMEWORK_H
#define TEST_FRAMEWORK_H

#include <stddef.h>

#include "disk_types.h"

/* ---- Beklenen yol noktaları için kısaltmalar ---- */
#define P_START(c)  ((PathPoint){(c), PT_START, false})
#define P_REQ(c)    ((PathPoint){(c), PT_REQUEST, false})
#define P_REQ_J(c)  ((PathPoint){(c), PT_REQUEST, true})   /* C-LOOK geçişi */
#define P_BND(c)    ((PathPoint){(c), PT_BOUNDARY, false})
#define P_BND_J(c)  ((PathPoint){(c), PT_BOUNDARY, true})  /* C-SCAN geçişi */

/* ---- Temel doğrulamalar ---- */
#define CHECK(cond) \
    tf_check((cond) ? 1 : 0, #cond, __FILE__, __LINE__)

#define CHECK_EQ_INT(expected, actual) \
    tf_check_int((long long)(expected), (long long)(actual), #actual, __FILE__, __LINE__)

#define CHECK_EQ_DBL(expected, actual) \
    tf_check_dbl((double)(expected), (double)(actual), #actual, __FILE__, __LINE__)

/* ---- SimulationResult doğrulamaları (değişken sayıda beklenen değer) ---- */
#define CHECK_ORDER(r, ...) do { \
        const int exp_[] = {__VA_ARGS__}; \
        tf_check_order((r), exp_, sizeof exp_ / sizeof exp_[0], __FILE__, __LINE__); \
    } while (0)

#define CHECK_PATH(r, ...) do { \
        const PathPoint exp_[] = {__VA_ARGS__}; \
        tf_check_path((r), exp_, sizeof exp_ / sizeof exp_[0], __FILE__, __LINE__); \
    } while (0)

/* Adım mesafeleri: path[i-1] -> path[i], i = 1..path_count-1 */
#define CHECK_STEPS(r, ...) do { \
        const long long exp_[] = {__VA_ARGS__}; \
        tf_check_steps((r), exp_, sizeof exp_ / sizeof exp_[0], __FILE__, __LINE__); \
    } while (0)

#define RUN_TEST(fn) tf_run(#fn, fn)

/* ---- Uygulama (test_framework.c) ---- */
void tf_check(int ok, const char *expr, const char *file, int line);
void tf_check_int(long long expected, long long actual, const char *expr,
                  const char *file, int line);
void tf_check_dbl(double expected, double actual, const char *expr,
                  const char *file, int line);
void tf_check_order(const SimulationResult *r, const int *expected, size_t n,
                    const char *file, int line);
void tf_check_path(const SimulationResult *r, const PathPoint *expected, size_t n,
                   const char *file, int line);
void tf_check_steps(const SimulationResult *r, const long long *expected, size_t n,
                    const char *file, int line);

void tf_suite(const char *name);
void tf_run(const char *name, void (*fn)(void));
int tf_summary(void);   /* 0: hepsi geçti, 1: başarısız var */

#endif /* TEST_FRAMEWORK_H */
