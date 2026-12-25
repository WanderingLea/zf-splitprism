#include <assert.h>
#include <stdio.h>
#include <string.h>
#define SP_FLOW_TEST
#include "../src/stub_render.c"

static _Alignas(8) uint8_t shm[ZF_SP_SHM_TOTAL_BYTES];
static ZfSplitCtrl *c=(void *)shm;
static uint32_t now;
static void tick(unsigned loops) {
    for (unsigned i=0;i<loops;i++) {
        now+=20;
        zf_splitprism_stub_entry(ZF_SP_OP_TICK,(uintptr_t)shm,now,1);
        assert(!locks);
    }
}
static void tap(unsigned x,unsigned y) {
    c->hook_dev=dev;
    c->hook_can_wh=mock_dims();
    c->hook_seq+=2;
    c->hook_rect_u64=(x-5ull)|((y-5ull)<<16)|((x+5ull)<<32)|((y+5ull)<<48);
}
static void check_point(uint32_t x,uint32_t y) {
    if (!vis || !enabled || c->suppress_orig_box!=dev || x!=sample_x || y!=sample_y) fprintf(stderr,"t=%u p=%u drawn=%u vis=%u en=%u dev=%u sup=%u sample=%u,%u expected=%u,%u\n",now,c->progress,draws,vis,enabled,dev,c->suppress_orig_box,sample_x,sample_y,x,y);
    assert(vis && enabled && c->suppress_orig_box==dev);
    assert(sample_x==x && sample_y==y);
}
/* No menu or view change between entry and recovery. */
static void test_exit(unsigned display, unsigned fixed, unsigned no_box, unsigned missing) {
    memset(shm,0,sizeof shm);
    memset(mock_surfaces,0,sizeof mock_surfaces);
    dev=display; vis=enabled=peer=count=1; app=layout=focus=popup=0;
    c->cfg_mode=fixed ? ZF_SP_MODE_MF_LOUPE : ZF_SP_MODE_MF_LOUPE_DBG;
    c->cfg_position=fixed;
    unsigned x=fixed ? 2048 : 1024;
    tap(dev==4 ? 320 : 180,dev==4 ? 240 : 120);
    tick(25);check_point(x,x);
    for (unsigned round=0;round<2;round++) {
        unsigned n=draws;
        peer=0;lv_zoom=nav_flags=words[0]=1;
        tick(10);tap(360,240);tick(25);
        assert(draws==n && !c->suppress_orig_box);
        if (missing&1) vis=0;
        if (missing&2) enabled=0;
        count=!no_box;
        lv_zoom=nav_flags=words[0]=0;bad_lv=1;
        peer=1;tick(15);assert(draws==n);
        bad_lv=0;tick(6);assert(draws==n);
        tick(7);
        if (!no_box) check_point(x,x);
        tick(68);
        check_point(x,x);
        assert(draws>n);
        count=1;
    }
    /* Once back, a subsequent DISP hide must still win. */
    unsigned n=draws,h=shows;
    vis=0;tick(40);assert(!vis && draws==n && shows==h);
}
static void test_blocked_return(void) {
    memset(shm,0,sizeof shm);
    memset(mock_surfaces,0,sizeof mock_surfaces);
    c->cfg_mode=ZF_SP_MODE_MF_LOUPE_DBG;
    dev=4;vis=enabled=count=1;peer=0;
    tap(320,240);tick(25);check_point(1024,1024);
    peer=1;tick(10);
    unsigned n=draws;
    lv_zoom=words[1]=1;nav_flags=256;tick(30);
    assert(c->zoom.result==SP_Z_ENTER);
    popup=1;
    lv_zoom=words[1]=nav_flags=vis=enabled=count=0;
    tick(80);
    assert(draws==n && !vis && !enabled && c->zoom.result==SP_Z_SETTLE);
    popup=0;freeze_src=1;tick(85);
    assert(draws==n && !vis && c->zoom.result==SP_Z_BOX);
    freeze_src=0;peer=0;remap=1;tick(85);
    assert(draws==n && !vis && !enabled && c->zoom.result==SP_Z_BINDING);
    remap=0;sample_ok=0;tick(15);
    assert(draws==n && !vis && c->zoom.result==SP_Z_SAMPLE);
    sample_ok=1;race=1;tick(20);
    assert(draws==n && !vis && !enabled && c->zoom.result==SP_Z_ENTER);
    lv_zoom=nav_flags=words[0]=0;tick(80);
    assert(c->zoom.result==SP_Z_REOPEN);
    check_point(1024,1024);
    view_id_mock=0;tick(15);
    assert(c->zoom.result==SP_Z_REOPEN && !c->zoom.return_dev);
    view_id_mock=3;
    puts("PASS: delayed HUD, popup, frozen EVF, remap, sample miss, zoom reentry, MENU diagnostics");
}
/* During the transition the HUD can go away one tick before the
 * navigator appears. Simulate both an abrupt exit with an RF change
 * and a staged return through a lower native zoom level. */
