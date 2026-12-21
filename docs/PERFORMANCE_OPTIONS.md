# Performance options (`--opt`)

`--opt <mask>` turns on optional runner optimisations. Each bit turns on one; add the values of the ones you
want. These optimisations come from the UFO 50 port's runtime (cobaltgit).

```sh
butterscotch --opt 15 ./data.win     # all of them
butterscotch --opt 5  ./data.win     # 1 + 4: draw-event mask and collision broad phase
butterscotch --opt 0x6 ./data.win    # hex works too: 2 + 4
```

The default is `0` (all off). When a mask is set, the log says at start-up: `Optimisations: --opt 15 (0xF)`.

| Bit | Value | Name | What it speeds up |
|----:|------:|------|-------------------|
| 0 | 1 | Draw-event mask | Draw phases in rooms with many instances |
| 1 | 2 | Tile culling | Rooms whose tiles extend beyond the view |
| 2 | 4 | Collision broad phase | Collision events and `collision_rectangle` with many instances |
| 3 | 8 | Locals on the C stack | Script and event calls (less `malloc`/`free`) |

## 1: Draw-event mask

At start-up the runner records which of the 8 draw phases (Draw, Draw GUI, Draw Begin/End, Draw GUI
Begin/End, Pre/Post Draw) each object handles, including events it inherits from its parents. In each phase,
instances whose object has no handler for that phase are skipped before the event lookup and the layer lookup.

Instances without a Draw event still get their default sprite drawn: the mask only says there is no user code to
run. Code: `objectDrawMask` and `objectLacksDrawPhase()` in `src/runner.c`.

## 2: Tile culling

Tiles that lie completely outside what the current view (or surface) shows are not sent to the renderer.
This covers legacy tiles (GMS1 rooms and GMS2 asset layers) and GMS2 tile layers. Tile layers only visit the
cells inside the visible area.

The visible area is the world-space box seen through the current world-view-projection matrix, with a 2-pixel
margin. Tile layers get one extra cell on each side, for flipped and rotated tiles. The box is computed again
only when the matrix changes. If the projection is not a plain 2D one (3D, perspective), nothing is culled.

Only the GPU renderer (`modern-gl`) has this hook (`getRasterBounds`); with the software renderer the bit does
nothing. Code: `glGetRasterBounds()` in `src/gl/gl_renderer.c`, `Renderer_drawTile()` in `src/renderer.h`,
`Runner_drawTileLayer()` in `src/runner.c`.

## 4: Collision broad phase

Three changes:

- **Cached target lists.** Collision events visit their targets in the YoYo runner's order: object index, then
  instance id. Before, the target list was copied and sorted for every instance and every collision event,
  every frame. Now each object's sorted list is kept and only rebuilt when an instance of that object (or of a
  child) is created, destroyed or changes object.
- **Grid prefilter in collision events.** Targets whose cells in the spatial grid don't overlap the colliding
  instance's cells are skipped before their bounding boxes are computed.
- **Grid prefilter in `collision_rectangle`.** The same check against the rectangle's cells.

The grid filter only skips an instance when its grid cells are known to be current: it is active, not
destroyed, not waiting for a grid update, and in the grid. Every other instance gets the exact test, as before.
That includes instances destroyed earlier in the same collision pass, which AM2R relies on: a missile destroys
itself in its own event before the Metroid's event deals the damage. Coordinates that don't fit the grid's
16-bit cells turn the filter off for that call. Code: `pushCollisionTargets()` and `dispatchCollisionEvents()` in
`src/runner.c`, `builtin_collision_rectangle()` in `src/vm_builtins.c`.

## 8: Locals and arguments on the C stack

Every script call and event used to allocate its local variables, and every script call its arguments, on the
heap, then free them when it returned. With this bit, a call keeps up to 16 locals and 16 arguments in arrays on
its own C stack frame. Calls with more, or code that grows past 16 later (sparse BC17 locals, writes to
`argument[n]`), move to the heap as before.

Each frame records where its storage lives, so nothing on the stack is ever freed, including nested event
calls from the runner. Code: `beginCodeLocals()`, `resolveLocalSlot()`, `VM_ensureScriptArg()` and
`VM_callCodeIndex()` in `src/vm.c`, and the context save/restore in `executeCode()` (`src/runner.c`).

The scratch arrays take about 0.5 KB of C stack per nested call even with the bit off, which is harmless at
normal GML call depths.

## Measurements

Measured on an RG35XX (Cortex-A9 at 1.296 GHz, PowerVR SGX544) with `--renderer modern-gl`. Work = time per frame spent in game logic, drawing and presenting, before waiting for the next frame.

| Game, scene | `--opt 0` | `--opt 15` |
|-------------|-----------|------------|
| UFO 50, Barbuta (`rm40_Traps`, 1279 instances), same inputs | 14.5 ms work, 4.9 ms step, 82 of 872 frames over 16.7 ms | 11.1 ms work, 4.1 ms step, 60 of 924 frames over 16.7 ms |

## Adding an optimisation

1. Add a `PERF_OPT_*` bit in `src/perf_opts.h` and include it in `PERF_OPT_ALL`.
2. Guard the new path with `PerfOpt_on(PERF_OPT_...)`. With the bit off, the old code must run unchanged.
3. Update the `--opt` help text in `src/cli/args.c` and this file.
