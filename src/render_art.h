/* Integer K2 loupe and split-prism renderer. */
#ifndef ZF_SPLITPRISM_RENDER_ART_H
#define ZF_SPLITPRISM_RENDER_ART_H

#include <stdint.h>
#include "zf_splitprism_shared.h"

static inline uint32_t sp_isqrt(uint32_t n) {
    if (n == 0u) return 0u;
    uint32_t shift = (31u - (uint32_t)__builtin_clz(n)) & ~1u;
    uint32_t res = 0u;
    uint32_t bit = 1u << shift;
    while (bit) {
        uint32_t t = res + bit;
        if (n >= t) { n -= t; res = (res >> 1) + bit; }
        else res >>= 1;
        bit >>= 2;
    }
    return res;
}

static inline int32_t sp_iabs(int32_t v) { return v < 0 ? -v : v; }

static inline uint32_t sp_clamp8(int32_t v) {
    return v < 0 ? 0u : (v > 255 ? 255u : (uint32_t)v);
}

static inline uint32_t sp_rgba(uint32_t r, uint32_t g, uint32_t b, uint32_t a) {
    return (r & 255u) | ((g & 255u) << 8) | ((b & 255u) << 16) | ((a & 255u) << 24);
}

static inline uint32_t sp_blend_over(uint32_t dst, uint32_t sr, uint32_t sg, uint32_t sb, uint32_t sa) {
    if (sa == 0u) return dst;
    if (sa >= 255u) return sp_rgba(sr, sg, sb, 255u);
    uint32_t da = (dst >> 24) & 255u;
    if (da == 0u) return sp_rgba(sr, sg, sb, sa);
    uint32_t dr = dst & 255u, dg = (dst >> 8) & 255u, db = (dst >> 16) & 255u;
    uint32_t inv = 256u - sa;
    if (da >= 255u) {
        uint32_t r = (sr * sa + dr * inv + 128u) >> 8;
        uint32_t g = (sg * sa + dg * inv + 128u) >> 8;
        uint32_t b = (sb * sa + db * inv + 128u) >> 8;
        return sp_rgba(r > 255u ? 255u : r, g > 255u ? 255u : g, b > 255u ? 255u : b, 255u);
    }
    uint32_t d_eff = (da * inv + 128u) >> 8;
    uint32_t out_a = sa + d_eff;
    if (out_a == 0u) return 0u;
    if (out_a > 255u) out_a = 255u;
    uint32_t r = (sr * sa + dr * d_eff + (out_a >> 1)) / out_a;
    uint32_t g = (sg * sa + dg * d_eff + (out_a >> 1)) / out_a;
    uint32_t b = (sb * sa + db * d_eff + (out_a >> 1)) / out_a;
    return sp_rgba(r > 255u ? 255u : r, g > 255u ? 255u : g, b > 255u ? 255u : b, out_a);
}

/* Pure optical image sharpness analyzer on LiveView NV12 luma plane */
static __attribute__((noinline)) void sp_analyze_lv_sharpness(
    const uint8_t *lv_y, int32_t lv_cx, int32_t lv_cy,
    uint32_t *out_edge_energy, uint32_t *out_hf_sharp)
{
    if (!lv_y) { *out_edge_energy = 0u; *out_hf_sharp = 0u; return; }
    int32_t x0 = lv_cx - 28;
    int32_t y0 = lv_cy - 28;
    if (x0 < 3) x0 = 3;
    if (y0 < 3) y0 = 3;
    if (x0 > (int32_t)ZF_SP_LV_CROP_W - 60) x0 = (int32_t)ZF_SP_LV_CROP_W - 60;
    if (y0 > (int32_t)ZF_SP_LV_CROP_H - 60) y0 = (int32_t)ZF_SP_LV_CROP_H - 60;

    uint32_t hf_sum = 0u, lf_sum = 0u, samples = 0u;
    for (int32_t dy = 0; dy < 56; dy += 2) {
        const uint8_t *row   = lv_y + (uint32_t)(y0 + dy) * ZF_SP_LV_CROP_W;
        const uint8_t *rowp1 = lv_y + (uint32_t)(y0 + dy + 1) * ZF_SP_LV_CROP_W;
        const uint8_t *rowm2 = lv_y + (uint32_t)(y0 + dy - 2) * ZF_SP_LV_CROP_W;
        const uint8_t *rowp2 = lv_y + (uint32_t)(y0 + dy + 2) * ZF_SP_LV_CROP_W;
        for (int32_t dx = 0; dx < 56; dx += 2) {
            int32_t x = x0 + dx;
            int32_t c = (int32_t)row[x];
            uint32_t hf = (uint32_t)(sp_iabs((int32_t)row[x + 1] - c) + sp_iabs((int32_t)rowp1[x] - c));
            uint32_t lf = (uint32_t)(sp_iabs((int32_t)row[x + 2] - (int32_t)row[x - 2]) +
                                     sp_iabs((int32_t)rowp2[x] - (int32_t)rowm2[x]));
            hf_sum += hf; lf_sum += lf; ++samples;
        }
    }
    uint32_t energy = samples ? (lf_sum / samples) : 0u;
    *out_edge_energy = energy > 255u ? 255u : energy;
    uint32_t sharp = (lf_sum > 256u) ? ((hf_sum * 280u) / (lf_sum + 1u)) : 0u;
    *out_hf_sharp = sharp > 255u ? 255u : sharp;
}

