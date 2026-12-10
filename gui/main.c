/**
 * @file main.c
 * @brief Entry point: window, main loop, control panel (GUI layer).
 *
 * Every frame: read the mouse/keyboard, update the animation, draw the
 * 3D scene, the graph and the control panel. Physics is delegated to the
 * SERVICES layer (simulation.h, view_map.h).
 */
#include <stdio.h>
#include "raylib.h"
#include "app.h"
#include "widgets.h"
#include "simulation.h"
#include "view_map.h"
#include "numeric.h"

/** @brief Removes all photons from the screen and the histogram. */
static void app_clear_hits(AppState *app) {
    int i;
    app->hit_count = 0;
    app->hit_next = 0;
    app->emit_budget = 0.0;
    for (i = 0; i < MAX_FLYING; i++) {
        app->flying[i].active = 0;
    }
    sim_histogram_reset(&app->histogram, app->params.screen_half_mm * 1e-3);
}

/**
 * @brief Validates the parameters, corrects them if needed and recomputes
 *        everything that depends on them (pattern, sampler, colour).
 */
static void app_apply_params(AppState *app) {
    app->status = sim_params_validate(&app->params); /* remembered for the panel */
    sim_params_sanitize(&app->params);               /* never run with bad values */
    sim_compute_pattern(&app->params, app->pattern, PATTERN_SAMPLES);
    app->pattern_max = num_max_value(app->pattern, PATTERN_SAMPLES);
    sim_sampler_build(&app->sampler, &app->params);
    sim_wavelength_to_rgb(app->params.wavelength_nm, app->color);
    app_clear_hits(app);
}

/** @brief Puts the camera back to its starting position. */
static void app_reset_camera(AppState *app) {
    app->cam_yaw = -2.1;
    app->cam_pitch = 0.3;
    app->cam_dist = 22.0;
}

/** @brief Starting state of the application. */
static void app_init(AppState *app) {
    app->params = sim_params_default();
    app->mode = MODE_WAVE;
    app->photon_rate = 60.0;
    app->show_waves = 1;
    app->paused = 0;
    app->time = 0.0;
    rng_seed(&app->rng, 2026);
    app_reset_camera(app);
    app_apply_params(app);
}

/** @brief Stores a photon that reached the screen. */
static void app_add_hit(AppState *app, float x, double y_m) {
    app->hit_x[app->hit_next] = x;
    app->hit_y_m[app->hit_next] = (float)y_m;
    app->hit_next = (app->hit_next + 1) % MAX_HITS;
    if (app->hit_count < MAX_HITS) {
        app->hit_count++;
    }
    sim_histogram_add(&app->histogram, y_m);
}

/** @brief Creates one photon: decides where it lands and which way it goes. */
static void app_spawn_photon(AppState *app) {
    double y = 0.0;
    int detected = sim_sampler_draw(&app->sampler, &app->rng, &y);
    float x = (float)((rng_uniform(&app->rng) - 0.5) * (SCENE_SCREEN_WIDTH - 0.4));
    double half_sep = vm_scene_separation(app->params.slit_separation_um) / 2.0;
    int s1 = app->params.slit1_open, s2 = app->params.slit2_open;
    FlyingPhoton *f = NULL;
    int i;

    for (i = 0; i < MAX_FLYING && f == NULL; i++) {
        if (!app->flying[i].active) {
            f = &app->flying[i];
        }
    }
    if (f == NULL) { /* too many in the air: skip the animation */
        if (detected) {
            app_add_hit(app, x, y);
        }
        return;
    }
    f->active = 1;
    f->t = 0.0;
    f->absorbed = !detected;
    f->target_y_m = y;
    f->target_x = x;
    f->both_slits = 0;
    f->slit_y = 0.0;
    if (s1 && s2 && !app->params.detector_on) {
        f->both_slits = 1;                 /* superposition */
        f->slit_y = half_sep;
    } else if (s1 && s2) {
        f->slit_y = rng_uniform(&app->rng) < 0.5 ? half_sep : -half_sep; /* measured */
    } else if (s1) {
        f->slit_y = half_sep;
    } else if (s2) {
        f->slit_y = -half_sep;
    }
}

/** @brief Moves the photons and emits new ones (particle mode). */
static void app_update_photons(AppState *app, float dt) {
    int i;
    int n = vm_photons_to_emit(app->photon_rate, dt, &app->emit_budget);
    for (i = 0; i < n; i++) {
        app_spawn_photon(app);
    }
    for (i = 0; i < MAX_FLYING; i++) {
        FlyingPhoton *f = &app->flying[i];
        if (!f->active) {
            continue;
        }
        f->t += dt / FLIGHT_TIME;
        if (f->absorbed && f->t >= 0.5) {
            f->active = 0;                 /* stopped by the barrier */
        } else if (f->t >= 1.0) {
            f->active = 0;
            app_add_hit(app, f->target_x, f->target_y_m);
        }
    }
}

