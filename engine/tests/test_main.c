#include "test_framework.h"
#include "test_suites.h"

int main(void) {
    test_fcfs_suite();
    test_sstf_suite();
    test_scan_suite();
    test_cscan_suite();
    test_look_suite();
    test_clook_suite();
    return print_summary();
}
