/**
 * @file test_main.c
 * @brief Runs every unit test and prints a summary.
 *
 * Exit code 0 = all tests passed, 1 = at least one failure.
 */
#include <stdio.h>
#include "test_framework.h"

int g_checks_run = 0;
int g_checks_failed = 0;

/** @brief Runs one group of tests and prints its name. */
static void run_group(const char *name, void (*group)(void)) {
    printf("[%s]\n", name);
    group();
}

int main(void) {
    run_group("maths/complex", run_complex_tests);
    run_group("maths/vec3", run_vec3_tests);
    run_group("maths/numeric", run_numeric_tests);
    run_group("maths/rng", run_rng_tests);
    run_group("services/simulation", run_simulation_tests);
    run_group("services/view_map", run_view_map_tests);

    printf("\n%d checks, %d failed\n", g_checks_run, g_checks_failed);
    if (g_checks_failed == 0) {
        printf("All tests passed!\n");
        return 0;
    }
    return 1;
}
