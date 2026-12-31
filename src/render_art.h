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

/* Reject low-contrast samples without deriving split direction from texture. */
static __attribute__((noinline)) uint32_t sp_edge_energy(
    const uint8_t *lv_y, int32_t lv_cx, int32_t lv_cy)
{
    int32_t x0 = lv_cx - 28;
    int32_t y0 = lv_cy - 28;
    if (x0 < 3) x0 = 3;
    if (y0 < 3) y0 = 3;
    if (x0 > (int32_t)ZF_SP_LV_CROP_W - 60) x0 = (int32_t)ZF_SP_LV_CROP_W - 60;
    if (y0 > (int32_t)ZF_SP_LV_CROP_H - 60) y0 = (int32_t)ZF_SP_LV_CROP_H - 60;

    uint32_t lf_sum = 0u, samples = 0u;
    for (int32_t dy = 0; dy < 56; dy += 2) {
        const uint8_t *row   = lv_y + (uint32_t)(y0 + dy) * ZF_SP_LV_CROP_W;
        const uint8_t *rowm2 = lv_y + (uint32_t)(y0 + dy - 2) * ZF_SP_LV_CROP_W;
        const uint8_t *rowp2 = lv_y + (uint32_t)(y0 + dy + 2) * ZF_SP_LV_CROP_W;
        for (int32_t dx = 0; dx < 56; dx += 2) {
            int32_t x = x0 + dx;
            uint32_t lf = (uint32_t)(sp_iabs((int32_t)row[x + 2] - (int32_t)row[x - 2]) +
                                     sp_iabs((int32_t)rowp2[x] - (int32_t)rowm2[x]));
            lf_sum += lf; ++samples;
        }
    }
    uint32_t energy = samples ? (lf_sum / samples) : 0u;
    return energy > 255u ? 255u : energy;
}

#if SP_LAB == 3
/* Catmull-Rom interpolation in Q4, bounded by the active pair. */
static int sp_curve(int a,int b,int c,int d,int f) {
    int delta=(c-a)*256+f*((2*a-5*b+4*c-d)*16+f*(3*(b-c)+d-a));
    int v=b+((f*delta+4096)>>13);
    int lo=b<c?b:c, hi=b<c?c:b;
    return v<lo?lo:v>hi?hi:v;
}
static __attribute__((noinline)) int sp_detail_y(const uint8_t *p,int fx,int fy) {
    int row[4];
    for(int i=0;i<4;i++){
        const uint8_t *q=p+(i-1)*(int)ZF_SP_LV_CROP_W;
        row[i]=sp_curve(q[-1],q[0],q[1],q[2],fx);
    }
    return sp_curve(row[0],row[1],row[2],row[3],fy);
}
#endif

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

#if SP_LAB == 3
    if(x0>0 && y0>0 && x0+2<(int)ZF_SP_LV_CROP_W && y0+2<(int)ZF_SP_LV_CROP_H)
        vy=sp_detail_y(r0+x0,fx,fy);
#endif
    const uint8_t *uvrow = lv_uv + ((uint32_t)y0 >> 1) * ZF_SP_LV_CROP_W;
    int32_t u0_idx = x0 & ~1;
    int32_t vu = (int32_t)uvrow[u0_idx] - 128;
    int32_t vv = (int32_t)uvrow[u0_idx + 1] - 128;

    *out_r = sp_clamp8(vy + ((359 * vv + 128) >> 8));
    *out_g = sp_clamp8(vy - ((88 * vu + 183 * vv + 128) >> 8));
    *out_b = sp_clamp8(vy + ((454 * vu + 128) >> 8));
}

/* The high color byte caps opacity. Pack the radius and slope into
 * one argument so every etched edge shares the same falloff calculation. */
static __attribute__((noinline)) uint32_t sp_rim(uint32_t px, int d, uint32_t curve, uint32_t color) {
    int width=(int)(curve>>8);
    if (d>=width) return px;
    uint32_t alpha=(width-d)*(curve&255u), cap=color>>24;
    return sp_blend_over(px,color&255u,(color>>8)&255u,(color>>16)&255u,alpha>cap?cap:alpha);
}
#define SP_RIM(d,w,k,r,g,b,a) sp_rim(px,d,((w)<<8)|(k),sp_rgba(r,g,b,a))

