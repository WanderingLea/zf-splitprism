#ifndef SP_OVERLAY_POLICY_H
#define SP_OVERLAY_POLICY_H
#include <stdint.h>

/* Only a measured nonzero -> zero transition grants one reacquisition.
 * Keep the diagnostic counters across menus. */
typedef struct {
    uint32_t phase, normal_since, pending, return_dev, result;
    uint32_t yield_at, early, live, starts, ends, previous, last_frame, valid_frame;
} SpZoomGate;

enum {
    SP_Z_ENTER=1, SP_Z_SETTLE, SP_Z_BOX, SP_Z_SAMPLE, SP_Z_BINDING,
    SP_Z_UNKNOWN, SP_Z_DRAW, SP_Z_BACK, SP_Z_REOPEN
};

static inline int sp_zoom_hold(SpZoomGate *z,int live,int normal,uint32_t now) {
    z->live=live<0 ? 2u : (uint32_t)live;
    if (live<0) {
        if (z->phase) z->phase=1u;
        return 1;
    }
    if (live && !z->previous) ++z->starts;
    if (!live && z->previous) ++z->ends;
    z->previous=(uint32_t)live;
    if (live) z->phase=1u;
    else if (z->phase) {
        if (!normal) z->phase=1u;
        else if (z->phase==1u) {
            z->phase=2u;
            z->normal_since=now;
        } else if (now-z->normal_since>=160u) z->phase=0u;
    }
    return z->phase!=0u;
}

/* Bits 0/1 are visibility and target enable. Yield on loss. Only the
 * separately qualified target-only case may resume on a live MF page. */
enum { SP_VISIBLE=1, SP_ENABLED=2, SP_BOTH=3, SP_YIELD=4 };
static inline unsigned sp_plane_action(int owned, unsigned flags) {
    if (owned && flags!=SP_BOTH) return SP_YIELD;
    return SP_BOTH & ~flags;
}

/* Normal MF can lose the target while the surface is still visible.
 * Require fresh capture buffers after the loss. Never infer intent from
 * a focus paint or a HUD change. The token is only compared, never read. */
typedef struct {
    uint32_t token, since, attempt, healthy_since;
    uint8_t samples, losses, repairs, contact;
} SpTargetRecovery;

static inline int sp_target_ready(SpTargetRecovery *r, uint32_t token, uint32_t now) {
    if (!r->samples) {
        r->since=now;
        r->token=token;
        r->samples=1u;
        return 0;
    }
    if (token==r->token) return 0;
    r->token=token;
    if (r->samples<4u) ++r->samples;
    /* Only after the live page, owner and target were revalidated.
       Require two buffer changes at rest and three during a press. */
    unsigned delay=r->contact==0u ? 16u : r->contact==1u ? 80u : 120u;
    if (r->samples<(r->contact==0u ? 3u : 4u) || now-r->since<delay ||
        (r->attempt && now-r->attempt<1000u)) return 0;
    r->attempt=now ? now : 1u;
    r->samples=0u;
    return 1;
}

/* Don't re-enable on a single AF paint from half-press. During a short
 * dropout retain the last frame and suppression; do not draw on a dialog. */
enum { SP_HIDE, SP_HOLD, SP_SHOW };
typedef struct {
    uint32_t open, streak, since, last_seq, last_seen;
} SpBoxGate;

static __attribute__((noinline,unused)) int sp_box_gate(SpBoxGate *g, uint32_t count, uint32_t seq, uint32_t now) {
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

/* Continuous rendering is only for the owner of a previously successful
 * frame on the same verified MF page. Never use it to open a closed view. */
static inline int sp_keep_loupe(int live, int owner, int readable, uint32_t count) {
    return live && owner && readable && count<=16u;
}

/* Hold through a brief RF dropout, never transfer a lock to another point. */
static inline uint32_t sp_green(uint32_t *last, uint32_t *point, uint32_t now,
                                uint32_t xy, uint32_t rf) {
    if (rf==1u) {
        *last=now;
        *point=xy;
    }
    if (*point!=xy || now-*last>=90u) *point=0u;
    return *point!=0u;
}

/* Some bodies leave the MF box static after boot. Require a full second
 * on the same verified page and a cycling live source, never just a timer.
 * Pulses during a half-press restart qualification. */
typedef struct {
    uint64_t view, source;
    uint32_t since, last, changes, changed_at;
} SpIdleView;
static inline int sp_idle_ready(const SpIdleView *v, uint64_t view, uint32_t now) {
    return view && v->view==view && v->changes>=3u && now-v->since>=1000u &&
           now-v->last<=250u && now-v->changed_at<=300u;
}
static __attribute__((noinline,unused)) int sp_idle_live(SpIdleView *v, uint64_t view, uint64_t source, uint32_t now) {
    if (!source || !view || view != v->view || now-v->last > 250u) {
        v->view = source ? view : 0u;
        v->since = now;
        v->changes = 0u;
    } else if (source != v->source) {
        if (v->changes<3u) ++v->changes;
        v->changed_at = now;
    }
    v->source = source;
    v->last = now;
    return sp_idle_ready(v,view,now);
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

/* Keep display histories independent. Repeated submissions at the same
 * position must not immediately evict the last moving rectangle. */
typedef struct {
    SpTrail trail;
    uint32_t target, hud, stamped, size;
} SpHistory;
static inline SpHistory *sp_history(SpHistory *slots, uint32_t *initialized,
                                    uint32_t dev, uint32_t target, uint32_t size) {
    SpHistory *h=slots+(dev==4u ? 2u : dev==2u);
    if (!(*initialized & dev) || h->target!=target || h->size!=size) {
        for (unsigned i=0;i<SP_TRAIL;i++) h->trail.rect[i]=0u;
        h->hud=h->stamped=0u;
        h->target=target;
        h->size=size;
        *initialized |= dev;
    }
    return h;
}
static inline void sp_record_rect(SpHistory *h, uint64_t r, uint32_t now) {
    if (r==h->trail.rect[0] && now-h->stamped<40u) return;
    sp_push_rect(&h->trail,r);
    h->stamped=now;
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
