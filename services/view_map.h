/**
 * @file view_map.h
 * @brief Pure calculations needed by the GUI (SERVICES layer).
 *
 * Everything the interface computes (slider values, mapping metres to
 * scene units, colours, camera position, how many photons to emit) lives
 * here, so it can be unit-tested. The GUI layer only draws.
 */
#ifndef VIEW_MAP_H
#define VIEW_MAP_H

#include "vec3.h"

/** At most this many photons are emitted in one frame. */
#define VM_MAX_EMIT_PER_FRAME 1000

/**
 * @brief Value of a slider when the mouse is at mouse_x.
 * @return a value in [min, max]; min if the track width is not positive
 */
double vm_slider_value(double mouse_x, double track_x, double track_w,
                       double min, double max);

/**
 * @brief Position of the slider knob, as a fraction 0..1 of the track.
 * @return the fraction, or 0 if max <= min
 */
double vm_slider_fraction(double value, double min, double max);

/**
 * @brief Linearly maps x from [in_lo, in_hi] to [out_lo, out_hi].
 * @return the mapped value, or out_lo if in_lo == in_hi
 */
double vm_map_range(double x, double in_lo, double in_hi,
                    double out_lo, double out_hi);

/**
 * @brief Darkens a colour according to an intensity.
 * @param base colour at full intensity
 * @param t intensity, limited to 0..1
 * @param out result (nothing happens if base or out is NULL)
 */
void vm_shade(const unsigned char base[3], double t, unsigned char out[3]);

/**
 * @brief Slit separation in 3D scene units (illustrative, not to scale).
 * @param d_um real separation in micrometres
 * @return a value between 0.6 and 2.4
 */
double vm_scene_separation(double d_um);

/**
 * @brief Slit width in scene units, keeping the real ratio a/d.
 * @return scene_sep * a / d, or 0 if d <= 0
 */
double vm_scene_width(double a_um, double d_um, double scene_sep);

/**
 * @brief Camera position orbiting around a target point.
 * @param target point the camera looks at
 * @param yaw horizontal angle (radians)
 * @param pitch vertical angle (radians), limited to [-1.4, 1.4]
 * @param dist distance from the target
 */
Vec3 vm_orbit_position(Vec3 target, double yaw, double pitch, double dist);

/**
 * @brief How many photons to emit this frame for a given rate.
 *
 * The fractional part is kept in *budget for the next frame, so a rate
 * of 0.5 photons/frame emits one photon every second frame.
 * @param rate_per_s photons per second
 * @param dt frame duration in seconds
 * @param budget accumulator kept between frames
 * @return number of photons (0 if budget is NULL or rate/dt negative),
 *         at most VM_MAX_EMIT_PER_FRAME
 */
int vm_photons_to_emit(double rate_per_s, double dt, double *budget);

#endif
