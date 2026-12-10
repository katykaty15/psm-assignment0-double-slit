# Double-Slit Experiment

Problem Solving Methods, Assignment 0. A 3D desktop simulation of the
**wave-particle duality of light**, written in C with
[raylib](https://www.raylib.com/).

Light goes through two narrow slits and lands on a screen.

- **Wave mode** shows the continuous interference pattern (bright and dark
  fringes) and the wavefronts leaving each slit.
- **Particle mode** sends photons one at a time. Each photon lands at a
  random point, yet after thousands of photons the same fringes appear.
- **Which-slit detector**: when we measure which slit the photon used, the
  interference disappears and only two overlapping single-slit patterns remain.

Every parameter can be changed from the interface: wavelength, slit
separation, slit width, screen distance, visible screen size, photon rate,
open/closed slits, detector, wavefronts, pause.

## Architecture (layers)

```
 GUI        gui/        window, 3D scene, graph, sliders/buttons   (raylib)
  |
 SERVICES   services/   physics of the experiment, GUI calculations
  |
 MATHS      maths/      complex numbers, 3D vectors, numeric helpers, RNG
```

Each layer only uses the layer below it. The maths and services layers do
not include raylib, so they are tested without opening a window.

| Folder | File | Content |
|---|---|---|
| `maths/` | `complex.c/.h` | complex numbers, Euler's formula `e^(ix)` |
| | `vec3.c/.h` | 3D vectors: add, scale, dot product, length, distance |
| | `numeric.c/.h` | clamp, interpolation, `sinc`, max, binary search |
| | `rng.c/.h` | xorshift64* pseudo-random generator |
| `services/` | `simulation.c/.h` | parameters + validation, intensity, photon sampling, histogram, colour |
| | `view_map.c/.h` | slider values, scene scaling, camera orbit, photon rate |
| `gui/` | `main.c` | main loop, control panel, photon animation |
| | `scene.c` | 3D drawing and graph |
| | `widgets.c/.h` | slider, checkbox and button controls, written from scratch |
| `tests/` | `test_*.c` | unit tests and a small test framework |

## The physics

Each slit is split into 64 point sources (Huygens' principle). A source at
distance `r` from a screen point contributes the complex wave `e^(i k r)`,
with `k = 2 pi / lambda`. Adding all the contributions gives the amplitude
`E`, and the intensity is `|E|^2`:

- no detector: `I = |E1 + E2|^2 / 4` (amplitudes add, so they interfere)
- detector on: `I = (|E1|^2 + |E2|^2) / 4` (probabilities add, no interference)

The tests check this numerical result against the textbook formula
`I = cos^2(pi d sin t / lambda) * sinc^2(pi a sin t / lambda)`.
Bright fringes are `lambda L / d` apart.

In particle mode the intensity is used as a probability distribution: a
random number is converted into a landing position through the cumulative
distribution and a binary search (inverse transform sampling).

## Build and run

### Windows (MSYS2)

1. Install [MSYS2](https://www.msys2.org/), open the **MSYS2 UCRT64**
   terminal and install the tools:
   ```
   pacman -S mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-raylib mingw-w64-ucrt-x86_64-doxygen make
   ```
2. Go to the project folder (example path):
   ```
   cd /c/Users/HP/Downloads/github/psm-assignment0-double-slit
   ```
3. Use `make`:

| Command | What it does |
|---|---|
| `make run` | builds and starts the application |
| `make test` | builds and runs the unit tests |
| `make coverage` | runs the tests and prints the line coverage (gcov) |
| `make docs` | generates the documentation in `docs/html/index.html` |
| `make clean` | deletes generated files |

### Linux

Install gcc, make, raylib and doxygen with your package manager (or build
raylib from source), then use the same `make` commands.

## Tests and coverage

`make coverage` measures the maths and services layers (all of the logic).
Current result: **100% of lines** (311/311), 20,000+ checks. The GUI layer
contains only drawing calls and is checked by running the application.

## Input validation

- `sim_params_validate()` checks every parameter (range, NaN, `a <= 0.8 d`,
  flags are 0 or 1) and returns an error code.
- `sim_params_sanitize()` forces any value into its valid range. The GUI
  calls it after every change, so the program never runs with impossible
  values. When a value had to be corrected, the panel shows the reason.
- Sliders cannot leave their range, and every function checks `NULL`
  pointers and array sizes.

## Controls

| Action | Control |
|---|---|
| Rotate the view | drag with the mouse in the 3D view |
| Zoom | mouse wheel |
| Pause | `Space` or the *Pause* checkbox |
| Wave / particle mode | buttons, or keys `1` / `2` |
| Clear the photons | *Clear screen* button, or `C` |