/* 2D bilinear subpixel sample from NV12 crop (Q4 x & y -> crisp, stair-step-free optical zoom!) */
static inline void sp_sample_nv12(const uint8_t *lv_y, const uint8_t *lv_uv,
                                        int32_t sx_q4, int32_t sy_q4,
                                        uint32_t *out_r, uint32_t *out_g, uint32_t *out_b) {
    int32_t max_x = ((int32_t)ZF_SP_LV_CROP_W - 2) << 4;
    int32_t max_y = ((int32_t)ZF_SP_LV_CROP_H - 2) << 4;
    if (sx_q4 < 0) sx_q4 = 0; else if (sx_q4 > max_x) sx_q4 = max_x;
    if (sy_q4 < 0) sy_q4 = 0; else if (sy_q4 > max_y) sy_q4 = max_y;

    int32_t x0 = sx_q4 >> 4, fx = sx_q4 & 15;
    int32_t y0 = sy_q4 >> 4, fy = sy_q4 & 15;
    const uint8_t *r0 = lv_y + (uint32_t)y0 * ZF_SP_LV_CROP_W;
    const uint8_t *r1 = r0 + ZF_SP_LV_CROP_W;
    int32_t wy0 = (int32_t)r0[x0] * (16 - fx) + (int32_t)r0[x0 + 1] * fx;
    int32_t wy1 = (int32_t)r1[x0] * (16 - fx) + (int32_t)r1[x0 + 1] * fx;
    int32_t vy = (wy0 * (16 - fy) + wy1 * fy + 128) >> 8;

    const uint8_t *uvrow = lv_uv + ((uint32_t)y0 >> 1) * ZF_SP_LV_CROP_W;
    int32_t u0_idx = x0 & ~1;
    int32_t vu = (int32_t)uvrow[u0_idx] - 128;
    int32_t vv = (int32_t)uvrow[u0_idx + 1] - 128;

    *out_r = sp_clamp8(vy + ((359 * vv + 128) >> 8));
    *out_g = sp_clamp8(vy - ((88 * vu + 183 * vv + 128) >> 8));
    *out_b = sp_clamp8(vy + ((454 * vu + 128) >> 8));
}

/* Neutral loupe rim. Reuse only if the previous render into this
 * buffer was also a loupe. The moving image remains inside radius 43. */
