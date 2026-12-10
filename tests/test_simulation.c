/**
 * @file test_simulation.c
 * @brief Unit tests for services/simulation.
 */
#include <stddef.h>
#include "test_framework.h"
#include "simulation.h"

static void test_defaults_are_valid(void) {
    SimParams p = sim_params_default();
    CHECK(sim_params_validate(&p) == SIM_OK);
    CHECK(p.slit1_open == 1 && p.slit2_open == 1 && p.detector_on == 0);
}

static void test_validate_each_error(void) {
    SimParams p;
    CHECK(sim_params_validate(NULL) == SIM_ERR_NULL);

    p = sim_params_default(); p.wavelength_nm = 100;
    CHECK(sim_params_validate(&p) == SIM_ERR_WAVELENGTH);
    p = sim_params_default(); p.wavelength_nm = NAN;
    CHECK(sim_params_validate(&p) == SIM_ERR_WAVELENGTH);
    p = sim_params_default(); p.slit_separation_um = 500;
    CHECK(sim_params_validate(&p) == SIM_ERR_SEPARATION);
    p = sim_params_default(); p.slit_width_um = 0.1;
    CHECK(sim_params_validate(&p) == SIM_ERR_WIDTH);
    p = sim_params_default(); p.slit_separation_um = 20; p.slit_width_um = 18;
    CHECK(sim_params_validate(&p) == SIM_ERR_WIDTH_TOO_LARGE);
    p = sim_params_default(); p.screen_distance_m = -1;
    CHECK(sim_params_validate(&p) == SIM_ERR_DISTANCE);
    p = sim_params_default(); p.screen_half_mm = 1000;
    CHECK(sim_params_validate(&p) == SIM_ERR_SCREEN);
    p = sim_params_default(); p.slit1_open = 2;
    CHECK(sim_params_validate(&p) == SIM_ERR_FLAG);
    p = sim_params_default(); p.slit2_open = -1;
    CHECK(sim_params_validate(&p) == SIM_ERR_FLAG);
    p = sim_params_default(); p.detector_on = 7;
    CHECK(sim_params_validate(&p) == SIM_ERR_FLAG);
}

static void test_sanitize(void) {
    SimParams p;
    p.wavelength_nm = NAN;
    p.slit_separation_um = 1e9;
    p.slit_width_um = 1e9;
    p.screen_distance_m = -5;
    p.screen_half_mm = 0;
    p.slit1_open = 5;
    p.slit2_open = 0;
    p.detector_on = -3;
    CHECK(sim_params_sanitize(&p) == SIM_OK);
    CHECK(sim_params_validate(&p) == SIM_OK);
    CHECK_NEAR(p.wavelength_nm, SIM_WAVELENGTH_MIN_NM, 1e-9);
    CHECK_NEAR(p.slit_separation_um, SIM_SEPARATION_MAX_UM, 1e-9);
    CHECK_NEAR(p.slit_width_um, SIM_WIDTH_MAX_UM, 1e-9);
    CHECK(p.slit1_open == 1 && p.slit2_open == 0 && p.detector_on == 1);

    /* width larger than 0.8*d is reduced */
    p = sim_params_default();
    p.slit_separation_um = 20;
    p.slit_width_um = 30;
    sim_params_sanitize(&p);
    CHECK_NEAR(p.slit_width_um, 16, 1e-9);
    CHECK(sim_params_sanitize(NULL) == SIM_ERR_NULL);
}

static void test_error_messages(void) {
    int e;
    for (e = SIM_OK; e <= SIM_ERR_SIZE; e++) {
        const char *msg = sim_error_message((SimError)e);
        CHECK(msg != NULL && msg[0] != '\0');
    }
    CHECK(sim_error_message((SimError)99)[0] == 'U'); /* "Unknown error" */
}

