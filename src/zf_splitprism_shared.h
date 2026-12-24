/* Shared module / renderer layout. Both components must be rebuilt together. */
#ifndef ZF_SPLITPRISM_SHARED_H
#define ZF_SPLITPRISM_SHARED_H

#include <stdint.h>
#include "overlay_policy.h"

/* Free zero-filled executable DRAM cave: 0x41282000..0x41287FFF (6 pages = 24 KiB verified 100% zero) */
#define ZF_SP_CAVE_VA          UINT64_C(0x41282000)
#define ZF_SP_CAVE_MAX_BYTES   0x6000u

/* Stock focus-box rect drawer entry (sub sp, sp, #0x50 = 0xd10143ff) */
#define ZF_SP_RECT_DRAW_VA     UINT64_C(0x403fb220)
#define ZF_SP_RECT_ORIG_INSN   UINT32_C(0xd10143ff)

/* DRAM bounds for safe EL1 address checks */
#define ZF_SP_DRAM_MIN         UINT64_C(0x0a00000000)
#define ZF_SP_DRAM_MAX         UINT64_C(0x0a40000000)
#define ZF_SP_PAR_PA_MASK      UINT64_C(0x0000fffffffff000)

/* Nikon FM2/F3 Type K2 optical focusing screen canvas (160x160 RGBA8) */
#define ZF_SP_RETICLE_W        160u
#define ZF_SP_RETICLE_H        160u
#define ZF_SP_RETICLE_STRIDE   (ZF_SP_RETICLE_W * 4u)
#define ZF_SP_RETICLE_BYTES    (ZF_SP_RETICLE_STRIDE * ZF_SP_RETICLE_H) /* 102,400 B */

/* LiveView NV12 crop copied by EL1 around active focus point */
#define ZF_SP_LV_CROP_W        160u
#define ZF_SP_LV_CROP_H        128u
#define ZF_SP_LV_Y_BYTES       (ZF_SP_LV_CROP_W * ZF_SP_LV_CROP_H)      /* 20,480 B */
#define ZF_SP_LV_UV_BYTES      (ZF_SP_LV_CROP_W * (ZF_SP_LV_CROP_H / 2u)) /* 10,240 B */
#define ZF_SP_LV_TOTAL_BYTES   (ZF_SP_LV_Y_BYTES + ZF_SP_LV_UV_BYTES)   /* 30,720 B */

/* Compact telemetry debug strip */
#define ZF_SP_HUD_W            288u
#define ZF_SP_HUD_H            16u
#define ZF_SP_HUD_STRIDE       (ZF_SP_HUD_W * 4u)
#define ZF_SP_HUD_BYTES        (ZF_SP_HUD_STRIDE * ZF_SP_HUD_H)         /* 18,432 B */

/* Shared buffer layout allocated via core.memory (156 KiB = 159,744 B) */
#define ZF_SP_SHM_CTRL_OFF     0u
#define ZF_SP_SHM_LV_OFF       512u
#define ZF_SP_SHM_RETICLE_OFF  (ZF_SP_SHM_LV_OFF + ZF_SP_LV_TOTAL_BYTES)       /* 31,232 */
#define ZF_SP_SHM_HUD_OFF      (ZF_SP_SHM_RETICLE_OFF + ZF_SP_RETICLE_BYTES)   /* 133,632 */
#define ZF_SP_SHM_TOTAL_BYTES  159744u

/* Menu modes */
enum {
    ZF_SP_MODE_OFF = 0u,
    ZF_SP_MODE_MF_LOUPE = 1u,       /* K2 etched look + pure optical center zoom (no split/microprism) */
    ZF_SP_MODE_MF_SPLIT = 2u,       /* Classic K2 split-prism + microprism */
    ZF_SP_MODE_MF_LOUPE_DBG = 3u,   /* MF Loupe + Debug HUD */
    ZF_SP_MODE_MF_SPLIT_DBG = 4u,   /* MF Split + Debug HUD */
    ZF_SP_MODE_COUNT = 5u
};

/* Loupe center magnification options */
enum {
    ZF_SP_ZOOM_1_5X = 0u,
    ZF_SP_ZOOM_2_0X = 1u,
    ZF_SP_ZOOM_3_0X = 2u,
    ZF_SP_ZOOM_4_0X = 3u,
    ZF_SP_ZOOM_COUNT = 4u
};

/* Split sensitivity presets */
enum {
    ZF_SP_SENS_NORMAL = 0u,
    ZF_SP_SENS_HIGH = 1u,
    ZF_SP_SENS_LOW = 2u,
    ZF_SP_SENS_COUNT = 3u
};

/* Stub operations passed in arg0 (x0) */
enum {
    ZF_SP_OP_TICK = 0u,
    ZF_SP_OP_HIDE = 1u
};

#define ZF_SP_DEFOCUS_INVALID  INT32_C(0x7fffffff)
#define ZF_SP_HIST_LEN         8u

