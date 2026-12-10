/**
 * @file simulation.c
 * @brief Implementation of the double-slit physics.
 */
#include <math.h>
#include <stddef.h>
#include "simulation.h"
#include "complex.h"
#include "numeric.h"
#include "vec3.h"

/* ---------- parameters ---------- */

SimParams sim_params_default(void) {
    SimParams p;
    p.wavelength_nm = 550.0;      /* green */
    p.slit_separation_um = 50.0;
    p.slit_width_um = 10.0;
    p.screen_distance_m = 1.0;
    p.screen_half_mm = 60.0;
    p.slit1_open = 1;
    p.slit2_open = 1;
    p.detector_on = 0;
    return p;
}

/** @brief 1 if lo <= x <= hi (always 0 for NaN). */
static int in_range(double x, double lo, double hi) {
    return x >= lo && x <= hi;
}

/** @brief 1 if the flag is exactly 0 or 1. */
static int is_flag(int f) {
    return f == 0 || f == 1;
}

SimError sim_params_validate(const SimParams *p) {
    if (p == NULL) {
        return SIM_ERR_NULL;
    }
    if (!in_range(p->wavelength_nm, SIM_WAVELENGTH_MIN_NM, SIM_WAVELENGTH_MAX_NM)) {
        return SIM_ERR_WAVELENGTH;
    }
    if (!in_range(p->slit_separation_um, SIM_SEPARATION_MIN_UM, SIM_SEPARATION_MAX_UM)) {
        return SIM_ERR_SEPARATION;
    }
    if (!in_range(p->slit_width_um, SIM_WIDTH_MIN_UM, SIM_WIDTH_MAX_UM)) {
        return SIM_ERR_WIDTH;
    }
    if (p->slit_width_um > SIM_WIDTH_MAX_RATIO * p->slit_separation_um) {
        return SIM_ERR_WIDTH_TOO_LARGE;
    }
    if (!in_range(p->screen_distance_m, SIM_DISTANCE_MIN_M, SIM_DISTANCE_MAX_M)) {
        return SIM_ERR_DISTANCE;
    }
    if (!in_range(p->screen_half_mm, SIM_SCREEN_MIN_MM, SIM_SCREEN_MAX_MM)) {
        return SIM_ERR_SCREEN;
    }
    if (!is_flag(p->slit1_open) || !is_flag(p->slit2_open) || !is_flag(p->detector_on)) {
        return SIM_ERR_FLAG;
    }
    return SIM_OK;
}

SimError sim_params_sanitize(SimParams *p) {
    double max_width;
    if (p == NULL) {
        return SIM_ERR_NULL;
    }
    p->wavelength_nm = num_clamp(p->wavelength_nm, SIM_WAVELENGTH_MIN_NM, SIM_WAVELENGTH_MAX_NM);
    p->slit_separation_um = num_clamp(p->slit_separation_um, SIM_SEPARATION_MIN_UM, SIM_SEPARATION_MAX_UM);
    p->slit_width_um = num_clamp(p->slit_width_um, SIM_WIDTH_MIN_UM, SIM_WIDTH_MAX_UM);
    max_width = SIM_WIDTH_MAX_RATIO * p->slit_separation_um;
    if (p->slit_width_um > max_width) {
        p->slit_width_um = max_width;
    }
    p->screen_distance_m = num_clamp(p->screen_distance_m, SIM_DISTANCE_MIN_M, SIM_DISTANCE_MAX_M);
    p->screen_half_mm = num_clamp(p->screen_half_mm, SIM_SCREEN_MIN_MM, SIM_SCREEN_MAX_MM);
    p->slit1_open = (p->slit1_open != 0);
    p->slit2_open = (p->slit2_open != 0);
    p->detector_on = (p->detector_on != 0);
    return SIM_OK;
}

const char *sim_error_message(SimError err) {
    switch (err) {
    case SIM_OK: return "OK";
    case SIM_ERR_NULL: return "Missing data (NULL pointer)";
    case SIM_ERR_WAVELENGTH: return "Wavelength must be between 380 and 750 nm";
    case SIM_ERR_SEPARATION: return "Slit separation must be between 10 and 200 um";
    case SIM_ERR_WIDTH: return "Slit width must be between 1 and 50 um";
    case SIM_ERR_WIDTH_TOO_LARGE: return "Slit width must be at most 0.8 x separation";
    case SIM_ERR_DISTANCE: return "Screen distance must be between 0.2 and 3 m";
    case SIM_ERR_SCREEN: return "Screen size must be between 5 and 100 mm";
    case SIM_ERR_FLAG: return "On/off options must be 0 or 1";
    case SIM_ERR_SIZE: return "Invalid number of samples";
    default: return "Unknown error";
    }
}

