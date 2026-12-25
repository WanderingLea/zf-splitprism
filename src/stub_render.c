/* Zf C 3.01 display controller, NV12 sampling and loupe presentation. */
#include <stdint.h>
#include "zf_splitprism_shared.h"
#include "render_art.h"
#include "loupe_geometry.h"

#define ADDR_GUI_BASE                    UINT64_C(0x0a03370000)
#define ADDR_CURRENT_VIEW_PTR            (ADDR_GUI_BASE + 0x49d0u)
#define ADDR_FB_CANVAS_W                 (ADDR_GUI_BASE + 0x2b14u)
#define ADDR_FB_CANVAS_H                 (ADDR_GUI_BASE + 0x2b16u)
#define ADDR_FB_HDMI_BOXES               (ADDR_GUI_BASE + 0x2d48u)
#define ADDR_FB_HDMI_COUNT               (ADDR_GUI_BASE + 0x2de4u)
#define ADDR_FB_MAIN_BOXES               (ADDR_GUI_BASE + 0x2de6u)
#define ADDR_FB_MAIN_COUNT               (ADDR_GUI_BASE + 0x2e84u)
#define ADDR_FB_ORIGIN_X                 (ADDR_GUI_BASE + 0x2f5cu)
#define ADDR_FB_ORIGIN_Y                 (ADDR_GUI_BASE + 0x2f60u)
#define ADDR_GUI_MUTEX                   UINT64_C(0x0a03408b68)

#define ADDR_APPLV_STATE                 UINT64_C(0x0a034593f0)
#define ADDR_APPLV_LAYOUT_MODE           UINT64_C(0x0a02834af8)
#define ADDR_PAGE_STACK_VEC              UINT64_C(0x0a03401c20)

#define ADDR_AF_BASE                     UINT64_C(0x0a03a09b00)
#define ADDR_PDAF_STATE_BASE             UINT64_C(0x0a03929f20)
#define ADDR_PDAF_SEL_DEFOCUS_I32        UINT64_C(0x0a02926308)

#define DISP_UNIT0_BASE                  UINT64_C(0x15480000)
#define DISP_UNIT1_BASE                  UINT64_C(0x15484000)
#define GLOBAL_SURFACE_INDEX             4u
#define SHOOTING_VIEW_ID                 3u
#define PLAYBACK_VIEW_ID                 2u

enum {
    FN_GUI_BIND = 0u, FN_GUI_GET_VIS, FN_GUI_SET_VIS, FN_GUI_DIMS, FN_GUI_SURF_INIT,
    FN_GLOBAL_SURF, FN_GLOBAL_TGT, FN_EVF_DEV, FN_DISP_ACTIVE, FN_TGT_ENABLED, FN_TGT_ENABLE,
    FN_GFX_ACQUIRE, FN_BACKING_RECT, FN_GFX_RELEASE, FN_COMP_SUBMIT, FN_MUTEX_ACQ,
    FN_MUTEX_REL, FN_TRANS_CLEAR, FN_VIEW_ID, FN_VIEW_STATE, FN_PROP_GET,
    FN_FB_DIV_X, FN_FB_DIV_Y,
    FN_VG_CLEAR, FN_VG_GET_ERR, FN_VG_GETFV, FN_VG_GETI, FN_VG_SETFV, FN_VG_SETI,
    FN_VG_CREATE_IMG, FN_VG_DESTROY_IMG, FN_VG_IMG_SUBDATA, FN_VG_DRAW_IMG,
    FN_VG_LOAD_MAT, FN_VG_GET_MAT, FN_MENU_PROG,
};

#ifdef SP_FLOW_TEST
#include "../tests/mock_display.h"
#else
static const uint32_t g_fn_tab[] = {
    0x40329164u, 0x403fb660u, 0x403fb654u, 0x40329194u, 0x4033459cu,
    0x403a129cu, 0x403fac7cu, 0x4039f1f0u, 0x4034006cu, 0x4034b994u, 0x4034b964u,
    0x40328c98u, 0x4034bd24u, 0x40328c9cu, 0x403f9d98u, 0x40d31444u,
    0x40d313f0u, 0x403353a4u, 0x4039ae04u, 0x4039adc0u, 0x40fd93d0u,
    0x403fc5b0u, 0x403fc5f4u,
    0x40252e8cu, 0x402517fcu, 0x40251ae8u, 0x40251a84u, 0x40251908u, 0x402518a8u,
    0x40253d10u, 0x40253e40u, 0x40253f74u, 0x4025449cu,
    0x40252a68u, 0x40252ac0u, 0x403f9d34u,
};
#define CALL(id, sig) ((sig)(uintptr_t)ft[id])

/* Naked reversible hook for 0x403fb220 (w0=dev, w1=plane, x2=ctx, x3=&{sw,sh}, x4=&{l,t,r,b}, w5=color).
 * Uses ONLY caller-saved IP0/IP1 (x16/x17).
 * Atomically snapshots {dev, sw_sh, rect, can_wh (0x0A03372B14), orig_x (0x0A03372F5C), orig_y (0x0A03372F60)}
 * at the exact nanosecond 0x403887cc draws the stock focus box -> ZERO torn/mismatched origin jumps!
 */
__attribute__((section(".text.rect_hook"), naked, used))
void zf_sp_rect_hook(void) {
    __asm__ volatile(
        "ldr  x16, 1f\n"
        "cbz  x16, 2f\n"
        "ldr  x17, 3f\n"            /* 0x403887d0 */
        "cmp  x30, x17\n"
        "b.ne 7f\n"
        "cbz  x3, 8f\n"
        "cbz  x4, 8f\n"
        /* Mark snapshot in progress before changing any fields. */
        "ldr  w17, [x16, #0x04]\n"
        "orr  w17, w17, #1\n"
        "str  w17, [x16, #0x04]\n"
        "dmb  ishst\n"
        "str  w0, [x16, #0x08]\n"   /* hook_dev */
        "ldr  w17, [x3]\n"
        "str  w17, [x16, #0x0c]\n"  /* hook_sw_sh */
        "ldr  x17, [x4]\n"
        "str  x17, [x16, #0x10]\n"  /* hook_rect_u64 */
        "ldr  x17, 9f\n"            /* 0x0A03372B00 */
        "ldr  w17, [x17, #0x14]\n"  /* {can_w, can_h} @ 0x0A03372B14 */
        "str  w17, [x16, #0x18]\n"
        "ldr  x17, 9f\n"
        "ldrh w17, [x17, #0x45c]\n" /* orig_x @ 0x0A03372F5C */
        "strh w17, [x16, #0x1c]\n"
        "ldr  x17, 9f\n"
        "ldrh w17, [x17, #0x460]\n" /* orig_y @ 0x0A03372F60 */
        "strh w17, [x16, #0x1e]\n"
        "dmb  ishst\n"
        "ldr  w17, [x16, #0x04]\n"
        "add  w17, w17, #1\n"
        "str  w17, [x16, #0x04]\n"  /* hook_seq++ */
        "8:\n"
        "ldr  w17, [x16, #0x00]\n"  /* suppress_orig_box */
        "cbz w17, 2f\n"
        "cmp w17, w0\n"
        "b.eq 4f\n"
        "b    2f\n"
        "7:\n"
        "ldr  x17, 5f\n"            /* 0x409ff8fc */
        "cmp  x30, x17\n"
        "b.ne 2f\n"
        "ldr  w17, [x16, #0x00]\n"
        "cbz w17, 2f\n"
        "cmp w17, w0\n"
        "b.ne 2f\n"
        "4:\n"
        "ret\n"
        "2:\n"
        "sub  sp, sp, #0x50\n"
        "ldr  x16, 6f\n"
        "br   x16\n"
        ".balign 8\n"
        ".global zf_sp_hook_shm_slot\n"
        "zf_sp_hook_shm_slot:\n"
        "1: .quad 0\n"
        "3: .quad 0x403887d0\n"
        "5: .quad 0x409ff8fc\n"
        "6: .quad 0x403fb224\n"
        "9: .quad 0x0a03372b00\n"
    );
}

static __attribute__((noinline)) uint64_t at_s1e1r(uint64_t va) {
    uint64_t daif, saved_par, par;
    __asm__ volatile(
        "mrs %0, daif\n"
        "msr daifset, #0xf\n"
        "mrs %1, par_el1\n"
        "at s1e1r, %3\n"
        "isb\n"
        "mrs %2, par_el1\n"
        "msr par_el1, %1\n"
        "msr daif, %0\n"
        : "=&r"(daif), "=&r"(saved_par), "=&r"(par) : "r"(va) : "memory"
    );
    return par;
}

static __attribute__((noinline)) int safe_can_read_dram(uint64_t va, uint32_t bytes) {
    if (va < ZF_SP_DRAM_MIN || !bytes || va > ZF_SP_DRAM_MAX - bytes) return 0;
    uint64_t par = at_s1e1r(va);
    if (par & 1u) return 0;
    uint64_t pa = (par & ZF_SP_PAR_PA_MASK) | (va & UINT64_C(0xfff));
    return pa >= ZF_SP_DRAM_MIN && pa < ZF_SP_DRAM_MAX - bytes;
}

static __attribute__((noinline)) int safe_copy_dram(uint64_t va, void *dst, uint32_t n) {
    if (!safe_can_read_dram(va, n)) return 0;
    const volatile uint8_t *s = (const volatile uint8_t *)(uintptr_t)va;
    uint8_t *d = (uint8_t *)dst;
    for (uint32_t i = 0u; i < n; ++i) d[i] = s[i];
    return 1;
}

#endif

static __attribute__((noinline)) uint32_t u32_to_f32(uint32_t v) {
    if (!v) return 0u;
    uint32_t e = 31u - (uint32_t)__builtin_clz(v);
    return ((127u + e) << 23) | ((v << (23u - e)) & 0x7fffffu);
}

