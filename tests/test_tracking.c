#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include "../src/zf_splitprism_shared.h"

static void test_follow(void) {
    SpFollow paced={0};
    unsigned px=2048,py=2048;
    sp_grid_pace(&paced,0,0,&px,&py);
    for (unsigned t=8;t<=64;t+=8) {
        unsigned old=px;
        px=2189;
        sp_grid_pace(&paced,1,t,&px,&py);
        assert(px>old && px<=old+18 && py==2048);
    }
    assert(px==2189);
    for(unsigned k=1;k<=10;k++) {
        unsigned target=2189+k*141;
        px=target;
        sp_grid_pace(&paced,1,64+k*24,&px,&py);
        assert(px<target && target-px<=142);
    }
    px=333; py=121;
    sp_grid_pace(&paced,0,305,&px,&py);
    assert(px==333 && py==121);
    puts("PASS: paced grid steps, bounded long press, direct touch bypass");
    SpFollow f = {0};
    assert(sp_follow_poll(&f,20,0));
    assert(!sp_follow_poll(&f,20,1));
    assert(!sp_follow_poll(&f,300,1));
    assert(!sp_follow_poll(&f,20,1));
    for (unsigned pos=30;pos<=350;pos+=10)
        assert(sp_follow_poll(&f,pos,1) && f.poll==pos);
    assert(!sp_follow_poll(&f,1000,1));
    assert(sp_follow_poll(&f,1000,1));
    assert(!sp_follow_poll(&f,2100,1));
    assert(sp_follow_poll(&f,2130,1));
    /* The measured position can arrive just before the grid index. */
    SpFollow async={0};
    unsigned a=2048,b=2048;
    assert(!sp_follow_grid(&async,1,14,8,&a,&b));
    a=2189;
    assert(!sp_follow_grid(&async,1,14,8,&a,&b));
    assert(!sp_follow_grid(&async,1,15,8,&a,&b) && a==2189);
    assert(sp_follow_grid(&async,1,16,8,&a,&b) && a==2330);
    assert(!sp_follow_grid(&async,1,16,8,&a,&b) && a==2330);
    /* Press OK from every off-center cell, including the four corners.
       Stale rectangles must not pull the loupe back after the reset. */
    for(int col=0;col<29;col++) for(int row=0;row<17;row++) {
        if(col==14 && row==8) continue;
        SpFollow reset={0};
        unsigned x=300,y=3400;
        sp_follow_grid(&reset,1,col,row,&x,&y);
        for(unsigned i=0;i<8;i++) {
            x=300+i*17; y=3400-i;
            assert(!sp_follow_grid(&reset,i!=3,14,8,&x,&y));
            assert(x==2048 && y==2048 && reset.rebased);
        }
        x=419; y=3393;
        assert(sp_follow_grid(&reset,1,15,8,&x,&y));
        assert(x==2189 && y==2048);
        x=3000; y=400;
        assert(!sp_follow_grid(&reset,1,19,2,&x,&y));
        assert(x==3000 && y==400 && !reset.rebased);
    }
    SpFollow touch={0};
    unsigned tx=3800,ty=1400;
    sp_follow_grid(&touch,1,27,5,&tx,&ty);
    sp_follow_grid(&touch,1,14,8,&tx,&ty);
    assert(tx==2048 && ty==2048);
    tx=300; ty=1500;
    sp_follow_grid(&touch,1,2,6,&tx,&ty);
    assert(tx==300 && ty==1500 && !touch.rebased);
    sp_follow_grid(&touch,1,14,8,&tx,&ty);
    sp_grid_pace(&touch,0,260,&tx,&ty);
    tx=2090; ty=2110;
    sp_follow_grid(&touch,1,14,8,&tx,&ty);
    assert(tx==2090 && ty==2110 && !touch.rebased);
    puts("PASS: absolute OK reset from 492 cells, late rectangles, next step and touch");
    /* Continuous long press, instant direction changes, no settling time. */
    for (unsigned i=0;i<300;i++) {
        unsigned x=2048,y=2048;
        int offset=(int)(i%20);
        if (offset>10) offset=20-offset;
        if (i/20%2) offset=-offset;
        int active=sp_follow_grid(&f,1,14+offset,8,&x,&y);
        assert(active==(offset!=0));
        assert((int)x==2048+offset*4096/29 && y==2048);
    }
    /* Independent edge test: start with a fresh measured anchor,
       not a return to (14,8) from the long-press sequence. */
    f=(SpFollow){0};
    unsigned x=20,y=4090;
    assert(!sp_follow_grid(&f,1,14,8,&x,&y));
    assert(sp_follow_grid(&f,1,13,9,&x,&y));
    assert(x==0 && y==4095);
    x=20; y=4090;
    assert(sp_follow_grid(&f,0,0,0,&x,&y));
    assert(x==0 && y==4095);
    x=1000; y=400;
    assert(!sp_follow_grid(&f,1,13,9,&x,&y));
    assert(!sp_follow_grid(&f,1,-1,17,&x,&y));
    assert(!sp_follow_grid(&f,1,28,16,&x,&y));
    assert(x==1000 && y==400);
    assert(sp_follow_grid(&f,1,28,16,&x,&y));
}

