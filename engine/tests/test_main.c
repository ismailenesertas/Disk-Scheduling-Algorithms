#include "test_framework.h"
#include "test_suites.h"

int main(void) {
    test_fcfs_suite();
    test_sstf_suite();
    return print_summary();
}
