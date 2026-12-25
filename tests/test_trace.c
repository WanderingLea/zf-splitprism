#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../src/module.c"

/* Drive actual SDK requests, including independent root action, simulated
 * frame copies, an existing filename and a short write. No camera I/O. */
static FxServiceExchange mail;
static FxServiceModule api={.base.bytes=sizeof(api),.service_abi=FX_SERVICE_ABI,
    .capabilities=FX_SDK_CAPS,.exchange=&mail,.generation=1};
static unsigned opens, writes, closes, ticks, on_label, saved, errors, stop_sent;
static unsigned start_request, fail_write, expected, ends, read_count;
static unsigned block_child, child_retries;
static FILE *out;
static SpRecord header;
static void drive(unsigned count) {
    for (unsigned i=0;i<count;i++) {
        api.time_ms+=10;
        assert(!fenestra_module_entry(&api.base));
        if (!client.pending) continue;
        FxServiceRequest *q=&mail.request;
        FxServiceReply r={.sequence=q->sequence,.result=FX_OK};
        if (stage==ST_UI_DIAG && block_child) {
            r.result=FX_BUSY;
            ++child_retries;
        } else if (stage==ST_EVENTS) {
            FxUiEvent ev={.event=FX_INPUT_ACTIVATE,.control=UI_SD_LOG};
            if (start_request) start_request=0;
            else if (trace.state==LOG_ACTIVE && !fail_write && !stop_sent && writes>=3) ++stop_sent;
            else if (trace.state==LOG_ACTIVE && !fail_write && writes==1 && peak==1) {
                ev=(FxUiEvent){.event=FX_INPUT_CHANGE,.control=UI_PEAK_ID,.value=2};
            } else {r.result=FX_EMPTY;mail.reply=r;continue;}
            memcpy(r.data,&ev,sizeof ev);r.bytes=sizeof ev;
        } else if(stage==ST_LOG_IO) {
            FxFileRequest req;memcpy(&req,q->data,sizeof req);
            assert(q->arg[1]==44);
            switch(q->arg[2]) {
            case FX_FILE_OPEN:
                assert(strlen(req.name)==12 && !strncmp(req.name,"sp",2) && !strcmp(req.name+8,".log"));
                if (!opens++) {assert(!req.mode);r.value[0]=87;}
                else if (trace.state==LOG_REOPEN) { assert(!req.mode);r.value[0]=89; }
                else if (!req.mode) r.result=FX_EMPTY;
                else {assert(req.mode==FX_FILE_CREATE_EXCLUSIVE);r.value[0]=88;expected=0;}
                break;
            case FX_FILE_WRITE:
                assert(req.handle==88 && req.bytes && req.bytes<=256 && req.bytes%128==0 && q->bytes==sizeof req+req.bytes);
                if (fail_write) {r.value[0]=req.bytes-1;break;}
                for (unsigned j=0;j<req.bytes;j+=sizeof(SpRecord)) {
                    SpRecord e;memcpy(&e,q->data+sizeof req+j,sizeof e);
                    assert(e.magic==0x33315053 && e.sequence==++expected);
                    assert(e.crc==trace_crc(&e));
                    if (expected==1) {assert(e.kind==REC_START);header=e;}
                    if (e.kind==REC_TICK) assert(e.frame.decision==TR_YIELD && e.frame.last_pause==0x07000004);
                    if (e.kind==REC_END) ++ends;
                    assert(fwrite(&e,sizeof e,1,out)==1);
                }
                writes++;r.value[0]=req.bytes;
                break;
            case FX_FILE_READ:
                assert(req.handle==89 && req.bytes==128 && q->bytes==sizeof(req));
                memcpy(r.data,&header,sizeof header);r.bytes=sizeof header;break;
            case FX_FILE_CLOSE:assert(req.handle>=87 && req.handle<=89);++closes;break;
            default:assert(0);
            }
        } else if (stage==ST_CALL_TICK) {
            uint64_t args[8];memcpy(args,q->data,sizeof args);
            assert(args[3]==(trace.state==LOG_ACTIVE ? trace.count+1 : 0));
            assert(args[3]<=SP_TRACE_BATCH);++ticks;
        } else if (stage==ST_LOG_READ) {
            FxModuleMemoryRequest m;memcpy(&m,q->data,sizeof m);
            assert(m.offset==SP_TRACE_OFF && m.bytes==sizeof trace.frames);
            if (!read_count++) r.result=FX_BUSY;
            else {
                for (unsigned j=0;j<SP_TRACE_BATCH;++j)
                    trace.frames[j]=(SpFrame){.decision=TR_YIELD,.last_pause=0x07000004,.rf=4,
                        .binding=0x11040104,.scene=0x01010003,.state=0x10000,.focus=0x4b0000};
                r.value[0]=m.bytes;
            }
        } else if (stage==ST_SYNC_STATUS) {
            FxUiControl row;memcpy(&row,q->data,sizeof row);
            assert(row.parent==UI_PAGE_ID && row.id==UI_SD_LOG);
            if(!strcmp(row.label,"Stop SD log")) ++on_label;
            if(!strcmp(row.text,"Saved")) ++saved;
            if(!strcmp(row.text,"SD error")) ++errors;
        } else if (stage==ST_PREF_IO) {
            /* Only the user changing peaking may schedule a save. */
            assert(peak==2 && save_at==0);r.result=FX_IO;
        }
        mail.reply=r;
    }
}
int main(void) {
    out=fopen("build/mock-sp713.log","wb");assert(out);
    stage=ST_IDLE;cfg_dirty=0;ui_done=1;prefs.files=44;stub_fn_handle=55;mem_handle=66;shm_handle=77;
    block_child=1;stage=ST_UI_DIAG;drive(20);
    assert(!opens && !writes && ticks && child_retries==3 && diag_missing);
    block_child=0;
    start_request=1;drive(210);
    assert(trace.state==LOG_OFF && !trace.error && !trace.handle && closes==3 && ends==1);
    assert(on_label && saved && read_count>1 && !errors && peak==2 && !diag_missing);
    fclose(out);
    start_request=fail_write=1;drive(90);
    assert(errors && !trace.handle && closes==4 && trace.state==LOG_OFF);
    unsigned n=ticks;drive(30);assert(ticks>n);
    FxServiceReply bad={.result=FX_OK,.bytes=128};
    trace.state=LOG_VERIFY;trace.error=0;
    trace_reply(&bad,1);assert(trace.error && trace.state==LOG_DONE);
    trace.state=LOG_ACTIVE;trace.count=trace.ending=trace.seq=trace.last.kind=0;
    for(unsigned i=0;i<5;i++) {
        trace_record(i,REC_TICK,0,0,0);
        trace.frames[i]=(SpFrame){.scene=3,.decision=TR_SUBMIT,.hook_seq=i};
    }
    trace.frames[2].state=1u<<24;
    trace.frames[3].decision=TR_VG_FAIL;
    trace_prepare();
    assert(trace.count==4 && trace.batch[1].skipped==1 && trace.batch[1].frame.state==1u<<24);
    trace.state=LOG_ACTIVE;trace.count=0;trace.seq=SP_LOG_LIMIT-2;
    for (unsigned i=0;i<5;i++) trace_record(500+i,REC_INPUT,1,2,3);
    trace_prepare();
    assert(trace.count==2 && trace.seq==SP_LOG_LIMIT && trace.ending==2 && trace.batch[1].kind==REC_END);
    puts("PASS: root SD action, existing file, tick batches, change event, close, short write and continued live view");
}