static __attribute__((noinline)) uint32_t sp_outer_ring(int32_t r_q4) {
    uint32_t px=0;
    const int32_t R_12MM=77*16;
    int32_t d = sp_iabs(r_q4 - R_12MM);
    px = SP_RIM(d,22,3,228,230,232,55);
    px = SP_RIM(d,13,15,16,18,20,175);
    return px;
}

/* Neutral loupe rim. Reuse only if the previous render into this
 * buffer was also a loupe. The moving image remains inside radius 43. */
static __attribute__((noinline)) void sp_render_k2_loupe(
    uint32_t *rgba,
    const uint8_t *lv_y, const uint8_t *lv_uv,
    int32_t lv_cx, int32_t lv_cy,
    int32_t step_q8, uint32_t reuse_rings, uint32_t peak, uint32_t green)
{
    const int32_t W = (int32_t)ZF_SP_RETICLE_W;
    const int32_t H = (int32_t)ZF_SP_RETICLE_H;
    const int32_t cx2 = W - 1, cy2 = H - 1;
#if SP_LAB == 4
    /* A single glass disc with no split, extra rings or texture. */
    (void)reuse_rings;
    for(int y=0;y<H;y++) for(int x=0;x<W;x++){
        int dx=2*x-cx2,dy=2*y-cy2,d2=dx*dx+dy*dy;
        uint32_t pixel=0;
        if(d2<152*152 && lv_y && lv_uv){
            uint32_t r,g,b;
            int sx=lv_cx*16+((dx*step_q8)>>5),sy=lv_cy*16+((dy*step_q8)>>5);
            sp_sample_nv12(lv_y,lv_uv,sx,sy,&r,&g,&b);
            pixel=sp_rgba(r,g,b,255);
            if(peak && sx>=16 && sy>=16 && sx<159*16 && sy<127*16){
                const uint8_t *q=lv_y+(sy>>4)*160+(sx>>4);
                if(sp_iabs(q[1]-q[-1])+sp_iabs(q[160]-q[-160])>=(peak==2?36:68))
                    pixel=sp_blend_over(pixel,255,45,20,180);
            }
        } else if(d2>=152*152 && d2<156*156){
            pixel=green?sp_rgba(42,244,96,245):sp_rgba(32,32,32,200);
        }
        rgba[y*W+x]=pixel;
    }
    return;
#endif
    const int32_t R_LOUPE = 42 * 16;   /* Generous optical magnifier lens circle (diam 84 px) */
    const int32_t R_MID   = 56 * 16;   /* Classic K2 middle etched ring (completely clear glass inside!) */

    const int has_lv = (lv_y != 0 && lv_uv != 0);
    const int32_t lv_cx_q4 = lv_cx << 4;
    const int32_t lv_cy_q4 = lv_cy << 4;

    /* Only the inner disc changes between loupe frames. The rings are
       kept in our own RGBA image, never accumulated on the GUI surface. */
#ifdef SP_MAIN
    const int bubble=(reuse_rings&2u)!=0;
#else
    const int bubble=0;
#endif
    int32_t inset = reuse_rings==1u ? 36 : 0;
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
            /* Edge coverage in squared diameter units. In each one-pixel
               transition, linearise r*r around the ideal boundary. */
            uint32_t rim=green ? sp_rgba(42,244,96,245) : sp_rgba(32,32,32,200);
            if (bubble && r2_sq>=153u*153u) {
                uint32_t a=r2_sq>=157u*157u ? 0u : r2_sq<=155u*155u ? 256u :
                    (157u*157u-r2_sq)*256u/624u;
                row[x]=a ? (rim&0xffffffu)|(((rim>>24)*a>>8)<<24) : 0;
                continue;
            }
            if (!bubble && (r2_sq > 25000u ||
                (r2_sq > 7744u && r2_sq < 11664u) ||
                (r2_sq > 13456u && r2_sq < 22500u))) {
                row[x] = 0u;
                continue;
            }

            /* === FAST PATH: Strictly inside optical magnifier circle (r < 40, r2_sq < 6400) === */
            if (bubble || r2_sq < 6400u) {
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
                if (bubble && r2_sq>151u*151u) {
                    uint32_t f=(r2_sq-151u*151u)*256u/608u;
                    uint32_t rb=0xff00ffu, inv=256u-f;
                    px=((((px&rb)*inv+(rim&rb)*f)>>8)&rb) |
                       ((((px>>8)&rb)*inv+((rim>>8)&rb)*f)&~rb);
                }
                /* Tiny K2 horizon ticks ONLY near outer rim (32 < |dx| < 40) so center stays 100% clear! */
                if (!bubble && abs_dy < 12 && r2_sq > 4096u) {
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
                px = SP_RIM(d,22,4,232,234,236,70);
                px = SP_RIM(d,15,14,12,14,18,195);
                /* The inner rim is regenerated even with cached outer rings. */
                if (green && d<19) {
                    uint32_t alpha=(uint32_t)(19-d)*22u;
                    px=sp_blend_over(px,42u,244u,96u,alpha>245u ? 245u : alpha);
                }
                row[x] = px;
                continue;
            }

            if (r2_sq <= 13456u) {
                /* Neutral rim. The stock rangefinder can toggle near focus. */
                int32_t d = sp_iabs(r_q4 - R_MID);
                px = SP_RIM(d,16,10,16,18,22,150);
                row[x] = px;
                continue;
            }

            /* Outer 12mm laser-etched matte black metering ring (R_12MM = 77 px) */
            row[x] = sp_outer_ring(r_q4);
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
                    /* Equal signs already give oy=ox. For opposite signs the
                     * original rotation (-oy,ox) also gives (ox,ox). */
                    int32_t oy = ox;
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
                        int32_t ox = ((x + y) & 2) ? -prism_d : prism_d, oy = ox;
                        int32_t sx_q4 = lv_cx_q4 + ((dx2 * step_q8) >> 5) + (ox * 16);
                        uint32_t r, g, b;
                        sp_sample_nv12(lv_y, lv_uv, sx_q4, sy_q4 + (oy * 16), &r, &g, &b);
                        px = sp_blend_over(px, r, g, b, mask);
                    }
                }
                int32_t d = sp_iabs(r_q4 - R_SPLIT);
                px = SP_RIM(d,18,11,12,14,18,180);
                row[x] = px;
                continue;
            }

            if (r2_sq <= 11664u) {
                if (r_q4 < R_MICRO + 8 && !in_focus && prism_d > 0 && has_lv) {
                    int32_t cov = (R_MICRO + 8) - r_q4;
                    uint32_t mask = cov >= 16 ? 255u : (cov <= 0 ? 0u : (uint32_t)cov * 16u);
                    if (mask > 0u) {
                        int32_t ox = ((x + y) & 2) ? -prism_d : prism_d, oy = ox;
                        int32_t sx_q4 = lv_cx_q4 + ((dx2 * step_q8) >> 5) + (ox * 16);
                        uint32_t r, g, b;
                        sp_sample_nv12(lv_y, lv_uv, sx_q4, sy_q4 + (oy * 16), &r, &g, &b);
                        px = sp_rgba(r, g, b, mask);
                    }
                }
                int32_t d = sp_iabs(r_q4 - R_MICRO);
                if (in_focus) {
                    px = SP_RIM(d,22,7,8,20,12,130);
                    px = SP_RIM(d,13,19,64,242,128,235);
                } else px = SP_RIM(d,18,10,16,18,22,165);
                row[x] = px;
                continue;
            }

            row[x] = sp_outer_ring(r_q4);
        }
    }
}

