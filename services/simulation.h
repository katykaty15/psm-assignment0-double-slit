/**
 * @file simulation.h
 * @brief Double-slit physics (SERVICES layer).
 *
 * Model: monochromatic light of wavelength lambda hits a barrier with two
 * slits (width a, centre-to-centre distance d). A screen is placed at
 * distance L. Every slit is split into many point sources (Huygens'
 * principle). Each source sends a wave e^(i*k*r) to a point on the screen,
 * where k = 2*pi/lambda and r is the path length. Adding all these complex
 * numbers gives the amplitude E; the intensity is |E|^2.
 *
 * Coordinates (metres): the barrier is the plane z = 0, the slits are
 * centred at y = +d/2 (slit 1) and y = -d/2 (slit 2), the screen is the
 * plane z = L, and a screen point has height y.
 *
 * This layer uses only the MATHS layer; it knows nothing about graphics.
 */
#ifndef SIMULATION_H
#define SIMULATION_H

#include "rng.h"

/** @name Valid parameter ranges (also used by the GUI sliders) */
/** @{ */
#define SIM_WAVELENGTH_MIN_NM 380.0  /**< violet */
#define SIM_WAVELENGTH_MAX_NM 750.0  /**< red */
#define SIM_SEPARATION_MIN_UM 10.0   /**< slit separation d, micrometres */
#define SIM_SEPARATION_MAX_UM 200.0
#define SIM_WIDTH_MIN_UM 1.0         /**< slit width a, micrometres */
#define SIM_WIDTH_MAX_UM 50.0
#define SIM_WIDTH_MAX_RATIO 0.8      /**< a must be at most 0.8*d */
#define SIM_DISTANCE_MIN_M 0.2       /**< screen distance L, metres */
#define SIM_DISTANCE_MAX_M 3.0
#define SIM_SCREEN_MIN_MM 5.0        /**< half height of the screen, mm */
#define SIM_SCREEN_MAX_MM 100.0
/** @} */

/** Point sources used for each slit (Huygens' principle). */
#define SIM_SOURCES_PER_SLIT 64
/** Resolution of the probability table used in particle mode. */
#define SIM_SAMPLER_BINS 512
/** Number of bins of the photon-count histogram. */
#define SIM_HIST_BINS 200

/** @brief All the parameters of the experiment. */
typedef struct {
    double wavelength_nm;        /**< wavelength lambda, nanometres */
    double slit_separation_um;   /**< d, micrometres */
    double slit_width_um;        /**< a, micrometres */
    double screen_distance_m;    /**< L, metres */
    double screen_half_mm;       /**< the screen shows y in [-H, +H], mm */
    int slit1_open;              /**< 1 = slit 1 open, 0 = closed */
    int slit2_open;              /**< 1 = slit 2 open, 0 = closed */
    int detector_on;             /**< 1 = which-path detector at the slits */
} SimParams;

/** @brief Result of a validation or of an operation. */
typedef enum {
    SIM_OK = 0,                  /**< everything is fine */
    SIM_ERR_NULL,                /**< a NULL pointer was given */
    SIM_ERR_WAVELENGTH,          /**< wavelength outside its range */
    SIM_ERR_SEPARATION,          /**< slit separation outside its range */
    SIM_ERR_WIDTH,               /**< slit width outside its range */
    SIM_ERR_WIDTH_TOO_LARGE,     /**< slit width larger than 0.8*d */
    SIM_ERR_DISTANCE,            /**< screen distance outside its range */
    SIM_ERR_SCREEN,              /**< screen size outside its range */
    SIM_ERR_FLAG,                /**< an on/off flag is not 0 or 1 */
    SIM_ERR_SIZE                 /**< invalid array size */
} SimError;

/** @brief Inverse-CDF table used to draw random photon positions. */
typedef struct {
    double cdf[SIM_SAMPLER_BINS]; /**< cumulative intensity, non-decreasing */
    double half_width_m;          /**< screen half height, metres */
    double total;                 /**< cdf[last]; 0 = no light at all */
} SimSampler;

/** @brief Counts where photons landed on the screen. */
typedef struct {
    int counts[SIM_HIST_BINS];    /**< photons per bin */
    int total;                    /**< photons counted */
    double half_width_m;          /**< screen half height, metres */
} SimHistogram;

/** @brief Returns the default parameters (green light, both slits open). */
SimParams sim_params_default(void);

/**
 * @brief Checks every parameter.
 * @return SIM_OK or the first error found
 */
SimError sim_params_validate(const SimParams *p);

/**
 * @brief Forces every parameter into its valid range (NaN becomes the
 *        minimum, flags become 0/1, a is limited to 0.8*d).
 *
 * After this call sim_params_validate() always returns SIM_OK, so the
 * program can never run with impossible values.
 * @return SIM_OK, or SIM_ERR_NULL if p is NULL
 */
SimError sim_params_sanitize(SimParams *p);

/** @brief Human readable text for an error code. */
const char *sim_error_message(SimError err);

/**
 * @brief Height (metres) of screen sample i out of n, from -H to +H.
 * @return the height, or 0 if p is NULL or n < 2
 */
double sim_screen_position(const SimParams *p, int i, int n);

/**
 * @brief Distance between two bright fringes: lambda * L / d (metres).
 * @return the spacing, or 0 if p is NULL
 */
double sim_fringe_spacing(const SimParams *p);

/**
 * @brief Numerical intensity at height y_m, by adding complex waves.
 *
 * With the detector off the amplitudes are added first (interference):
 * I = |E1 + E2|^2 / 4. With the detector on we know which slit the photon
 * used, so the intensities are added: I = (|E1|^2 + |E2|^2) / 4.
 * The value 1 is the central maximum with both slits open.
 *
 * @return the intensity (>= 0), or 0 if p is NULL
 */
double sim_intensity(const SimParams *p, double y_m);

/**
 * @brief Textbook (Fraunhofer) formula, used to check sim_intensity():
 *        I = cos^2(pi*d*sin(t)/lambda) * sinc^2(pi*a*sin(t)/lambda).
 * @return the intensity (>= 0), or 0 if p is NULL
 */
double sim_intensity_analytic(const SimParams *p, double y_m);

/**
 * @brief Fills out[0..n-1] with the intensity along the screen.
 * @return SIM_OK, SIM_ERR_NULL, SIM_ERR_SIZE (n < 2) or a validation error
 */
SimError sim_compute_pattern(const SimParams *p, double *out, int n);

/**
 * @brief Builds the probability table for particle mode.
 * @return SIM_OK or an error (the sampler is left unchanged on error)
 */
SimError sim_sampler_build(SimSampler *s, const SimParams *p);

/**
 * @brief Draws the landing height of one photon.
 * @param s probability table
 * @param rng random generator
 * @param out_y receives the height in metres
 * @return 1 if a photon was detected, 0 if no light reaches the screen
 *         or an argument is NULL
 */
int sim_sampler_draw(const SimSampler *s, Rng *rng, double *out_y);

/** @brief Empties the histogram (ignored if h is NULL). */
void sim_histogram_reset(SimHistogram *h, double half_width_m);

/**
 * @brief Counts one photon that landed at height y_m.
 * @return the bin index, or -1 if outside the screen or h is NULL
 */
int sim_histogram_add(SimHistogram *h, double y_m);

/**
 * @brief Approximate RGB colour of visible light.
 * @param wavelength_nm wavelength; outside 380..750 gives grey
 * @param rgb receives red, green, blue (0..255)
 * @return 1 for visible light, 0 for grey/out of range or NULL rgb
 */
int sim_wavelength_to_rgb(double wavelength_nm, unsigned char rgb[3]);

#endif
