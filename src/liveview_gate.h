/* Z f C 3.01. 40f480d4 compares the capture state (+1cc) with this
 * persistent word, sets StartLvZoom (bit 21) or EndLvZoom (bit 22)
 * and stores the new state at 03ccbb60+5c. Read only, never consume
 * or emit the event. A missing read is not an EndLvZoom. */
#define SP_LV_ZOOM_LATCH UINT64_C(0x0a03ccbbbc)
static inline int sp_lv_zoom(void) {
    uint32_t value;
    if (!safe_copy_dram(SP_LV_ZOOM_LATCH,&value,4u) || value==UINT32_MAX) return -1;
    return value!=0u;
}

/* C 3.01 input decoder 403ef0e8..403ef14c, getter 403f0d30.
 * The rear counter maps both 1 and 2 to "pressed" at 40432638.
 * Only code 1 is observed in the on-body half-press trace. */
static inline uint8_t sp_release_contact(void) {
    uint32_t v;
    return safe_copy_dram(UINT64_C(0x0a034071a8),&v,4u) && v<=2u ? (uint8_t)v : 3u;
}

/* Navigator fields are telemetry only. The first word mirrors capture
 * +1cc, the second word and HUD flags can outlive the zoom transition. */
#define SP_NAV_FLAGS UINT64_C(0x0a0341cf10)
#define SP_NAV_WORDS UINT64_C(0x0a03cc0c94)
#define SP_NAV_UNKNOWN 16u
static inline uint32_t sp_nav_bits(void) {
    uint8_t f[2];
    uint32_t w[2];
    if (!safe_copy_dram(SP_NAV_FLAGS,f,2u) ||
        !safe_copy_dram(SP_NAV_WORDS,w,8u)) return SP_NAV_UNKNOWN;
    return (f[0]!=0u) | ((f[1]!=0u)<<1) | ((w[0]==1u)<<2) | ((w[1]==1u)<<3);
}
static inline int sp_nav_active(uint32_t bits) {
    return (bits&3u) && (bits&12u);
}

enum { SP_PAGE_LIVE=1, SP_PAGE_ZOOM=2 };
/* Zf C3.01 APPLV state 17 is independent of HUD layout 9.
 * See QHXWL/zf-battery, src/zf_battery_pins.h. */
static inline uint32_t sp_applv_state(void) {
    uint32_t state=UINT32_MAX;
    if (!safe_copy_dram(ADDR_APPLV_STATE,&state,4u) || state>35u) return UINT32_MAX;
    return state;
}
static __attribute__((noinline)) int sp_live_page(uint32_t view_id, uint32_t view_state, uint32_t *out_layout) {
    uint32_t lm=99u;
    (void)safe_copy_dram(ADDR_APPLV_LAYOUT_MODE,&lm,4u);
    *out_layout=lm;
    if (view_id!=SHOOTING_VIEW_ID || view_state!=1u || (lm!=0u && lm!=9u && lm!=10u)) return 0;
    uint64_t ptr=0, top=0;
    struct { uint32_t elem,pad,count,pad2; uint64_t items; } vec;
    struct { uint16_t group,id; uint32_t pad; uint64_t child,unused[2],overlay; } page;
    _Static_assert(sizeof(vec)==24 && sizeof(page)==40,"unexpected page ABI");
    if (!safe_copy_dram(ADDR_PAGE_STACK_VEC,&ptr,8u) || !ptr || (ptr&7u) ||
        !safe_copy_dram(ptr,&vec,24u) || vec.elem!=8u || !vec.count ||
        vec.count>64u || !vec.items || (vec.items&7u) || vec.items>UINT64_MAX-512u ||
        !safe_copy_dram(vec.items+8u*(vec.count-1u),&top,8u) || !top || (top&7u) ||
        !safe_copy_dram(top,&page,40u)) return -1;
    if (page.group!=5u || page.id!=0x61du || page.child || page.overlay) return 0;
    /* Native zoom permits removal of our previous overlay only. */
    return lm==9u ? SP_PAGE_ZOOM : SP_PAGE_LIVE;
}
