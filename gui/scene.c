/**
 * @file scene.c
 * @brief Drawing of the 3D experiment and of the graph (GUI layer).
 *
 * Only drawing happens here. All numbers (intensities, photon positions,
 * scene sizes) come from the SERVICES layer.
 */
#include <math.h>
#include <stdio.h>
#include "app.h"
#include "numeric.h"
#include "view_map.h"

/** @brief Converts our RGB triple to a raylib Color. */
static Color to_color(const unsigned char rgb[3], unsigned char alpha) {
    return (Color){ rgb[0], rgb[1], rgb[2], alpha };
}

/** @brief Maps a physical screen height (metres) to scene units. */
static float screen_y_to_scene(const AppState *app, double y_m) {
    double h = app->params.screen_half_mm * 1e-3;
    return (float)vm_map_range(y_m, -h, h, -SCENE_SCREEN_HALF, SCENE_SCREEN_HALF);
}

Camera3D scene_camera(const AppState *app) {
    Camera3D cam = { 0 };
    Vec3 target = vec3_create(0.0, 0.0, 0.0);
    Vec3 pos = vm_orbit_position(target, app->cam_yaw, app->cam_pitch, app->cam_dist);
    cam.position = (Vector3){ (float)pos.x, (float)pos.y, (float)pos.z };
    cam.target = (Vector3){ 0.0f, 0.0f, 0.0f };
    cam.up = (Vector3){ 0.0f, 1.0f, 0.0f };
    cam.fovy = 45.0f;
    cam.projection = CAMERA_PERSPECTIVE;
    return cam;
}

/** @brief Draws one horizontal piece of the barrier between heights y0 and y1. */
static void draw_barrier_piece(float y0, float y1, Color color) {
    Vector3 centre = { 0.0f, (y0 + y1) / 2.0f, SCENE_BARRIER_Z };
    if (y1 - y0 <= 0.0f) {
        return;
    }
    DrawCube(centre, 4.0f, y1 - y0, 0.15f, color);
    DrawCubeWires(centre, 4.0f, y1 - y0, 0.15f, (Color){ 30, 30, 35, 255 });
}

/** @brief Draws the barrier with its two slits (closed slits are filled). */
static void draw_barrier(const AppState *app, float sep, float w) {
    Color wall = (Color){ 120, 125, 140, 255 };
    Color closed = (Color){ 150, 60, 60, 255 };
    float up_top = sep / 2 + w / 2, up_bot = sep / 2 - w / 2;

    draw_barrier_piece(up_top, SCENE_BARRIER_HALF, wall);      /* above slit 1 */
    draw_barrier_piece(-up_bot, up_bot, wall);                 /* between slits */
    draw_barrier_piece(-SCENE_BARRIER_HALF, -up_top, wall);    /* below slit 2 */
    if (!app->params.slit1_open) {
        draw_barrier_piece(up_bot, up_top, closed);
    }
    if (!app->params.slit2_open) {
        draw_barrier_piece(-up_top, -up_bot, closed);
    }
    if (app->params.detector_on) {
        /* small yellow sensors next to the slits */
        DrawCube((Vector3){ 1.6f, sep / 2, SCENE_BARRIER_Z - 0.35f }, 0.35f, 0.35f, 0.35f, GOLD);
        DrawCube((Vector3){ 1.6f, -sep / 2, SCENE_BARRIER_Z - 0.35f }, 0.35f, 0.35f, 0.35f, GOLD);
    }
}

/** @brief Draws the interference pattern (wave mode) as coloured strips. */
static void draw_pattern(const AppState *app) {
    int i;
    float strip = 2.0f * SCENE_SCREEN_HALF / (PATTERN_SAMPLES - 1);
    for (i = 0; i < PATTERN_SAMPLES; i++) {
        unsigned char c[3];
        double t = app->pattern_max > 0.0 ? app->pattern[i] / app->pattern_max : 0.0;
        float y = (float)vm_map_range(i, 0, PATTERN_SAMPLES - 1, -SCENE_SCREEN_HALF, SCENE_SCREEN_HALF);
        vm_shade(app->color, t, c);
        DrawCube((Vector3){ 0.0f, y, SCENE_SCREEN_Z - 0.02f }, SCENE_SCREEN_WIDTH,
                 strip * 1.05f, 0.02f, to_color(c, 255));
    }
}

/** @brief Draws the photon dots collected on the screen (particle mode). */
static void draw_hits(const AppState *app) {
    int i;
    Color c = to_color(app->color, 255);
    for (i = 0; i < app->hit_count; i++) {
        Vector3 p = { app->hit_x[i], screen_y_to_scene(app, app->hit_y_m[i]), SCENE_SCREEN_Z - 0.03f };
        DrawCube(p, 0.035f, 0.035f, 0.01f, c);
    }
}

