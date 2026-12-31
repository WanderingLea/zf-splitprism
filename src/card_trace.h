/* Controller only. Serialize requests through the same SDK client as
 * preferences. No filesystem work in the renderer or under its locks. */
#ifndef SP_CARD_TRACE_H
#define SP_CARD_TRACE_H
enum { LOG_OFF, LOG_FIND, LOG_SKIP, LOG_CREATE, LOG_ACTIVE, LOG_FLUSH, LOG_CLOSE,
       LOG_REOPEN, LOG_VERIFY, LOG_DONE };
enum { REC_START=1, REC_TICK, REC_INPUT, REC_CONFIG, REC_PREF, REC_END, REC_ERROR };
typedef struct {
    uint32_t magic, sequence, ms, kind, result, value, config, extra;
    SpFrame frame;
    uint32_t session, skipped, crc;
} SpRecord;
typedef struct { FxFileRequest request; SpRecord records[2]; } SpPacket;
_Static_assert(sizeof(SpRecord)==128 && sizeof(SpPacket)<=FX_SERVICE_BYTES,"SD packet size");
#define SP_LOG_LIMIT 262144u /* 32 MiB including start and end */
static struct {
    SpPacket packet;
    SpRecord batch[SP_TRACE_BATCH], last;
    uint32_t offset, skipped, header_crc;
    SpFrame frames[SP_TRACE_BATCH];
    uint64_t handle, files, flush_at;
    uint32_t state, seq, count, id, collisions, ending, error, busy, frames_pending;
} trace;

/* Q46. Kind 14 carries the Q46 SpFrame. Only successful service
 * replies use this kind. result carries flags and two saturated 12-bit
 * durations. skipped carries log transport time instead of repeat count. */
static uint32_t transport_start, transport_flags, queue_ms, poll_ms, log_ms;
static void transport_reset(void) {
    transport_flags=queue_ms=poll_ms=log_ms=0u;
}
static uint32_t sat12(uint32_t v) { return v>4095u ? 4095u : v; }
static void trace_name(char *out) {
    copy_str(out,13u,"sp000000.log");
    for (uint32_t i=0;i<6u;++i) out[2u+i]="0123456789abcdef"[(trace.id>>(20u-4u*i))&15u];
}
static void trace_record(uint64_t now,uint32_t kind,uint32_t result,uint32_t value,uint32_t extra) {
    if (trace.state!=LOG_ACTIVE || trace.count>=SP_TRACE_BATCH || (trace.ending && kind!=REC_END)) return;
    if (!trace.count) trace.flush_at=now+250u;
    SpRecord *r=&trace.batch[trace.count++];
    *r=(SpRecord){.magic=0x33315053u,.session=trace.id,.ms=(uint32_t)now,.kind=kind,
        .result=result,.value=value,.extra=extra,
        .config=mode|(loupe_zoom<<4)|(sensitivity<<8)|(display<<12)|(peak<<16)|
                (position<<20)|(guard<<24)|(half_hide<<25)|(prefs.state<<28)};
    if (kind==REC_START) transport_reset();
    if (kind==REC_TICK) {
        trace.frames_pending=1u;
        if (!result) {
            r->result=transport_flags | ((ui_caps&FX_UI_CAP_QUEUE)?1u:0u) |
                (sat12(queue_ms)<<8) | (sat12(poll_ms)<<20);
            r->skipped=log_ms;
            r->kind=14u;
        }
    }
    if (kind==REC_TICK || kind==REC_ERROR) transport_reset();
}
static uint32_t trace_crc(const SpRecord *r) {
    const uint8_t *b=(const uint8_t *)r;
    uint32_t x=UINT32_MAX;
    for (unsigned i=0;i<sizeof(*r)-4u;i++) {
        x^=b[i];
        for (unsigned j=0;j<8u;j++) x=(x>>1)^((0u-(x&1u))&0xedb88320u);
    }
    return ~x;
}
/* Ignore repaint counters, not changes of source, position or policy.
 * Error and first recovery frames always survive coalescing. */
