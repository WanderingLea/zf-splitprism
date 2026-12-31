#define SP_MAIN 1
/* Zf C 3.01 L07 controller. No drawing or display hook. */
#include <stdint.h>
#include "zf_splitprism_shared.h"
static inline int sp_iabs(int n){return n<0?-n:n;}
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

/* Poll the stock focus coordinates. L07 installs no rectangle hook. */
static __attribute__((noinline)) void update_latched_focus(const uint32_t *ft, ZfSplitCtrl *c, uint32_t dev) {
    int have_snap = 0, polling = 0;
    int16_t orig_x = 0, orig_y = 0, can_w = 0, can_h = 0;
    uint16_t lx0 = 0u, ly0 = 0u, lx1 = 0u, ly1 = 0u;
    uint32_t box_dev = dev;

    {
        /* Recheck the backing data, without patching the stock box draw. */
        polling = 1;
        uint16_t check[6];
        uint16_t cnt = 0u, b0[6];
        if (safe_copy_dram(ADDR_FB_ORIGIN_X, &orig_x, 2u) &&
            safe_copy_dram(ADDR_FB_ORIGIN_Y, &orig_y, 2u) &&
            safe_copy_dram(ADDR_FB_CANVAS_W, &can_w, 2u) &&
            safe_copy_dram(ADDR_FB_CANVAS_H, &can_h, 2u) &&
            safe_copy_dram(dev==2u ? ADDR_FB_HDMI_COUNT : ADDR_FB_MAIN_COUNT, &cnt, 2u) &&
            cnt == 1u &&
            safe_copy_dram(dev==2u ? ADDR_FB_HDMI_BOXES : ADDR_FB_MAIN_BOXES, b0, 12u) &&
            safe_copy_dram(ADDR_FB_MAIN_BOXES,check,12u) &&
            check[2]==b0[2] && check[3]==b0[3] && check[4]==b0[4] && check[5]==b0[5]) {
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


// Only the paired L07 plugin owns this port. No fallback to other versions.
static uint64_t *l07_port(void) {
    const uint64_t addr=UINT64_C(0x0a02816400);
    const uint32_t *s=(const uint32_t *)(uintptr_t)addr;
    if(!safe_can_read_dram(addr,72) || __atomic_load_n(s+3,__ATOMIC_ACQUIRE)!=1u ||
       s[0]!=0x5a465354u || s[1]!=3 || s[5] || s[6]!=874 ||
       s[7]!=213440 || s[8]!=196608 || s[9]!=310656 ||
       s[11]!=0x098217a3u || s[12]!=s[11])return 0;
    uint64_t base=(uint64_t)s[16]|((uint64_t)s[17]<<32);
    if((base&4095u) || base<ZF_SP_DRAM_MIN || base>ZF_SP_DRAM_MAX-524096u)return 0;
    uint64_t va=base+213440-16;
    if(!safe_can_read_dram(va,16))return 0;
    uint64_t *port=(uint64_t *)(uintptr_t)va;
    return port[0]==UINT64_C(0x374c5443465a3037) ? port+1 : 0;
}

static uint32_t l07_control(const uint32_t *ft,ZfSplitCtrl *c,uint32_t now) {
    uint32_t view,state,layout;
    uint32_t dev=query_active_dev(ft);
    uint32_t cmd=(1u<<31)|((dev==4u)<<28)|((c->cfg_position==1u)<<29);
    if(!c->cfg_mode || c->cfg_mode>6u || (dev!=1 && dev!=4) ||
       (c->cfg_display && c->cfg_display!=(dev==4u?1u:2u)))return cmd;
    if(!query_view(ft,&view,&state) || sp_live_page(view,state,&layout)!=SP_PAGE_LIVE ||
       sp_lv_zoom()!=0)return cmd|(1u<<30);
    uint32_t app=sp_applv_state();
    if(app==UINT32_MAX || app==17u || ((c->cfg_guard&2u)&&sp_release_contact()!=0))
        return cmd|(1u<<30);
    uint32_t mode=CALL(FN_PROP_GET,uint32_t (*)(uint32_t))(0x1f25u);
    if(mode!=0u)return cmd|(1u<<27);
    if(c->active_dev!=dev || c->cfg_reset_filter || c->resume!=c->cfg_position){
        for(unsigned j=0;j<sizeof(c->follow);j++)((volatile uint8_t *)&c->follow)[j]=0;
        c->latched_valid=c->green_point=c->cfg_reset_filter=0;
        c->active_dev=dev; c->resume=c->cfg_position;
        for(unsigned j=0;j<sizeof(c->split);j++)((volatile uint8_t *)&c->split)[j]=0;
    }
    uint32_t x=2048,y=2048,rf=0;
    if(!c->cfg_position){
        update_latched_focus(ft,c,dev);
        int16_t cell[2]={0,0};
        int ok=safe_copy_dram(ADDR_AF_BASE,cell,4u) &&
                (uint16_t)cell[0]<29u && (uint16_t)cell[1]<17u;
        if(c->latched_valid){
            x=c->latched_cx_q12;y=c->latched_cy_q12;
            sp_follow_grid(&c->follow,ok,cell[0],cell[1],&x,&y);
            c->follow.updated=now;
        }else if(ok){
            x=((unsigned)cell[0]*2+1)*2048/29;
            y=((unsigned)cell[1]*2+1)*2048/17;
        }else return cmd|(1u<<26);
    }
    uint32_t xy=x|(y<<12);
    // Fixed centre cannot claim a lock for an off-centre rangefinder.
    int16_t rf_cell[2]={0,0};
    int aligned=!c->cfg_position || (safe_copy_dram(ADDR_AF_BASE,rf_cell,4u) &&
                                      rf_cell[0]==14 && rf_cell[1]==8);
    if(aligned && safe_copy_dram(ADDR_AF_BASE+0x8cu,&rf,4u) &&
       sp_green(&c->green_last,&c->green_point,now,xy+1,rf))cmd|=1u<<23;
    unsigned aux=(c->cfg_zoom<<2)|(c->cfg_peak&3u);
    if(c->cfg_mode>=5){
        // Experimental. Use only the selected, filtered value. No fallback
        // to a stale previous shift on failed reads or off-centre fixed MF.
        int32_t raw=ZF_SP_DEFOCUS_INVALID;
        int valid=aligned && safe_copy_dram(ADDR_PDAF_STATE_BASE+0x24,&raw,4u)
                  && raw!=ZF_SP_DEFOCUS_INVALID && raw!=INT32_MIN;
        // This controller has no access to image contrast. Gate by data
        // validity only, without attributing a measured energy to the image.
        sp_split_step(&c->split,now,(x<<16)|y,valid?2u:0u,raw,rf,
                      ZF_SP_SENS_NORMAL,valid?8u:0u);
        int shift=valid && !(cmd&(1u<<23)) ? c->split.shift/20 : 0;
        aux=(unsigned)(8+(shift>7?7:shift< -7?-7:shift));
    }
    return cmd|(x>>2)|((y>>2)<<10)|(c->cfg_mode<<20)|(aux<<24);
}

__attribute__((section(".text.entry"),used))
uint64_t zf_splitprism_stub_entry(uint64_t op,uint64_t shm_va,uint64_t time_ms,uint64_t slot) {
    (void)slot;
    if((shm_va&7u)||!safe_can_read_dram(shm_va,4096u))return 0xffu;
    uint64_t *out=l07_port();
    if(!out)return 0x21u;
    ZfSplitCtrl *c=(ZfSplitCtrl *)(uintptr_t)shm_va;
    const uint32_t *ft=g_fn_tab; __asm__("" : "+r"(ft));
    uint32_t cmd=op==ZF_SP_OP_TICK ? l07_control(ft,c,(uint32_t)time_ms):0;
    if(!((cmd>>20)&7u))c->active_dev=0;
    uint64_t ticks;
    __asm__ volatile("mrs %0,cntvct_el0" : "=r"(ticks));
    __atomic_store_n(out,cmd?((ticks>>16)<<32)|cmd:0,__ATOMIC_RELEASE);
    return 0;
}
