/**
 * @file vec3.h
 * @brief 3D vectors (linear algebra), written from scratch (MATHS layer).
 *
 * Used to compute distances between a point inside a slit and a point
 * on the screen (the path length of the light), and the camera position.
 */
#ifndef VEC3_H
#define VEC3_H

/** @brief A vector / point in 3D space. */
typedef struct {
    double x; /**< x coordinate */
    double y; /**< y coordinate */
    double z; /**< z coordinate */
} Vec3;

/** @brief Creates the vector (x, y, z). */
Vec3 vec3_create(double x, double y, double z);

/** @brief Returns a + b. */
Vec3 vec3_add(Vec3 a, Vec3 b);

/** @brief Returns a - b. */
Vec3 vec3_sub(Vec3 a, Vec3 b);

/** @brief Returns k * a. */
Vec3 vec3_scale(Vec3 a, double k);

/** @brief Returns the dot product a . b = ax*bx + ay*by + az*bz. */
double vec3_dot(Vec3 a, Vec3 b);

/** @brief Returns the length ||a|| = sqrt(a . a). */
double vec3_length(Vec3 a);

/** @brief Returns the distance ||a - b|| between two points. */
double vec3_distance(Vec3 a, Vec3 b);

#endif