static __attribute__((noinline)) uint32_t ratio_f32(uint32_t n, uint32_t den) {
    int32_t e = (int32_t)__builtin_clz(den) - (int32_t)__builtin_clz(n);
    if (e >= 0 ? (uint64_t)n < ((uint64_t)den << e) : ((uint64_t)n << -e) < den) --e;
    uint64_t v = (uint64_t)n << (23 - e);
    uint64_t q = v / den, r = v % den;
    if (r * 2u > den || (r * 2u == den && (q & 1u))) ++q;
    if (q == (UINT64_C(1) << 24)) { q >>= 1; ++e; }
    return ((uint32_t)(e + 127) << 23) | ((uint32_t)q & 0x7fffffu);
}

static __attribute__((noinline)) uint32_t query_active_dev(const uint32_t *ft) {
    uint32_t evf_dev = CALL(FN_EVF_DEV, uint32_t (*)(void))(); /* 1=LCD, 4=EVF */
    if (evf_dev == 4u) return 4u;
    uint32_t m = CALL(FN_DISP_ACTIVE, uint32_t (*)(void))();
    if (m == 2u) return 2u;
    return 1u;
}

static __attribute__((noinline)) uint64_t query_view(const uint32_t *ft, uint32_t *out_id, uint32_t *out_state) {
    *out_id = UINT32_MAX; *out_state = UINT32_MAX;
    uint64_t view_va = 0u;
    if (!safe_copy_dram(ADDR_CURRENT_VIEW_PTR, &view_va, 8u)) return 0u;
    if ((view_va & 7u) || !safe_can_read_dram(view_va, 0x110u)) return 0u;
    *out_id = CALL(FN_VIEW_ID, uint32_t (*)(void *))((void *)(uintptr_t)view_va);
    *out_state = CALL(FN_VIEW_STATE, uint32_t (*)(void *))((void *)(uintptr_t)view_va);
    return view_va;
}

#include "liveview_gate.h"

static __attribute__((noinline)) uint32_t append_i32(char *d, uint32_t pos, uint32_t cap, int32_t v) {
    uint32_t uv;
    if (v < 0) {
        if (pos + 1u < cap) d[pos++] = '-';
        uv = (uint32_t)(-(v + 1)) + 1u;
    } else {
        uv = (uint32_t)v;
    }
    char tmp[12];
    uint32_t k = 0u;
    do { tmp[k++] = (char)('0' + (uv % 10u)); uv /= 10u; } while (uv && k < sizeof(tmp));
    while (k && pos + 1u < cap) d[pos++] = tmp[--k];
    if (cap) d[pos] = '\0';
    return pos;
}

#ifndef SP_FLOW_TEST
static __attribute__((noinline)) void copy_plane_cached(uint8_t *dst, uint64_t src_base, uint32_t stride,
                                                        uint32_t x0, uint32_t y0, uint32_t rows,
                                                        uint32_t step, uint32_t is_uv) {
    uint32_t span = ZF_SP_LV_CROP_W * step;
    for (uint32_t r = 0u; r < rows; ++r) {
        const uint8_t *src = (const uint8_t *)(uintptr_t)(src_base + (uint64_t)(y0 + r * step) * stride + x0);
        /* A four-byte aligned row can cross one extra cache line. */
        uint32_t first = 64u - (uint32_t)((uintptr_t)src & 63u);
        __asm__ volatile("dc civac, %0" :: "r"(src) : "memory");
        for (uint32_t off = first; off < span; off += 64u)
            __asm__ volatile("dc civac, %0" :: "r"(src + off) : "memory");
    }
    /* Complete the whole plane before the first CPU read, not once per row. */
    __asm__ volatile("dsb sy" ::: "memory");
    for (uint32_t r = 0u; r < rows; ++r) {
        const uint8_t *src = (const uint8_t *)(uintptr_t)(src_base + (uint64_t)(y0 + r * step) * stride + x0);
        uint8_t *d = dst + r * ZF_SP_LV_CROP_W;
        if (step == 1u) {
            const uint32_t *s32 = (const uint32_t *)(const void *)src;
            uint32_t *d32 = (uint32_t *)(void *)d;
            for (uint32_t i = 0u; i < ZF_SP_LV_CROP_W / 4u; ++i) d32[i] = s32[i];
        } else if (!is_uv) {
            for (uint32_t i = 0u; i < ZF_SP_LV_CROP_W; ++i) d[i] = src[i * 2u];
        } else {
            for (uint32_t i = 0u; i < ZF_SP_LV_CROP_W; i += 2u) {
                d[i] = src[i * 2u];
                d[i + 1u] = src[i * 2u + 1u];
            }
        }
    }
}

static __attribute__((noinline)) uint32_t clamp_crop(uint32_t fc, uint32_t max_v, uint32_t crop, uint32_t mask) {
    int32_t v = (int32_t)fc - (int32_t)(crop >> 1);
    if (v < 0) v = 0;
    if (v > (int32_t)(max_v - crop)) v = (int32_t)(max_v - crop);
    return (uint32_t)v & ~mask;
}

/* Read only the same two display descriptors used by the loupe.
 * Dimensions alone do not prove independent streams or optical resolution. */
static __attribute__((noinline)) uint32_t display_size(uint64_t base, uint64_t *source) {
    if (at_s1e1r(base) & 1u) return 0u;
    const volatile uint32_t *r = (const volatile uint32_t *)(uintptr_t)base;
    if ((r[0x100u/4u] & 3u) != 3u || (r[0x200u/4u] & 31u) != 4u) return 0u;
    *source = r[0x210u/4u] | ((uint64_t)(r[0x214u/4u] & 15u) << 32);
    return r[0x208u/4u] & 0x3fffffffu;
}

static __attribute__((noinline)) int sample_liveview_crop(uint8_t *shm, uint32_t cx_q12, uint32_t *screen_y,
                                                          uint32_t pre_w, uint32_t pre_h, uint32_t size,
                                                          uint32_t dev, int force_step1,
                                                          int32_t *out_cx, int32_t *out_cy,
                                                          uint32_t *out_lv_w, uint32_t *out_step,
                                                          uint32_t *frame_token) {
    static const uint16_t offs[9] = { 0x100u, 0x200u, 0x208u, 0x250u, 0x254u, 0x210u, 0x214u, 0x230u, 0x234u };
    uint32_t r[9];
    uint64_t b0 = (dev == 4u) ? DISP_UNIT0_BASE : DISP_UNIT1_BASE;
    uint64_t b1 = (dev == 4u) ? DISP_UNIT1_BASE : DISP_UNIT0_BASE;
    uint64_t bases[2] = { b0, b1 };
    int found = 0;
    for (int t = 0; t < 2; ++t) {
        if (at_s1e1r(bases[t]) & 1u) continue;
        for (uint32_t i = 0u; i < 9u; ++i) r[i] = *(const volatile uint32_t *)(uintptr_t)(bases[t] + offs[i]);
        if ((r[0] & 3u) == 3u && (r[1] & 31u) == 4u) { found = 1; break; }
    }
    if (!found) return 0;

    uint32_t vw = r[2] & 0xffffu, vh = (r[2] >> 16) & 0x3fffu;
    uint32_t ys = r[3] & 0xffffu, cs = r[4] & 0xffffu;
    uint32_t step = (!force_step1 && dev == 4u && vw >= ZF_SP_LV_CROP_W * 2u && vh >= ZF_SP_LV_CROP_H * 2u) ? 2u : 1u;
    uint32_t win_w = ZF_SP_LV_CROP_W * step;
    uint32_t win_h = ZF_SP_LV_CROP_H * step;
    if (vw < win_w || vh < win_h || vw > 4096u || vh > 4096u ||
        ys < vw || cs < vw || ys > vw + 8192u || cs > vw + 8192u || ((ys | cs) & 3u)) return 0;

    uint64_t ybus = (uint64_t)r[5] | ((uint64_t)(r[6] & 0xfu) << 32);
    uint64_t cbus = (uint64_t)r[7] | ((uint64_t)(r[8] & 0xfu) << 32);
    if ((ybus >> 34) == 3u) ybus -= UINT64_C(0x400000000);
    if ((cbus >> 34) == 3u) cbus -= UINT64_C(0x400000000);
    if (((ybus | cbus) & 3u) || !safe_can_read_dram(ybus, ys * vh) || !safe_can_read_dram(cbus, cs * ((vh + 1u) >> 1))) return 0;
    *frame_token=(uint32_t)(ybus>>2);

    ZfSplitCtrl *ctrl = (ZfSplitCtrl *)(void *)shm;
    uint32_t cy_q12 = *screen_y;
    if (force_step1) {
        if (ctrl->cfg_position == 0u && !ctrl->follow.rebased && ctrl->latched_valid && (dev == 1u || dev == 4u)) {
            uint32_t slot = dev == 4u;
            ctrl->sample_dev = dev;
            ctrl->sample_y = *screen_y;
            ctrl->sample_canvas = (uint32_t)ctrl->last_canvas_w | ((uint32_t)ctrl->last_canvas_h << 16);
            ctrl->sample_size = vw | (vh << 16);
            if (ctrl->cal_y[slot] && ctrl->sample_canvas == ctrl->cal_canvas[slot] && ctrl->sample_size == ctrl->cal_size[slot])
                *screen_y = sp_center_y(*screen_y, ctrl->cal_y[slot]);
            else if (ctrl->center_match)
                *screen_y = 2048u;
        }
        cy_q12 = sp_loupe_y(screen_y, pre_w, pre_h, vw, vh,
                            (uint32_t)ctrl->last_canvas_w, (uint32_t)ctrl->last_canvas_h);
    }
    uint32_t fcx = (cx_q12 * vw) >> 12, fcy = (cy_q12 * vh) >> 12;
    uint32_t x0 = clamp_crop(fcx, vw, win_w, 3u);
    uint32_t y0 = clamp_crop(fcy, vh, win_h, 3u);

    uint32_t first = 0u, end = ZF_SP_LV_CROP_H;
    if (force_step1 && pre_w) {
        uint32_t natural = (256u * size * vw) / (ZF_SP_RETICLE_W * pre_w);
        if (natural < 64u) natural = 64u;
        if (natural > 1024u) natural = 1024u;
        sp_loupe_rows(fcy - y0, sp_zoom_step(natural, ctrl->cfg_zoom),
                      ZF_SP_LV_CROP_H, &first, &end);
    }
    uint8_t *dst_y = shm + ZF_SP_SHM_LV_OFF;
    copy_plane_cached(dst_y + first * ZF_SP_LV_CROP_W, ybus, ys, x0, y0 + first, end - first, step, 0u);
    copy_plane_cached(dst_y + ZF_SP_LV_Y_BYTES + (first / 2u) * ZF_SP_LV_CROP_W,
                      cbus, cs, x0, (y0 + first) >> 1, (end - first) / 2u, step, 1u);

    *out_cx = (int32_t)((fcx - x0) / step);
    *out_cy = (int32_t)((fcy - y0) / step);
    *out_lv_w = vw;
    *out_step = step;
    return 1;
}