static void test_geometry(void) {
    SimParams p = sim_params_default(); /* H = 60 mm */
    CHECK_NEAR(sim_screen_position(&p, 0, 5), -0.060, 1e-12);
    CHECK_NEAR(sim_screen_position(&p, 2, 5), 0.0, 1e-12);
    CHECK_NEAR(sim_screen_position(&p, 4, 5), 0.060, 1e-12);
    CHECK_NEAR(sim_screen_position(NULL, 1, 5), 0.0, 1e-12);
    CHECK_NEAR(sim_screen_position(&p, 0, 1), 0.0, 1e-12);
    /* 550e-9 * 1 / 50e-6 = 11 mm */
    CHECK_NEAR(sim_fringe_spacing(&p), 0.011, 1e-9);
    CHECK_NEAR(sim_fringe_spacing(NULL), 0.0, 1e-12);
}

static void test_intensity_physics(void) {
    SimParams p = sim_params_default();
    double dy = sim_fringe_spacing(&p);

    /* bright central fringe, normalised to 1 */
    CHECK_NEAR(sim_intensity(&p, 0.0), 1.0, 1e-6);
    /* next bright fringe one spacing away, first dark fringe at half */
    CHECK(sim_intensity(&p, dy) > 0.8);
    CHECK(sim_intensity(&p, dy / 2) < 0.01);
    /* symmetric pattern */
    CHECK_NEAR(sim_intensity(&p, 0.013), sim_intensity(&p, -0.013), 1e-9);
    CHECK_NEAR(sim_intensity(NULL, 0.0), 0.0, 1e-12);
}

static void test_numeric_matches_analytic(void) {
    SimParams p = sim_params_default();
    double ys[] = {0.0, 0.004, 0.0055, 0.011, 0.02, -0.03, 0.05};
    int i, ok = 1;
    for (i = 0; i < 7; i++) {
        double diff = sim_intensity(&p, ys[i]) - sim_intensity_analytic(&p, ys[i]);
        if (fabs(diff) > 0.01) {
            ok = 0;
        }
    }
    CHECK(ok);
    CHECK_NEAR(sim_intensity_analytic(NULL, 0.0), 0.0, 1e-12);
}

static void test_slits_and_detector(void) {
    SimParams p = sim_params_default();
    double dy = sim_fringe_spacing(&p);

    /* one slit: no fringes, a quarter of the light at the centre */
    p.slit2_open = 0;
    CHECK_NEAR(sim_intensity(&p, 0.0), 0.25, 1e-6);
    CHECK_NEAR(sim_intensity_analytic(&p, 0.0), 0.25, 1e-9);
    CHECK(sim_intensity(&p, dy / 2) > 0.2); /* no dark fringe any more */

    /* no slit: darkness */
    p.slit1_open = 0;
    CHECK_NEAR(sim_intensity(&p, 0.0), 0.0, 1e-12);
    CHECK_NEAR(sim_intensity_analytic(&p, 0.0), 0.0, 1e-12);

    /* detector on: interference disappears (wave-particle duality) */
    p = sim_params_default();
    p.detector_on = 1;
    CHECK_NEAR(sim_intensity(&p, 0.0), 0.5, 1e-6);
    CHECK_NEAR(sim_intensity_analytic(&p, 0.0), 0.5, 1e-9);
    CHECK(sim_intensity(&p, dy / 2) > 0.4);
}

static void test_compute_pattern(void) {
    SimParams p = sim_params_default();
    double out[101];
    CHECK(sim_compute_pattern(&p, out, 101) == SIM_OK);
    CHECK_NEAR(out[50], 1.0, 1e-6); /* middle sample is y = 0 */
    CHECK_NEAR(out[0], out[100], 1e-9);
    CHECK(sim_compute_pattern(NULL, out, 101) == SIM_ERR_NULL);
    CHECK(sim_compute_pattern(&p, NULL, 101) == SIM_ERR_NULL);
    CHECK(sim_compute_pattern(&p, out, 1) == SIM_ERR_SIZE);
    p.wavelength_nm = 5;
    CHECK(sim_compute_pattern(&p, out, 101) == SIM_ERR_WAVELENGTH);
}

