/**
 * @file widgets.c
 * @brief Implementation of the GUI controls.
 */
#include <stddef.h>
#include "widgets.h"
#include "view_map.h"

/** Colours of the interface. */
#define COL_TEXT (Color){ 230, 230, 235, 255 }
#define COL_DIM (Color){ 150, 150, 160, 255 }
#define COL_TRACK (Color){ 70, 72, 82, 255 }
#define COL_ACCENT (Color){ 90, 160, 255, 255 }
#define COL_BUTTON (Color){ 55, 58, 68, 255 }
#define COL_BUTTON_HOVER (Color){ 75, 78, 90, 255 }

/** The slider being dragged (identified by the address of its value). */
static double *g_active_slider = NULL;

int ui_is_dragging(void) {
    return g_active_slider != NULL;
}

int ui_slider(Rectangle bounds, const char *label, const char *value_text,
              double *value, double min, double max) {
    Rectangle track = { bounds.x, bounds.y + 22, bounds.width, 8 };
    Rectangle hit = { track.x - 6, track.y - 8, track.width + 12, track.height + 16 };
    Vector2 mouse = GetMousePosition();
    double old;
    float knob_x;

    if (value == NULL) {
        return 0;
    }
    old = *value;

    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && CheckCollisionPointRec(mouse, hit)) {
        g_active_slider = value;
    }
    if (!IsMouseButtonDown(MOUSE_BUTTON_LEFT)) {
        g_active_slider = NULL;
    }
    if (g_active_slider == value) {
        *value = vm_slider_value(mouse.x, track.x, track.width, min, max);
    }

    DrawText(label, (int)bounds.x, (int)bounds.y, 16, COL_TEXT);
    if (value_text != NULL) {
        int w = MeasureText(value_text, 16);
        DrawText(value_text, (int)(bounds.x + bounds.width - w), (int)bounds.y, 16, COL_ACCENT);
    }
    DrawRectangleRec(track, COL_TRACK);
    knob_x = track.x + (float)vm_slider_fraction(*value, min, max) * track.width;
    DrawRectangle((int)track.x, (int)track.y, (int)(knob_x - track.x), (int)track.height, COL_ACCENT);
    DrawCircle((int)knob_x, (int)(track.y + track.height / 2), 9, COL_TEXT);

    return *value != old;
}

int ui_checkbox(Rectangle bounds, const char *label, int *value) {
    Rectangle box = { bounds.x, bounds.y, 20, 20 };
    Vector2 mouse = GetMousePosition();
    int changed = 0;

    if (value == NULL) {
        return 0;
    }
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && CheckCollisionPointRec(mouse, bounds)) {
        *value = !*value;
        changed = 1;
    }
    DrawRectangleLinesEx(box, 2, COL_DIM);
    if (*value) {
        DrawRectangle((int)box.x + 5, (int)box.y + 5, 10, 10, COL_ACCENT);
    }
    DrawText(label, (int)bounds.x + 30, (int)bounds.y + 2, 16, COL_TEXT);
    return changed;
}

int ui_button(Rectangle bounds, const char *label, int highlighted) {
    Vector2 mouse = GetMousePosition();
    int hover = CheckCollisionPointRec(mouse, bounds);
    Color fill = highlighted ? COL_ACCENT : (hover ? COL_BUTTON_HOVER : COL_BUTTON);
    int w = MeasureText(label, 16);

    DrawRectangleRec(bounds, fill);
    DrawText(label, (int)(bounds.x + (bounds.width - w) / 2),
             (int)(bounds.y + (bounds.height - 16) / 2), 16,
             highlighted ? (Color){ 15, 20, 30, 255 } : COL_TEXT);
    return hover && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
}
