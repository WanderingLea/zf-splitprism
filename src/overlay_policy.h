#ifndef SP_OVERLAY_POLICY_H
#define SP_OVERLAY_POLICY_H
#include <stdint.h>

/* Don't re-enable on a single AF paint from half-press. During a short
 * dropout retain the last frame and suppression; do not draw on a dialog. */
enum { SP_HIDE, SP_HOLD, SP_SHOW };
typedef struct {
    uint32_t open, streak, since, last_seq, last_seen;
} SpBoxGate;

static inline int sp_box_gate(SpBoxGate *g, uint32_t count, uint32_t seq, uint32_t now) {
    int fresh = seq != g->last_seq && !(seq & 1u);
    g->last_seq = seq;
    int has = count > 0u && count <= 16u;
    if (g->open) {
        if (has || fresh) { g->streak = 0u; return SP_SHOW; }
        if (!g->streak++) g->since = now;
        if (now - g->since < 180u) return SP_HOLD;
        g->open = g->streak = 0u;
        return SP_HIDE;
    }
    /* At boot, focus paints can arrive less frequently than our ticks.
       Ignore the gaps between them, but never activate on a gap. */
    if (g->streak && now - g->last_seen > 180u) g->streak = 0u;
    if (!has && !fresh) return SP_HIDE;
    g->last_seen = now;
    if (!g->streak++) g->since = now;
    if (g->streak < 4u || now - g->since < 320u) return SP_HIDE;
    g->open = 1u;
    g->streak = 0u;
    return SP_SHOW;
}

/* Keep the last six submitted rectangles. A moving overlay may be
 * presented against different backing buffers on consecutive frames. */
#define SP_TRAIL 6u
typedef struct { uint64_t rect[SP_TRAIL]; } SpTrail;
static inline void sp_push_rect(SpTrail *t, uint64_t r) {
    for (uint32_t i = SP_TRAIL - 1u; i; --i) t->rect[i] = t->rect[i-1u];
    t->rect[0] = r;
}
static inline int sp_needs_clear(const SpTrail *t, uint32_t i, uint64_t next) {
    uint64_t r = t->rect[i];
    if (!r || r == next) return 0;
    for (uint32_t j = 0; j < i; ++j) if (t->rect[j] == r) return 0;
    return 1;
}

/* Only accept the central cell as a centre reference when the independent
 * box observation agrees within a bounded neighborhood. Never use cr on
 * read failure. An explicit user calibration takes priority. */
static inline int sp_at_center(int grid_ok, int col, int row, uint32_t x, uint32_t y) {
    return grid_ok && col == 14 && row == 8 && x >= 1992u && x <= 2104u &&
           y >= 1984u && y <= 2432u;
}

/* Reject a transient sub-window or a surface with stacked viewports.
 * A crop may be shallow, but its backing still has to span the display. */
static inline int sp_viewport_ok(uint32_t dev,uint32_t right,uint32_t bottom) {
    if (dev!=1u && dev!=4u) return 1;
    uint32_t wide=dev==4u ? 1280u : 720u, tall=dev==4u ? 960u : 480u;
    return (right<=wide && bottom<=tall) || (right<=tall && bottom<=wide);
}
static inline int sp_surface_ok(uint32_t dev,uint32_t w,uint32_t h,uint32_t vw,uint32_t vh) {
    if (vw<160u || vh<160u || vw>w || vh>h) return 0;
    if (dev!=1u && dev!=4u) return 1;
    uint32_t wide=dev==4u ? 1280u : 720u, tall=dev==4u ? 960u : 480u;
    return (w<=wide && h<=tall && vw*2u>=wide) ||
           (h<=wide && w<=tall && vh*2u>=wide);
}
#endif