static __attribute__((noinline)) void sp_render_k2_loupe(
    uint32_t *rgba,
    const uint8_t *lv_y, const uint8_t *lv_uv,
    int32_t lv_cx, int32_t lv_cy,
    int32_t step_q8, uint32_t reuse_rings, uint32_t peak)
{
    const int32_t W = (int32_t)ZF_SP_RETICLE_W;
    const int32_t H = (int32_t)ZF_SP_RETICLE_H;
    const int32_t cx2 = W - 1, cy2 = H - 1;
    const int32_t R_LOUPE = 42 * 16;   /* Generous optical magnifier lens circle (diam 84 px) */
    const int32_t R_MID   = 56 * 16;   /* Classic K2 middle etched ring (completely clear glass inside!) */
    const int32_t R_12MM  = 77 * 16;   /* Iconic Nikon FM2/F3 12mm laser-etched matte ring */

    const int has_lv = (lv_y != 0 && lv_uv != 0);
    const int32_t lv_cx_q4 = lv_cx << 4;
    const int32_t lv_cy_q4 = lv_cy << 4;

    /* Only the inner disc changes between loupe frames. The rings are
       kept in our own RGBA image, never accumulated on the GUI surface. */
    int32_t inset = reuse_rings ? 36 : 0;
    for (int32_t y = inset; y < H - inset; ++y) {
        const int32_t dy2 = 2 * y - cy2;
        const int32_t abs_dy = sp_iabs(dy2 * 8);
        const int32_t dy2_sq = dy2 * dy2;
        const int32_t sy_q4 = lv_cy_q4 + ((dy2 * step_q8) >> 5);
        uint32_t *row = rgba + (uint32_t)y * ZF_SP_RETICLE_W;

        for (int32_t x = inset; x < W - inset; ++x) {
            const int32_t dx2 = 2 * x - cx2;
            const uint32_t r2_sq = (uint32_t)(dx2 * dx2 + dy2_sq);

            /* Fast reject outside outer 12mm ring AND empty clear glass gaps (44<r<54 and 58<r<75) */
            if (r2_sq > 25000u ||
                (r2_sq > 7744u && r2_sq < 11664u) ||
                (r2_sq > 13456u && r2_sq < 22500u)) {
                row[x] = 0u;
                continue;
            }

            /* === FAST PATH: Strictly inside optical magnifier circle (r < 40, r2_sq < 6400) === */
            if (r2_sq < 6400u) {
                uint32_t px = 0u;
                if (has_lv) {
                    int32_t sx_q4 = lv_cx_q4 + ((dx2 * step_q8) >> 5);
                    uint32_t r, g, b;
                    sp_sample_nv12(lv_y, lv_uv, sx_q4, sy_q4, &r, &g, &b);
                    px = sp_rgba(r, g, b, 255u);
                    /* Measure contrast on the source, before interpolation. */
                    if (peak && sx_q4 >= 16 && sy_q4 >= 16 &&
                        sx_q4 < ((int32_t)ZF_SP_LV_CROP_W - 1) * 16 &&
                        sy_q4 < ((int32_t)ZF_SP_LV_CROP_H - 1) * 16) {
                        int32_t w = (int32_t)ZF_SP_LV_CROP_W;
                        const uint8_t *q = lv_y + (sy_q4 >> 4) * w + (sx_q4 >> 4);
                        int32_t grad = sp_iabs(q[1] - q[-1]) + sp_iabs(q[w] - q[-w]);
                        if (grad >= (peak == 2u ? 36 : 68))
                            px = sp_blend_over(px, 255u, 45u, 20u, 180u);
                    }
                }
                /* Tiny K2 horizon ticks ONLY near outer rim (32 < |dx| < 40) so center stays 100% clear! */
                if (abs_dy < 12 && r2_sq > 4096u) {
                    uint32_t a_tick = (uint32_t)(12 - abs_dy) * 12u;
                    px = sp_blend_over(px, 16u, 18u, 22u, a_tick > 140u ? 140u : a_tick);
                }
                row[x] = px;
                continue;
            }

            /* === EDGE BANDS ONLY (~2,000 px): Subpixel anti-aliased optical rings === */
            const int32_t r_q4 = (int32_t)sp_isqrt(r2_sq << 6);
            uint32_t px = 0u;

            if (r2_sq <= 7744u) {
                /* Loupe circle edge & dark glass bevel (R_LOUPE = 42 px) */
                if (has_lv && r_q4 < R_LOUPE + 8) {
                    int32_t cov = R_LOUPE + 8 - r_q4;
                    uint32_t mask = cov >= 16 ? 255u : (cov <= 0 ? 0u : (uint32_t)cov * 16u);
                    if (mask > 0u) {
                        int32_t sx_q4 = lv_cx_q4 + ((dx2 * step_q8) >> 5);
                        uint32_t r, g, b;
                        sp_sample_nv12(lv_y, lv_uv, sx_q4, sy_q4, &r, &g, &b);
                        px = sp_rgba(r, g, b, mask);
                    }
                }
                int32_t d = sp_iabs(r_q4 - R_LOUPE);
                if (d < 22) {
                    uint32_t a_hi = (uint32_t)(22 - d) * 4u;
                    px = sp_blend_over(px, 232u, 234u, 236u, a_hi > 70u ? 70u : a_hi);
                }
                if (d < 15) {
                    uint32_t a_rim = (uint32_t)(15 - d) * 14u;
                    px = sp_blend_over(px, 12u, 14u, 18u, a_rim > 195u ? 195u : a_rim);
                }
                row[x] = px;
                continue;
            }

            if (r2_sq <= 13456u) {
                /* Neutral rim. The stock rangefinder can toggle near focus. */
                int32_t d = sp_iabs(r_q4 - R_MID);
                if (d < 16) {
                    uint32_t a = (uint32_t)(16 - d) * 10u;
                    px = sp_blend_over(px, 16u, 18u, 22u, a > 150u ? 150u : a);
                }
                row[x] = px;
                continue;
            }

            /* Outer 12mm laser-etched matte black metering ring (R_12MM = 77 px) */
            {
                int32_t d = sp_iabs(r_q4 - R_12MM);
                if (d < 22) {
                    uint32_t a_hi = (uint32_t)(22 - d) * 3u;
                    px = sp_blend_over(px, 228u, 230u, 232u, a_hi > 55u ? 55u : a_hi);
                }
                if (d < 13) {
                    uint32_t a_etch = (uint32_t)(13 - d) * 15u;
                    px = sp_blend_over(px, 16u, 18u, 20u, a_etch > 175u ? 175u : a_etch);
                }
                row[x] = px;
            }
        }
    }
}

