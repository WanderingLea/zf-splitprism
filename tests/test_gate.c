#include <stdint.h>
#include <assert.h>
#include <stdio.h>
#include <string.h>
#define ADDR_APPLV_LAYOUT_MODE 1
#define ADDR_PAGE_STACK_VEC 16
#define ADDR_APPLV_STATE 2
#define SHOOTING_VIEW_ID 3
static uint32_t layout, app, navpair[2];
static uint8_t flags[2];
static int unknown, popup, child, wrong_page, invalid_size;
static int safe_copy_dram(uint64_t a,void *dst,uint32_t n) {
    uint64_t v=0;
    if (a==1) v=layout;
    else if (unknown) return 0;
    else if (a==0x0a0341cf10ull && n==2) {memcpy(dst,flags,n);return 1;}
    else if (a==0x0a03cc0c94ull && n==8) {memcpy(dst,navpair,n);return 1;}
    else if (a==2) v=app;
    else if (a==16 && n==8) v=32;
    else if (a==32 && n==24) {
        uint64_t vec[3]={invalid_size?4:8,2,64};
        memcpy(dst,vec,n); return 1;
    } else if (a==72 && n==8) v=128;
    else if (a==128 && n==40) {
        uint64_t page[5]={wrong_page?0x061e0005:0x061d0005,child,0,0,popup};
        memcpy(dst,page,n); return 1;
    } else return 0;
    memcpy(dst,&v,n);
    return 1;
}
#include "../src/liveview_gate.h"
#include "../src/zf_splitprism_shared.h"
int main(void){
    uint32_t out;
    assert(sp_keep_loupe(1,1,1,0));
    assert(!sp_keep_loupe(0,1,1,0));
    assert(!sp_keep_loupe(1,0,1,0));
    assert(!sp_keep_loupe(1,1,0,0));
    assert(!sp_keep_loupe(1,1,1,17));
    uint32_t last=0, point=0;
    assert(!sp_green(&last,&point,0,1,0));
    assert(sp_green(&last,&point,10,1,1));
    assert(sp_green(&last,&point,90,1,2));
    assert(!sp_green(&last,&point,100,1,3));
    assert(sp_green(&last,&point,110,1,1));
    assert(!sp_green(&last,&point,120,2,2));
    SpBoxGate g = {0}, boot = {0};
    for (uint32_t t=0; t<=400; t+=20) {
        int result=sp_box_gate(&boot,0,2u*(1u+t/100u),t);
        assert(result==(t==400 ? SP_SHOW : SP_HIDE));
    }
    /* With lens stowed, isolated focus draws and short half-press bursts
       must not submit even one frame or trigger a subsequent clear. */
    uint32_t seq = 0;
    for (uint32_t t=0; t<5000; t+=20) {
        uint32_t pulse = t%500 < 120;
        if (pulse) seq+=2;
        assert(sp_box_gate(&g,pulse,seq,t)==SP_HIDE);
    }
    for (uint32_t t=5000;t<5320;t+=20)
        assert(sp_box_gate(&g,1,seq,t)==SP_HIDE);
    assert(sp_box_gate(&g,1,seq,5320)==SP_SHOW);
    assert(sp_box_gate(&g,0,seq,5340)==SP_HOLD);
    assert(sp_box_gate(&g,1,seq,5400)==SP_SHOW);
    assert(sp_box_gate(&g,0,seq,5420)==SP_HOLD);
    assert(sp_box_gate(&g,0,seq,5600)==SP_HIDE);
    assert(sp_box_gate(&g,0,seq+2,5630)==SP_HIDE);
    /* Each conceptual backing buffer retains old marks until cleared. */
    for (uint32_t banks=1; banks<=SP_TRAIL; ++banks) {
        SpTrail trail={0};
        uint32_t marks[SP_TRAIL]={0};
        for(uint32_t frame=0;frame<600;frame++) {
            uint32_t slot=frame%banks;
            uint32_t next=1u+((frame<300 ? frame : frame/17u)%19u);
            for(uint32_t i=0;i<SP_TRAIL;i++)
                if(sp_needs_clear(&trail,i,next)) marks[slot]&=~(1u<<trail.rect[i]);
            marks[slot] |= 1u<<next;
            assert(marks[slot]==(1u<<next));
            sp_push_rect(&trail,next);
        }
    }
    assert(sp_at_center(1,14,8,2048,2230));
    assert(!sp_at_center(0,14,8,2048,2230));
    assert(!sp_at_center(1,14,9,2048,2230));
    assert(!sp_at_center(1,14,8,2048,3500));
    puts("PASS: half-press pulses, dropout hold, recovery, 1-6 backing buffers and center reference");
    assert(sp_live_page(3,1,&out)==1);
    popup=1;
    assert(!sp_live_page(3,1,&out));
    popup=0; child=1;
    assert(sp_live_page(3,1,&out)==0);
    child=0; wrong_page=1;
    assert(sp_live_page(3,1,&out)==0);
    wrong_page=0; invalid_size=1;
    assert(sp_live_page(3,1,&out)==-1);
    invalid_size=0; unknown=1;
    assert(sp_live_page(3,1,&out)==-1);
    unknown=0;
    assert(sp_live_page(3,1,&out)==1);
    assert(sp_viewport_ok(1,720,480));
    assert(sp_viewport_ok(1,480,720));
    assert(!sp_viewport_ok(1,720,960));
    assert(sp_surface_ok(1,720,480,720,266));
    assert(sp_surface_ok(4,1280,960,1280,472));
    assert(!sp_surface_ok(1,720,960,720,480));
    assert(!sp_surface_ok(1,720,480,128,96));
    assert(!sp_live_page(2,1,&out));
    assert(!sp_live_page(3,0,&out));
    layout=9;
    assert(sp_live_page(3,1,&out)==SP_PAGE_ZOOM);
    popup=1; assert(!sp_live_page(3,1,&out));
    popup=0; child=1; assert(!sp_live_page(3,1,&out));
    child=0; unknown=1; assert(sp_live_page(3,1,&out)<0);
    unknown=0; layout=10; assert(sp_live_page(3,1,&out)==SP_PAGE_LIVE);
    layout=3; assert(!sp_live_page(3,1,&out));
    ZfSplitCtrl c={.latch_dev=4,.latched_valid=1,.cfg_mode=1};
    c.follow.box=123;
    c.confirmed_xy=c.follow.shown=456;
    c.follow.cell=55;
    c.follow.anchor=54;
    for (unsigned t=0;t<5000;t+=5) {
        assert(!sp_native_zoom(0,0) && !sp_native_zoom(5,0) && !sp_native_zoom(6,0));
        sp_pause_follow(&c,t%10 ? 4 : 0);
        assert(c.latched_valid && c.follow.box==123 && c.follow.shown==456);
        assert(c.follow.cell==55 && c.follow.anchor==54);
    }
    sp_pause_follow(&c,1);
    assert(c.latched_valid && c.resume && c.follow.shown==456);
    c.cfg_mode=0; sp_pause_follow(&c,0);
    assert(!c.latched_valid && !c.follow.box && !c.follow.shown && !c.resume);
    assert(sp_native_zoom(17,0) && sp_native_zoom(0,9) && sp_native_zoom(5,9));
    for (unsigned flags=0;flags<4;flags++) {
        assert(sp_plane_action(0,flags)==(3u^flags));
        assert(sp_plane_action(1,flags)==(flags==3u ? 0u : SP_YIELD));
    }
    SpHistory slots[3]={0};
    unsigned mask=0;
    SpHistory *evf=sp_history(slots,&mask,4,2,960);
    sp_record_rect(evf,42,0);
    sp_record_rect(evf,101,1);
    for(unsigned i=2;i<160;i++) sp_record_rect(evf,101,i);
    sp_record_rect(sp_history(slots,&mask,1,2,480),7,100);
    assert(sp_history(slots,&mask,4,2,960)==evf && evf->trail.rect[4]==42);
    assert(sp_history(slots,&mask,4,1,960)->trail.rect[0]==0);
    assert(sp_history(slots,&mask,1,2,480)->trail.rect[0]==7);
    sp_note_ui(&c,13,0); sp_note_ui(&c,13,250); sp_note_ui(&c,9,300);
    assert(c.ui_last==13 && !c.ui_prev);
    sp_note_ui(&c,9,550);
    assert(c.ui_prev==13 && c.ui_last==9);
    sp_note_pause(&c,7,0,0,255); sp_note_pause(&c,2,0,0,3); sp_note_pause(&c,2,0,0,3);
    assert(c.prev_pause==0x070000ff && c.last_pause==0x02000003);
    for (unsigned i=0;i<16;i++) {
        flags[0]=i&1; flags[1]=(i>>1)&1;
        navpair[0]=(i>>2)&1; navpair[1]=(i>>3)&1;
        assert(sp_nav_bits()==i);
        assert(sp_nav_active(i)==((flags[0]||flags[1])&&(navpair[0]||navpair[1])));
    }
    navpair[0]=navpair[1]=2;
    assert(!sp_nav_active(sp_nav_bits()));
    unknown=1;
    assert(sp_nav_bits()==SP_NAV_UNKNOWN && !sp_nav_active(sp_nav_bits()));
    unknown=0;
    SpZoomGate pulse={0};
    assert(sp_zoom_hold(&pulse,0,1,0,1,1));
    assert(sp_zoom_hold(&pulse,0,1,5000,1,1));
    assert(sp_zoom_hold(&pulse,0,1,5010,0,0));
    assert(sp_zoom_hold(&pulse,0,1,6010,0,0));
    assert(sp_zoom_hold(&pulse,0,1,6020,0,1));
    assert(!sp_zoom_hold(&pulse,0,1,6180,0,1));
    puts("PASS: Follow persistence, native HUD yield, zoom pulse, EVF/LCD history, pause diagnostics");
    SpZoomGate zoom={0};
    layout=0; app=17;
    assert(sp_live_page(3,1,&out)==SP_PAGE_LIVE);
    for (unsigned i=0;i<100;i++) {
        layout=i==2 ? 9 : 0;
        assert(sp_zoom_hold(&zoom,layout==9 || sp_applv_state()==17,1,i*20,0,0));
    }
    app=0;
    assert(sp_zoom_hold(&zoom,0,1,2000,0,0));
    assert(sp_zoom_hold(&zoom,0,1,2100,0,0));
    assert(sp_zoom_hold(&zoom,1,0,2120,0,0));
    unknown=1;
    assert(sp_applv_state()==UINT32_MAX);
    assert(sp_zoom_hold(&zoom,0,0,3000,0,0));
    unknown=0;
    assert(sp_zoom_hold(&zoom,0,1,3020,0,0));
    assert(!sp_zoom_hold(&zoom,0,1,3180,0,0));
    SpIdleView v={0};
    for (unsigned i=0;i<=2000;i+=50) assert(!sp_idle_live(&v,1,42,i));
    for (unsigned i=0;i<=1200;i+=50)
        assert(sp_idle_live(&v,2,42+i,i+2050)==(i>=1000));
    for (unsigned t=3300;t<3600;t+=50) assert(sp_idle_live(&v,2,1242,t));
    assert(!sp_idle_live(&v,2,1242,3600));
    assert(!sp_idle_live(&v,2,21,3950));
    assert(!sp_idle_live(&v,2,0,4000));
    for (unsigned i=0;i<3000;i+=50)
        assert(!sp_idle_live(&v,1, i%500 ? 42+i : 0,4050+i));
    puts("PASS: normal, popup, unreadable page, non-shooting, inactive, zoom");
}