static void test_early_yield(unsigned display,unsigned abrupt) {
    memset(shm,0,sizeof shm);
    memset(mock_surfaces,0,sizeof mock_surfaces);
    dev=display; vis=enabled=peer=count=1; app=layout=focus=popup=0;
    c->cfg_mode=ZF_SP_MODE_MF_LOUPE;
    tap(dev==4 ? 320 : 180,dev==4 ? 240 : 120);
    tick(26);check_point(1024,1024);
    unsigned n=draws;
    vis=peer=0;tick(3);
    assert(c->yielded && (c->last_pause>>24)==7 && !c->suppress_orig_box);
    lv_zoom=1;bad_nav=1;tick(40);
    if(abrupt) { rf=1;count=0; }
    else { layout=9;tick(15);layout=0;tick(10); }
    assert(draws==n && !vis && !c->suppress_orig_box);
    /* The navigation layer lags the real end indefinitely. */
    lv_zoom=bad_nav=0;nav_flags=words[1]=1;
    tick(10);count=1;
    tick(45);check_point(1024,1024);
    assert(c->zoom.result==SP_Z_REOPEN && !c->yielded);
    assert(c->zoom.early && c->zoom.starts==1 && c->zoom.ends==1);
    nav_flags=words[1]=0;
}
static void test_layout_lead(void) {
    memset(shm,0,sizeof shm);
    memset(mock_surfaces,0,sizeof mock_surfaces);
    c->cfg_mode=ZF_SP_MODE_MF_LOUPE;
    dev=1;vis=enabled=count=1;
    tap(180,120);tick(25);check_point(1024,1024);
    layout=9;tick(4);
    lv_zoom=1;vis=0;tick(30);
    layout=0;lv_zoom=0;tick(40);
    check_point(1024,1024);
    assert(c->zoom.result==SP_Z_REOPEN);
    /* A sustained manual hide preceding a zoom remains respected. */
    vis=0;tick(35);unsigned n=draws;
    lv_zoom=1;tick(30);lv_zoom=0;tick(60);
    assert(!vis && draws==n);
}
static void test_target(unsigned display) {
    memset(shm,0,sizeof shm);
    memset(mock_surfaces,0,sizeof mock_surfaces);
    SpFrame *log=(void *)(shm+SP_TRACE_OFF);
    dev=display; vis=enabled=count=1; app=layout=focus=popup=0;
    c->cfg_mode=ZF_SP_MODE_MF_LOUPE;
    tap(dev==4 ? 320 : 180,dev==4 ? 240 : 120);
    tick(25);check_point(1024,1024);
    unsigned n=draws, e=enables, h=shows;
    enabled=count=0;rf=4;contact=1;
    tick(3);
    assert(!enabled && draws==n && log->decision==TR_YIELD && c->seen==8);
    assert(log->last_pause==0x07000004 && log->state>>24==1 && log->rf==4);
    tick(2);check_point(1024,1024);
    assert(enables==e+1 && shows==h && (log->decision&511)==(TR_SUBMIT|256));
    enabled=0;tick(30);assert(!enabled);
    tick(21);check_point(1024,1024);assert(enables==e+2);
    enabled=0;freeze_src=1;tick(60);assert(!enabled);
    freeze_src=0;popup=1;tick(40);assert(!enabled);
    popup=0;app=5;tick(30);assert(!enabled);
    app=0;remap=1;tick(30);assert(!enabled);
    remap=0;tick(3);assert(!enabled);
    vg_fail=1;tick(3);assert(!enabled);
    vg_fail=0;tick(55);check_point(1024,1024);
    assert(enables==e+3 && shows==h && c->recovery.repairs==3);
    enabled=0;tick(3);lv_zoom=1;tick(60);assert(!enabled);
    lv_zoom=contact=0;count=1;tick(60);check_point(1024,1024);
    c->cfg_mode=0;tick(2);assert(!enabled);
}
static void test_half(unsigned screen) {
    memset(shm,0,sizeof shm); memset(mock_surfaces,0,sizeof mock_surfaces);
    dev=screen; contact=0; vis=enabled=count=1; rf=1;
    c->cfg_mode=ZF_SP_MODE_MF_LOUPE;
    tap(dev==4 ? 320 : 180,dev==4 ? 240 : 120);
    tick(25);check_point(1024,1024);
    contact=1;tick(10);check_point(1024,1024);
    c->cfg_guard=2;contact=0;tick(5);check_point(1024,1024);
    unsigned n=draws;
    contact=1;tick(60);
    assert(draws==n && !c->suppress_orig_box && c->last_pause>>24==9);
    assert(((SpFrame *)(shm+SP_TRACE_OFF))->decision==TR_HALF_HIDE);
    contact=0;tick(1);check_point(1024,1024);
    contact=3;tick(5);check_point(1024,1024);
    lv_zoom=1;n=draws;tick(15);contact=1;lv_zoom=0;tick(45);
    assert(draws==n && !c->suppress_orig_box);
    contact=0;tick(40);check_point(1024,1024);
    SpFrame *trace_frame=(void *)(shm+SP_TRACE_OFF);
    vg_pending=0x1000u;tick(1);check_point(1024,1024);
    assert((trace_frame->detail>>24)==128 && !(trace_frame->detail&(1u<<23)));
    fail_upload=1;tick(1);check_point(1024,1024);
    assert((trace_frame->detail&(1u<<23)) && (trace_frame->decision&255)==TR_SUBMIT);
    fail_upload=2;n=draws;tick(1);
    assert(!fail_upload && draws==n && (trace_frame->decision&255)==TR_VG_FAIL);
    tick(1);check_point(1024,1024);
    enabled=0;tick(2);assert(!enabled);
    tick(1);check_point(1024,1024);
    /* a second loss shortly after a successful recovery. */
    assert(c->recovery.attempt);
    tick(5);assert(c->recovery.attempt);
    tick(1);assert(!c->recovery.attempt);
    tick(5);contact=1;c->cfg_guard=0;enabled=0;
    tick(4);assert(!enabled);
    tick(1);check_point(1024,1024);
    freeze_src=1;tick(10);assert(c->recovery.attempt);
    freeze_src=0;enabled=0;tick(10);assert(!enabled);
    tick(31);check_point(1024,1024);
    contact=0;
}
/* switch to LCD, enter playback before the first LCD draw,
   then return without a second eye-sensor transition. */