/* ---------- geometry ---------- */

double sim_screen_position(const SimParams *p, int i, int n) {
    double h;
    if (p == NULL || n < 2) {
        return 0.0;
    }
    h = p->screen_half_mm * 1e-3;
    return -h + 2.0 * h * (double)i / (double)(n - 1);
}

double sim_fringe_spacing(const SimParams *p) {
    if (p == NULL) {
        return 0.0;
    }
    return (p->wavelength_nm * 1e-9) * p->screen_distance_m / (p->slit_separation_um * 1e-6);
}

/* ---------- physics ---------- */

/**
 * @brief Complex amplitude produced by ONE slit at screen height y_m.
 *
 * The slit (centred at centre_y, width a) is split into
 * SIM_SOURCES_PER_SLIT point sources. Each one contributes e^(i*k*(r-L)),
 * where r is its distance to the screen point (computed with Vec3).
 * Subtracting L only shifts all phases by the same amount, which does not
 * change |E|, but keeps the numbers small and precise.
 * The sum is divided by the number of sources, so |E| <= 1.
 */
static Complex slit_amplitude(const SimParams *p, double centre_y, double y_m) {
    double lambda = p->wavelength_nm * 1e-9;
    double a = p->slit_width_um * 1e-6;
    double L = p->screen_distance_m;
    double k = 2.0 * NUM_PI / lambda;
    Vec3 target = vec3_create(0.0, y_m, L);
    Complex sum = complex_create(0.0, 0.0);
    int j;
    for (j = 0; j < SIM_SOURCES_PER_SLIT; j++) {
        double ys = centre_y - a / 2.0 + (j + 0.5) * a / SIM_SOURCES_PER_SLIT;
        double r = vec3_distance(vec3_create(0.0, ys, 0.0), target);
        sum = complex_add(sum, complex_expi(k * (r - L)));
    }
    return complex_scale(sum, 1.0 / SIM_SOURCES_PER_SLIT);
}

double sim_intensity(const SimParams *p, double y_m) {
    double half_d;
    Complex e1 = complex_create(0.0, 0.0);
    Complex e2 = complex_create(0.0, 0.0);
    if (p == NULL) {
        return 0.0;
    }
    half_d = p->slit_separation_um * 1e-6 / 2.0;
    if (p->slit1_open) {
        e1 = slit_amplitude(p, +half_d, y_m);
    }
    if (p->slit2_open) {
        e2 = slit_amplitude(p, -half_d, y_m);
    }
    if (p->detector_on) {
        /* particle-like: we know the slit, probabilities add */
        return (complex_abs2(e1) + complex_abs2(e2)) / 4.0;
    }
    /* wave-like: amplitudes add, then we square -> interference */
    return complex_abs2(complex_add(e1, e2)) / 4.0;
}

double sim_intensity_analytic(const SimParams *p, double y_m) {
    double lambda, sin_t, alpha, beta, envelope;
    int open_slits;
    if (p == NULL) {
        return 0.0;
    }
    open_slits = p->slit1_open + p->slit2_open;
    if (open_slits == 0) {
        return 0.0;
    }
    lambda = p->wavelength_nm * 1e-9;
    sin_t = y_m / sqrt(y_m * y_m + p->screen_distance_m * p->screen_distance_m);
    beta = NUM_PI * (p->slit_width_um * 1e-6) * sin_t / lambda;
    alpha = NUM_PI * (p->slit_separation_um * 1e-6) * sin_t / lambda;
    envelope = num_sinc(beta) * num_sinc(beta);
    if (open_slits == 1) {
        return 0.25 * envelope;
    }
    if (p->detector_on) {
        return 0.5 * envelope;
    }
    return cos(alpha) * cos(alpha) * envelope;
}

