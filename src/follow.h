#ifndef SP_FOLLOW_H
#define SP_FOLLOW_H
#include <stdint.h>

typedef struct {
    uint32_t poll, pending, box, anchor, cell, candidate, preceding;
    uint32_t shown, updated, rebased, centered_at;
} SpFollow;

/* Do not wait for a second frame on normal motion. A stale polled copy
 * after a tap remains the baseline until the camera changes it. */
static inline int sp_follow_poll(SpFollow *s, uint32_t xy, int latched) {
    uint32_t last = s->poll, prev = s->pending;
    s->pending = xy;
    if (latched) {
        if (!last) s->poll = xy;
        if (!last || xy==last) return 0;
        int a=(int)last-1, b=(int)xy-1;
        int dx=(b&4095)-(a&4095), dy=(b>>12)-(a>>12);
        if (dx>128 || dx< -128 || dy>128 || dy< -128) {
            if (!prev) return 0;
            int p=(int)prev-1;
            dx=(b&4095)-(p&4095);
            dy=(b>>12)-(p>>12);
            if (dx>128 || dx< -128 || dy>128 || dy< -128) return 0;
        }
    }
    s->poll = xy;
    return 1;
}

static inline uint32_t sp_follow_axis(uint32_t q, int32_t delta, int32_t cells) {
    int32_t pos = (int32_t)q + (delta * 4096) / cells;
    return pos < 0 ? 0u : pos > 4095 ? 4095u : (uint32_t)pos;
}

/* If the GUI rectangle stays put, follow changes of the existing 29x17
 * focus grid relative to the last real box. Never accumulate rounding
 * error or write the estimate back into the measured box. */
static inline int sp_follow_grid(SpFollow *s, int readable, int col, int row,
                                 uint32_t *x, uint32_t *y) {
    uint32_t box = 1u + (*x | (*y << 12));
    uint32_t cell = readable && (unsigned)col<29u && (unsigned)row<17u ?
                    (uint32_t)(1+col+row*32) : 0u;
    /* OK returns the camera's grid to (14,8). Never apply this as a
       relative delta to an old touch location. Ignore late rectangles
       while centered and start the next grid step from the true center. */
    const uint32_t center = 1u+14u+8u*32u;
    int reset = s->box && cell==center && s->cell && s->cell!=center;
    int hold = s->rebased && s->cell==center && (!cell || cell==center);
    /* A subsequent touch can move within the central grid cell. Keep
       the old rectangle rejected until it actually changes. */
    if (hold && cell && s->box!=box && s->updated-s->centered_at>=150u)
        hold=0;
    if (reset || hold) {
        if (reset) {
            s->centered_at=s->updated;
            s->pending=s->preceding=0u;
        }
        s->anchor=s->candidate=s->cell=center;
        s->rebased=1u;
        s->box=box;
        *x=*y=2048u;
        return 0;
    }
    if (s->box != box || !s->anchor) {
        s->rebased=0u;
        /* A measured rectangle always wins over a grid estimate. */
        s->preceding = (cell && cell==s->cell && s->cell==s->anchor) ? s->box : 0u;
        s->box = box;
        s->anchor = s->cell = s->candidate = cell;
        return 0;
    }
    uint32_t previous = s->preceding;
    s->preceding = 0u;
    if (cell) {
        int old=(int)s->cell-1;
        int dx=col-old%32, dy=row-old/32;
        /* A grid update may trail the corresponding measured move by
           one frame. Rebase only if the two displacements agree. */
        if (previous && (dx || dy)) {
            int ax=(int)*x-(int)((previous-1u)&4095u)-dx*4096/29;
            int ay=(int)*y-(int)((previous-1u)>>12)-dy*4096/17;
            if (ax>=-65 && ax<=65 && ay>=-110 && ay<=110) {
                s->anchor=s->cell=s->candidate=cell;
                return 0;
            }
        }
        /* D-pad repeats can advance on every frame, including diagonals
           and skipped points. Only recheck implausibly large jumps. */
        if ((dx>=-4 && dx<=4 && dy>=-4 && dy<=4) || s->candidate==cell)
            s->cell=cell;
        else if (s->candidate) {
            int trial=(int)s->candidate-1;
            dx=col-trial%32; dy=row-trial/32;
            if (dx>=-2 && dx<=2 && dy>=-2 && dy<=2) s->cell=cell;
        }
    }
    s->candidate=cell;
    if (s->rebased) *x=*y=2048u;
    if (s->cell == s->anchor) return 0;
    int32_t a = (int32_t)s->anchor-1, b = (int32_t)s->cell-1;
    *x = sp_follow_axis(*x,(b%32)-(a%32),29);
    *y = sp_follow_axis(*y,(b/32)-(a/32),17);
    return 1;
}
/* Spread an estimated grid step over about 65 ms. Limit the backlog to
 * one cell even on rapid repeats. Never delay a measured rectangle. */
static inline uint32_t sp_grid_step(int from, int to, int pitch, int elapsed) {
    int gap=to-from, step=(pitch*elapsed+63)/64;
    if (gap>pitch) from=to-pitch;
    if (gap< -pitch) from=to+pitch;
    if (to-from>step) return (uint32_t)(from+step);
    if (from-to>step) return (uint32_t)(from-step);
    return (uint32_t)to;
}

static inline void sp_grid_pace(SpFollow *s, int estimate, uint32_t now,
                                uint32_t *x, uint32_t *y) {
    uint32_t dt=now-s->updated;
    if (estimate && s->shown && dt<64u) {
        uint32_t from=s->shown-1u;
        *x=sp_grid_step((int)(from&4095u),(int)*x,142,(int)dt);
        *y=sp_grid_step((int)(from>>12),(int)*y,241,(int)dt);
    }
    s->updated=now;
    s->shown=1u+(*x | (*y<<12));
}
#endif
