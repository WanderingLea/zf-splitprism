/* Host-only display adapter. Exercise do_tick/do_hide with synthetic
 * inputs and record presentation operations. No native code runs. */
static const uint32_t g_fn_tab[FN_MENU_PROG+1];
static uint32_t dev=1, layout, app, focus, rf, count=1, nav_flags, words[2];
static uint32_t popup, view_id_mock=3, vis, enabled, locks, clears, submits, shows, draws;
static uint32_t sample_ok=1, sample_x, sample_y, remap, race, binds;
static uint32_t peer, freeze_src, bad_nav, lv_zoom, bad_lv;
static uint32_t contact, frame_id, enables, vg_fail;
static uint32_t vg_pending, fail_upload;
static uint32_t mock_read_error(void) {
    uint32_t result=vg_pending;
    vg_pending=0;
    return result ? result : vg_fail;
}
static uint32_t mock_surfaces[5][0x118/4];
static int16_t cell[2]={14,8};
static uint64_t cam_view=128;
static int safe_can_read_dram(uint64_t va,uint32_t n) {return va!=0 && n>0;}
static int safe_copy_dram(uint64_t a,void *dst,uint32_t n) {
    uint64_t v=0;
    if (a==ADDR_CURRENT_VIEW_PTR) v=cam_view;
    else if (a==ADDR_APPLV_LAYOUT_MODE) v=layout;
    else if (a==ADDR_APPLV_STATE) v=app;
    else if (a==ADDR_PAGE_STACK_VEC) v=32;
    else if (a==32 && n==24) {
        uint64_t vec[3]={8,2,64}; memcpy(dst,vec,n);return 1;
    } else if (a==72) v=128;
    else if (a==128 && n==40) {
        uint64_t page[5]={0x061d0005,0,0,0,popup}; memcpy(dst,page,n);return 1;
    } else if (a==ADDR_AF_BASE) {memcpy(dst,cell,4);return 1;}
    else if (a==ADDR_AF_BASE+0x8cu) v=rf;
    else if (a==ADDR_FB_MAIN_COUNT) v=count;
    else if (a==0x0a034071a8ull) {assert(n==4);v=contact;}
    else if (a==0x0a03ccbbbcull) {assert(n==4); if(bad_lv) return 0; v=lv_zoom;}
    else if (a==0x0a0341cf10ull) {if(bad_nav) return 0; v=nav_flags;}
    else if (a==0x0a03cc0c94ull) {memcpy(dst,words,8);return 1;}
    else return 0;
    assert(n<=8);memcpy(dst,&v,n);return 1;
}
static uint32_t display_size(uint64_t base,uint64_t *src) {
    static uint32_t id;
    *src=freeze_src ? 42u : ++id;
    return 720u|(480u<<16);
}
static int sample_liveview_crop(uint8_t *shm,uint32_t x,uint32_t *y,
        uint32_t w,uint32_t h,uint32_t size,uint32_t device,int step,
        int32_t *cx,int32_t *cy,uint32_t *lw,uint32_t *ls,uint32_t *token) {
    if (!freeze_src) ++frame_id;
    *token=frame_id;
    sample_x=x;sample_y=*y;
    if (race) { lv_zoom=nav_flags=words[0]=1;race=0; }
    return sample_ok;
}
static uint32_t mock_dims(void) {return dev==1 ? 720u|(480u<<16) : 1280u|(960u<<16);}
static int backing(uint16_t *r) {
    r[0]=r[1]=0;r[2]=(uint16_t)mock_dims();r[3]=mock_dims()>>16;
    return 1;
}
static void present(unsigned visible) {
    assert(locks && !(popup && visible));
    vis=visible;shows+=visible;
}
static void bind_mock(void) { assert(locks && !popup); ++binds; }
static void paint(void) {
    assert(locks && !popup && layout!=9 && app!=17);
    assert(!lv_zoom && !bad_lv);
    ++draws;
}
static void clear_mock(void) {assert(locks && !popup); ++clears;}
static void submit_mock(void) {assert(!locks && !popup); ++submits;}
#define CALL(id,sig) mock_##id
#define mock_FN_VIEW_ID(...) view_id_mock
#define mock_FN_VIEW_STATE(...) 1u
#define mock_FN_EVF_DEV() dev
#define mock_FN_DISP_ACTIVE() dev
#define mock_FN_PROP_GET(...) focus
#define mock_FN_FB_DIV_X(...) 1u
#define mock_FN_FB_DIV_Y(...) 1u
#define mock_FN_GLOBAL_SURF(x,i) mock_surfaces[i]
#define mock_FN_GLOBAL_TGT(i) ((i)==4 && remap ? 3u : (i))
#define mock_FN_MUTEX_ACQ(...) do {assert(!locks);locks=1;} while(0)
#define mock_FN_MUTEX_REL(...) do {assert(locks);locks=0;} while(0)
#define mock_FN_GUI_GET_VIS(s) ((void *)(s)==(void *)mock_surfaces[4] ? vis : ((void *)(s)==(void *)mock_surfaces[0] && peer))
#define mock_FN_GUI_SET_VIS(s,v) present(v)
#define mock_FN_TGT_ENABLED(d,l,t) ((t)==0u ? peer : enabled)
#define mock_FN_TGT_ENABLE(a,b,c,v) do {assert(locks && !popup);enabled=(v);enables+=(v);} while(0)
#define mock_FN_BACKING_RECT(a,b,c,r) backing(r)
#define mock_FN_GUI_SURF_INIT(s,d) do { memcpy((uint8_t *)(s)+0x108,(d)+0x70,12); vis=(d)[0x22]; } while(0)
#define mock_FN_GUI_BIND(s) bind_mock()
#define mock_FN_GUI_DIMS(s) mock_dims()
#define mock_FN_COMP_SUBMIT(...) submit_mock()
#define mock_FN_VG_CLEAR(...) clear_mock()
#define mock_FN_VG_DRAW_IMG(...) paint()
#define mock_FN_VG_CREATE_IMG(...) 1u
#define mock_FN_VG_GET_ERR() mock_read_error()
#define mock_FN_VG_GETI(...) 0u
#define mock_FN_VG_SETI(...) ((void)0)
#define mock_FN_VG_GETFV(...) ((void)0)
#define mock_FN_VG_SETFV(...) ((void)0)
#define mock_FN_VG_LOAD_MAT(...) ((void)0)
#define mock_FN_VG_GET_MAT(...) ((void)0)
#define mock_FN_VG_IMG_SUBDATA(...) do { if (fail_upload) { --fail_upload; vg_pending=0x1000u; } } while(0)
#define mock_FN_VG_DESTROY_IMG(...) ((void)0)
#define mock_FN_GFX_RELEASE() ((void)0)
#define mock_FN_GFX_ACQUIRE() ((void)0)
#define mock_FN_TRANS_CLEAR(...) ((void)0)
