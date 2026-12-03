/*
 * test_main.c — Tüm test paketlerini çalıştırır.
 * Çıkış kodu: 0 = hepsi geçti, 1 = en az bir başarısız test.
 */
#include "test_framework.h"
#include "test_suites.h"

int main(void)
{
    test_fcfs_suite();
    return tf_summary();
}