SimError sim_compute_pattern(const SimParams *p, double *out, int n) {
    int i;
    SimError err;
    if (p == NULL || out == NULL) {
        return SIM_ERR_NULL;
    }
    if (n < 2) {
        return SIM_ERR_SIZE;
    }
    err = sim_params_validate(p);
    if (err != SIM_OK) {
        return err;
    }
    for (i = 0; i < n; i++) {
        out[i] = sim_intensity(p, sim_screen_position(p, i, n));
    }
    return SIM_OK;
}

/* ---------- particle mode ---------- */

SimError sim_sampler_build(SimSampler *s, const SimParams *p) {
    int i;
    double h, bin_w, running = 0.0;
    SimError err;
    if (s == NULL || p == NULL) {
        return SIM_ERR_NULL;
    }
    err = sim_params_validate(p);
    if (err != SIM_OK) {
        return err;
    }
    h = p->screen_half_mm * 1e-3;
    bin_w = 2.0 * h / SIM_SAMPLER_BINS;
    for (i = 0; i < SIM_SAMPLER_BINS; i++) {
        running += sim_intensity(p, -h + (i + 0.5) * bin_w);
        s->cdf[i] = running;
    }
    s->half_width_m = h;
    s->total = running;
    return SIM_OK;
}

int sim_sampler_draw(const SimSampler *s, Rng *rng, double *out_y) {
    double u, bin_w;
    int idx;
    if (s == NULL || rng == NULL || out_y == NULL || !(s->total > 0.0)) {
        return 0;
    }
    /* u is in (0, total], so dark bins (zero width in the cdf) are never chosen */
    u = s->total * (1.0 - rng_uniform(rng));
    idx = num_lower_bound(s->cdf, SIM_SAMPLER_BINS, u);
    bin_w = 2.0 * s->half_width_m / SIM_SAMPLER_BINS;
    *out_y = -s->half_width_m + (idx + rng_uniform(rng)) * bin_w;
    return 1;
}

void sim_histogram_reset(SimHistogram *h, double half_width_m) {
    int i;
    if (h == NULL) {
        return;
    }
    for (i = 0; i < SIM_HIST_BINS; i++) {
        h->counts[i] = 0;
    }
    h->total = 0;
    h->half_width_m = half_width_m;
}

int sim_histogram_add(SimHistogram *h, double y_m) {
    int bin;
    if (h == NULL || !(h->half_width_m > 0.0) ||
        !(y_m >= -h->half_width_m && y_m < h->half_width_m)) {
        return -1;
    }
    bin = (int)((y_m + h->half_width_m) / (2.0 * h->half_width_m) * SIM_HIST_BINS);
    if (bin >= SIM_HIST_BINS) bin = SIM_HIST_BINS - 1; /* rounding guard */
    h->counts[bin]++;
    h->total++;
    return bin;
}

/* ---------- colour ---------- */

int sim_wavelength_to_rgb(double wl, unsigned char rgb[3]) {
    double r, g, b, factor;
    if (rgb == NULL) {
        return 0;
    }
    if (!in_range(wl, SIM_WAVELENGTH_MIN_NM, SIM_WAVELENGTH_MAX_NM)) {
        rgb[0] = rgb[1] = rgb[2] = 128;
        return 0;
    }
    if (wl < 440) {
        r = (440 - wl) / 60; g = 0; b = 1;
    } else if (wl < 490) {
        r = 0; g = (wl - 440) / 50; b = 1;
    } else if (wl < 510) {
        r = 0; g = 1; b = (510 - wl) / 20;
    } else if (wl < 580) {
        r = (wl - 510) / 70; g = 1; b = 0;
    } else if (wl < 645) {
        r = 1; g = (645 - wl) / 65; b = 0;
    } else {
        r = 1; g = 0; b = 0;
    }
    /* the eye is less sensitive at the ends of the spectrum */
    if (wl < 420) {
        factor = 0.3 + 0.7 * (wl - 380) / 40;
    } else if (wl > 700) {
        factor = 0.3 + 0.7 * (750 - wl) / 50;
    } else {
        factor = 1.0;
    }
    rgb[0] = (unsigned char)(255.0 * r * factor + 0.5);
    rgb[1] = (unsigned char)(255.0 * g * factor + 0.5);
    rgb[2] = (unsigned char)(255.0 * b * factor + 0.5);
    return 1;
}