/* Mode 2: Classic Nikon FM2/F3 Type K2 Split-Prism + Microprism (100% transparent microprism when in focus!) */
static __attribute__((noinline)) void sp_render_k2_screen(
    uint32_t *rgba,
    const uint8_t *lv_y, const uint8_t *lv_uv,
    int32_t lv_cx, int32_t lv_cy,
    int32_t step_q8,
    int32_t shift_q4, uint32_t blur_level,
    uint32_t in_focus, uint32_t valid)
{
    const int32_t W = (int32_t)ZF_SP_RETICLE_W;
    const int32_t H = (int32_t)ZF_SP_RETICLE_H;
    const int32_t cx2 = W - 1, cy2 = H - 1;

    if (shift_q4 > 256) shift_q4 = 256;
    if (shift_q4 < -256) shift_q4 = -256;
    if (in_focus) { shift_q4 = 0; blur_level = 0u; }

    const int32_t R_SPLIT = 32 * 16;
    const int32_t R_MICRO = 52 * 16;
    const int32_t R_12MM  = 77 * 16;

    /* Microprism is 100% TRANSPARENT when in focus or blur_level <= 24! */
    int32_t prism_d = (!in_focus && blur_level > 24u) ? (int32_t)(((blur_level - 20u) * 5u + 117u) / 235u) : 0;
    if (!in_focus && blur_level > 28u && prism_d < 1) prism_d = 1;

    const int has_lv = (lv_y != 0 && lv_uv != 0);
    const int32_t lv_cx_q4 = lv_cx << 4;
    const int32_t lv_cy_q4 = lv_cy << 4;

    for (int32_t y = 0; y < H; ++y) {
        const int32_t dy2 = 2 * y - cy2;
        const int32_t dy_q4 = dy2 * 8;
        const int32_t abs_dy = sp_iabs(dy_q4);
        const int32_t dy2_sq = dy2 * dy2;
        const int32_t sy_q4 = lv_cy_q4 + ((dy2 * step_q8) >> 5);
        uint32_t *row = rgba + (uint32_t)y * ZF_SP_RETICLE_W;

        for (int32_t x = 0; x < W; ++x) {
            const int32_t dx2 = 2 * x - cx2;
            const uint32_t r2_sq = (uint32_t)(dx2 * dx2 + dy2_sq);

            if (r2_sq > 25000u || (r2_sq > 11664u && r2_sq < 22500u)) {
                row[x] = 0u;
                continue;
            }

            uint32_t px = 0u;

            /* Fast path A: Inside split-image circle (r < 30) */
            if (r2_sq < 3600u) {
                if (has_lv) {
                    int32_t sx_q4 = lv_cx_q4 + ((dx2 * step_q8) >> 5) + (dy_q4 < 0 ? shift_q4 : -shift_q4);
                    uint32_t r, g, b;
                    sp_sample_nv12(lv_y, lv_uv, sx_q4, sy_q4, &r, &g, &b);
                    if (!in_focus && valid && sp_iabs(shift_q4) > 8) {
                        int32_t tint = (dy_q4 < 0) ? 3 : -4;
                        r = sp_clamp8((int32_t)r + tint);
                        g = sp_clamp8((int32_t)g + tint);
                        b = sp_clamp8((int32_t)b + tint);
                    }
                    px = sp_rgba(r, g, b, 255u);
                }
                if (abs_dy < 14) {
                    uint32_t a_seam = (uint32_t)(14 - abs_dy) * 11u;
                    px = sp_blend_over(px, 14u, 15u, 18u, a_seam > 155u ? 155u : a_seam);
                }
                row[x] = px;
                continue;
            }

            /* Fast path B: Microprism collar (34 < r < 50) — 100% transparent when in_focus or prism_d == 0! */
            if (r2_sq > 4624u && r2_sq < 10000u) {
                if (!in_focus && prism_d > 0 && has_lv) {
                    int32_t u = (x + y) & 3;
                    int32_t v = (x - y + 512) & 3;
                    int32_t facet_bright = ((u < 2) ^ (v < 2));
                    int32_t ox = (u < 2) ? prism_d : -prism_d;
                    int32_t oy = (v < 2) ? prism_d : -prism_d;
                    if (facet_bright) { int32_t t = ox; ox = -oy; oy = t; }
                    int32_t sx_q4 = lv_cx_q4 + ((dx2 * step_q8) >> 5) + (ox * 16);
                    uint32_t r, g, b;
                    sp_sample_nv12(lv_y, lv_uv, sx_q4, sy_q4 + (oy * 16), &r, &g, &b);
                    int32_t shade = (int32_t)(((blur_level - 20u) * 20u) >> 8);
                    if (!facet_bright) shade = -shade;
                    px = sp_rgba(sp_clamp8((int32_t)r + shade),
                                 sp_clamp8((int32_t)g + shade),
                                 sp_clamp8((int32_t)b + shade), 255u);
                }
                /* When in_focus or prism_d == 0: px stays 0u -> 100% crystal-clear transparent glass! */
                row[x] = px;
                continue;
            }

            /* Edge bands */
            const int32_t r_q4 = (int32_t)sp_isqrt(r2_sq << 6);

            if (r2_sq <= 4624u) {
                if (r_q4 < R_SPLIT + 8) {
                    int32_t cov = R_SPLIT + 8 - r_q4;
                    uint32_t mask = cov >= 16 ? 255u : (cov <= 0 ? 0u : (uint32_t)cov * 16u);
                    if (has_lv && mask > 0u) {
                        int32_t sx_q4 = lv_cx_q4 + ((dx2 * step_q8) >> 5) + (dy_q4 < 0 ? shift_q4 : -shift_q4);
                        uint32_t r, g, b;
                        sp_sample_nv12(lv_y, lv_uv, sx_q4, sy_q4, &r, &g, &b);
                        px = sp_rgba(r, g, b, mask);
                    }
                    if (abs_dy < 14 && r_q4 < R_SPLIT - 4) {
                        uint32_t a_seam = (uint32_t)(14 - abs_dy) * 11u;
                        px = sp_blend_over(px, 14u, 15u, 18u, a_seam > 155u ? 155u : a_seam);
                    }
                }
                if (r_q4 >= R_SPLIT - 8 && !in_focus && prism_d > 0 && has_lv) {
                    int32_t cov = r_q4 - (R_SPLIT - 8);
                    uint32_t mask = cov >= 16 ? 255u : (cov <= 0 ? 0u : (uint32_t)cov * 16u);
                    if (mask > 0u) {
                        int32_t u = (x + y) & 3, v = (x - y + 512) & 3;
                        int32_t fb = ((u < 2) ^ (v < 2));
                        int32_t ox = (u < 2) ? prism_d : -prism_d, oy = (v < 2) ? prism_d : -prism_d;
                        if (fb) { int32_t t = ox; ox = -oy; oy = t; }
                        int32_t sx_q4 = lv_cx_q4 + ((dx2 * step_q8) >> 5) + (ox * 16);
                        uint32_t r, g, b;
                        sp_sample_nv12(lv_y, lv_uv, sx_q4, sy_q4 + (oy * 16), &r, &g, &b);
                        px = sp_blend_over(px, r, g, b, mask);
                    }
                }
                int32_t d = sp_iabs(r_q4 - R_SPLIT);
                if (d < 18) {
                    uint32_t a = (uint32_t)(18 - d) * 11u;
                    px = sp_blend_over(px, 12u, 14u, 18u, a > 180u ? 180u : a);
                }
                row[x] = px;
                continue;
            }

            if (r2_sq <= 11664u) {
                if (r_q4 < R_MICRO + 8 && !in_focus && prism_d > 0 && has_lv) {
                    int32_t cov = (R_MICRO + 8) - r_q4;
                    uint32_t mask = cov >= 16 ? 255u : (cov <= 0 ? 0u : (uint32_t)cov * 16u);
                    if (mask > 0u) {
                        int32_t u = (x + y) & 3, v = (x - y + 512) & 3;
                        int32_t fb = ((u < 2) ^ (v < 2));
                        int32_t ox = (u < 2) ? prism_d : -prism_d, oy = (v < 2) ? prism_d : -prism_d;
                        if (fb) { int32_t t = ox; ox = -oy; oy = t; }
                        int32_t sx_q4 = lv_cx_q4 + ((dx2 * step_q8) >> 5) + (ox * 16);
                        uint32_t r, g, b;
                        sp_sample_nv12(lv_y, lv_uv, sx_q4, sy_q4 + (oy * 16), &r, &g, &b);
                        px = sp_rgba(r, g, b, mask);
                    }
                }
                int32_t d = sp_iabs(r_q4 - R_MICRO);
                if (in_focus) {
                    if (d < 22) {
                        uint32_t a_dark = (uint32_t)(22 - d) * 7u;
                        px = sp_blend_over(px, 8u, 20u, 12u, a_dark > 130u ? 130u : a_dark);
                    }
                    if (d < 13) {
                        uint32_t a_grn = (uint32_t)(13 - d) * 19u;
                        px = sp_blend_over(px, 64u, 242u, 128u, a_grn > 235u ? 235u : a_grn);
                    }
                } else if (d < 18) {
                    uint32_t a = (uint32_t)(18 - d) * 10u;
                    px = sp_blend_over(px, 16u, 18u, 22u, a > 165u ? 165u : a);
                }
                row[x] = px;
                continue;
            }

            {
                int32_t d = sp_iabs(r_q4 - R_12MM);
                if (d < 22) {
                    uint32_t a_hi = (uint32_t)(22 - d) * 3u;
                    px = sp_blend_over(px, 228u, 230u, 232u, a_hi > 55u ? 55u : a_hi);
                }
                if (d < 13) {
                    uint32_t a_etch = (uint32_t)(13 - d) * 15u;
                    px = sp_blend_over(px, 16u, 18u, 20u, a_etch > 175u ? 175u : a_etch);
                }
                row[x] = px;
            }
        }
    }
}

