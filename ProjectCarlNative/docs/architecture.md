# PROJECT CARL — native architecture

The engine is a single-threaded, fixed-step loop with no runtime dependencies
beyond the C standard library and, on Windows, `user32`/`gdi32`.

```
platform (input + framebuffer)
        |
        v
   game_update(dt)  --->  physics_step(dt)  --->  sim_tick(dt)
        |
        v
   game_render()    --->  render.c  ->  framebuffer  ->  platform blit
```

## Modules

### `render.c`

A perspective software rasterizer. Boxes are drawn as six quads, spheres as
subdivided quads, and text comes from a generated 8×8 bitmap font
(`font_data.h`, produced by `tools/genfont.py`).

The projection matrix is **row major** (`m[row * 4 + col]`), and every
transform that consumes it has to agree on that. `m4apply()` and `project()`
therefore read the same rows in the same order; a mismatch there was the cause
of props being drawn at the wrong scale.

### `physics.c`

Rigid bodies with sphere-vs-AABB contacts, slope support, raycasts and
constrained joints.

* **Contacts** use a small skin (`PC_CONTACT_SKIN`). Without it a body that
  settles exactly on a surface fails the strict `distance >= radius` test on
  the next frame and falls through the floor.
* **Inside-box escape** follows the direction the body came from rather than
  the nearest face. The nearest face is wrong for thin slabs such as the
  floor, where a body has to leave through the top again.
* **Joints** close 65 % of the anchor error per pass. The correction is scaled
  by the inverse masses so the pair covers exactly that fraction, and the
  constraint also holds in velocity space — otherwise a stretched rig keeps
  its separating speed and releases it as a jolt the moment a limb is severed.
* **Joints fold.** A pure translation can only slide a limb along the
  constraint, never fold it, so a rig whose joints cannot rotate stays a
  standing mannequin instead of collapsing under gravity. Each pass therefore
  also rotates the child until its anchor points at the parent's anchor.
* **Angular limits** rotate a child back toward its rest orientation, but
  only past the joint's free range (86°). Pulling the limb towards the rest
  orientation at all times makes the rig rigid. The inverse of a unit
  quaternion is its conjugate (only the vector part changes sign); negating
  `w` as well yields a different rotation and makes the limit push the limb
  the wrong way.
* **Contacts and joints alternate** for three iterations per step, so a joint
  that pulls a limb into the floor cannot win over the contact resolution.

Body slots are recycled through a freelist, and `physics_release_owner()`
frees every body and joint of a rig at once, so repeated spawns and respawns
never exhaust the pool.

### `sim.c`

The injury and physiology model described in `design.md`. It is completely
independent of the renderer and the physics, which is why the same simulation
can be asserted from the Unity prototype and from the native test suite.

### `game.c`

The laboratory layout, the subject and hostile rigs, weapons, tools, machinery
and the scripted demo sequence used by the headless screenshot mode. The demo
is frame indexed and edge triggered, so each action fires exactly once instead
of once per frame.

### `hud.c`

The world/entity overlay, the laboratory overlay, the medical monitor and the
help overlay. Wound markers are stored per subject (`SimSubject.wound_point`),
so a hostile keeps its own wounds instead of sharing the player's.

### Platforms

`platform_linux.c` is headless: it renders frames to a PPM when `--shot` is
given. `platform_win.c` opens a Win32 window, blits the framebuffer with GDI,
maps the input, and writes a 24-bit bitmap on `F12`.

## Testing

`tests/test_sim.c` asserts the injury model and mirrors the Unity design
checks. `tests/test_lifecycle.c` covers the parts a model test cannot reach:
body-slot reuse, owner release, joint-correction bounds, the quaternion error
metric, repeated subject resets, hostile respawns, per-subject wound markers
and a long unattended run.

Both suites are run by `./build.sh release` before the Windows binary is
cross-compiled and packaged.
