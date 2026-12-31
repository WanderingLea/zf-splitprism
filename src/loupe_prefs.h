#ifndef SP_PREFS_H
#define SP_PREFS_H
#include <stdint.h>
/* card.files can only create new files. Never truncate an earlier record.
 * Probe contiguous slots exponentially then bisect. Read back after close. */
enum { P_DONE, P_BIND, P_FIND, P_FOUND_CLOSE, P_LOAD, P_READ, P_READ_CLOSE,
       P_CREATE, P_WRITE, P_WRITE_CLOSE, P_VERIFY, P_CHECK, P_CHECK_CLOSE, P_ABORT };
enum { PS_DEFAULT, PS_LOADED, PS_PENDING, PS_SAVED, PS_ERROR, PS_RECOVERED };
typedef struct {
    uint64_t files, handle;
    uint32_t op, state, low, high, slot, next, failed, valid, retries;
    uint8_t record[16], last[16];
} SpPrefs;

static inline void pref_name(char *name, uint32_t slot) {
    const char *hex = "0123456789abcdef";
    for (uint32_t i=0;i<4u;++i) {
        name[i]="zl05"[i];
        name[i+4u]=hex[(slot>>(12u-i*4u))&15u];
        name[i+8u]=".sel"[i];
    }
    name[12]=0;
}
static inline uint8_t pref_check(const uint8_t *r) {
    uint8_t v=0x5a;
    for (uint32_t i=0;i<15u;++i) v=(uint8_t)((uint32_t)v*31u+r[i]);
    return v;
}
static inline void pref_encode(uint8_t *r, uint32_t mode, uint32_t zoom, uint32_t sens,
                               uint32_t display, uint32_t peak, uint32_t position, uint32_t guard) {
    r[0]='Z'; r[1]='F'; r[2]='L'; r[3]='P'; r[4]=1;
    r[5]=(uint8_t)mode; r[6]=(uint8_t)zoom; r[7]=(uint8_t)sens; r[8]=(uint8_t)display;
    r[9]=(uint8_t)peak; r[10]=(uint8_t)position; r[11]=(uint8_t)guard;
    r[12]=r[13]=r[14]=0;
    r[15]=pref_check(r);
}
static inline int pref_valid(const uint8_t *r, uint32_t n) {
    return n==16u && r[0]=='Z' && r[1]=='F' && r[2]=='L' && r[3]=='P' && r[4]==1u &&
        r[5]<7u &&
        r[6]<4u && r[7]<3u && r[8]<3u && r[9]<3u &&
        r[10]<2u && r[11]<2u && r[12]<2u && r[15]==pref_check(r);
}
static inline int pref_same(const uint8_t *a,const uint8_t *b) {
    for (uint32_t i=0;i<16u;++i) if(a[i]!=b[i])return 0;
    return 1;
}
static inline void pref_fail(SpPrefs *s) { s->state=PS_ERROR; s->op=P_DONE; }
static inline void pref_probe(SpPrefs *s, int exists) {
    if (exists) s->low=s->slot+1u; else s->high=s->slot;
    if (s->low==s->high) {
        s->next=s->low;
        if (!s->next) { s->op=P_DONE; s->state=PS_DEFAULT; return; }
        s->slot=s->next-1u; s->op=P_LOAD; return;
    }
    s->slot=s->high==65536u ? s->low*2u-1u : (s->low+s->high)/2u;
    s->op=P_FIND;
}
static inline void pref_reply(SpPrefs *s,int ok,int absent,uint64_t value,const uint8_t *data,uint32_t n) {
    switch(s->op) {
    case P_BIND:
        if (!ok || !value) { pref_fail(s); break; }
        s->files=value; s->high=65536u; s->op=P_FIND; break;
    case P_FIND: case P_LOAD: case P_CREATE: case P_VERIFY:
        if (!ok || !value) {
            if(s->op==P_FIND && absent) pref_probe(s,0);
            else pref_fail(s);
            break;
        }
        s->handle=value;
        s->op=s->op==P_FIND ? P_FOUND_CLOSE : s->op==P_LOAD ? P_READ :
              s->op==P_CREATE ? P_WRITE : P_CHECK;
        break;
    case P_READ: case P_CHECK:
        s->failed=(!ok || !pref_valid(data,n));
        if(!s->failed) {
            if(s->op==P_CHECK) s->failed=!pref_same(s->record,data);
            else for(uint32_t i=0;i<16u;++i)s->record[i]=data[i];
        }
        s->op=s->op==P_READ ? P_READ_CLOSE : P_CHECK_CLOSE; break;
    case P_WRITE:
        s->failed=(!ok || value!=16u); s->op=P_WRITE_CLOSE; break;
    case P_FOUND_CLOSE: case P_READ_CLOSE: case P_WRITE_CLOSE: case P_CHECK_CLOSE: case P_ABORT:
        s->handle=0;
        if(!ok || s->op==P_ABORT) { s->files=0; pref_fail(s); break; }
        if(s->op==P_FOUND_CLOSE) { pref_probe(s,1); break; }
        if(s->op==P_WRITE_CLOSE) {
            ++s->next;
            if(s->failed) pref_fail(s); else s->op=P_VERIFY;
            break;
        }
        if(s->failed) {
            if(s->op==P_READ_CLOSE && s->slot && s->retries<4u) {
                --s->slot; ++s->retries; s->op=P_LOAD;
            } else pref_fail(s);
            break;
        }
        for(uint32_t i=0;i<16u;++i)s->last[i]=s->record[i];
        s->valid=1u;
        s->state=s->op==P_CHECK_CLOSE ? PS_SAVED : s->retries ? PS_RECOVERED : PS_LOADED;
        s->op=P_DONE; break;
    default: pref_fail(s); break;
    }
}
#endif
