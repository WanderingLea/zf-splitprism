#ifndef SP_SPLIT_FILTER_H
#define SP_SPLIT_FILTER_H
#include <stdint.h>

/* Signed PDAF samples drive the split. The rangefinder can confirm the
 * green indicator only. Its arrows never enter the motion calculation. */
typedef struct {
    int32_t shift, target, candidate, prev, older;
    uint32_t source, point, since, last, accepted, votes, locked, prism;
    uint32_t confirm_since, confirmed;
} SpSplit;

static inline int32_t sp_median3(int32_t a, int32_t b, int32_t c) {
    if (a>b) { int32_t t=a; a=b; b=t; }
    return c<a ? a : c>b ? b : c;
}

static inline void sp_split_step(SpSplit *s, uint32_t now, uint32_t point,
                                 uint32_t source, int32_t raw, uint32_t rf,
                                 uint32_t sensitivity, uint32_t energy) {
    uint32_t dt = now - s->last;
    int32_t dx = (int32_t)(point>>16)-(int32_t)(s->point>>16);
    int32_t dy = (int32_t)(point&65535u)-(int32_t)(s->point&65535u);
    if (dx>24 || dx< -24 || dy>24 || dy< -24 || dt>250u) {
        s->confirm_since = now;
        s->confirmed = 0u;
        s->votes = s->locked = s->prism = 0u;
        s->target = s->shift = 0;
        s->point = point;
    }
    s->last = now;
    int32_t div = sensitivity == ZF_SP_SENS_HIGH ? 32 : sensitivity == ZF_SP_SENS_LOW ? 120 : 64;
    int32_t near = sensitivity == ZF_SP_SENS_HIGH ? 1100 : sensitivity == ZF_SP_SENS_LOW ? 2800 : 1800;
    int32_t far = sensitivity == ZF_SP_SENS_HIGH ? 2200 : sensitivity == ZF_SP_SENS_LOW ? 4600 : 3200;
    int32_t band = s->locked ? far : near;
    int32_t dir = raw > band ? 1 : raw < -band ? -1 : 0;
    int valid = source && raw != INT32_MIN && raw != INT32_MAX && energy >= 8u;
    /* Do not mix different PDAF sources or trust flat scenes. */
    if (!valid) {
        s->votes = 0u;
    } else {
        int32_t vote = dir;
        if (!s->votes || vote!=s->candidate || source!=s->source) {
            s->votes = 0u;
            s->since = now;
            s->candidate = vote;
            s->source = source;
        }
        if (s->votes<3u) ++s->votes;
        uint32_t dwell = s->locked && dir ? 200u : 80u;
        if (s->votes>=3u && now-s->since>=dwell) {
            int32_t q = dir ? (sp_median3(raw,s->prev,s->older)-dir*near)/div : 0;
            s->target = q>160 ? 160 : q< -160 ? -160 : q;
            s->locked = !dir;
            s->accepted = now;
        }
        s->older = s->prev;
        s->prev = raw;
    }
    if (now-s->accepted > 240u) {
        s->target = 0;
        s->locked = 0u;
    }
    if (!s->locked || !valid || rf!=1u || dir) {
        s->confirm_since = now;
        s->confirmed = 0u;
    } else if (now-s->confirm_since >= 120u) s->confirmed = 1u;
    int32_t delta = s->target - s->shift;
    int32_t limit = dt>60u ? 24 : (int32_t)((dt*2u+4u)/5u);
    if (s->target==0 || delta>4 || delta< -4)
        s->shift += delta>limit ? limit : delta< -limit ? -limit : delta;

    /* Use the same filtered distance for both elements. Hysteresis stops
       the collar flashing at the threshold between adjacent pixel offsets. */
    uint32_t distance = (uint32_t)(s->shift<0 ? -s->shift : s->shift);
    if (s->prism<4u && distance >= 32u+s->prism*32u) ++s->prism;
    else if (s->prism && distance+12u < s->prism*32u) --s->prism;
}
#endif