static void test_sampler(void) {
    SimParams p = sim_params_default();
    SimSampler s;
    SimHistogram h;
    Rng rng;
    double y;
    int i, inside = 1, centre = 0, dark = 0;
    double dy = sim_fringe_spacing(&p);

    CHECK(sim_sampler_build(&s, &p) == SIM_OK);
    CHECK(s.total > 0);
    rng_seed(&rng, 123);
    sim_histogram_reset(&h, s.half_width_m);
    for (i = 0; i < 20000; i++) {
        CHECK(sim_sampler_draw(&s, &rng, &y) == 1);
        if (y < -s.half_width_m || y > s.half_width_m) {
            inside = 0;
        }
        if (fabs(y) < 0.001) {
            centre++;                       /* near the bright fringe */
        }
        if (fabs(fabs(y) - dy / 2) < 0.001) {
            dark++;                         /* near the first dark fringe */
        }
        sim_histogram_add(&h, y);
    }
    CHECK(inside);
    CHECK(centre > 10 * (dark + 1)); /* photons avoid the dark fringes */
    CHECK(h.total > 19000);

    /* errors */
    CHECK(sim_sampler_build(NULL, &p) == SIM_ERR_NULL);
    CHECK(sim_sampler_build(&s, NULL) == SIM_ERR_NULL);
    p.screen_distance_m = 100;
    CHECK(sim_sampler_build(&s, &p) == SIM_ERR_DISTANCE);
    CHECK(sim_sampler_draw(NULL, &rng, &y) == 0);
    CHECK(sim_sampler_draw(&s, NULL, &y) == 0);
    CHECK(sim_sampler_draw(&s, &rng, NULL) == 0);

    /* both slits closed: no photon is ever detected */
    p = sim_params_default();
    p.slit1_open = 0;
    p.slit2_open = 0;
    CHECK(sim_sampler_build(&s, &p) == SIM_OK);
    CHECK(sim_sampler_draw(&s, &rng, &y) == 0);
}

static void test_histogram(void) {
    SimHistogram h;
    sim_histogram_reset(&h, 0.01);
    CHECK(h.total == 0);
    CHECK(sim_histogram_add(&h, -0.01) == 0);
    CHECK(sim_histogram_add(&h, 0.0) == SIM_HIST_BINS / 2);
    CHECK(sim_histogram_add(&h, 0.0099999) == SIM_HIST_BINS - 1);
    CHECK(sim_histogram_add(&h, 0.01) == -1);   /* outside */
    CHECK(sim_histogram_add(&h, -0.5) == -1);
    CHECK(sim_histogram_add(&h, NAN) == -1);
    CHECK(h.total == 3);
    CHECK(sim_histogram_add(NULL, 0.0) == -1);
    sim_histogram_reset(&h, 0.0);
    CHECK(sim_histogram_add(&h, 0.0) == -1);    /* zero-size screen */
    sim_histogram_reset(NULL, 1.0);             /* must not crash */
}

static void test_colours(void) {
    unsigned char c[3];
    CHECK(sim_wavelength_to_rgb(400, c) == 1 && c[2] > 0 && c[1] == 0);   /* violet */
    CHECK(sim_wavelength_to_rgb(470, c) == 1 && c[2] == 255);             /* blue */
    CHECK(sim_wavelength_to_rgb(500, c) == 1 && c[1] == 255);             /* cyan */
    CHECK(sim_wavelength_to_rgb(550, c) == 1 && c[1] == 255 && c[2] == 0); /* green */
    CHECK(sim_wavelength_to_rgb(600, c) == 1 && c[0] == 255);             /* orange */
    CHECK(sim_wavelength_to_rgb(680, c) == 1 && c[0] == 255 && c[1] == 0); /* red */
    CHECK(sim_wavelength_to_rgb(740, c) == 1 && c[0] < 255);              /* deep red, dimmer */
    CHECK(sim_wavelength_to_rgb(1000, c) == 0 && c[0] == 128);            /* not visible */
    CHECK(sim_wavelength_to_rgb(550, NULL) == 0);
}

void run_simulation_tests(void) {
    test_defaults_are_valid();
    test_validate_each_error();
    test_sanitize();
    test_error_messages();
    test_geometry();
    test_intensity_physics();
    test_numeric_matches_analytic();
    test_slits_and_detector();
    test_compute_pattern();
    test_sampler();
    test_histogram();
    test_colours();
}
