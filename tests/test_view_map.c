/**
 * @file test_view_map.c
 * @brief Unit tests for services/view_map.
 */
#include <stddef.h>
#include "test_framework.h"
#include "view_map.h"
#include "simulation.h"

#define EPS 1e-9

static void test_slider(void) {
    /* track from x=100 to x=300, values 0..10 */
    CHECK_NEAR(vm_slider_value(100, 100, 200, 0, 10), 0, EPS);
    CHECK_NEAR(vm_slider_value(200, 100, 200, 0, 10), 5, EPS);
    CHECK_NEAR(vm_slider_value(999, 100, 200, 0, 10), 10, EPS); /* clamped */
    CHECK_NEAR(vm_slider_value(-50, 100, 200, 0, 10), 0, EPS);
    CHECK_NEAR(vm_slider_value(200, 100, 0, 3, 10), 3, EPS);    /* bad track */
    CHECK_NEAR(vm_slider_fraction(5, 0, 10), 0.5, EPS);
    CHECK_NEAR(vm_slider_fraction(50, 0, 10), 1.0, EPS);
    CHECK_NEAR(vm_slider_fraction(5, 10, 10), 0.0, EPS);
}

static void test_map_range(void) {
    CHECK_NEAR(vm_map_range(0.5, 0, 1, -3, 3), 0, EPS);
    CHECK_NEAR(vm_map_range(-0.06, -0.06, 0.06, -3, 3), -3, EPS);
    CHECK_NEAR(vm_map_range(1, 2, 2, 7, 9), 7, EPS);
}

static void test_shade(void) {
    unsigned char base[3] = {200, 100, 0};
    unsigned char out[3];
    vm_shade(base, 0.5, out);
    CHECK(out[0] == 100 && out[1] == 50 && out[2] == 0);
    vm_shade(base, 2.0, out); /* clamped to 1 */
    CHECK(out[0] == 200);
    vm_shade(base, -1.0, out);
    CHECK(out[0] == 0);
    vm_shade(NULL, 0.5, out); /* must not crash */
    vm_shade(base, 0.5, NULL);
}

static void test_scene_sizes(void) {
    CHECK_NEAR(vm_scene_separation(SIM_SEPARATION_MIN_UM), 0.6, EPS);
    CHECK_NEAR(vm_scene_separation(SIM_SEPARATION_MAX_UM), 2.4, EPS);
    CHECK_NEAR(vm_scene_separation(1e9), 2.4, EPS); /* clamped */
    CHECK_NEAR(vm_scene_width(10, 50, 1.0), 0.2, EPS);
    CHECK_NEAR(vm_scene_width(10, 0, 1.0), 0.0, EPS);
}

static void test_orbit(void) {
    Vec3 t = vec3_create(1, 2, 3);
    Vec3 c = vm_orbit_position(t, 0, 0, 10);
    CHECK_NEAR(c.x, 1, EPS);
    CHECK_NEAR(c.y, 2, EPS);
    CHECK_NEAR(c.z, 13, EPS);
    CHECK_NEAR(vec3_distance(vm_orbit_position(t, 0.7, 0.3, 5), t), 5, EPS);
    /* pitch is limited, so the camera never flips over the top */
    c = vm_orbit_position(t, 0, 10, 1);
    CHECK(c.y < t.y + 1.0);
}

static void test_emit(void) {
    double budget = 0;
    CHECK(vm_photons_to_emit(30, 0.1, &budget) == 3);
    CHECK_NEAR(budget, 0, 1e-9);
    CHECK(vm_photons_to_emit(5, 0.1, &budget) == 0);   /* 0.5 kept */
    CHECK(vm_photons_to_emit(5, 0.1, &budget) == 1);   /* 0.5 + 0.5 */
    CHECK(vm_photons_to_emit(1e9, 1.0, &budget) == VM_MAX_EMIT_PER_FRAME);
    CHECK_NEAR(budget, 0, EPS);
    CHECK(vm_photons_to_emit(-1, 0.1, &budget) == 0);
    CHECK(vm_photons_to_emit(10, -0.1, &budget) == 0);
    CHECK(vm_photons_to_emit(10, 0.1, NULL) == 0);
}

void run_view_map_tests(void) {
    test_slider();
    test_map_range();
    test_shade();
    test_scene_sizes();
    test_orbit();
    test_emit();
}