#undef SP_RIM

/* Flat relocation-free 5x7 uppercase/digits/symbols bitmap font for telemetry HUD */
static inline uint8_t sp_font_row(char c, uint32_t r) {
    static const uint8_t glyphs[] = {
        0x0e,0x11,0x13,0x15,0x19,0x11,0x0e,  0x04,0x0c,0x04,0x04,0x04,0x04,0x0e,
        0x0e,0x11,0x01,0x06,0x08,0x10,0x1f,  0x1e,0x01,0x01,0x0e,0x01,0x01,0x1e,
        0x02,0x06,0x0a,0x12,0x1f,0x02,0x02,  0x1f,0x10,0x1e,0x01,0x01,0x11,0x0e,
        0x06,0x08,0x10,0x1e,0x11,0x11,0x0e,  0x1f,0x01,0x02,0x04,0x08,0x08,0x08,
        0x0e,0x11,0x11,0x0e,0x11,0x11,0x0e,  0x0e,0x11,0x11,0x0f,0x01,0x02,0x0c,
#ifdef SP_MAIN
        0,0,0,31,0,0,0, 1,2,2,4,8,8,16
    };
    if (c==' ') return 0;
    unsigned idx=c=='-' ? 10u : c=='/' ? 11u : (unsigned)(c-'0');
    return idx<12 && r<7 ? glyphs[idx*7+r] : 0;
#else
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
#endif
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
