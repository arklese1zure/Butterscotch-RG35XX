#pragma once

/**
 * @file perf_opts.h
 * @brief Opt-in runner optimisations, selected with --opt <mask> (each bit enables one).
 *
 * Every optimisation is meant to give the same game behaviour, only faster; they are opt-in so a game that
 * misbehaves with one can leave it off. None of them skips frames, draws or game steps.
 * See docs/PERFORMANCE_OPTIONS.md for what each bit does and when it helps.
 */

#include <stdbool.h>
#include <stdint.h>

/** Bit 0 (1): skip draw-event lookups for objects that have no handler for that draw phase. */
#define PERF_OPT_DRAW_MASK     1u
/** Bit 1 (2): don't submit tiles that are outside the visible area of the current view/surface. */
#define PERF_OPT_TILE_CULL     2u
/** Bit 2 (4): collision broad phase (cached sorted target lists + spatial-grid prefilter). */
#define PERF_OPT_COLLISION     4u
/** Bit 3 (8): keep up to 16 locals and 16 script arguments per call on the C stack instead of the heap. */
#define PERF_OPT_STACK_LOCALS  8u
/** All the bits above. */
#define PERF_OPT_ALL          15u

/** Enabled optimisations (PERF_OPT_* bits); set once from the command line before the game starts. */
extern uint32_t g_perfOpts;

/**
 * @brief Tells whether an optimisation is enabled.
 *
 * @param bit One PERF_OPT_* value.
 * @return true when the bit is set in g_perfOpts.
 */
static inline bool PerfOpt_on(uint32_t bit) {
    return (g_perfOpts & bit) != 0;
}