static int trace_repeat(const SpRecord *r) {
    const SpRecord *last=&trace.last;
    const SpFrame *a=&r->frame,*b=&last->frame;
    if (r->kind!=REC_TICK || last->kind!=REC_TICK || r->config!=last->config ||
        r->value || last->value || r->result || r->extra>=50u ||
        r->ms-last->ms>=((a->scene&65535u)==3u ? 200u : 1000u)) return 0;
    return a->scene==b->scene && a->state==b->state && a->focus==b->focus &&
        a->rf==b->rf && a->decision==b->decision && !(a->decision&256u) &&
        (a->boxes&0xffffffu)==(b->boxes&0xffffffu) && a->grid==b->grid &&
        a->xy==b->xy && a->sample==b->sample && a->binding==b->binding &&
        a->best==b->best && a->last_pause==b->last_pause && a->zoom==b->zoom &&
        a->transitions==b->transitions && a->canvas==b->canvas &&
        a->confirmed==b->confirmed && a->overlay==b->overlay &&
        a->recover==b->recover && a->masks==b->masks && a->detail==b->detail;
}
static void trace_prepare(void) {
    uint32_t kept=0u;
    for (uint32_t i=0;i<trace.count;++i) {
        SpRecord r=trace.batch[i];
        if (r.kind==REC_TICK || r.kind==14u) r.frame=trace.frames[i];
#ifdef SP_LAB
        if (r.kind==REC_TICK) r.kind=9u;
#elif defined(SP_ROUTE_PROBE)
        if (r.kind==REC_TICK) r.kind=8u; /* every independent route sample */
#endif
        if (trace_repeat(&r)) { ++trace.skipped;continue; }
        r.sequence=++trace.seq;
        if (r.kind!=14u) r.skipped=trace.skipped;
        trace.skipped=0u;
        if (r.sequence==SP_LOG_LIMIT && r.kind!=REC_END) {
            r.kind=REC_END;r.value=trace.ending=2u;
            r.frame=(SpFrame){0};r.result=r.extra=r.skipped=0u;
        }
        r.crc=trace_crc(&r);
        if (r.kind==REC_START) trace.header_crc=r.crc;
        trace.last=trace.batch[kept++]=r;
        if (r.kind==REC_END) break;
    }
    trace.count=kept;
    trace.offset=trace.frames_pending=trace.busy=0u;
    trace.state=kept ? LOG_FLUSH : LOG_ACTIVE;
}
static void trace_finish(uint64_t now,uint32_t reason) {
    if (trace.state!=LOG_ACTIVE || trace.ending) return;
    trace.ending=reason;
    if (trace.count<SP_TRACE_BATCH) trace_record(now,REC_END,0u,reason,0u);
}
static inline void trace_start(uint64_t now) {
    if (trace.state!=LOG_OFF || trace.handle) return;
    trace.files=prefs.files;
    trace.last.kind=trace.offset=trace.skipped=0u;
    trace.id=(uint32_t)now&0xffffffu;
    trace.collisions=trace.ending=trace.error=trace.busy=trace.count=trace.seq=trace.frames_pending=0u;
    if (!trace.files || preflight_err) trace.error=1u;
    else trace.state=LOG_FIND;
    status_dirty=1u;
}
static void trace_fail(void) {
    trace.error=1u;
    trace.busy=0u;
    trace.state=trace.handle && trace.state!=LOG_CLOSE && trace.state!=LOG_SKIP &&
                trace.state!=LOG_DONE ? LOG_CLOSE : LOG_OFF;
    status_dirty=1u;
}
static FxResult trace_io(const FxServiceModule *api) {
    FxFileRequest *q=&trace.packet.request;
    *q=(FxFileRequest){.handle=trace.handle};
    uint32_t op=FX_FILE_CLOSE;
    if (trace.state==LOG_VERIFY) {
        q->bytes=(uint32_t)sizeof(SpRecord);
        return fx_sdk_platform(&client,api,FX_BIND_CALL,trace.files,FX_FILE_READ,0u,q,sizeof(*q));
    }
    if (trace.state==LOG_FIND || trace.state==LOG_CREATE || trace.state==LOG_REOPEN) {
        op=FX_FILE_OPEN;
        q->mode=trace.state==LOG_CREATE ? FX_FILE_CREATE_EXCLUSIVE : FX_FILE_READ_ONLY;
        trace_name(q->name);
    } else if (trace.state==LOG_FLUSH) {
        op=FX_FILE_WRITE;
        /* Never cover a full sector in one call. On-body SP025B42.LOG
           shows periodic damage on precisely those old 560-byte writes. */
        uint32_t n=trace.count-trace.offset;
        if (n>2u) n=2u;
        for (uint32_t j=0;j<n;j++) trace.packet.records[j]=trace.batch[trace.offset+j];
        q->bytes=n*(uint32_t)sizeof(SpRecord);
    }
    return fx_sdk_platform(&client,api,FX_BIND_CALL,trace.files,op,0u,&trace.packet,
                           (uint32_t)sizeof(*q)+q->bytes);
}
static void trace_reply(const FxServiceReply *r,uint64_t now) {
    trace.busy=0u;
    if (trace.state==LOG_FIND && (r->result==FX_EMPTY ||
        (r->result==FX_IO && (uint32_t)r->value[3]==0x80000010u))) {
        trace.state=LOG_CREATE;
        return;
    }
    if (r->result!=FX_OK) { trace_fail(); return; }
    switch (trace.state) {
    case LOG_FIND: case LOG_CREATE:
        if (!r->value[0]) { trace_fail(); break; }
        trace.handle=r->value[0];
        if (trace.state==LOG_FIND) { trace.state=LOG_SKIP; break; }
        trace.state=LOG_ACTIVE;
        trace_record(now,REC_START,717u,trace.id,301u);
        status_dirty=1u;
        break;
    case LOG_SKIP:
        trace.handle=0u;
        if (++trace.collisions>=32u) { trace_fail(); break; }
        trace.id=(trace.id+1u)&0xffffffu;
        trace.state=LOG_FIND;
        break;
    case LOG_FLUSH:
        if (r->value[0]!=trace.packet.request.bytes) { trace_fail(); break; }
        trace.offset+=trace.packet.request.bytes/(uint32_t)sizeof(SpRecord);
        if (trace.offset<trace.count) break;
        trace.count=trace.frames_pending=0u;
        trace.state=trace.ending ? LOG_CLOSE : LOG_ACTIVE;
        break;
    case LOG_REOPEN:
        if (!r->value[0]) { trace_fail();break; }
        trace.handle=r->value[0];
        trace.state=LOG_VERIFY;
        break;
    case LOG_VERIFY: {
        SpRecord h;
        if (r->bytes!=sizeof(h)) { trace_fail();break; }
        for (unsigned i=0;i<sizeof(h);++i) ((uint8_t *)&h)[i]=r->data[i];
        if (trace_crc(&h)!=trace.header_crc || h.crc!=trace.header_crc ||
            h.session!=trace.id || h.kind!=REC_START) trace.error=1u;
        trace.state=LOG_DONE;
        break;
    }
    case LOG_CLOSE: case LOG_DONE:
        trace.handle=0u;
        if (trace.state==LOG_CLOSE && !trace.error && !stopping) {
            trace.state=LOG_REOPEN;
            break;
        }
        trace.state=LOG_OFF;
        status_dirty=1u;
        break;
    default: trace_fail(); break;
    }
}
#endif