/** @brief Rotates / zooms the camera with the mouse over the 3D view. */
static void app_update_camera(AppState *app, Rectangle view) {
    static int dragging = 0;
    Vector2 mouse = GetMousePosition();
    int inside = CheckCollisionPointRec(mouse, view);
    float wheel = GetMouseWheelMove();

    if ((IsMouseButtonPressed(MOUSE_BUTTON_LEFT) || IsMouseButtonPressed(MOUSE_BUTTON_RIGHT))
        && inside && !ui_is_dragging()) {
        dragging = 1;
    }
    if (!IsMouseButtonDown(MOUSE_BUTTON_LEFT) && !IsMouseButtonDown(MOUSE_BUTTON_RIGHT)) {
        dragging = 0;
    }
    if (dragging) {
        Vector2 d = GetMouseDelta();
        app->cam_yaw -= d.x * 0.005;
        app->cam_pitch = num_clamp(app->cam_pitch + d.y * 0.005, -1.4, 1.4);
    }
    if (inside && wheel != 0.0f) {
        app->cam_dist = num_clamp(app->cam_dist * (1.0 - wheel * 0.08), 8.0, 45.0);
    }
}

/** @brief Draws the control panel and applies the user's changes. */
static void app_panel(AppState *app, int screen_h) {
    SimParams before = app->params;
    char txt[64];
    float x = 15, w = PANEL_WIDTH - 30, y = 15;
    double width_max;

    DrawRectangle(0, 0, PANEL_WIDTH, screen_h, (Color){ 32, 34, 42, 255 });
    DrawText("Double-Slit Experiment", (int)x, (int)y, 22, RAYWHITE);
    DrawText("wave-particle duality of light", (int)x, (int)y + 26, 14, GRAY);
    y += 52;

    if (ui_button((Rectangle){ x, y, w / 2 - 4, 30 }, "Wave", app->mode == MODE_WAVE)) {
        app->mode = MODE_WAVE;
    }
    if (ui_button((Rectangle){ x + w / 2 + 4, y, w / 2 - 4, 30 }, "Particle",
                  app->mode == MODE_PARTICLE)) {
        app->mode = MODE_PARTICLE;
        app_clear_hits(app);
    }
    y += 44;

    snprintf(txt, sizeof txt, "%.0f nm", app->params.wavelength_nm);
    ui_slider((Rectangle){ x, y, w, 40 }, "Wavelength", txt, &app->params.wavelength_nm,
              SIM_WAVELENGTH_MIN_NM, SIM_WAVELENGTH_MAX_NM);
    y += 50;
    snprintf(txt, sizeof txt, "%.0f um", app->params.slit_separation_um);
    ui_slider((Rectangle){ x, y, w, 40 }, "Slit separation d", txt,
              &app->params.slit_separation_um, SIM_SEPARATION_MIN_UM, SIM_SEPARATION_MAX_UM);
    y += 50;
    width_max = SIM_WIDTH_MAX_RATIO * app->params.slit_separation_um;
    if (width_max > SIM_WIDTH_MAX_UM) {
        width_max = SIM_WIDTH_MAX_UM;
    }
    snprintf(txt, sizeof txt, "%.1f um", app->params.slit_width_um);
    ui_slider((Rectangle){ x, y, w, 40 }, "Slit width a", txt, &app->params.slit_width_um,
              SIM_WIDTH_MIN_UM, width_max);
    y += 50;
    snprintf(txt, sizeof txt, "%.2f m", app->params.screen_distance_m);
    ui_slider((Rectangle){ x, y, w, 40 }, "Screen distance L", txt,
              &app->params.screen_distance_m, SIM_DISTANCE_MIN_M, SIM_DISTANCE_MAX_M);
    y += 50;
    snprintf(txt, sizeof txt, "+/- %.0f mm", app->params.screen_half_mm);
    ui_slider((Rectangle){ x, y, w, 40 }, "Visible screen", txt, &app->params.screen_half_mm,
              SIM_SCREEN_MIN_MM, SIM_SCREEN_MAX_MM);
    y += 50;
    snprintf(txt, sizeof txt, "%.0f /s", app->photon_rate);
    ui_slider((Rectangle){ x, y, w, 40 }, "Photons per second", txt, &app->photon_rate, 1.0, 1000.0);
    y += 52;

    ui_checkbox((Rectangle){ x, y, w, 22 }, "Slit 1 open", &app->params.slit1_open);
    y += 28;
    ui_checkbox((Rectangle){ x, y, w, 22 }, "Slit 2 open", &app->params.slit2_open);
    y += 28;
    ui_checkbox((Rectangle){ x, y, w, 22 }, "Which-slit detector", &app->params.detector_on);
    y += 28;
    ui_checkbox((Rectangle){ x, y, w, 22 }, "Show wavefronts", &app->show_waves);
    y += 28;
    ui_checkbox((Rectangle){ x, y, w, 22 }, "Pause (space)", &app->paused);
    y += 34;

    if (ui_button((Rectangle){ x, y, w / 2 - 4, 30 }, "Clear screen", 0)) {
        app_clear_hits(app);
    }
    if (ui_button((Rectangle){ x + w / 2 + 4, y, w / 2 - 4, 30 }, "Reset values", 0)) {
        app->params = sim_params_default();
    }
    y += 38;
    if (ui_button((Rectangle){ x, y, w, 30 }, "Reset camera", 0)) {
        app_reset_camera(app);
    }
    y += 42;

    /* any parameter changed? -> validate and recompute */
    if (before.wavelength_nm != app->params.wavelength_nm ||
        before.slit_separation_um != app->params.slit_separation_um ||
        before.slit_width_um != app->params.slit_width_um ||
        before.screen_distance_m != app->params.screen_distance_m ||
        before.screen_half_mm != app->params.screen_half_mm ||
        before.slit1_open != app->params.slit1_open ||
        before.slit2_open != app->params.slit2_open ||
        before.detector_on != app->params.detector_on) {
        app_apply_params(app);
    }

    snprintf(txt, sizeof txt, "Fringe spacing: %.2f mm", sim_fringe_spacing(&app->params) * 1e3);
    DrawText(txt, (int)x, (int)y, 16, RAYWHITE);
    y += 22;
    if (app->status == SIM_OK) {
        DrawText("Parameters: valid", (int)x, (int)y, 16, (Color){ 120, 220, 120, 255 });
    } else {
        DrawText("Auto-corrected:", (int)x, (int)y, 16, ORANGE);
        DrawText(sim_error_message(app->status), (int)x, (int)y + 18, 12, ORANGE);
    }
    DrawText("Drag in 3D view: rotate - wheel: zoom", (int)x, screen_h - 22, 12, GRAY);
}

