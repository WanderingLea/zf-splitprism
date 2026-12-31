/* Shared module / renderer layout. Both components must be rebuilt together. */
#ifndef ZF_SPLITPRISM_SHARED_H
#define ZF_SPLITPRISM_SHARED_H

#include <stdint.h>
#include "overlay_policy.h"
#include "follow.h"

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
#ifdef SP_MAIN
#define ZF_SP_LV_CROP_W 224u
#define ZF_SP_LV_CROP_H 224u
#else
#define ZF_SP_LV_CROP_W        160u
#define ZF_SP_LV_CROP_H        128u
#endif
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
#ifdef SP_MAIN
#define ZF_SP_SHM_TOTAL_BYTES 204800u
#else
#define ZF_SP_SHM_TOTAL_BYTES  159744u
#endif

/* Menu modes */
enum {
    ZF_SP_MODE_OFF = 0u,
    ZF_SP_MODE_MF_LOUPE = 1u,       /* K2 etched look + pure optical center zoom (no split/microprism) */
    ZF_SP_MODE_MF_SPLIT = 2u,       /* Classic K2 split-prism + microprism */
    ZF_SP_MODE_MF_LOUPE_DBG = 3u,   /* MF Loupe + Debug HUD */
    ZF_SP_MODE_MF_SPLIT_DBG = 4u,   /* MF Split + Debug HUD */
#ifdef SP_MAIN
    ZF_SP_MODE_BUBBLE = 5u, ZF_SP_MODE_COUNT = 6u
#else
    ZF_SP_MODE_COUNT = 5u
#endif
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
#include "split_filter.h"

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
    uint32_t latch_dev, last_pause;
    uint32_t sample_y, sample_dev, sample_canvas, sample_size, cal_status;
    uint32_t cal_canvas[2], cal_size[2], cal_y[2];
    SpBoxGate gate;
    SpIdleView idle_view;
    uint64_t active_view;
    uint32_t rings_ready, sample_miss, center_match;
    uint32_t probe[2][2], probe_ms;
    uint8_t probe_dev[2], same_source[2];

    /* Persistent EL1 overlay & double-buffer dirty-rect state */
    uint8_t overlay_active, orig_visible, orig_target_enabled, active_dev;
    uint32_t active_target;
    uint64_t active_surface;
    uint32_t history_mask, prev_pause, seen, ui_last, ui_prev, ui_pending, ui_since;
    uint8_t yielded, parked, resume, reserved_handoff;
    uint64_t playback_surface; /* identity only, never dereferenced */
    uint32_t confirmed_xy;

    /* Latched full-screen focus point (Q12 normalized 0..4096) */
    uint32_t latched_valid;
    uint32_t last_hook_seq;
    uint32_t latched_cx_q12;
    uint32_t latched_cy_q12;
    int32_t  last_full_cy;
    int32_t  last_canvas_w;
    int32_t  last_canvas_h;

    SpSplit split;
    SpFollow follow;
    SpZoomGate zoom;
    uint32_t green_last, green_point;

    /* Live telemetry summary */
    /* Furthest stage since last configuration change. Menu entry must
       not replace the last shooting result with its own hidden state. */
    uint32_t progress, page_unknown, draw_error, diag_dev;
    SpTargetRecovery recovery;
} ZfSplitCtrl;

#define ZF_SP_HISTORY_OFF (ZF_SP_SHM_HUD_OFF + ZF_SP_HUD_BYTES)
_Static_assert(ZF_SP_HISTORY_OFF%8u==0 && ZF_SP_HISTORY_OFF+3u*sizeof(SpHistory)<=ZF_SP_SHM_TOTAL_BYTES, "history overflow");

/* No pixels or pointers on disk. One private worker, one request in
 * flight. The controller copies the batch before reusing any slot. */
#define SP_TRACE_BATCH 5u
#define SP_TRACE_OFF (ZF_SP_SHM_TOTAL_BYTES-1024u)
typedef struct {
    uint32_t scene, state, focus, rf, decision, boxes, grid, xy, sample, binding;
    uint32_t best, last_pause, zoom, transitions, hook_seq, canvas, confirmed;
    uint32_t overlay, recover, masks, detail;
} SpFrame;
_Static_assert(sizeof(SpFrame)==84 && SP_TRACE_OFF+SP_TRACE_BATCH*sizeof(SpFrame)<=ZF_SP_SHM_TOTAL_BYTES &&
               ZF_SP_HISTORY_OFF+3u*sizeof(SpHistory)<=SP_TRACE_OFF,"trace overlap");
enum { TR_WAIT=1, TR_HIDE, TR_HOLD, TR_SAMPLE, TR_MISS, TR_SWITCH, TR_LOCK,
       TR_REMAP, TR_MISSING, TR_YIELD, TR_REPAIR, TR_DRAW, TR_SUBMIT, TR_VG_FAIL, TR_HALF_HIDE };

/* A temporary pause is not an OK press. Keep the measured rectangle and
 * relative grid anchor together, including across a menu round trip. */
static inline void sp_pause_follow(ZfSplitCtrl *c, uint32_t dev) {
    c->green_point=0u;
    c->split.point=UINT32_MAX;
    c->follow.pending=0u;
    if (c->cfg_mode==ZF_SP_MODE_OFF) {
        c->resume=c->confirmed_xy=0u;
        c->follow.shown=c->follow.poll=c->follow.box=c->follow.rebased=0u;
        c->latched_valid=0u;
    }
    if (dev && dev!=c->latch_dev) {
        /* Raw canvas dimensions belong to the previous display. Keep the
           normalized selection until the next measurement on this one. */
        if (c->confirmed_xy && !c->cfg_position) c->resume=1u;
        c->latch_dev=dev;
    }
}

static inline void sp_note_pause(ZfSplitCtrl *c, uint32_t reason, uint32_t app,
                                 uint32_t layout, uint32_t rf) {
    uint32_t v=(reason<<24) | ((app&255u)<<16) | ((layout&255u)<<8) | (rf>254u ? 255u : rf);
    if (v!=c->last_pause) {
        c->prev_pause=c->last_pause;
        c->last_pause=v;
    }
}

static inline void sp_note_ui(ZfSplitCtrl *c, uint32_t state, uint32_t now) {
    if (c->ui_pending!=state) {
        c->ui_pending=state;
        c->ui_since=now;
    } else if (c->ui_last!=state && now-c->ui_since>=250u) {
        c->ui_prev=c->ui_last;
        c->ui_last=state;
    }
}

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
