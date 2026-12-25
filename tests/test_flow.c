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
        do_tick(g_fn_tab,shm,now);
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
    nav_flags=words[0]=0;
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
        count=0;tick(15);tap(360,240);tick(15);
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
    /* A visible stock surface is retained through a modal. If the
       camera disables it inside zoom, wait for the camera to restore it. */
    memset(shm,0,sizeof shm);
    c->cfg_mode=ZF_SP_MODE_MF_LOUPE;
    vis=enabled=1;
    count=1;cell[0]=14;
    tap(180,120);tick(25);check_point(1024,1024);
    n=draws;popup=1;tick(25);assert(vis && enabled && draws==n);
    popup=0;tick(25);check_point(1024,1024);
    words[1]=1;nav_flags=256;tick(20);assert(vis && enabled);
    enabled=0;n=draws;
    nav_flags=words[1]=0;tick(50);assert(!enabled && draws==n);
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
    puts("PASS: do_tick and do_hide, RF sweep, A0/L0 inset, zoom race, camera UI, popup, LCD-EVF, OK");
}