/** @brief Keyboard shortcuts. */
static void app_keys(AppState *app) {
    if (IsKeyPressed(KEY_SPACE)) {
        app->paused = !app->paused;
    }
    if (IsKeyPressed(KEY_C)) {
        app_clear_hits(app);
    }
    if (IsKeyPressed(KEY_ONE)) {
        app->mode = MODE_WAVE;
    }
    if (IsKeyPressed(KEY_TWO)) {
        app->mode = MODE_PARTICLE;
    }
}

/** The state is large (photon buffers), so it is static, not on the stack. */
static AppState g_app;

int main(void) {
    SetConfigFlags(FLAG_MSAA_4X_HINT | FLAG_WINDOW_RESIZABLE);
    InitWindow(1300, 800, "Double-Slit Experiment - wave-particle duality");
    SetWindowMinSize(1000, 780);
    SetTargetFPS(60);
    app_init(&g_app);

    while (!WindowShouldClose()) {
        int sw = GetScreenWidth(), sh = GetScreenHeight();
        Rectangle view = { PANEL_WIDTH, 0, (float)(sw - PANEL_WIDTH), (float)(sh - GRAPH_HEIGHT) };
        Rectangle graph = { PANEL_WIDTH + 10, (float)(sh - GRAPH_HEIGHT + 5),
                            (float)(sw - PANEL_WIDTH - 20), GRAPH_HEIGHT - 15 };
        float dt = GetFrameTime();
        Camera3D camera;

        app_keys(&g_app);
        app_update_camera(&g_app, view);
        if (!g_app.paused) {
            g_app.time += dt;
            if (g_app.mode == MODE_PARTICLE) {
                app_update_photons(&g_app, dt);
            }
        }
        camera = scene_camera(&g_app);

        BeginDrawing();
        ClearBackground((Color){ 18, 19, 24, 255 });
        scene_draw(&g_app, camera);
        scene_draw_labels(camera);
        graph_draw(&g_app, graph);
        app_panel(&g_app, sh);
        DrawFPS(sw - 90, 10);
        EndDrawing();
    }
    CloseWindow();
    return 0;
}