/* Flat relocation-free 5x7 uppercase/digits/symbols bitmap font for telemetry HUD */
static inline uint8_t sp_font_row(char c, uint32_t r) {
    static const uint8_t glyphs[38 * 7] = {
        0x0e,0x11,0x13,0x15,0x19,0x11,0x0e,  0x04,0x0c,0x04,0x04,0x04,0x04,0x0e,
        0x0e,0x11,0x01,0x06,0x08,0x10,0x1f,  0x1e,0x01,0x01,0x0e,0x01,0x01,0x1e,
        0x02,0x06,0x0a,0x12,0x1f,0x02,0x02,  0x1f,0x10,0x1e,0x01,0x01,0x11,0x0e,
        0x06,0x08,0x10,0x1e,0x11,0x11,0x0e,  0x1f,0x01,0x02,0x04,0x08,0x08,0x08,
        0x0e,0x11,0x11,0x0e,0x11,0x11,0x0e,  0x0e,0x11,0x11,0x0f,0x01,0x02,0x0c,
        0x0e,0x11,0x11,0x1f,0x11,0x11,0x11,  0x1e,0x11,0x11,0x1e,0x11,0x11,0x1e,
        0x0e,0x11,0x10,0x10,0x10,0x11,0x0e,  0x1c,0x12,0x11,0x11,0x11,0x12,0x1c,
        0x1f,0x10,0x10,0x1e,0x10,0x10,0x1f,  0x1f,0x10,0x10,0x1e,0x10,0x10,0x10,
        0x0e,0x11,0x10,0x17,0x11,0x11,0x0f,  0x11,0x11,0x11,0x1f,0x11,0x11,0x11,
        0x0e,0x04,0x04,0x04,0x04,0x04,0x0e,
        0x11,0x12,0x14,0x18,0x14,0x12,0x11,  0x10,0x10,0x10,0x10,0x10,0x10,0x1f,
        0x11,0x1b,0x15,0x15,0x11,0x11,0x11,  0x11,0x19,0x15,0x13,0x11,0x11,0x11,
        0x0e,0x11,0x11,0x11,0x11,0x11,0x0e,  0x1e,0x11,0x11,0x1e,0x10,0x10,0x10,
        0x1e,0x11,0x11,0x1e,0x14,0x12,0x11,  0x0f,0x10,0x10,0x0e,0x01,0x01,0x1e,
        0x1f,0x04,0x04,0x04,0x04,0x04,0x04,  0x11,0x11,0x11,0x11,0x11,0x11,0x0e,
        0x11,0x11,0x11,0x11,0x11,0x0a,0x04,  0x11,0x11,0x0a,0x04,0x0a,0x11,0x11,
        0x11,0x11,0x0a,0x04,0x04,0x04,0x04,
        0x00,0x04,0x04,0x1f,0x04,0x04,0x00,  0x00,0x00,0x00,0x1f,0x00,0x00,0x00,
        0x00,0x04,0x04,0x00,0x04,0x04,0x00,  0x00,0x00,0x00,0x00,0x04,0x04,0x08,
        0x00,0x00,0x00,0x00,0x00,0x0c,0x0c,  0x01,0x02,0x02,0x04,0x08,0x08,0x10,
    };
    if (r >= 7u) return 0u;
    int32_t idx = -1;
    if (c >= '0' && c <= '9') idx = c - '0';
    else if (c >= 'A' && c <= 'I') idx = 10 + (c - 'A');
    else if (c >= 'K' && c <= 'P') idx = 19 + (c - 'K');
    else if (c >= 'R' && c <= 'V') idx = 25 + (c - 'R');
    else if (c == 'X') idx = 30;
    else if (c == 'Y') idx = 31;
    else if (c == '+') idx = 32;
    else if (c == '-') idx = 33;
    else if (c == ':') idx = 34;
    else if (c == ',') idx = 35;
    else if (c == '.') idx = 36;
    else if (c == '/') idx = 37;
    return idx >= 0 ? glyphs[(uint32_t)idx * 7u + r] : 0u;
}