#endif

/* Read atomic focus-box snapshot from zf_sp_rect_hook (zero origin/rect tearing!) */
static __attribute__((noinline)) void update_latched_focus(const uint32_t *ft, ZfSplitCtrl *c, uint32_t dev) {
    uint32_t hseq = c->hook_seq;
    int have_snap = 0, polling = 0;
    int16_t orig_x = 0, orig_y = 0, can_w = 0, can_h = 0;
    uint16_t lx0 = 0u, ly0 = 0u, lx1 = 0u, ly1 = 0u;
    uint32_t box_dev = dev;

    if (hseq != c->last_hook_seq) {
        /* Read atomic snapshot written inside zf_sp_rect_hook */
        uint32_t seq1 = c->hook_seq;
        __atomic_thread_fence(__ATOMIC_ACQUIRE);
        uint32_t hdev = c->hook_dev;
        uint64_t r64 = c->hook_rect_u64;
        uint32_t cwh = c->hook_can_wh;
        int16_t ox = (int16_t)c->hook_orig_x;
        int16_t oy = (int16_t)c->hook_orig_y;
        __atomic_thread_fence(__ATOMIC_ACQUIRE);
        if (!(seq1 & 1u) && seq1 == c->hook_seq) {
            c->last_hook_seq = seq1;
            lx0 = (uint16_t)(r64 & 0xffffu);
            ly0 = (uint16_t)((r64 >> 16) & 0xffffu);
            lx1 = (uint16_t)((r64 >> 32) & 0xffffu);
            ly1 = (uint16_t)((r64 >> 48) & 0xffffu);
            can_w = (int16_t)(cwh & 0xffffu);
            can_h = (int16_t)(cwh >> 16);
            orig_x = ox; orig_y = oy;
            box_dev = hdev ? hdev : dev;
            have_snap = 1;
            c->follow.pending = 0u;
        }
    } else if (!c->latched_valid || c->cfg_position==0u) {
        /* A drag or multi-selector step can update the backing rectangle
           without issuing a fresh draw. Recheck the sequence after reading. */
        polling = 1;
        uint16_t cnt = 0u, b0[6];
        if (safe_copy_dram(ADDR_FB_ORIGIN_X, &orig_x, 2u) &&
            safe_copy_dram(ADDR_FB_ORIGIN_Y, &orig_y, 2u) &&
            safe_copy_dram(ADDR_FB_CANVAS_W, &can_w, 2u) &&
            safe_copy_dram(ADDR_FB_CANVAS_H, &can_h, 2u) &&
            safe_copy_dram(dev==2u ? ADDR_FB_HDMI_COUNT : ADDR_FB_MAIN_COUNT, &cnt, 2u) &&
            cnt == 1u &&
            safe_copy_dram(dev==2u ? ADDR_FB_HDMI_BOXES : ADDR_FB_MAIN_BOXES, b0, 12u) &&
            hseq == *(volatile uint32_t *)&c->hook_seq) {
            lx0 = b0[2]; ly0 = b0[3]; lx1 = b0[4]; ly1 = b0[5];
            have_snap = 1;
        }
    }

    if (!have_snap || box_dev!=dev || can_w<160 || can_w>4096 || can_h<120 || can_h>4096 ||
        lx0>=lx1 || ly0>=ly1 || lx1-lx0>320 || ly1-ly0>320 ||
        orig_x< -64 || orig_y< -64 || orig_x>=can_w || orig_y>=can_h) {
        c->follow.pending=0u;
        return;
    }

    int32_t dx = (int32_t)CALL(FN_FB_DIV_X, uint32_t (*)(uint32_t, uint32_t))(box_dev, 2u);
    int32_t dy = (int32_t)CALL(FN_FB_DIV_Y, uint32_t (*)(uint32_t, uint32_t))(box_dev, 2u);
    if (dx < 1 || dx > 8) dx = 1;
    if (dy < 1 || dy > 8) dy = 1;

    int32_t full_cx = (int32_t)orig_x + (((int32_t)(lx0 + lx1) * dx) >> 1);
    int32_t full_cy = (int32_t)orig_y + (((int32_t)(ly0 + ly1) * dy) >> 1);
    /* A cropped canvas may carry a separate centering offset. Avoid
       counting it twice only when it matches the physical margins. */
    int32_t panel_h = dev == 4u ? 960 : 480;
    if (sp_wide((uint32_t)can_w, (uint32_t)can_h) && dev != 2u &&
        sp_iabs(2 * (int32_t)orig_y + can_h - panel_h) <= 4)
        full_cy -= orig_y;
    if (full_cx < 0 || full_cy < 0 || full_cx >= can_w || full_cy >= can_h) return;

    uint32_t xy = 1u + ((uint32_t)full_cx | ((uint32_t)full_cy << 12));
    if (polling) {
        if (can_w!=c->last_canvas_w || can_h!=c->last_canvas_h) {
            /* Rebase raw pixels, not the selected normalized position. */
            c->follow.pending=c->follow.poll=0u;
            c->last_canvas_w=can_w;
            c->last_canvas_h=can_h;
        }
        if (!sp_follow_poll(&c->follow,xy,c->latched_valid!=0u)) return;
        full_cx = (int32_t)((c->follow.poll-1u) & 4095u);
        full_cy = (int32_t)((c->follow.poll-1u) >> 12);
    }
    c->last_full_cy = full_cy;
    c->last_canvas_w = (int32_t)can_w;
    c->last_canvas_h = (int32_t)can_h;
    c->latched_cx_q12 = ((uint32_t)full_cx << 12) / (uint32_t)can_w;
    c->latched_cy_q12 = ((uint32_t)full_cy << 12) / (uint32_t)can_h;
    c->latched_valid = 1u;
}

static __attribute__((noinline)) void clear_trail(const uint32_t *ft, const SpTrail *t, uint64_t next) {
    for (uint32_t i = 0; i < SP_TRAIL; ++i) {
        if (!sp_needs_clear(t, i, next)) continue;
        uint64_t r = t->rect[i];
        CALL(FN_VG_CLEAR, void (*)(int32_t, int32_t, int32_t, int32_t))(
            (uint16_t)r, (uint16_t)(r >> 16), (uint16_t)(r >> 32), (uint16_t)(r >> 48));
    }
}

static __attribute__((noinline)) uint32_t vg_draw_layer(const uint32_t *ft, const uint8_t *rgba,
                                                        const uint32_t *p,
                                                        const SpTrail *trail, uint64_t next, uint32_t *stage) {
    *stage=1u;
    uint32_t h = CALL(FN_VG_CREATE_IMG, uint32_t (*)(uint32_t, int32_t, int32_t, uint32_t))(
        193u, (int32_t)p[0], (int32_t)p[1], 2u);
    if (!h) { uint32_t e = CALL(FN_VG_GET_ERR, uint32_t (*)(void))(); return e ? e : 0x1002u; }
    *stage=2u;
    int32_t stride = (int32_t)(p[0] * 4u);
    CALL(FN_VG_IMG_SUBDATA, void (*)(uint32_t, const void *, int32_t, uint32_t, int32_t, int32_t, int32_t, int32_t))(
        h, rgba + (p[1] - 1u) * (uint32_t)stride, -stride, 193u, 0, 0, (int32_t)p[0], (int32_t)p[1]);
    uint32_t err = CALL(FN_VG_GET_ERR, uint32_t (*)(void))();
    if (!err) {
        *stage=3u;
        if (trail) clear_trail(ft, trail, next);
        uint32_t prev[9], s = p[4] ? p[4] : 0x3f800000u;
        uint32_t mat[9] = { s, 0u, 0u, 0u, s, 0u, u32_to_f32(p[2]), u32_to_f32(p[3]), 0x3f800000u };
        CALL(FN_VG_SETI, void (*)(uint32_t, int32_t))(0x1100u, 0x1401);
        CALL(FN_VG_GET_MAT, void (*)(void *))(prev);
        CALL(FN_VG_LOAD_MAT, void (*)(const void *))(mat);
        CALL(FN_VG_DRAW_IMG, void (*)(uint32_t))(h);
        err = CALL(FN_VG_GET_ERR, uint32_t (*)(void))();
        CALL(FN_VG_LOAD_MAT, void (*)(const void *))(prev);
        CALL(FN_VG_SETI, void (*)(uint32_t, int32_t))(0x1100u, 0x1400);
    }
    CALL(FN_VG_DESTROY_IMG, void (*)(uint32_t))(h);
    uint32_t err2 = CALL(FN_VG_GET_ERR, uint32_t (*)(void))();
    if (!err) *stage=err2 ? 4u : 0u;
    return err ? err : err2;
}

static inline SpHistory *history_for(ZfSplitCtrl *c, uint32_t dev, uint32_t target, uint32_t dims) {
    return sp_history((SpHistory *)(void *)((uint8_t *)c+ZF_SP_HISTORY_OFF),
                      &c->history_mask,dev,target,dims);
}

static inline uint32_t plane_flags(const uint32_t *ft, void *surface, uint32_t dev, uint32_t target) {
    return (CALL(FN_GUI_GET_VIS, uint32_t (*)(void *))(surface)&1u) |
           (!!CALL(FN_TGT_ENABLED, uint32_t (*)(uint32_t,uint32_t,uint32_t))(dev,1u,target)<<1);
}

