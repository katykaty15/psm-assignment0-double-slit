/**
 * @file widgets.h
 * @brief Simple GUI controls built from scratch on top of raylib (GUI layer).
 *
 * Each function draws the control and handles the mouse in the same call
 * ("immediate mode" GUI). It returns 1 when the user changed something.
 */
#ifndef WIDGETS_H
#define WIDGETS_H

#include "raylib.h"

/**
 * @brief Horizontal slider.
 * @param bounds area of the control (label on top, track below)
 * @param label text shown above the track
 * @param value_text current value, already formatted (e.g. "550 nm")
 * @param value the value to edit; always stays inside [min, max]
 * @param min smallest value
 * @param max largest value
 * @return 1 if the value changed this frame
 */
int ui_slider(Rectangle bounds, const char *label, const char *value_text,
              double *value, double min, double max);

/**
 * @brief Checkbox with a label.
 * @param bounds clickable area (box + label)
 * @param label text next to the box
 * @param value 0 or 1, toggled when clicked
 * @return 1 if it was toggled this frame
 */
int ui_checkbox(Rectangle bounds, const char *label, int *value);

/**
 * @brief Push button.
 * @param bounds area of the button
 * @param label text in the middle
 * @param highlighted 1 to draw it as selected (used for mode buttons)
 * @return 1 if it was clicked this frame
 */
int ui_button(Rectangle bounds, const char *label, int highlighted);

/** @brief 1 if the mouse is currently dragging a slider. */
int ui_is_dragging(void);

#endif
