#include <stdint.h>
#include <assert.h>
#include <stdio.h>
#include <string.h>
#define ADDR_APPLV_LAYOUT_MODE 1
#define ADDR_PAGE_STACK_VEC 16
#define SHOOTING_VIEW_ID 3
static uint32_t layout;
static int unknown, popup, child, wrong_page, invalid_size;
static int safe_copy_dram(uint64_t a,void *dst,uint32_t n) {
    uint64_t v=0;
    if (a==1) v=layout;
    else if (unknown) return 0;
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
#include "../src/overlay_policy.h"
int main(void){
    uint32_t out;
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
    assert(is_clean_liveview(3,1,&out)==1);
    popup=1;
    assert(!is_clean_liveview(3,1,&out));
    popup=0; child=1;
    assert(is_clean_liveview(3,1,&out)==0);
    child=0; wrong_page=1;
    assert(is_clean_liveview(3,1,&out)==0);
    wrong_page=0; invalid_size=1;
    assert(is_clean_liveview(3,1,&out)==-1);
    invalid_size=0; unknown=1;
    assert(is_clean_liveview(3,1,&out)==-1);
    unknown=0;
    assert(is_clean_liveview(3,1,&out)==1);
    assert(sp_viewport_ok(1,720,480));
    assert(sp_viewport_ok(1,480,720));
    assert(!sp_viewport_ok(1,720,960));
    assert(sp_surface_ok(1,720,480,720,266));
    assert(sp_surface_ok(4,1280,960,1280,472));
    assert(!sp_surface_ok(1,720,960,720,480));
    assert(!sp_surface_ok(1,720,480,128,96));
    assert(!is_clean_liveview(2,1,&out));
    assert(!is_clean_liveview(3,0,&out));
    layout=9;
    assert(!is_clean_liveview(3,1,&out));
    puts("PASS: normal, popup, unreadable page, non-shooting, inactive, zoom");
}
