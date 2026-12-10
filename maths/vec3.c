/**
 * @file vec3.c
 * @brief Implementation of the 3D vector module.
 */
#include <math.h>
#include "vec3.h"

Vec3 vec3_create(double x, double y, double z) {
    Vec3 v;
    v.x = x;
    v.y = y;
    v.z = z;
    return v;
}

Vec3 vec3_add(Vec3 a, Vec3 b) {
    return vec3_create(a.x + b.x, a.y + b.y, a.z + b.z);
}

Vec3 vec3_sub(Vec3 a, Vec3 b) {
    return vec3_create(a.x - b.x, a.y - b.y, a.z - b.z);
}

Vec3 vec3_scale(Vec3 a, double k) {
    return vec3_create(a.x * k, a.y * k, a.z * k);
}

double vec3_dot(Vec3 a, Vec3 b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

double vec3_length(Vec3 a) {
    return sqrt(vec3_dot(a, a));
}

double vec3_distance(Vec3 a, Vec3 b) {
    return vec3_length(vec3_sub(a, b));
}