/* Control, atomic hook-latch, filter, and telemetry block at offset 0 of SHM (<= 512 bytes).
 * CRITICAL OFFSETS (used by naked ASM zf_sp_rect_hook):
 *   +0x00: uint32_t suppress_orig_box
 *   +0x04: uint32_t hook_seq
 *   +0x08: uint32_t hook_dev
 *   +0x0c: uint32_t hook_sw_sh    (packed u16 sw | (u16 sh << 16))
 *   +0x10: uint64_t hook_rect_u64 (packed u16 l, t, r, b)
 *   +0x18: uint32_t hook_can_wh   (atomic snapshot of 0x0A03372B14 {can_w, can_h})
 *   +0x1c: uint16_t hook_orig_x   (atomic snapshot of 0x0A03372F5C)
 *   +0x1e: uint16_t hook_orig_y   (atomic snapshot of 0x0A03372F60)
 */
typedef struct {
    /* Offset 0x00..0x1f: touched directly by zf_sp_rect_hook */
    uint32_t suppress_orig_box;
    uint32_t hook_seq;
    uint32_t hook_dev;
    uint32_t hook_sw_sh;
    uint64_t hook_rect_u64;
    uint32_t hook_can_wh;
    uint16_t hook_orig_x;
    uint16_t hook_orig_y;

    /* Offset 0x20..0x43: EL0 -> EL1 configuration */
    uint32_t cfg_mode;
    uint32_t cfg_zoom;
    uint32_t cfg_sens;
    uint32_t cfg_reset_filter;
    uint32_t cfg_display, cfg_peak, cfg_position;
    uint32_t cfg_cal_action, cfg_guard;
    uint32_t latch_dev, source_h;
    uint32_t sample_y, sample_dev, sample_canvas, sample_size, cal_status;
    uint32_t cal_canvas[2], cal_size[2], cal_y[2];
    SpBoxGate gate;
    uint32_t rings_ready, sample_miss, center_match;
    uint32_t draw_start, draw_frames, draw_rate;
    uint32_t probe[2][2], probe_dev[2], probe_ms, same_source[2];
    uint32_t source_changes, source_rate, prev_buffer;

    /* Persistent EL1 overlay & double-buffer dirty-rect state */
    uint32_t overlay_active;
    uint32_t orig_visible;
    uint32_t orig_target_enabled;
    uint32_t active_dev;
    uint32_t active_target;
    SpTrail trail;
    uint32_t trail_dev, trail_target;
    uint32_t prev_hud_drawn;

    /* Latched full-screen focus point (Q12 normalized 0..4096) */
    uint32_t latched_valid;
    uint32_t last_hook_seq;
    uint32_t latched_cx_q12;
    uint32_t latched_cy_q12;
    int32_t  last_full_cx;
    int32_t  last_full_cy;
    int32_t  last_canvas_w;
    int32_t  last_canvas_h;

    /* Anti-twitch optical filter & Schmitt-trigger focus lock state */
    int32_t  def_hist[ZF_SP_HIST_LEN];
    uint32_t hist_count;
    uint32_t hist_pos;
    int32_t  smooth_shift_q4;
    int32_t  prev_med_shift_q4;
    int32_t  dir_streak;
    uint32_t have_smooth;
    uint32_t rf_in_streak;
    uint32_t rf_out_streak;
    uint32_t lock_quiet_streak;
    uint32_t focus_locked;
    uint32_t smooth_blur;
    uint32_t last_edge_energy;
    uint32_t last_hf_sharp;

    /* Live telemetry summary */
    uint32_t view_id;
    uint32_t layout_mode;
    uint32_t focus_mode;
    uint32_t dev;
    uint32_t rf_state;
    uint32_t vp_w;
    uint32_t vp_h;
    uint32_t status_flags;
    /* Furthest stage since last configuration change. Menu entry must
       not replace the last shooting result with its own hidden state. */
    uint32_t progress, page_unknown, draw_error, diag_dev;
} ZfSplitCtrl;

_Static_assert(sizeof(ZfSplitCtrl) <= ZF_SP_SHM_LV_OFF, "ZfSplitCtrl exceeds 512 bytes");
_Static_assert(ZF_SP_SHM_HUD_OFF + ZF_SP_HUD_BYTES <= ZF_SP_SHM_TOTAL_BYTES, "SHM buffer overflow");
_Static_assert(__builtin_offsetof(ZfSplitCtrl, suppress_orig_box) == 0x00u, "offset mismatch");
_Static_assert(__builtin_offsetof(ZfSplitCtrl, hook_seq) == 0x04u, "offset mismatch");
_Static_assert(__builtin_offsetof(ZfSplitCtrl, hook_dev) == 0x08u, "offset mismatch");
_Static_assert(__builtin_offsetof(ZfSplitCtrl, hook_sw_sh) == 0x0cu, "offset mismatch");
_Static_assert(__builtin_offsetof(ZfSplitCtrl, hook_rect_u64) == 0x10u, "offset mismatch");
_Static_assert(__builtin_offsetof(ZfSplitCtrl, hook_can_wh) == 0x18u, "offset mismatch");
_Static_assert(__builtin_offsetof(ZfSplitCtrl, hook_orig_x) == 0x1cu, "offset mismatch");
_Static_assert(__builtin_offsetof(ZfSplitCtrl, hook_orig_y) == 0x1eu, "offset mismatch");
_Static_assert(__builtin_offsetof(ZfSplitCtrl, cfg_mode) == 0x20u, "offset mismatch");

#endif /* ZF_SPLITPRISM_SHARED_H */