static __attribute__((unused)) void sp_render_hud(uint32_t *rgba, const char *text, uint32_t in_focus) {
    const uint32_t bg = sp_rgba(12u, 14u, 18u, 184u);
    const uint32_t border = in_focus ? sp_rgba(64u, 240u, 128u, 220u) : sp_rgba(180u, 185u, 190u, 150u);
    const uint32_t fg = in_focus ? sp_rgba(96u, 255u, 144u, 255u) : sp_rgba(244u, 244u, 240u, 255u);

    for (uint32_t y = 0u; y < ZF_SP_HUD_H; ++y) {
        for (uint32_t x = 0u; x < ZF_SP_HUD_W; ++x) {
            uint32_t is_edge = (y == 0u || y + 1u == ZF_SP_HUD_H || x == 0u || x + 1u == ZF_SP_HUD_W);
            rgba[y * ZF_SP_HUD_W + x] = is_edge ? border : bg;
        }
    }

    uint32_t cx = 6u;
    for (uint32_t i = 0u; text && text[i] && cx + 6u < ZF_SP_HUD_W; ++i) {
        char ch = text[i];
        if (ch >= 'a' && ch <= 'z') ch = (char)(ch - 'a' + 'A');
        for (uint32_t r = 0u; r < 7u; ++r) {
            uint8_t bits = sp_font_row(ch, r);
            uint32_t py = 4u + r;
            for (uint32_t col = 0u; col < 5u; ++col) {
                if (bits & (1u << (4u - col))) rgba[py * ZF_SP_HUD_W + cx + col] = fg;
            }
        }
        cx += 6u;
    }
}

#endif /* ZF_SPLITPRISM_RENDER_ART_H */