static void test_split(unsigned period, unsigned sens) {
    SpSplit s={0};
    unsigned now=UINT32_MAX-200;
    for (unsigned t=0;t<500;t+=period,now+=period) {
        sp_split_step(&s,now,4,1,30,1,sens,20);
        assert(!s.shift && !s.prism);
    }
    assert(s.locked && s.confirmed);
    /* Shallow depth of field: arrows alternate continuously near zero,
       one-sided hand movement occasionally exceeds the exit threshold. */
    for (int i=0;i<100;i++,now+=period) {
        int raw = i%10<2 ? 9000 : (i%2 ? -950 : 950);
        sp_split_step(&s,now,4,1,raw,i%2 ? 2 : 3,sens,20);
        assert(!s.shift && !s.prism && !s.confirmed);
    }
    for (int i=0;i<100;i++,now+=period) {
        int noisy=i%3;
        sp_split_step(&s,now,4,1,noisy==1 ? -24000 : noisy ? 24000 : 30,
                      noisy==1 ? 2 : noisy ? 3 : 1,sens,20);
        assert(!s.shift && !s.prism);
    }
    for (int i=0;i<40;i++,now+=period) {
        sp_split_step(&s,now,4,0,INT32_MAX,i%2 ? 2 : 3,sens,20);
        assert(!s.shift && !s.prism);
    }
    assert(!s.locked);
    SpSplit reference=s;
    for (int sign=1;sign>=-1;sign-=2) {
        for (unsigned t=0;t<1200;t+=period,now+=period) {
            int previous=s.shift;
            sp_split_step(&s,now,4,1,sign*22000,sign<0 ? 2 : 3,sens,18);
            sp_split_step(&reference,now,4,1,sign*22000,(t/period)%2 ? 2 : 3,sens,18);
            assert(s.shift==reference.shift && s.prism==reference.prism);
            assert(abs(s.shift-previous)<=(period>60 ? 24 : (int)(period*2+4)/5) && abs(s.shift)<=160);
        }
        assert(sign*s.shift>120 && s.prism && !s.locked);
    }
    for (int i=0;i<100;i++,now+=period) {
        sp_split_step(&s,now,4,1,INT32_MIN,1,sens,20);
        assert(!s.locked);
    }
    assert(!s.shift && !s.prism);
    for (int i=0;i<100;i++,now+=period) {
        sp_split_step(&s,now,4,1,15000,3,sens,0);
        assert(!s.shift && !s.prism);
    }
    for (int i=0;i<100;i++,now+=period) {
        sp_split_step(&s,now,4,1+i%2,15000,3,sens,20);
        assert(!s.shift && !s.prism);
    }
    for (int i=0;i<100;i++,now+=period)
        sp_split_step(&s,now,4,1,15000,3,sens,20);
    assert(s.shift>0);
    sp_split_step(&s,now,70,1,15000,3,sens,20);
    assert(!s.shift && !s.prism && !s.locked);
}
int main(void) {
    test_follow();
    for (unsigned sens=0;sens<3;sens++) {
        test_split(10,sens);
        test_split(33,sens);
        test_split(80,sens);
    }
    puts("PASS: stale box, grid fallback, bounded split, RF noise, dropouts, source changes, clock wrap");
}
