/* Host verification & photorealistic visual preview for Nikon K2 v2 optical split-prism + microprism.
 * Generates a realistic synthetic NV12 scene (vertical architectural pillar, window mullions, brick/wood
 * texture) and renders Side-by-Side: [Out-of-Focus Split & Microprism Shatter] vs [In-Focus Lock].
 */
#include <stdio.h>
#include <assert.h>
#include <stdlib.h>
#include <stdint.h>
#include "../src/render_art.h"

/* Synthesize a crisp architectural / street scene pixel (RGB888) at (x, y) in a 320x240 frame */
static void synth_scene_rgb(int x, int y, uint8_t *r, uint8_t *g, uint8_t *b) {
    /* Soft sky gradient background */
    int rv = 155 + (y / 4), gv = 180 + (y / 5), bv = 215 + (y / 8);
    if (rv > 235) rv = 235; if (gv > 240) gv = 240; if (bv > 248) bv = 248;

    /* Dark vertical historic building pillar right through the center (x = 148..172) */
    if (x >= 146 && x <= 174) {
        int shade = (x < 152) ? -25 : (x > 168 ? 18 : 0);
        int brick = (((y / 10) + ((x / 12) & 1)) & 1) ? 8 : -8;
        rv = 78 + shade + brick;
        gv = 68 + shade + brick;
        bv = 62 + shade + brick;
        /* Bright stone trim line along x = 160 */
        if (x >= 158 && x <= 162) { rv = 228; gv = 220; bv = 205; }
    }
    /* Secondary dark iron pole at x = 112..118 and x = 202..208 (tests microprism collar!) */
    if ((x >= 112 && x <= 118) || (x >= 202 && x <= 208)) {
        rv = 42; gv = 46; bv = 52;
    }
    /* Diagonal wire / roof overhang crossing upper half */
    int d = (y - 75) - ((x - 160) / 3);
    if (d >= -3 && d <= 3) {
        rv = 36; gv = 38; bv = 42;
    }
    /* Horizontal window sill at y = 146..152 */
    if (y >= 146 && y <= 152) {
        rv = 105; gv = 95; bv = 88;
    }
    *r = (uint8_t)sp_clamp8(rv);
    *g = (uint8_t)sp_clamp8(gv);
    *b = (uint8_t)sp_clamp8(bv);
}

static void fill_nv12_crop(uint8_t *lv_y, uint8_t *lv_uv, int cx, int cy) {
    int x0 = cx - (int)(ZF_SP_LV_CROP_W / 2u);
    int y0 = cy - (int)(ZF_SP_LV_CROP_H / 2u);
    for (int y = 0; y < (int)ZF_SP_LV_CROP_H; ++y) {
        for (int x = 0; x < (int)ZF_SP_LV_CROP_W; ++x) {
            uint8_t r, g, b;
            synth_scene_rgb(x0 + x, y0 + y, &r, &g, &b);
            int vy = ((77 * r + 150 * g + 29 * b + 128) >> 8);
            lv_y[y * (int)ZF_SP_LV_CROP_W + x] = (uint8_t)sp_clamp8(vy);
            if ((y & 1) == 0 && (x & 1) == 0) {
                int vu = ((-43 * r - 85 * g + 128 * b + 128) >> 8) + 128;
                int vv = ((128 * r - 107 * g - 21 * b + 128) >> 8) + 128;
                lv_uv[(y / 2) * (int)ZF_SP_LV_CROP_W + x]     = (uint8_t)sp_clamp8(vu);
                lv_uv[(y / 2) * (int)ZF_SP_LV_CROP_W + x + 1] = (uint8_t)sp_clamp8(vv);
            }
        }
    }
}

static void write_panel(FILE *f, const uint32_t *ret_oof, const uint32_t *ret_in) {
    const int PW = 320, PH = 240, GAP = 12;
    const int W = PW * 2 + GAP, H = PH;
    fprintf(f, "P6\n%d %d\n255\n", W, H);
    for (int y = 0; y < H; ++y) {
        for (int x = 0; x < W; ++x) {
            if (x >= PW && x < PW + GAP) {
                uint8_t sep[3] = { 20, 20, 22 };
                fwrite(sep, 1, 3, f);
                continue;
            }
            int right = (x >= PW + GAP);
            int lx = right ? (x - PW - GAP) : x;
            uint8_t br, bg, bb;
            synth_scene_rgb(lx, y, &br, &bg, &bb);
            uint32_t out = sp_rgba(br, bg, bb, 255u);

            int rx = lx - (PW - (int)ZF_SP_RETICLE_W) / 2;
            int ry = y  - (PH - (int)ZF_SP_RETICLE_H) / 2;
            if (rx >= 0 && rx < (int)ZF_SP_RETICLE_W && ry >= 0 && ry < (int)ZF_SP_RETICLE_H) {
                const uint32_t *ret = right ? ret_in : ret_oof;
                uint32_t p = ret[ry * (int)ZF_SP_RETICLE_W + rx];
                out = sp_blend_over(out, p & 255u, (p >> 8) & 255u, (p >> 16) & 255u, (p >> 24) & 255u);
            }
            uint8_t rgb[3] = { (uint8_t)(out & 255u), (uint8_t)((out >> 8) & 255u), (uint8_t)((out >> 16) & 255u) };
            fwrite(rgb, 1, 3, f);
        }
    }
}

int main(void) {
    static uint8_t pattern[ZF_SP_LV_Y_BYTES];
    assert(!sp_edge_energy(pattern,0,0));
    for (unsigned j=0;j<sizeof pattern;++j) pattern[j]=(j&4u) ? 255 : 0;
    assert(sp_edge_energy(pattern,159,127)>=8u);
    assert(sp_edge_energy(pattern,80,64)>=8u);
    static uint8_t  lv_y[ZF_SP_LV_Y_BYTES];
    static uint8_t  lv_uv[ZF_SP_LV_UV_BYTES];
    static uint32_t ret_oof[ZF_SP_RETICLE_W * ZF_SP_RETICLE_H];
    static uint32_t ret_in[ZF_SP_RETICLE_W * ZF_SP_RETICLE_H];

    fill_nv12_crop(lv_y, lv_uv, 160, 120);

    /* Left: Out-of-focus (+10 px optical split + active 45-deg microprism shatter) */
    sp_render_k2_screen(ret_oof, lv_y, lv_uv, (int32_t)(ZF_SP_LV_CROP_W / 2u), (int32_t)(ZF_SP_LV_CROP_H / 2u),
                        256, 160, 210u, 0u, 1u);
    /* Right: In-focus lock (0 px seamless split + crystal-clear microprism + subtle emerald hairline) */
    sp_render_k2_screen(ret_in, lv_y, lv_uv, (int32_t)(ZF_SP_LV_CROP_W / 2u), (int32_t)(ZF_SP_LV_CROP_H / 2u),
                        256, 0, 0u, 1u, 1u);

    if (ret_oof[0] != 0u || ret_in[0] != 0u) {
        fprintf(stderr, "FAIL: corner not transparent!\n");
        return 1;
    }

    FILE *f = fopen("build/k2_preview.ppm", "wb");
    if (!f) { perror("fopen"); return 1; }
    write_panel(f, ret_oof, ret_in);
    fclose(f);
    printf("Host K2 optical render test PASS -> build/k2_preview.ppm\n");
    return 0;
}