static __attribute__((noinline)) uint64_t do_hide(const uint32_t *ft, ZfSplitCtrl *c, uint32_t view_id) {
    c->suppress_orig_box = 0u;
    if (!c->overlay_active && !c->zoom.pending) return 0u;
    if (view_id != SHOOTING_VIEW_ID) {
        c->overlay_active = 0u;
        return 0u;
    }

    uint64_t rc = 0u;
    void *mtx = (void *)(uintptr_t)ADDR_GUI_MUTEX; __asm__("" : "+r"(mtx));
    CALL(FN_MUTEX_ACQ, void (*)(void *))(mtx);

    void *surface = CALL(FN_GLOBAL_SURF, void *(*)(void *, uint32_t))(0, GLOBAL_SURFACE_INDEX);
    if (!safe_can_read_dram((uint64_t)(uintptr_t)surface, 0x118u)) { rc = 2u; goto out_unlock; }

    uint32_t checked_layout;
    uint64_t view = 0u;
    if (!safe_copy_dram(ADDR_CURRENT_VIEW_PTR,&view,8u) || view!=c->active_view ||
        (uintptr_t)surface!=c->active_surface) goto out_unlock;
    if (CALL(FN_VIEW_ID,uint32_t (*)(void *))((void *)(uintptr_t)view)!=SHOOTING_VIEW_ID ||
        CALL(FN_VIEW_STATE,uint32_t (*)(void *))((void *)(uintptr_t)view)!=1u) goto out_unlock;
    int page=sp_live_page(view_id,1u,&checked_layout);
    if (page<0) goto out_unlock;
    if (!c->overlay_active && !c->zoom.phase) {
        c->zoom.pending=0u;
        goto out_unlock;
    }
    uint32_t dev = c->active_dev;
    uint32_t target = c->active_target;
    const uint32_t *bound = (const uint32_t *)(const void *)((uint8_t *)surface + 0x108u);
    if (bound[0] != 1u || bound[1] != dev || bound[2] != target ||
        CALL(FN_GLOBAL_TGT, uint32_t (*)(uint32_t))(GLOBAL_SURFACE_INDEX) != target) {
        c->overlay_active = c->zoom.pending = 0u;
        goto out_unlock; /* Already handed to another view. Never clear it. */
    }
    if (c->yielded) {
        if (!c->cfg_mode) c->overlay_active=c->yielded=0u;
        goto out_unlock;
    }
    if (page==0) {
        if (checked_layout==99u) goto out_unlock;
        /* Never clear dialog pixels or disable a shared target. Withdraw
           only the exact surface that we made visible ourselves. */
        if (c->overlay_active && !c->orig_visible && !c->parked &&
            (plane_flags(ft,surface,dev,target)&SP_VISIBLE)) {
            CALL(FN_GUI_SET_VIS, void (*)(void *,uint32_t))(surface,0u);
            c->parked=1u;
        }
        c->suppress_orig_box=0u;
        goto out_unlock;
    }
    uint16_t vp[4] = { 0u, 0u, 0u, 0u };
    if (!(CALL(FN_BACKING_RECT, uint32_t (*)(uint32_t, uint32_t, uint32_t, void *))(dev, 1u, target, vp) & 1u) ||
        vp[0] >= vp[2] || vp[1] >= vp[3] || vp[2] > 4096u || vp[3] > 4096u) { rc = 3u; goto out_unlock; }

    if (!sp_viewport_ok(dev,vp[2],vp[3])) { rc = 6u; goto out_unlock; }
    CALL(FN_GUI_BIND, void (*)(void *))(surface);
    uint32_t dims = CALL(FN_GUI_DIMS, uint32_t (*)(void *))(surface);
    uint32_t surf_w = dims & 0xffffu, surf_h = dims >> 16;
    if (!surf_w || !surf_h || surf_w > 4096u || surf_h > 4096u ||
        vp[2]>surf_w || vp[3]>surf_h || !sp_surface_ok(dev,surf_w,surf_h,vp[2]-vp[0],vp[3]-vp[1])) { rc = 4u; goto out_unlock; }

    uint64_t bind_1x1 = UINT64_C(0x0001000100000000);
    CALL(FN_TRANS_CLEAR, void (*)(const void *, const uint32_t *, void *))(&bind_1x1, &dims, 0);
    CALL(FN_GFX_ACQUIRE, void (*)(void))();
    uint32_t saved_sc = CALL(FN_VG_GETI, uint32_t (*)(uint32_t))(0x1131u);
    uint32_t old_clear[4];
    uint64_t zero_clear[2] = { 0u, 0u };
    CALL(FN_VG_GETFV, void (*)(uint32_t, int32_t, void *))(0x1121u, 4, old_clear);
    CALL(FN_VG_SETI, void (*)(uint32_t, int32_t))(0x1131u, 0);
    CALL(FN_VG_SETFV, void (*)(uint32_t, int32_t, const void *))(0x1121u, 4, zero_clear);
    SpHistory *hist=history_for(c,dev,target,dims);
    clear_trail(ft, &hist->trail, 0u);
    if (hist->hud)
        CALL(FN_VG_CLEAR, void (*)(int32_t, int32_t, int32_t, int32_t))(
            (int32_t)vp[0]+12, (int32_t)(surf_h-vp[3])+12, ZF_SP_HUD_W, ZF_SP_HUD_H);
    CALL(FN_VG_SETFV, void (*)(uint32_t, int32_t, const void *))(0x1121u, 4, old_clear);
    CALL(FN_VG_SETI, void (*)(uint32_t, int32_t))(0x1131u, (int32_t)saved_sc);
    CALL(FN_GFX_RELEASE, void (*)(void))();

    if (c->overlay_active) {
        if (!c->orig_target_enabled) CALL(FN_TGT_ENABLE, void (*)(uint32_t, uint32_t, uint32_t, uint32_t))(dev, 1u, target, 0u);
        if (!c->orig_visible) CALL(FN_GUI_SET_VIS, void (*)(void *, uint32_t))(surface, 0u);
        c->overlay_active = 0u;
    }
    if (c->zoom.pending) --c->zoom.pending;
    if (!c->zoom.pending) hist->hud = 0u;

    CALL(FN_MUTEX_REL, void (*)(void *))(mtx);
    CALL(FN_COMP_SUBMIT, void (*)(void *, uint32_t, uint32_t))(
        (void *)(uintptr_t)ft[FN_MENU_PROG], 1u << (target & 7u), dev);
    return 0u;

out_unlock:
    CALL(FN_MUTEX_REL, void (*)(void *))(mtx);
    c->suppress_orig_box = 0u;
    return rc;
}

