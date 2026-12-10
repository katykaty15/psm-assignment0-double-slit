/**
 * @file app.h
 * @brief State of the application shared by the GUI files (GUI layer).
 *
 * The GUI layer reads user input, calls the SERVICES layer and draws.
 * It contains no physics.
 */
#ifndef APP_H
#define APP_H

#include "raylib.h"
#include "simulation.h"
#include "rng.h"

/** @name 3D scene layout (scene units, not to scale) */
/** @{ */
#define SCENE_GUN_Z (-7.0f)       /**< front of the light source */
#define SCENE_BARRIER_Z 0.0f      /**< plane of the double slit */
#define SCENE_SCREEN_Z 7.0f       /**< plane of the screen */
#define SCENE_SCREEN_HALF 3.0f    /**< screen shows y in [-3, 3] */
#define SCENE_SCREEN_WIDTH 4.0f   /**< size of the screen along x */
#define SCENE_BARRIER_HALF 3.5f   /**< half height of the barrier */
/** @} */

#define PATTERN_SAMPLES 240       /**< intensity samples along the screen */
#define MAX_HITS 8000             /**< photon dots kept on the screen */
#define MAX_FLYING 256            /**< photons animated at the same time */
#define FLIGHT_TIME 1.2           /**< seconds from source to screen */
#define PANEL_WIDTH 330           /**< width of the control panel, pixels */
#define GRAPH_HEIGHT 190          /**< height of the graph, pixels */

/** @brief What the simulation shows. */
typedef enum {
    MODE_WAVE = 0,     /**< continuous interference pattern + wavefronts */
    MODE_PARTICLE = 1  /**< single photons arriving one by one */
} ViewMode;

/** @brief One photon travelling through the scene. */
typedef struct {
    int active;        /**< 1 while the photon is flying */
    int absorbed;      /**< 1 if it stops at the barrier (no light passes) */
    int both_slits;    /**< 1 = no detector: drawn passing through both slits */
    double t;          /**< progress 0 (source) .. 1 (screen) */
    double slit_y;     /**< scene height where it crosses the barrier */
    double target_y_m; /**< landing height on the screen, metres */
    float target_x;    /**< landing x on the screen, scene units */
} FlyingPhoton;

/** @brief Everything the application remembers between frames. */
typedef struct {
    SimParams params;              /**< physical parameters */
    SimError status;               /**< result of the last validation */
    ViewMode mode;                 /**< wave or particle view */
    double photon_rate;            /**< photons per second (particle mode) */
    int show_waves;                /**< draw animated wavefronts */
    int paused;                    /**< freeze the animation */

    double pattern[PATTERN_SAMPLES]; /**< intensity along the screen */
    double pattern_max;            /**< largest value of pattern */
    unsigned char color[3];        /**< colour of the light */

    SimSampler sampler;            /**< random photon positions */
    SimHistogram histogram;        /**< photon counts */
    Rng rng;                       /**< random generator */
    double emit_budget;            /**< fractional photons left over */

    float hit_x[MAX_HITS];         /**< dots on the screen: x (scene) */
    float hit_y_m[MAX_HITS];       /**< dots on the screen: y (metres) */
    int hit_count;                 /**< dots stored (at most MAX_HITS) */
    int hit_next;                  /**< next slot in the ring buffer */
    FlyingPhoton flying[MAX_FLYING]; /**< photons in the air */

    double time;                   /**< animation clock, seconds */
    double cam_yaw;                /**< camera horizontal angle */
    double cam_pitch;              /**< camera vertical angle */
    double cam_dist;               /**< camera distance */
} AppState;

/* scene.c */
/** @brief Builds the raylib camera from the orbit angles in the state. */
Camera3D scene_camera(const AppState *app);
/** @brief Draws the 3D experiment (source, slits, screen, waves, photons). */
void scene_draw(const AppState *app, Camera3D camera);
/** @brief Draws 2D labels next to the 3D objects. */
void scene_draw_labels(Camera3D camera);
/** @brief Draws the intensity / photon-count graph inside the rectangle. */
void graph_draw(const AppState *app, Rectangle area);

#endif