/** @brief Draws an arc of a circular wavefront in the y-z plane. */
static void draw_arc(float centre_y, float radius, Color color) {
    int s;
    const int segments = 28;
    const double max_angle = 1.3; /* about 75 degrees */
    for (s = 0; s < segments; s++) {
        double a0 = num_lerp(-max_angle, max_angle, (double)s / segments);
        double a1 = num_lerp(-max_angle, max_angle, (double)(s + 1) / segments);
        Vector3 p0 = { 0.0f, centre_y + radius * (float)sin(a0), SCENE_BARRIER_Z + radius * (float)cos(a0) };
        Vector3 p1 = { 0.0f, centre_y + radius * (float)sin(a1), SCENE_BARRIER_Z + radius * (float)cos(a1) };
        DrawLine3D(p0, p1, color);
    }
}

/** @brief Animated wavefronts: plane waves before the barrier, circles after. */
static void draw_waves(const AppState *app, float sep) {
    float spacing = (float)vm_map_range(app->params.wavelength_nm, SIM_WAVELENGTH_MIN_NM,
                                        SIM_WAVELENGTH_MAX_NM, 0.35, 0.7);
    float run_in = SCENE_BARRIER_Z - SCENE_GUN_Z;
    float run_out = SCENE_SCREEN_Z - SCENE_BARRIER_Z;
    float offset = (float)fmod(app->time * 1.5, spacing);
    float d;

    for (d = offset; d < run_in; d += spacing) {
        float z = SCENE_GUN_Z + d;
        DrawLine3D((Vector3){ 0.0f, -1.3f, z }, (Vector3){ 0.0f, 1.3f, z }, to_color(app->color, 200));
    }
    for (d = offset; d < run_out; d += spacing) {
        unsigned char alpha = (unsigned char)(220.0f * (1.0f - d / run_out));
        if (app->params.slit1_open) {
            draw_arc(sep / 2, d, to_color(app->color, alpha));
        }
        if (app->params.slit2_open) {
            draw_arc(-sep / 2, d, to_color(app->color, alpha));
        }
    }
}

/** @brief Draws the photons that are on their way to the screen. */
static void draw_flying(const AppState *app) {
    int i;
    for (i = 0; i < MAX_FLYING; i++) {
        const FlyingPhoton *f = &app->flying[i];
        Vector3 p;
        if (!f->active) {
            continue;
        }
        if (f->t < 0.5) { /* source -> barrier */
            float s = (float)(f->t / 0.5);
            float sy = f->both_slits ? 0.0f : (float)f->slit_y;
            p = (Vector3){ 0.0f, sy * s, SCENE_GUN_Z + (SCENE_BARRIER_Z - SCENE_GUN_Z) * s };
            DrawSphere(p, 0.07f, to_color(app->color, 255));
        } else {          /* barrier -> screen */
            float s = (float)((f->t - 0.5) / 0.5);
            float ty = screen_y_to_scene(app, f->target_y_m);
            float z = SCENE_BARRIER_Z + (SCENE_SCREEN_Z - SCENE_BARRIER_Z) * s;
            float sy = (float)f->slit_y;
            p = (Vector3){ f->target_x * s, sy + (ty - sy) * s, z };
            if (f->both_slits) {
                /* no detector: the photon "goes through both slits" (superposition) */
                Vector3 q = { f->target_x * s, -sy + (ty + sy) * s, z };
                DrawSphere(p, 0.06f, to_color(app->color, 150));
                DrawSphere(q, 0.06f, to_color(app->color, 150));
            } else {
                DrawSphere(p, 0.07f, to_color(app->color, 255));
            }
        }
    }
}

void scene_draw(const AppState *app, Camera3D camera) {
    float sep = (float)vm_scene_separation(app->params.slit_separation_um);
    float w = (float)vm_scene_width(app->params.slit_width_um, app->params.slit_separation_um, sep);

    BeginMode3D(camera);
    DrawGrid(20, 1.0f);

    /* light source */
    DrawCylinderEx((Vector3){ 0, 0, SCENE_GUN_Z - 1.6f }, (Vector3){ 0, 0, SCENE_GUN_Z },
                   0.5f, 0.5f, 24, (Color){ 140, 140, 210, 255 });
    DrawSphere((Vector3){ 0, 0, SCENE_GUN_Z }, 0.2f, to_color(app->color, 255));

    draw_barrier(app, sep, w);

    /* screen background */
    DrawCube((Vector3){ 0, 0, SCENE_SCREEN_Z + 0.05f }, SCENE_SCREEN_WIDTH + 0.2f,
             2 * SCENE_SCREEN_HALF + 0.2f, 0.06f, (Color){ 20, 20, 24, 255 });

    if (app->mode == MODE_WAVE) {
        draw_pattern(app);
        if (app->show_waves) {
            draw_waves(app, sep);
        }
    } else {
        draw_hits(app);
        draw_flying(app);
    }
    EndMode3D();
}

