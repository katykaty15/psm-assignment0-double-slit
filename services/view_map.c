/**
 * @file view_map.c
 * @brief Implementation of the GUI helper calculations.
 */
#include <math.h>
#include <stddef.h>
#include "view_map.h"
#include "numeric.h"
#include "simulation.h"

double vm_slider_value(double mouse_x, double track_x, double track_w,
                       double min, double max) {
    double t;
    if (!(track_w > 0.0)) {
        return min;
    }
    t = num_clamp((mouse_x - track_x) / track_w, 0.0, 1.0);
    return num_lerp(min, max, t);
}

double vm_slider_fraction(double value, double min, double max) {
    if (!(max > min)) {
        return 0.0;
    }
    return num_clamp((value - min) / (max - min), 0.0, 1.0);
}

double vm_map_range(double x, double in_lo, double in_hi,
                    double out_lo, double out_hi) {
    if (in_hi == in_lo) {
        return out_lo;
    }
    return num_lerp(out_lo, out_hi, (x - in_lo) / (in_hi - in_lo));
}

void vm_shade(const unsigned char base[3], double t, unsigned char out[3]) {
    int i;
    if (base == NULL || out == NULL) {
        return;
    }
    t = num_clamp(t, 0.0, 1.0);
    for (i = 0; i < 3; i++) {
        out[i] = (unsigned char)(base[i] * t + 0.5);
    }
}

double vm_scene_separation(double d_um) {
    double d = num_clamp(d_um, SIM_SEPARATION_MIN_UM, SIM_SEPARATION_MAX_UM);
    return vm_map_range(d, SIM_SEPARATION_MIN_UM, SIM_SEPARATION_MAX_UM, 0.6, 2.4);
}

double vm_scene_width(double a_um, double d_um, double scene_sep) {
    if (!(d_um > 0.0)) {
        return 0.0;
    }
    return scene_sep * a_um / d_um;
}

Vec3 vm_orbit_position(Vec3 target, double yaw, double pitch, double dist) {
    Vec3 dir;
    pitch = num_clamp(pitch, -1.4, 1.4);
    dir = vec3_create(cos(pitch) * sin(yaw), sin(pitch), cos(pitch) * cos(yaw));
    return vec3_add(target, vec3_scale(dir, dist));
}

int vm_photons_to_emit(double rate_per_s, double dt, double *budget) {
    int n;
    if (budget == NULL || !(rate_per_s >= 0.0) || !(dt >= 0.0)) {
        return 0;
    }
    *budget += rate_per_s * dt;
    n = (int)floor(*budget);
    if (n > VM_MAX_EMIT_PER_FRAME) {
        /* e.g. after the window was frozen: do not flood the screen */
        *budget = 0.0;
        return VM_MAX_EMIT_PER_FRAME;
    }
    *budget -= n;
    return n;
}
