#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../src/loupe_prefs.h"

static uint8_t disk[128][16];
static unsigned count;
static void drive(SpPrefs *p) {
    unsigned calls=0;
    while (p->op!=P_DONE) {
        assert(++calls<80);
        int present=p->slot<count;
        switch (p->op) {
        case P_BIND: pref_reply(p,1,0,111,NULL,0);break;
        case P_FIND: case P_LOAD: case P_VERIFY:
            pref_reply(p,present,!present,present?222:0,NULL,0);break;
        case P_CREATE:
            assert(p->slot==count && count<128);
            ++count;pref_reply(p,1,0,222,NULL,0);break;
        case P_WRITE:
            memcpy(disk[p->slot],p->record,16);
            pref_reply(p,1,0,16,NULL,0);break;
        case P_CHECK: case P_READ:
            assert(present);
            pref_reply(p,1,0,16,disk[p->slot],16);break;
        default: assert(p->handle); pref_reply(p,1,0,0,NULL,0);
        }
    }
    assert(!p->handle);
}
int main(void) {
    char name[64]={0};
    pref_name(name,0x012a);
    assert(!strcmp(name,"zflp012a.sel"));
    for(unsigned i=0;i<100u;i++) {
        SpPrefs p={.op=P_BIND};
        drive(&p);
        assert(p.next==i);
        if(!i)assert(p.state==PS_DEFAULT);
        else assert(p.state==PS_LOADED && pref_same(p.last,disk[i-1]));
        pref_encode(p.record,i%5u,i%4u,i%3u,i%3u,i%3u,i%2u,i%2u);
        p.op=P_CREATE; p.slot=p.next;
        drive(&p);
        assert(p.state==PS_SAVED && p.next==i+1u && pref_same(p.last,disk[i]));
    }
    disk[99][9]^=1;
    SpPrefs p={.op=P_BIND};
    drive(&p);
    assert(p.state==PS_RECOVERED && p.next==100 && pref_same(p.last,disk[98]));
    p.op=P_WRITE;
    pref_reply(&p,1,0,3,NULL,0);
    assert(p.op==P_WRITE_CLOSE);
    pref_reply(&p,1,0,0,NULL,0);
    assert(p.state==PS_ERROR);
    assert(!pref_valid(disk[0],15));
    pref_encode(disk[0],1,1,0,0,3,0,0);
    assert(!pref_valid(disk[0],16));
    puts("PASS: 100 restart/save cycles, truncated write, invalid choice, corrupt last record");
}