void scene_draw_labels(Camera3D camera) {
    Vector2 a = GetWorldToScreen((Vector3){ 0, 1.0f, SCENE_GUN_Z - 0.8f }, camera);
    Vector2 b = GetWorldToScreen((Vector3){ 0, SCENE_BARRIER_HALF + 0.4f, SCENE_BARRIER_Z }, camera);
    Vector2 c = GetWorldToScreen((Vector3){ 0, SCENE_SCREEN_HALF + 0.4f, SCENE_SCREEN_Z }, camera);
    DrawText("light source", (int)a.x - 45, (int)a.y, 16, RAYWHITE);
    DrawText("double slit", (int)b.x - 40, (int)b.y, 16, RAYWHITE);
    DrawText("screen", (int)c.x - 25, (int)c.y, 16, RAYWHITE);
}

void graph_draw(const AppState *app, Rectangle area) {
    int i;
    char text[64];
    float x0 = area.x + 50, x1 = area.x + area.width - 15;
    float y0 = area.y + area.height - 30, y1 = area.y + 28;
    Color line = to_color(app->color, 255);

    DrawRectangleRec(area, (Color){ 28, 29, 35, 235 });
    DrawLine((int)x0, (int)y0, (int)x1, (int)y0, GRAY);
    DrawLine((int)x0, (int)y0, (int)x0, (int)y1, GRAY);

    if (app->mode == MODE_WAVE) {
        DrawText("Intensity on the screen (1 = centre, both slits open)", (int)area.x + 10,
                 (int)area.y + 6, 16, RAYWHITE);
        for (i = 1; i < PATTERN_SAMPLES; i++) {
            float xa = (float)vm_map_range(i - 1, 0, PATTERN_SAMPLES - 1, x0, x1);
            float xb = (float)vm_map_range(i, 0, PATTERN_SAMPLES - 1, x0, x1);
            float ya = (float)vm_map_range(app->pattern[i - 1], 0, 1, y0, y1);
            float yb = (float)vm_map_range(app->pattern[i], 0, 1, y0, y1);
            DrawLineEx((Vector2){ xa, ya }, (Vector2){ xb, yb }, 2.0f, line);
        }
        DrawText("1", (int)x0 - 18, (int)y1 - 6, 14, GRAY);
    } else {
        int max_count = 1;
        float bar = (x1 - x0) / SIM_HIST_BINS;
        snprintf(text, sizeof text, "Photons per position (%d detected) - white: theory",
                 app->histogram.total);
        DrawText(text, (int)area.x + 10, (int)area.y + 6, 16, RAYWHITE);
        for (i = 0; i < SIM_HIST_BINS; i++) {
            if (app->histogram.counts[i] > max_count) {
                max_count = app->histogram.counts[i];
            }
        }
        for (i = 0; i < SIM_HIST_BINS; i++) {
            float h = (float)app->histogram.counts[i] / max_count * (y0 - y1);
            DrawRectangle((int)(x0 + i * bar), (int)(y0 - h), (int)bar + 1, (int)h, line);
        }
        for (i = 1; i < PATTERN_SAMPLES && app->pattern_max > 0.0; i++) {
            float xa = (float)vm_map_range(i - 1, 0, PATTERN_SAMPLES - 1, x0, x1);
            float xb = (float)vm_map_range(i, 0, PATTERN_SAMPLES - 1, x0, x1);
            float ya = (float)vm_map_range(app->pattern[i - 1] / app->pattern_max, 0, 1, y0, y1);
            float yb = (float)vm_map_range(app->pattern[i] / app->pattern_max, 0, 1, y0, y1);
            DrawLineEx((Vector2){ xa, ya }, (Vector2){ xb, yb }, 1.5f, RAYWHITE);
        }
    }
    snprintf(text, sizeof text, "-%.0f mm", app->params.screen_half_mm);
    DrawText(text, (int)x0 - 10, (int)y0 + 6, 14, GRAY);
    DrawText("0", (int)((x0 + x1) / 2), (int)y0 + 6, 14, GRAY);
    snprintf(text, sizeof text, "+%.0f mm", app->params.screen_half_mm);
    DrawText(text, (int)x1 - MeasureText(text, 14), (int)y0 + 6, 14, GRAY);
}