static __attribute__((noinline)) uint64_t do_tick(const uint32_t *ft, uint8_t *shm, uint32_t now, SpFrame *log) {
    ZfSplitCtrl *c = (ZfSplitCtrl *)(void *)shm;

    if (c->cfg_cal_action) {
        if (c->cfg_cal_action == 2u) {
            c->cal_y[0] = c->cal_y[1] = c->cal_status = 0u;
        } else if (c->cfg_position == 0u && (c->sample_dev == 1u || c->sample_dev == 4u) &&
                   c->sample_y >= 1536u && c->sample_y <= 2560u) {
            uint32_t slot = c->sample_dev == 4u;
            c->cal_y[slot] = c->sample_y;
            c->cal_canvas[slot] = c->sample_canvas;
            c->cal_size[slot] = c->sample_size;
            c->cal_status = 1u;
        } else c->cal_status = 2u;
        c->cfg_cal_action = 0u;
    }
    if (c->cfg_reset_filter & 2u) {
        c->progress = c->draw_error = c->page_unknown = c->diag_dev = 0u;

        c->cfg_reset_filter &= ~2u;
    }
    if (c->cfg_reset_filter) {
        c->cfg_reset_filter = 0u;
        c->split.point = UINT32_MAX;
    }

    /* Any early exit interrupts proof of uninterrupted healthy draws. */
    uint32_t healthy_since=c->recovery.healthy_since;
    c->recovery.healthy_since=0u;
    uint32_t view_id, view_state, layout_mode;
    uint64_t initial_view=query_view(ft, &view_id, &view_state);

    int page_result = sp_live_page(view_id, view_state, &layout_mode);
    uint32_t app_state = sp_applv_state();
    uint32_t dev = query_active_dev(ft);
    uint32_t mode = c->cfg_mode;
    int is_loupe = mode==ZF_SP_MODE_MF_LOUPE || mode==ZF_SP_MODE_MF_LOUPE_DBG;
    uint64_t afbase = ADDR_AF_BASE; __asm__("" : "+r"(afbase));
    uint32_t rf = 0xffu;
    (void)safe_copy_dram(afbase + 0x8cu, &rf, 4u);
    int owner = c->overlay_active && c->active_view==initial_view && c->active_dev==dev;
    int shooting = view_id==SHOOTING_VIEW_ID && view_state==1u;
    int live=shooting && mode ? sp_lv_zoom() : -1;
    int native_zoom=live>0;
    if (!shooting || !mode) {
        c->zoom.phase=c->zoom.previous=c->zoom.valid_frame=0u;
        c->zoom.return_dev=0u;
    }
    if (!is_loupe || initial_view!=c->active_view || dev!=c->active_dev ||
        (dev!=1u && dev!=4u)) c->zoom.return_dev=0u;
    else if (native_zoom && !c->parked && !c->zoom.return_dev &&
             (owner || (c->zoom.valid_frame && now-c->zoom.last_frame<=500u))) {
        /* Nikon may withdraw the plane before posting StartLvZoom.
           Retire that old ownership without touching the hidden surface.
           Unrelated DISP hides and remaps do not authorize a return. */
        int early=c->yielded && (c->last_pause>>24)==7u && now-c->zoom.yield_at<=500u;
        c->zoom.early=(uint32_t)early;
        if (!c->yielded || early) c->zoom.return_dev=dev;
        if (early) {
            owner=0;
            c->overlay_active=c->yielded=c->suppress_orig_box=0u;
        }
    }
    if (shooting && mode) c->seen |= (app_state==17u) | ((layout_mode==9u)<<1) | (native_zoom<<5);
    int normal=page_result==SP_PAGE_LIVE && app_state!=UINT32_MAX && app_state!=17u;
    int held=shooting && mode && sp_zoom_hold(&c->zoom,live,normal,now);
    int clean=normal && !held;
    if (shooting && mode && !normal && (layout_mode==9u || app_state==17u)) held=1;
    if (!held || page_result<=0 || initial_view!=c->active_view)
        c->zoom.pending=0u;
    /* Playback may precede LCD selection. Capture the last EVF identity
       before retiring ownership; only an LCD shooting page can use it. */
    if (view_id==PLAYBACK_VIEW_ID && c->overlay_active &&
        c->active_dev==4u && !c->yielded && !c->parked &&
        now-c->zoom.last_frame<=3000u)
        c->playback_surface=c->active_surface;
    if (!is_loupe || (view_id==SHOOTING_VIEW_ID && dev!=1u) ||
        now-c->zoom.last_frame>30000u ||
        (view_id!=PLAYBACK_VIEW_ID && view_id!=0u && view_id!=SHOOTING_VIEW_ID))
        c->playback_surface=0u;
    if (initial_view && (c->active_view != initial_view || view_id==PLAYBACK_VIEW_ID)) {
        c->overlay_active=c->suppress_orig_box=c->yielded=c->parked=0u;
        c->active_surface=0u;
    }
    uint32_t progress = view_id != SHOOTING_VIEW_ID ? 1u : view_state != 1u ? 2u :
        (layout_mode != 0u && layout_mode != 10u) ? 3u : !clean ? 4u : 5u;

    uint32_t focus_mode = CALL(FN_PROP_GET, uint32_t (*)(uint32_t))(0x1f25u);
    int half_option=is_loupe && (c->cfg_guard&2u);
    uint32_t contact=(log || half_option) ? sp_release_contact() : 3u;
    if (log) {
        log->detail=0u;
        log->scene=(view_id&65535u)|((view_state&255u)<<16)|(dev<<24);
        log->state=(app_state&255u)|((layout_mode&255u)<<8)|(((uint32_t)page_result&255u)<<16)|
                   (contact<<24);
        log->focus=focus_mode;
        log->rf=rf;
        log->decision=TR_WAIT;
        log->boxes=log->grid=log->xy=log->sample=log->binding=UINT32_MAX;
    }

    if (dev!=c->active_dev) c->zoom.pending=0u;


    /* A separate read-only sample, including when the loupe is absent.
       Read the five logical surfaces and their mapped physical targets.
       Do not bind or initialize a surface in this path. */
    if (is_loupe && shooting &&
        (dev==1u || dev==4u) && now-c->probe_ms>=100u) {
        uint32_t nav=sp_nav_bits();
        void *lock=(void *)(uintptr_t)ADDR_GUI_MUTEX;
        CALL(FN_MUTEX_ACQ, void (*)(void *))(lock);
        uint32_t masks=0u;
        for (unsigned i=0;i<5;i++) {
            void *s=CALL(FN_GLOBAL_SURF,void *(*)(void *,uint32_t))(0,i);
            uint32_t target=CALL(FN_GLOBAL_TGT,uint32_t (*)(uint32_t))(i);
            if (!safe_can_read_dram((uintptr_t)s,0x118u) || target>4u) {
                masks=UINT32_MAX;
                break;
            }
            uint32_t bits=plane_flags(ft,s,dev,target);
            masks |= ((bits&1u) | ((bits&2u)<<4))<<i;
        }
        CALL(FN_MUTEX_REL, void (*)(void *))(lock);
        if (masks!=UINT32_MAX)
            sp_note_ui(c,(nav<<27)|(dev<<24)|((app_state&255u)<<16)|((layout_mode&31u)<<11)|
                       ((page_result>0)<<10)|masks,now);
        c->probe_ms=now;
        if (clean || native_zoom) {
            uint32_t z = native_zoom!=0;
            uint64_t a = 0, b = 0;
            c->probe[z][0] = display_size(DISP_UNIT0_BASE, &a);
            c->probe[z][1] = display_size(DISP_UNIT1_BASE, &b);
            c->same_source[z] = (a && a == b);
            c->probe_dev[z] = dev;
        }
    }
    int selected = c->cfg_display == 0u || (c->cfg_display == 1u && dev == 4u) ||
                   (c->cfg_display == 2u && dev == 1u);

    int want_active = selected && (mode != ZF_SP_MODE_OFF) && clean && (focus_mode == 0u);
    if (log) log->focus=(focus_mode&65535u)|((uint32_t)selected<<16)|
        ((uint32_t)clean<<17)|((uint32_t)held<<18)|((uint32_t)owner<<19)|
        ((uint32_t)(live<0 ? 2 : live)<<20)|((uint32_t)want_active<<22);
    SpTargetRecovery *recovery=&c->recovery;
    if (!want_active || !owner || !is_loupe || c->parked || c->zoom.return_dev)
        recovery->samples=0u;
    if (!selected || (!held && page_result==0))
        c->zoom.return_dev=c->zoom.valid_frame=0u;
    int returning=c->zoom.return_dev!=0u;
    if (shooting && is_loupe && (returning || native_zoom || live<0))
        c->zoom.result=live<0 ? SP_Z_UNKNOWN : native_zoom ? SP_Z_ENTER :
                       (held || focus_mode) ? SP_Z_SETTLE : SP_Z_BOX;
    if (clean && focus_mode == 0u) progress = selected ? 7u : 6u;
    /* Explicit composition aid. Keep the qualified gate and selected
       point. Never treat this as zoom, RF confirmation or an OK press. */
    if (half_option && contact==1u && want_active) {
        if (log) log->decision=TR_HALF_HIDE;
        recovery->samples=0u;
        if (!c->cfg_position && c->confirmed_xy) {
            c->resume=1u;
            c->last_hook_seq=c->hook_seq;
        }
        if (owner && c->suppress_orig_box) sp_note_pause(c,9u,app_state,layout_mode,rf);
        if (owner) return do_hide(ft,c,view_id);
        c->suppress_orig_box=0u;
        return 0u;
    }
    if (!want_active || dev != c->latch_dev || (c->cfg_guard&1u)) {
        if (want_active && dev!=c->latch_dev) sp_pause_follow(c,dev);
        c->idle_view.view = 0u;
        c->gate.open = c->gate.streak = 0u;
        c->gate.last_seq = c->hook_seq;
    }
    if (want_active && !(c->cfg_guard&1u) && (dev == 1u || dev == 4u)) {
        uint16_t count = 0u;
        int readable = safe_copy_dram(ADDR_FB_MAIN_COUNT, &count, 2u);
        uint32_t seq = c->hook_seq;
        int quiet = readable && !count && seq == c->gate.last_seq && !(seq & 1u);
        int gate = sp_box_gate(&c->gate, count, seq, now);
        /* Green confirmation and point motion may both pause stock box
           paints. Keep rendering while our last good frame still owns it. */
        if (gate!=SP_SHOW && sp_keep_loupe(is_loupe && want_active,
            owner && (c->suppress_orig_box==dev || c->yielded),
            readable, count)) gate=SP_SHOW;
        int qualified = sp_idle_ready(&c->idle_view,initial_view,now);
        /* A measured zoom exit already settled for 160 ms. Do not stack
           the cold start delay on the same view with live box data. */
        if (returning && c->zoom.return_dev==dev && !c->zoom.phase &&
            live==0 && readable && count && count<=16u && c->gate.streak>=4u &&
            now-c->gate.since>=40u) {
            c->gate.open=1u;
            c->gate.streak=0u;
            gate=SP_SHOW;
        }
        /* After zoom the EVF may have a static MF point. Only extend
           the LCD readiness check to a previously working EVF session. */
        if ((dev==1u || returning) && is_loupe && readable && count<=16u && gate!=SP_SHOW &&
            (qualified || (quiet && gate==SP_HIDE))) {
            uint64_t source = 0u;
            if (!display_size(dev==4u ? DISP_UNIT0_BASE : DISP_UNIT1_BASE,&source))
                display_size(dev==4u ? DISP_UNIT1_BASE : DISP_UNIT0_BASE,&source);
            if (sp_idle_live(&c->idle_view, initial_view, source, now)) {
                gate = SP_SHOW;
            }
        } else c->idle_view.view = 0u;
        if (log) log->boxes=count|((uint32_t)readable<<16)|((uint32_t)gate<<17)|
            ((c->gate.streak&255u)<<24);
        if (gate == SP_HOLD) { if(log) log->decision=TR_HOLD; return 0u; }
        if (gate == SP_HIDE) {
            want_active = 0;
            c->diag_dev = dev;
            c->progress = 11u;
        } else if (c->progress == 11u) c->progress = 0u;
    }
    if (progress >= c->progress) {
        c->progress = progress;
        c->diag_dev = dev;
        c->page_unknown = page_result < 0;
    }

    if (!want_active && owner && c->suppress_orig_box==dev && shooting) {
        uint32_t reason = held ? 1u : !clean ? 2u : focus_mode ? 3u : 4u;
        sp_note_pause(c,reason,app_state,layout_mode,rf);
    }
    if (!want_active) sp_pause_follow(c,0u);
    /* Ignore positions produced by panning the native inset. Keep the
       last user-selected Follow location across requalification. */
    if (!want_active && is_loupe && c->confirmed_xy && !c->cfg_position)
        c->resume=1u;
    if (c->resume && !want_active) c->last_hook_seq=c->hook_seq;
    if (!want_active) {
        if (log) log->decision=TR_HIDE;
        c->sample_miss = 0u;
        /* The dialog now owns the GUI pixels. A transparent clear here
           erases its text. Let the owner repaint, resume on a clean page. */
        if (held && page_result>0 && (owner || c->zoom.pending)) {
            if (native_zoom && owner) c->zoom.pending=SP_TRAIL;
            return do_hide(ft, c, view_id);
        }
        if (!clean) {
            /* Retain ownership through transient page changes. Do not
               touch the surface until both page and binding are verified. */
            c->suppress_orig_box=0u;
            if (view_id==SHOOTING_VIEW_ID && view_state==1u && c->progress<7u) {
                c->progress=progress;
                c->page_unknown=page_result<0;
            }
            if (owner && shooting && page_result==0 && layout_mode!=99u)
                return do_hide(ft,c,view_id);
            return 0u;
        }
        if (dev!=c->active_dev) { c->suppress_orig_box=0u; return 0u; }
        return do_hide(ft, c, view_id);
    }

    if (returning) c->zoom.result=SP_Z_SAMPLE;
    int want_dbg = (mode == ZF_SP_MODE_MF_LOUPE_DBG || mode == ZF_SP_MODE_MF_SPLIT_DBG);

    /* Update exact atomic full-screen focus-box latch */
    int resume=c->resume && c->confirmed_xy && is_loupe && !c->cfg_position;
    if (resume) {
        c->resume=0u;
        c->last_hook_seq=c->hook_seq;
        c->follow.poll=c->follow.pending=0u;
    } else update_latched_focus(ft, c, dev);
    uint32_t cx_q12 = c->latched_valid ? c->latched_cx_q12 : 2048u;
    uint32_t cy_q12 = c->latched_valid ? c->latched_cy_q12 : 2048u;

    int fixed = is_loupe && c->cfg_position == 1u;
    if (fixed) {
        c->follow.rebased = c->follow.box = 0u;
        cx_q12 = cy_q12 = 2048u;
    }

    /* Query display backing rect FIRST so we know exact vw/vh for magnification math! */
    uint32_t target = CALL(FN_GLOBAL_TGT, uint32_t (*)(uint32_t))(GLOBAL_SURFACE_INDEX);
    uint16_t vp_pre[4] = { 0u, 0u, 0u, 0u };
    uint32_t pre_vw = (dev == 4u) ? 1280u : 720u;
    uint32_t pre_vh = (dev == 4u) ? 960u : 480u;
    if ((CALL(FN_BACKING_RECT, uint32_t (*)(uint32_t, uint32_t, uint32_t, void *))(dev, 1u, target, vp_pre) & 1u) &&
        vp_pre[2] > vp_pre[0] && vp_pre[3] > vp_pre[1]) {
        pre_vw = (uint32_t)(vp_pre[2] - vp_pre[0]);
        pre_vh = (uint32_t)(vp_pre[3] - vp_pre[1]);
    }
    uint32_t dst_size = (pre_vh * 33u) / 100u;
    if (dst_size < 160u) dst_size = 160u;
    if (dst_size > 340u) dst_size = 340u;
    if (dst_size > pre_vw) dst_size = pre_vw;
    if (dst_size > pre_vh) dst_size = pre_vh;
    dst_size &= ~1u;

    /* Read rangefinder & PDAF */
    int16_t cr[2] = { 14, 8 };
    int grid_ok = safe_copy_dram(afbase, cr, 4u);
    if (resume) {
        c->latched_valid=1u;
        cx_q12=c->latched_cx_q12=(c->confirmed_xy-1u)&4095u;
        cy_q12=c->latched_cy_q12=(c->confirmed_xy-1u)>>12;
        c->follow.box=c->follow.rebased=0u;
    }
    int estimated = is_loupe && !fixed &&
        sp_follow_grid(&c->follow,grid_ok,cr[0],cr[1],&cx_q12,&cy_q12);
    if (is_loupe && c->follow.rebased && !estimated) c->sample_dev=0u;
    if (is_loupe) sp_grid_pace(&c->follow,estimated,now,&cx_q12,&cy_q12);
    c->center_match = (uint32_t)(is_loupe && !fixed && c->latched_valid &&
        sp_at_center(grid_ok, cr[0], cr[1], cx_q12, cy_q12));

    /* Sample LiveView NV12 crop (Loupe mode keeps full native step=1 even on EVF for razor-sharp zoom!) */
    int32_t lv_cx = (int32_t)(ZF_SP_LV_CROP_W / 2u), lv_cy = (int32_t)(ZF_SP_LV_CROP_H / 2u);
    uint32_t lv_w = pre_vw, lv_step = 1u;
    uint32_t frame_token=0u;
    int lv_ok = sample_liveview_crop(shm, cx_q12, &cy_q12, pre_vw, pre_vh, dst_size, dev, is_loupe, &lv_cx, &lv_cy, &lv_w, &lv_step, &frame_token);
    if (log) {
        log->decision=lv_ok ? TR_SAMPLE : TR_MISS;
        if (grid_ok) log->grid=(uint16_t)cr[0]|((uint32_t)(uint16_t)cr[1]<<16);
        log->xy=cx_q12|(cy_q12<<16);
        log->sample=lv_w|(lv_step<<16)|((uint32_t)lv_ok<<24)|((uint32_t)resume<<25)|
                    ((uint32_t)estimated<<26);
    }
    if (!lv_ok) recovery->samples=0u;
    /* A missed read must not repeatedly expose the OEM focus box. */
    if (lv_ok) c->sample_miss = 0u;
    else if (is_loupe && c->overlay_active && c->active_dev == dev &&
             c->suppress_orig_box && ++c->sample_miss <= 2u) return 0u;
    if (is_loupe && !lv_ok) {
        if (c->confirmed_xy && !fixed) c->resume=1u;
        if (owner) sp_note_pause(c,5u,app_state,layout_mode,rf);
        return do_hide(ft, c, view_id);
    }

    const uint8_t *lv_y = lv_ok ? (shm + ZF_SP_SHM_LV_OFF) : 0;
    const uint8_t *lv_uv = lv_ok ? (shm + ZF_SP_SHM_LV_OFF + ZF_SP_LV_Y_BYTES) : 0;

    /* Compute exact 1:1 unmagnified buffer step (Q8) matching surrounding LiveView magnification */
    uint32_t nat_step_q8 = 256u;
    if (lv_ok && pre_vw > 0u && lv_step > 0u) {
        nat_step_q8 = (uint32_t)(((uint64_t)256u * dst_size * lv_w) /
                                 ((uint64_t)ZF_SP_RETICLE_W * pre_vw * lv_step));
        if (nat_step_q8 < 64u) nat_step_q8 = 64u;
        if (nat_step_q8 > 1024u) nat_step_q8 = 1024u;
    }

    uint32_t *reticle_rgba = (uint32_t *)(void *)(shm + ZF_SP_SHM_RETICLE_OFF);
    uint32_t in_focus = 0u;

    if (is_loupe) {
        int32_t loupe_step_q8 = (int32_t)sp_zoom_step(nat_step_q8, c->cfg_zoom);
        uint32_t key=1u+(cx_q12 | (cy_q12<<12));
        if (fixed && grid_ok) key=1u+((uint32_t)(uint16_t)cr[0] | ((uint32_t)(uint16_t)cr[1]<<16));
        in_focus=sp_green(&c->green_last,&c->green_point,now,key,rf);
        sp_render_k2_loupe(reticle_rgba, lv_y, lv_uv, lv_cx, lv_cy, loupe_step_q8,
                           c->rings_ready, c->cfg_peak, in_focus);
        c->rings_ready = 1u;
    } else {
        c->green_point = 0u;
        c->rings_ready = 0u;
        /* Classic Type K2 Split-Prism + 100%-transparent-on-focus Microprism */
        int32_t raw_def = ZF_SP_DEFOCUS_INVALID;
        uint32_t source = 0u;
        uint64_t pbase = ADDR_PDAF_STATE_BASE; __asm__("" : "+r"(pbase));
        if (grid_ok && cr[0] >= 0 && cr[0] < 29 && cr[1] >= 0 && cr[1] < 17) {
            uint64_t ptrs[2];
            if (safe_copy_dram(pbase + 0xc8u, ptrs, 16u)) {
                uint32_t idx = (uint32_t)cr[1] * 29u + (uint32_t)cr[0];
                uint8_t vb = 0xffu; int32_t dv = ZF_SP_DEFOCUS_INVALID;
                if (safe_copy_dram(ptrs[1] + idx, &vb, 1u) && safe_copy_dram(ptrs[0] + (uint64_t)idx * 4u, &dv, 4u) &&
                    vb <= 1u && dv != ZF_SP_DEFOCUS_INVALID) {
                    raw_def = dv; source = 1u;
                }
            }
        }
        if (!source) {
            int32_t filt_d = ZF_SP_DEFOCUS_INVALID;
            if (safe_copy_dram(pbase + 0x24u, &filt_d, 4u) && filt_d != ZF_SP_DEFOCUS_INVALID) {
                raw_def = filt_d; source = 2u;
            }
        }
        if (!source) {
            int32_t sel_d = ZF_SP_DEFOCUS_INVALID;
            if (safe_copy_dram(ADDR_PDAF_SEL_DEFOCUS_I32, &sel_d, 4u) && sel_d != ZF_SP_DEFOCUS_INVALID) {
                raw_def = sel_d; source = 3u;
            }
        }

        uint32_t edge_energy = lv_ok ? sp_edge_energy(lv_y, lv_cx, lv_cy) : 0u;
        uint32_t point = (cx_q12 << 16) | cy_q12;
        sp_split_step(&c->split, now, point, source, raw_def, rf, c->cfg_sens, edge_energy);
        in_focus = c->split.confirmed && !c->split.shift;
        sp_render_k2_screen(reticle_rgba, lv_y, lv_uv, lv_cx, lv_cy,
                            (int32_t)nat_step_q8, c->split.shift,
                            c->split.prism * 50u, in_focus, c->split.shift != 0);
    }

    if (query_active_dev(ft)!=dev) {
        if(log) log->decision=TR_SWITCH;
        recovery->samples=0u;
        if (c->confirmed_xy && !fixed && is_loupe) c->resume=1u;
        c->suppress_orig_box=0u;
        return 5u;
    }
    /* Acquire GUI mutex & bind Plane 4 surface with CORRECT Nikon tuple: bd = {1 (layer), dev (1/2/4), target}! */
    uint64_t rc = 0u;
    if(log) log->decision=TR_LOCK;
    void *mtx = (void *)(uintptr_t)ADDR_GUI_MUTEX; __asm__("" : "+r"(mtx));
    CALL(FN_MUTEX_ACQ, void (*)(void *))(mtx);

    void *surface = CALL(FN_GLOBAL_SURF, void *(*)(void *, uint32_t))(0, GLOBAL_SURFACE_INDEX);
    if (!safe_can_read_dram((uint64_t)(uintptr_t)surface, 0x118u)) { rc = 2u; goto out_unlock; }

    if (returning) c->zoom.result=SP_Z_BINDING;
    uint32_t current_layout, current_app=sp_applv_state();
    uint64_t current_view = 0u;
    if (!safe_copy_dram(ADDR_CURRENT_VIEW_PTR,&current_view,8u) || current_view!=initial_view ||
        CALL(FN_VIEW_ID,uint32_t (*)(void *))((void *)(uintptr_t)current_view)!=SHOOTING_VIEW_ID ||
        CALL(FN_VIEW_STATE,uint32_t (*)(void *))((void *)(uintptr_t)current_view)!=1u ||
        sp_live_page(view_id,view_state,&current_layout)!=SP_PAGE_LIVE ||
        current_layout!=layout_mode || current_app==17u || current_app==UINT32_MAX ||
        sp_lv_zoom()!=0 ||
        CALL(FN_GLOBAL_TGT, uint32_t (*)(uint32_t))(GLOBAL_SURFACE_INDEX)!=target) {
        rc=5u; goto out_unlock;
    }
    uint16_t vp[4] = { 0u, 0u, 0u, 0u };
    if (!(CALL(FN_BACKING_RECT, uint32_t (*)(uint32_t, uint32_t, uint32_t, void *))(dev, 1u, target, vp) & 1u) ||
        vp[0] >= vp[2] || vp[1] >= vp[3] || vp[2] > 4096u || vp[3] > 4096u ||
        vp[0]!=vp_pre[0] || vp[1]!=vp_pre[1] || vp[2]!=vp_pre[2] || vp[3]!=vp_pre[3]) {
        rc = 3u; goto out_unlock;
    }

    if (!sp_viewport_ok(dev,vp[2],vp[3])) {
        if (log) log->detail=vp[2]|((uint32_t)vp[3]<<16);
        rc=6u; goto out_unlock;
    }
    /* FIXED: Nikon surface +0x108 = layer(1), +0x10c = dev(1=LCD, 2=HDMI, 4=EVF), +0x110 = target! */
    uint32_t *sb = (uint32_t *)(void *)((uint8_t *)surface + 0x108u);
    int switched = !owner || c->active_target!=target || c->active_surface!=(uintptr_t)surface;
    int rebound=sb[0]!=1u || sb[1]!=dev || sb[2]!=target;
    int same=c->active_surface==(uintptr_t)surface && c->active_view==initial_view &&
             c->active_dev==dev && c->active_target==target;
    uint32_t before=plane_flags(ft,surface,dev,target);
    if(log) log->binding=(target&255u)|((sb[1]&255u)<<8)|((sb[2]&255u)<<16)|
        (before<<24)|((uint32_t)switched<<26)|((uint32_t)rebound<<27)|((uint32_t)same<<28);
    int prior_binding=c->active_dev!=dev && sb[0]==1u && sb[1]==c->active_dev &&
                      sb[2]==c->active_target;
    int handoff=prior_binding && c->overlay_active && c->active_surface==(uintptr_t)surface &&
                c->active_view==initial_view;
    /* Only the first validated live binding may consume this exception.
       A different surface, target, or already enabled LCD wins. */
    if (c->playback_surface) {
        if (prior_binding && c->playback_surface==(uintptr_t)surface &&
            target==c->active_target && before==SP_VISIBLE &&
            !(app_state|current_app|layout_mode) && query_active_dev(ft)==1u) {
            handoff=1;
            if (log) log->binding|=1u<<29;
        }
        c->playback_surface=0u;
    }
    /* Never take a newly assigned visible surface. */
    if ((owner && (switched || rebound)) ||
        (rebound && !handoff && sb[0]==1u && sb[1] && (before&SP_VISIBLE))) {
        c->seen |= 16u;
        if(log) log->decision=TR_REMAP;
        if (c->suppress_orig_box) sp_note_pause(c,8u,app_state,layout_mode,rf);
        c->yielded=1u;
        goto out_unlock;
    }
    int missing=switched && same &&
        ((c->orig_visible && !(before&SP_VISIBLE)) ||
         (c->orig_target_enabled && !(before&SP_ENABLED)));
    if (missing) c->seen |= (SP_BOTH^before)<<2;
    /* Missing stock bits used to block forever. Treat a verified zoom
       return as a fresh acquisition, once. Observe the current bits as
       the new baseline so teardown undoes only what we enabled. */
    if (returning && (!same || rebound)) goto out_unlock;
    if (missing && !returning) { if(log) log->decision=TR_MISSING; goto out_unlock; }
    if (returning) c->zoom.result=SP_Z_DRAW;
    if (rebound) {
        uint64_t desc[16];
        for (uint32_t i = 0u; i < 16u; ++i) desc[i] = 0u;
        uint8_t *db = (uint8_t *)desc;
        *(uint32_t *)(void *)db = 0x7fdfu;
        ((uint16_t *)(void *)(db + 0x10u))[2] = vp[2];
        ((uint16_t *)(void *)(db + 0x10u))[3] = vp[3];
        db[0x20u] = 1u;
        uint32_t *bd = (uint32_t *)(void *)(db + 0x70u);
        bd[0] = 1u; bd[1] = dev; bd[2] = target;
        CALL(FN_GUI_SURF_INIT, void (*)(void *, const void *))(surface, db);
        if (sb[0] != 1u || sb[1] != dev || sb[2] != target) { rc = 3u; goto out_unlock; }
    }

    uint32_t flags=rebound ? plane_flags(ft,surface,dev,target) : before;
    unsigned acquire=sp_plane_action(!switched,flags | (!switched && c->parked ? SP_VISIBLE : 0u));
    int repair=0;
    if (acquire==SP_YIELD) {
        if(log) log->decision=TR_YIELD;
        if (c->suppress_orig_box) {
            sp_note_pause(c,7u,app_state,layout_mode,rf);
            c->zoom.yield_at=now;
            if (flags==SP_VISIBLE && recovery->losses<255u) ++recovery->losses;
        }
        c->seen |= (SP_BOTH^flags)<<2;
        c->yielded=1u;
        c->suppress_orig_box=0u;
        /* Repair only the target of this already owned, still visible
           surface. A withdrawn surface, dialog or remap wins. */
        if (flags!=SP_VISIBLE || !same || rebound || !is_loupe || returning ||
            c->parked || current_app!=0u || app_state!=0u || !lv_ok ||
            (dev!=1u && dev!=4u)) goto out_unlock;
        recovery->contact=sp_release_contact();
        if (!sp_target_ready(recovery,frame_token,now)) goto wait_target;
        repair=1;
    } else recovery->samples=0u;
    if(log) log->decision=repair ? TR_REPAIR : TR_DRAW;

    CALL(FN_GUI_BIND, void (*)(void *))(surface);
    uint32_t dims = CALL(FN_GUI_DIMS, uint32_t (*)(void *))(surface);
    uint32_t surf_w = dims & 0xffffu, surf_h = dims >> 16;
    if (!surf_w || !surf_h || surf_w > 4096u || surf_h > 4096u || vp[2] > surf_w || vp[3] > surf_h ||
        !sp_surface_ok(dev,surf_w,surf_h,(uint32_t)(vp[2]-vp[0]),(uint32_t)(vp[3]-vp[1]))) {
        rc = 4u; goto out_unlock;
    }

    uint32_t vw = (uint32_t)(vp[2] - vp[0]), vh = (uint32_t)(vp[3] - vp[1]);

    dst_size = (vh * 33u) / 100u;
    if (dst_size < 160u) dst_size = 160u;
    if (dst_size > 340u) dst_size = 340u;
    if (dst_size > vw) dst_size = vw;
    if (dst_size > vh) dst_size = vh;
    dst_size &= ~1u;

    int32_t cx = (int32_t)((cx_q12 * vw + 2048u) >> 12);
    int32_t cy = (int32_t)((cy_q12 * vh + 2048u) >> 12);
    int32_t dst_x = cx - (int32_t)(dst_size / 2u);
    int32_t dst_y = cy - (int32_t)(dst_size / 2u);
    if (dst_x < 0) dst_x = 0;
    if (dst_y < 0) dst_y = 0;
    if (dst_x > (int32_t)(vw - dst_size)) dst_x = (int32_t)(vw - dst_size);
    if (dst_y > (int32_t)(vh - dst_size)) dst_y = (int32_t)(vh - dst_size);

    uint32_t want_hud = (want_dbg && vw >= ZF_SP_HUD_W + 16u && vh >= ZF_SP_HUD_H + 16u) ? 1u : 0u;
    if (want_hud) {
        char hud_text[56];
        uint32_t p = 0u;
        const int32_t values[] = {
            c->last_full_cy, c->last_canvas_h, grid_ok ? cr[0] : -1, grid_ok ? cr[1] : -1,
            dst_y+(int32_t)(dst_size/2u)-(int32_t)(vh/2u), (int32_t)((now/100u)%1000u),
            live, app_state<=35u ? (int32_t)app_state : -1, (int32_t)layout_mode,
            rf<=3u ? (int32_t)rf : -1
        };
        unsigned field=0;
        for (const char *fmt="Y:#/# G:#,# D:# T:# M:# A#L#F#"; *fmt && p+1u<sizeof hud_text; ++fmt) {
            if (*fmt=='#') {
                p=append_i32(hud_text,p,sizeof hud_text,values[field++]);
                if (!is_loupe && field==7u) break;
            } else hud_text[p++]=(*fmt=='G' && estimated) ? 'E' : *fmt;
        }
        hud_text[p]=0;
        sp_render_hud((uint32_t *)(void *)(shm + ZF_SP_SHM_HUD_OFF), hud_text, in_focus);
    }

    uint64_t bind_1x1 = UINT64_C(0x0001000100000000);
    CALL(FN_TRANS_CLEAR, void (*)(const void *, const uint32_t *, void *))(&bind_1x1, &dims, 0);
    CALL(FN_GFX_ACQUIRE, void (*)(void))();

    /* Separate a pending context error before we set any drawing state. */
    uint32_t prior_error=CALL(FN_VG_GET_ERR, uint32_t (*)(void))();
    static const uint16_t keys[7] = { 0x1131u, 0x1100u, 0x1102u, 0x1104u, 0x1105u, 0x1130u, 0x1170u };
    static const uint16_t defs[7] = { 0u, 0x1400u, 2u, 0x2000u, 0x1f00u, 0u, 0u };
    uint32_t saved[7], old_clear[4];
    uint64_t zero_clear[2] = { 0u, 0u };
    for (uint32_t i = 0u; i < 7u; ++i) saved[i] = CALL(FN_VG_GETI, uint32_t (*)(uint32_t))(keys[i]);
    CALL(FN_VG_GETFV, void (*)(uint32_t, int32_t, void *))(0x1121u, 4, old_clear);
    for (uint32_t i = 0u; i < 7u; ++i) CALL(FN_VG_SETI, void (*)(uint32_t, int32_t))(keys[i], (int32_t)defs[i]);
    CALL(FN_VG_SETFV, void (*)(uint32_t, int32_t, const void *))(0x1121u, 4, zero_clear);

    uint32_t left = (uint32_t)vp[0] + (uint32_t)dst_x;
    uint32_t bottom = surf_h - (uint32_t)vp[1] - ((uint32_t)dst_y + dst_size);
    uint32_t scale_f32 = (dst_size == ZF_SP_RETICLE_W) ? 0x3f800000u : ratio_f32(dst_size, ZF_SP_RETICLE_W);
    uint64_t cur_pack = (uint64_t)(uint16_t)left | ((uint64_t)(uint16_t)bottom << 16) |
                        ((uint64_t)(uint16_t)dst_size << 32) | ((uint64_t)(uint16_t)dst_size << 48);



    SpHistory *hist=history_for(c,dev,target,dims);
    if (hist->hud && !want_hud) {
        CALL(FN_VG_CLEAR, void (*)(int32_t, int32_t, int32_t, int32_t))(
            (int32_t)vp[0]+12, (int32_t)(surf_h-vp[3])+12, ZF_SP_HUD_W, ZF_SP_HUD_H);
        hist->hud = 0u;
    }
    /* Replace our pixels instead of compositing a translucent ring
       over the previous ring every frame. */
    uint32_t rp[5] = { ZF_SP_RETICLE_W, ZF_SP_RETICLE_H, left, bottom, scale_f32 };
    uint32_t vg_stage=9u;
    uint32_t vg_err=CALL(FN_VG_GET_ERR, uint32_t (*)(void))();
    if (!vg_err)
        vg_err=vg_draw_layer(ft,shm+ZF_SP_SHM_RETICLE_OFF,rp,&hist->trail,
                             (switched || c->parked) ? 0u : cur_pack,&vg_stage);
    /* Upload precedes clear_trail, so a fresh image can retry safely. */
    uint32_t retry=vg_err==0x1000u && vg_stage==2u && is_loupe;
    if (retry)
        vg_err=vg_draw_layer(ft,shm+ZF_SP_SHM_RETICLE_OFF,rp,&hist->trail,
                             (switched || c->parked) ? 0u : cur_pack,&vg_stage);
    if (!vg_err) sp_record_rect(hist,cur_pack,now);

    if (!vg_err && want_hud) {
        uint32_t hp[5] = { ZF_SP_HUD_W, ZF_SP_HUD_H,
                           (uint32_t)vp[0] + 12u,
                           surf_h - (uint32_t)vp[1] - ((vh - ZF_SP_HUD_H - 12u) + ZF_SP_HUD_H), 0x3f800000u };
        vg_err = vg_draw_layer(ft, shm + ZF_SP_SHM_HUD_OFF, hp, 0, 0, &vg_stage);
        if (vg_err) vg_stage+=4u;
        hist->hud = 1u;
    }

    CALL(FN_VG_SETFV, void (*)(uint32_t, int32_t, const void *))(0x1121u, 4, old_clear);
    for (uint32_t i = 7u; i-- > 0u; ) CALL(FN_VG_SETI, void (*)(uint32_t, int32_t))(keys[i], (int32_t)saved[i]);
    CALL(FN_GFX_RELEASE, void (*)(void))();

    if (repair && !vg_err) {
        /* Only expose a complete frame. We now own the enable bit and
           must release it on hide, even if it was on at first attach. */
        CALL(FN_TGT_ENABLE, void (*)(uint32_t, uint32_t, uint32_t, uint32_t))(dev, 1u, target, 1u);
        c->orig_target_enabled=0u;
        if (recovery->repairs<255u) ++recovery->repairs;
    }
    c->yielded=repair && vg_err;
    if (switched && !vg_err) {
        /* A global surface can survive LCD/EVF rebinding. Do not treat
           our previous SET_VIS(1) as stock ownership after that switch. */
        if (!handoff) c->orig_visible = before&1u;
        c->orig_target_enabled = flags>>1;
        c->active_view = initial_view;
        c->active_surface=(uintptr_t)surface;
        c->active_dev = dev; c->active_target = target; c->overlay_active = 1u;
        if (acquire & SP_ENABLED)
            CALL(FN_TGT_ENABLE, void (*)(uint32_t, uint32_t, uint32_t, uint32_t))(dev, 1u, target, 1u);
        if (acquire & SP_VISIBLE)
            CALL(FN_GUI_SET_VIS, void (*)(void *, uint32_t))(surface, 1u);
    }
    if (!vg_err && is_loupe) {
        /* Distinguish a new loss after recovery from a failing retry loop.
           Never clear the backoff merely because we issued TGT_ENABLE. */
        if (recovery->attempt && !repair && !switched && same && !rebound &&
            !returning && !c->parked && flags==SP_BOTH && lv_ok &&
            plane_flags(ft,surface,dev,target)==SP_BOTH) {
            if (!healthy_since || now-c->zoom.last_frame>80u) healthy_since=now;
            recovery->healthy_since=healthy_since;
            if (now-healthy_since>=100u && frame_token!=recovery->token)
                recovery->attempt=recovery->healthy_since=0u;
            recovery->token=frame_token;
        }
        c->zoom.last_frame=now;
        c->zoom.valid_frame=1u;
    }
    if (!vg_err && returning) {
        c->zoom.result=missing ? SP_Z_REOPEN : SP_Z_BACK;
        c->zoom.return_dev=0u;
    }
    if (!vg_err && c->parked) {
        if (!switched && !(flags&SP_VISIBLE))
            CALL(FN_GUI_SET_VIS, void (*)(void *,uint32_t))(surface,1u);
        c->parked=0u;
    }
    if (log) log->detail=(vg_err&65535u)|(vg_stage<<16)|
        (plane_flags(ft,surface,dev,target)<<20)|(1u<<22)|(retry<<23)|
        ((prior_error ? (prior_error&127u)|128u : 0u)<<24);
    if (log) log->decision=(vg_err ? TR_VG_FAIL : TR_SUBMIT)|((uint32_t)repair<<8)|
                            (in_focus<<9)|(acquire<<10);
    if (vg_err) sp_note_pause(c,6u,app_state,layout_mode,rf);
    else if (is_loupe && !fixed) c->confirmed_xy=c->follow.shown;
    c->suppress_orig_box = (!vg_err && lv_ok) ? dev : 0u;
    uint32_t drawn = vg_err ? 8u : lv_ok ? 10u : 9u;
    if (drawn >= c->progress || c->progress == 11u) {
        c->progress = drawn;
        c->diag_dev = dev;
        c->page_unknown = page_result < 0;
        c->draw_error = vg_err;
    }
    CALL(FN_MUTEX_REL, void (*)(void *))(mtx);
    CALL(FN_COMP_SUBMIT, void (*)(void *, uint32_t, uint32_t))(
        (void *)(uintptr_t)ft[FN_MENU_PROG], 1u << (target & 7u), dev);
    return vg_err ? (0x100u | vg_err) : 0u;

out_unlock:
    recovery->samples=0u;
wait_target:
    CALL(FN_MUTEX_REL, void (*)(void *))(mtx);
    c->suppress_orig_box = 0u;
    if (c->confirmed_xy && !fixed && is_loupe) c->resume=1u;
    if (rc) {
        c->draw_error=(uint32_t)rc;
        sp_note_pause(c,6u,app_state,layout_mode,rf);
    }
    return rc;
}

