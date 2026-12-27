# PROJECT CARL — Native Build

A standalone C implementation of the PROJECT CARL trauma sandbox: a
laboratory in which an anatomical subject, CARL, is subjected to firearms,
blades, burns and blunt machinery while the layered injury simulation tracks
what each round actually did to the body.

This is the native (no engine, no runtime dependency) counterpart to the Unity
prototype in `../ProjectCarl`. Both builds implement the same injury model, so
the native regression suite mirrors the Unity design assertions.

## Building

The compiler is [Zig](https://ziglang.org) acting as a drop-in C compiler:

```sh
python3 -m venv .venv
.venv/bin/pip install ziglang
ZIG="$PWD/.venv/bin/zig" ./build.sh release
```

`build.sh` targets:

| target     | what it does                                                        |
|------------|---------------------------------------------------------------------|
| `linux`    | builds the headless Linux binary                                    |
| `tests`    | builds and runs both native test suites                             |
| `windows`  | cross-compiles `ProjectCarl.exe` (x86-64, GUI subsystem)            |
| `release`  | linux + tests + windows + `build/ProjectCarl-Windows-x64.zip`       |
| `test`     | linux + tests                                                       |
| `all`      | linux + tests + windows                                             |

## Running

```sh
./build/projectcarl-linux                      # interactive, needs a display
./build/projectcarl-linux --shot shot.ppm --frames 300   # headless render
```

On Windows, `ProjectCarl.exe` opens a window and renders with GDI. Press
`F12` to write a numbered 24-bit bitmap (`ProjectCarl-NNNN.bmp`) of the current
frame into the working directory.

## Controls

| key | action                                            |
|-----|---------------------------------------------------|
| `W` `A` `S` `D` | move                                           |
| `Space` | jump / drop                                      |
| `Shift` | sprint                                           |
| `Ctrl` | crouch                                           |
| mouse | look, left button fires, right button uses the tool |
| `1`–`6` | select weapon                                    |
| `R` | reload                                           |
| `E` | hydraulic press                                  |
| `F` | incinerator                                      |
| `G` | guillotine                                       |
| `C` | surgical winch                                   |
| `N` | respawn a fresh subject                          |
| `X` | reset the current subject                        |
| `V` | scatter props                                    |
| `B` | toggle the ragdoll                                |
| `Z` | switch sandbox / survival mode                   |
| `M` | toggle the medical monitor                       |
| `H` | toggle the help overlay                          |
| `F12` | screenshot                                       |

## Layout

```
src/pc.h              shared API, globals, math and simulation types
src/render.c          perspective software rasterizer and font/primitive drawing
src/sim.c             layered anatomical injury and physiology simulation
src/physics.c         rigid bodies, contacts, constrained joints, raycasts
src/game.c            laboratory layout, rigs, combat, tools, AI, demo sequence
src/hud.c             world, entity, laboratory, medical monitor and help overlays
src/main.c            shared initialization, headless screenshot entry point
src/platform_linux.c  headless Linux platform
src/platform_win.c    Win32/GDI window, input, F12 screenshots
tests/test_sim.c      injury-model regression suite (mirrors the Unity checks)
tests/test_lifecycle.c lifecycle, joint-solver and long-run stress suite
tools/genfont.py      regenerates src/font_data.h
```

## Tests

```sh
ZIG="$PWD/.venv/bin/zig" ./build.sh tests
```

* `tests/test_sim.c` — 68 checks covering ballistics, layer penetration,
  vitals, severance, burns, crushing and joint chains.
* `tests/test_lifecycle.c` — thousands of checks covering body-slot reuse,
  owner release, joint correction scale, quaternion error, repeated subject
  resets, hostile respawns, per-subject wound markers and a long unattended
  simulation run. Pass a frame count to extend the long run, e.g.
  `./build/tests_lifecycle 36000` (ten minutes of simulated time).

## Documentation

* [`docs/design.md`](docs/design.md) — the injury model and laboratory layout.
* [`docs/architecture.md`](docs/architecture.md) — engine internals.