static void test_playback(unsigned conflict, unsigned direct) {
    memset(shm,0,sizeof shm);memset(mock_surfaces,0,sizeof mock_surfaces);
    cam_view=128;view_id_mock=3;dev=4;vis=enabled=count=1;
    app=layout=focus=popup=contact=lv_zoom=0;
    c->cfg_mode=ZF_SP_MODE_MF_LOUPE;
    tap(320,240);tick(25);check_point(1024,1024);
    unsigned n=draws;
    if (!direct) {dev=1;enabled=0;tick(4);}
    cam_view=256;view_id_mock=2;
    /* playback arrives on EVF 63 ms before LCD selection. */
    if (direct) {
        tick(1);layout=14;tick(2);
        assert(c->playback_surface && !c->overlay_active && draws==n);
        if (direct==2) {
            cam_view=512;view_id_mock=3;layout=0;tick(25);
            assert(!c->playback_surface && draws>n && c->active_dev==4);
            cam_view=128;return;
        }
        dev=1;enabled=0;
    }
    layout=14;tick(40);
    assert(!c->overlay_active && c->playback_surface && draws==n);
    cam_view=384;view_id_mock=0;tick(3);
    cam_view=512;view_id_mock=3;tick(2);
    layout=0;popup=1;tick(5);assert(draws==n && !enabled);
    popup=0;
    if (conflict==1) enabled=1;
    if (conflict==2) remap=1;
    if (conflict==3) c->playback_surface++;
    if (conflict==4) now+=31000;
    unsigned seen=0;
    for (unsigned i=0;i<40;++i) {
        tick(1);
        SpFrame *f=(void *)(shm+SP_TRACE_OFF);
        if ((f->decision&255)==TR_SUBMIT && (f->binding&(1u<<29))) ++seen;
    }
    assert(!c->playback_surface);
    if (conflict) assert(!seen && draws==n);
    else {assert(seen==1 && draws>n);check_point(1024,1024);}
    remap=0;cam_view=128;
}
int main(void) {
    c->cfg_mode=ZF_SP_MODE_MF_LOUPE_DBG;
    c->cfg_peak=1;
    tap(180,120);
    tick(25);
    check_point(1024,1024);
    assert(shows==1 && draws);
    count=0;
    for(unsigned i=0;i<8;i++){
        unsigned n=draws;
        app=(i%3==0) ? 5 : (i%3==1) ? 6 : 0;
        rf=(i&1) ? 255 : i%3+1;
        tick(30);
        assert(draws==n+60 && shows==1);
        check_point(1024,1024);
    }
    app=0; count=1;
    /* A0/L0 and an active focus signal must not defeat the inset.
       A zoom beginning during sampling must not get one more draw. */
    rf=1;race=1;
    unsigned n=draws, b=binds;
    tick(1);assert(draws==n && binds==b);
    tick(40);assert(draws==n && !vis && !enabled && !c->suppress_orig_box);
    assert(c->ui_last>>27==5 && (c->seen&32));
    assert(clears && c->latched_valid);
    tap(360,240);cell[0]=4;
    tick(10);
    lv_zoom=nav_flags=words[0]=0;
    tick(40);check_point(1024,1024);
    cell[0]=14;tick(1);check_point(2048,2048);
    cell[0]=21;tap(540,360);tick(12);check_point(3072,3072);
    for(unsigned i=0;i<2;i++) {
        n=draws;app=i ? 17 : 0;layout=i ? 0 : 9;
        tick(24);assert(draws==n && !vis && !enabled);
        app=layout=0;tick(40);check_point(3072,3072);
    }
    /* Camera hides the existing target or remaps it. No forced
       rebind or visibility write until the original tuple returns. */
    for(unsigned i=0;i<3;i++) {
        n=draws;b=binds;unsigned h=shows;
        vis=i!=0;enabled=i!=1;remap=i==2;
        freeze_src=1;count=0;tick(15);tap(360,240);tick(15);freeze_src=0;
        assert(n==draws && b==binds && h==shows && !c->suppress_orig_box);
        remap=0;vis=enabled=count=1;tick(20);
        check_point(3072,3072);
    }
    dev=4;tick(24);check_point(3072,3072);
    tap(320,240);tick(5);check_point(1024,1024);
    popup=1; n=draws;b=binds;unsigned sub=submits, cl=clears;
    tick(50);
    assert(n==draws && b==binds && sub==submits && cl==clears);
    assert(!c->suppress_orig_box && !vis);
    popup=0;tick(30);check_point(1024,1024);
    assert(clears>cl);
    dev=1;tick(30);check_point(1024,1024);
    assert(c->history_mask==5);
    view_id_mock=0;tick(10);view_id_mock=3;tick(30);check_point(1024,1024);
    sample_ok=0;tick(2);sample_ok=1;tick(2);check_point(1024,1024);
    c->cfg_position=1;tick(2);check_point(2048,2048);
    c->cfg_mode=0;tick(1);assert(!c->suppress_orig_box);
    /* No focus paints at LCD boot, then a stationary native box. */
    memset(shm,0,sizeof shm);
    c->cfg_mode=ZF_SP_MODE_MF_LOUPE;
    count=0;vis=enabled=0;n=draws;
    tick(48);assert(draws==n);
    tick(10);check_point(2048,2048);
    c->cfg_mode=0;tick(1);
    /* HUD flags alone do not authorize reacquisition. */
    memset(shm,0,sizeof shm);
    c->cfg_mode=ZF_SP_MODE_MF_LOUPE;
    vis=enabled=1;
    count=1;cell[0]=14;
    tap(180,120);tick(25);check_point(1024,1024);
    n=draws;popup=1;tick(25);assert(vis && enabled && draws==n);
    popup=0;tick(25);check_point(1024,1024);
    words[1]=1;nav_flags=256;tick(20);assert(vis && enabled);
    enabled=0;n=draws;
    freeze_src=1;nav_flags=words[1]=0;tick(50);assert(!enabled && draws==n);freeze_src=0;
    enabled=1;tick(20);check_point(1024,1024);
    /* Don't activate on a cycling EVF source with only half-press pulses. */
    memset(shm,0,sizeof shm);
    c->cfg_mode=ZF_SP_MODE_MF_LOUPE_DBG;
    dev=4;vis=enabled=0;n=draws;
    for (unsigned i=0;i<120;i++) {
        count=i%25<6;
        if (count) tap(640,480);
        tick(1);
    }
    assert(draws==n && !vis && !enabled);
    count=1;tick(25);check_point(2048,2048);
    for(unsigned d=1;d<=4;d*=4)
        for(unsigned f=0;f<2;f++)
            for(unsigned q=0;q<2;q++)
                for(unsigned m=0;m<4;m++) test_exit(d,f,q,m);
    test_blocked_return();
    for(unsigned d=1;d<=4;d*=4)
        for(unsigned a=0;a<2;a++) test_early_yield(d,a);
    test_layout_lead();
    test_target(1);test_target(4);
    test_half(1);test_half(4);
    for(unsigned i=0;i<5;++i) {
        test_playback(i,0);
        test_playback(i,1);
    }
    test_playback(0,2);
    puts("PASS: playback before LCD activation, direct LCD return and EVF-only return");
    puts("PASS: playback during EVF to LCD handoff, popup, enabled target, remap, foreign surface, expiry");
    puts("PASS: half hide off/on, green alone, unknown, zoom exit, restore on LCD and EVF");
    puts("PASS: target-only loss, live buffers, throttle, remap, dialog, VG failure, native zoom and traces");
    puts("PASS: P7 before inset, abrupt RF and stepped exits on LCD and EVF");
    puts("PASS: repeated zoom returns, LCD/EVF, Fixed/Follow, static MF, missing plane bits");
    puts("PASS: do_tick and do_hide, RF sweep, A0/L0 inset, zoom race, camera UI, popup, LCD-EVF, OK");
}
