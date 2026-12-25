#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../src/loupe_geometry.h"
#include "../src/render_art.h"
static uint8_t y[ZF_SP_LV_Y_BYTES], uv[ZF_SP_LV_UV_BYTES];
static uint32_t plain[160*160], peak[160*160];
int main(void) {
    assert(sp_center_y(2210,2210)==2048);
    assert(sp_center_y(2410,2210)==2248);
    assert(sp_center_y(100,2210)==0);
    assert(sp_center_y(4090,1800)==4095);
    assert(sp_center_y(2180,0)==2180);
    for (int i=0;i<2;i++) {
        uint32_t w=i?1280:720,h=i?960:480,c=i?472:266;
        assert(sp_wide(w,c) && !sp_wide(w,h));
        for(uint32_t q=0;q<4096;q+=128) {
            uint32_t a=q;
            assert(sp_loupe_y(&a,w,h,w,h,w,h)==q && a==q);
            uint32_t b=sp_loupe_y(&a,w,h,w,c,w,c);
            assert(sp_iabs((int)b-(int)q)<=3);
            assert(q!=2048 || a==2048);
            uint32_t d=a;
            assert(sp_loupe_y(&d,w,h,w,c,w,h)==b && d==a);
        }
    }
    memset(uv,128,sizeof uv);
    for(int j=0;j<128;j++) memset(y+j*160+80,220,80);
    int changed=0;
    for(int step=32;step<=704;step+=32)
    for(int x=0;x<=160;x+=80) for(int v=0;v<=128;v+=64) {
        sp_render_k2_loupe(plain,y,uv,x,v,step,0,0,0);
        sp_render_k2_loupe(peak,y,uv,x,v,step,0,2,0);
        for(int k=0;k<25600;k++) if(plain[k]!=peak[k]){
            int dx=2*(k%160)-159,dy=2*(k/160)-159;
            assert(dx*dx+dy*dy<6400);
            changed++;
        }
    }
    assert(changed>0);
    for(int step=32;step<=400;step+=32) {
        sp_render_k2_loupe(plain,y,uv,80,64,step,0,1,0);
        sp_render_k2_loupe(peak,y,uv,80,64,step,1,1,0);
        assert(!memcmp(plain,peak,sizeof peak));
    }
    sp_render_k2_loupe(plain,y,uv,80,64,128,0,2,0);
    sp_render_k2_loupe(peak,y,uv,80,64,128,1,2,1);
    unsigned greens=0;
    for(int i=0;i<25600;i++) if(plain[i]!=peak[i]){
        int x=2*(i%160)-159, v=2*(i/160)-159;
        assert(x*x+v*v>6400 && x*x+v*v<7744);
        if (((peak[i]>>8)&255u)>200u) greens++;
    }
    assert(greens>100);
    sp_render_k2_loupe(peak,y,uv,80,64,128,1,2,0);
    assert(!memcmp(plain,peak,sizeof peak));
    puts("PASS: green only on inner rim, peak pixels unchanged, no cached green residue");
    printf("PASS: cached rims match fresh render, control size %zu\n",sizeof(ZfSplitCtrl));
    /* Poison every row omitted by the windowed copier. Results must be
       identical to a full transfer for all zoom factors and border cases. */
    static uint8_t yy[sizeof y], uu[sizeof uv];
    for (unsigned k=0;k<sizeof y;k++) y[k]=(uint8_t)(k*17u+k/160u);
    for (unsigned k=0;k<sizeof uv;k++) uv[k]=(uint8_t)(k*7u);
    for (unsigned z=0;z<4;z++) for (unsigned n=64;n<=1024;n+=64)
    for (unsigned cy=0;cy<=128;cy+=16) {
        unsigned lo,hi,step=sp_zoom_step(n,z);
        sp_loupe_rows(cy,step,128,&lo,&hi);
        assert(lo<hi && hi<=128 && !((lo|hi)&1));
        memset(yy,0x55,sizeof yy); memset(uu,0xaa,sizeof uu);
        memcpy(yy+lo*160,y+lo*160,(hi-lo)*160);
        memcpy(uu+lo*80,uv+lo*80,(hi-lo)*80);
        sp_render_k2_loupe(plain,y,uv,80,cy,step,0,2,0);
        sp_render_k2_loupe(peak,yy,uu,80,cy,step,1,2,0);
        assert(!memcmp(plain,peak,sizeof peak));
    }
    puts("PASS: 576 partial transfers match the full NV12 render");
    memset(uv,128,sizeof uv);
    memset(y,100,sizeof y);
    sp_render_k2_loupe(plain,y,uv,80,64,128,0,0,0);
    sp_render_k2_loupe(peak,y,uv,80,64,128,0,1,0);
    assert(!memcmp(plain,peak,sizeof peak));
    sp_render_k2_loupe(plain,NULL,NULL,80,64,128,0,2,0);
    assert(plain[80*160+80]==0);
    int rim=0;
    for(int k=0;k<25600;k++) if(plain[k]) rim++;
    assert(rim>0);
    puts("PASS: missing sample retains rim and clear center");
    puts("PASS: FX, wide crop, sampling bounds, peak isolation and flat field");
}