__attribute__((section(".text.entry"), used))
uint64_t zf_splitprism_stub_entry(uint64_t op, uint64_t shm_va, uint64_t time_ms, uint64_t slot) {
    if ((shm_va & 7u) || !safe_can_read_dram(shm_va, ZF_SP_SHM_TOTAL_BYTES)) return 0xffu;
    const uint32_t *ft = g_fn_tab; __asm__("" : "+r"(ft));
    uint8_t *shm = (uint8_t *)(uintptr_t)shm_va;
    ZfSplitCtrl *c = (ZfSplitCtrl *)(void *)shm;
    if (op == ZF_SP_OP_TICK) {
        SpFrame *log=slot && slot<=SP_TRACE_BATCH ? (SpFrame *)(void *)(shm+SP_TRACE_OFF)+(slot-1u) : 0;
        uint64_t rc=do_tick(ft,shm,(uint32_t)time_ms,log);
        if (log) {
            log->best=c->progress|(c->sample_miss<<8)|(c->seen<<16);
            log->last_pause=c->last_pause;
            log->zoom=c->zoom.phase|(c->zoom.result<<8)|(c->zoom.pending<<16)|(c->zoom.return_dev<<24);
            log->transitions=(c->zoom.starts&65535u)|(c->zoom.ends<<16);
            log->hook_seq=c->hook_seq;
            log->canvas=c->hook_can_wh;
            log->confirmed=c->confirmed_xy;
            log->overlay=c->overlay_active|(c->yielded<<1)|(c->parked<<2)|(c->resume<<3)|
                (c->orig_visible<<4)|(c->orig_target_enabled<<5)|(c->gate.open<<6)|
                (c->suppress_orig_box<<8)|(c->active_dev<<16)|(c->active_target<<24);
            log->recover=c->recovery.samples|((uint32_t)c->recovery.losses<<8)|
                         ((uint32_t)c->recovery.repairs<<16)|(c->zoom.early<<24);
            log->masks=c->ui_last;
        }
        return rc;
    }
    if (op == ZF_SP_OP_HIDE) {
        uint32_t vid, vst;
        query_view(ft, &vid, &vst);
        return do_hide(ft, c, vst==1u ? vid : UINT32_MAX);
    }
    return 0xfeu;
}
