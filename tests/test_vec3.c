/**
 * @file test_vec3.c
 * @brief Unit tests for maths/vec3.
 */
#include "test_framework.h"
#include "vec3.h"

#define EPS 1e-9

static void test_create_add_sub(void) {
    Vec3 a = vec3_create(1, 2, 3);
    Vec3 b = vec3_create(4, -5, 6);
    Vec3 r = vec3_add(a, b);
    CHECK_NEAR(r.x, 5, EPS);
    CHECK_NEAR(r.y, -3, EPS);
    CHECK_NEAR(r.z, 9, EPS);
    r = vec3_sub(a, b);
    CHECK_NEAR(r.x, -3, EPS);
    CHECK_NEAR(r.y, 7, EPS);
    CHECK_NEAR(r.z, -3, EPS);
}

static void test_scale_dot(void) {
    Vec3 r = vec3_scale(vec3_create(1, -2, 0.5), 2);
    CHECK_NEAR(r.x, 2, EPS);
    CHECK_NEAR(r.y, -4, EPS);
    CHECK_NEAR(r.z, 1, EPS);
    CHECK_NEAR(vec3_dot(vec3_create(1, 2, 3), vec3_create(4, 5, 6)), 32, EPS);
    /* perpendicular vectors have dot product 0 */
    CHECK_NEAR(vec3_dot(vec3_create(1, 0, 0), vec3_create(0, 1, 0)), 0, EPS);
}

static void test_length_distance(void) {
    CHECK_NEAR(vec3_length(vec3_create(2, 3, 6)), 7, EPS);
    CHECK_NEAR(vec3_distance(vec3_create(1, 1, 1), vec3_create(4, 5, 1)), 5, EPS);
    CHECK_NEAR(vec3_distance(vec3_create(1, 2, 3), vec3_create(1, 2, 3)), 0, EPS);
}

void run_vec3_tests(void) {
    test_create_add_sub();
    test_scale_dot();
    test_length_distance();
}
