#ifndef ZF_LOUPE_GEOMETRY_H
#define ZF_LOUPE_GEOMETRY_H
#include <stdint.h>

/* zf-mods 65:24 can round to 1280x472. Allow up to four scanlines
 * of alignment padding. Never infer a crop from the device alone. */
static inline int sp_wide(uint32_t w, uint32_t h) {
    return w >= 160u && h >= 120u && w * 24u + 260u >= h * 65u &&
           h * 65u + 260u >= w * 24u;
}

static inline uint32_t sp_map_y(uint32_t q, uint32_t from, uint32_t to) {
    int32_t d = ((int32_t)q - 2048) * (int32_t)from;
    int32_t result = 2048 + d / (int32_t)to;
    return result < 0 ? 0u : result > 4095 ? 4095u : (uint32_t)result;
}

/* Report both positions. A full-height GUI and a cropped NV12 plane
 * share a center but have different vertical coordinate scales. */
static inline uint32_t sp_loupe_y(uint32_t *screen, uint32_t vw, uint32_t vh,
                                  uint32_t sw, uint32_t sh, uint32_t cw, uint32_t ch) {
    uint32_t active = vh;
    if (sp_wide(sw, sh)) active = (sh * vw + sw / 2u) / sw;
    else if (sp_wide(cw, ch)) active = (ch * vw + cw / 2u) / cw;
    if (!active || active >= vh || sp_wide(vw, vh)) return *screen;
    if (sp_wide(cw, ch)) *screen = sp_map_y(*screen, active, vh);
    return sp_wide(sw, sh) ? sp_map_y(*screen, vh, active) : *screen;
}
/* Offsets are in pre-crop Q12 units. Calibrate before mapping both
 * the displayed circle and the pixels sampled inside it. */
static inline uint32_t sp_center_y(uint32_t q, uint32_t center) {
    if (center < 1536u || center > 2560u) return q;
    int32_t v = (int32_t)q + 2048 - (int32_t)center;
    return v < 0 ? 0u : v > 4095 ? 4095u : (uint32_t)v;
}

/* Include interpolation neighbors and peak detection, align to UV pairs. */
static inline void sp_loupe_rows(uint32_t cy, uint32_t step_q8,
                                 uint32_t height, uint32_t *first, uint32_t *end) {
#if SP_LAB == 4
    const uint32_t radius=78u;
#else
    const uint32_t radius=44u;
#endif
    uint32_t margin = (radius * step_q8 + 255u) / 256u + 3u;
    *first = cy > margin ? (cy - margin) & ~1u : 0u;
    uint32_t limit = (cy + margin + 2u) & ~1u;
    *end = limit > height ? height : limit;
}
static inline uint32_t sp_zoom_step(uint32_t natural, uint32_t zoom) {
    static const uint32_t factors[4] = {24u,32u,48u,64u};
    uint32_t z = factors[zoom < 4u ? zoom : 1u];
    uint32_t step = (natural * 16u + z / 2u) / z;
    return step < 32u ? 32u : step;
}
#endif
