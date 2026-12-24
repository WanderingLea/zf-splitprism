#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../src/module.c"

/* Mock Fenestra service replies; no native bindings are executed. */
int main(void) {
    FxServiceExchange mail={0};
    FxServiceModule api={.base.bytes=sizeof(api),.service_abi=FX_SERVICE_ABI,
                          .capabilities=FX_SDK_CAPS,.exchange=&mail,.generation=1};
    uint8_t records[2][16];
    pref_encode(records[0],1,2,0,0,2,1,0);
    stage=ST_PREF_IO; prefs.op=P_BIND; stub_fn_handle=55;
    unsigned loaded=0, ticks=0, changed=0, written=0, opened=0, retry=0;
    for(unsigned i=0;i<400;i++) {
        api.time_ms+=10;
        assert(!fenestra_module_entry(&api.base));
        if(!client.pending) continue;
        FxServiceRequest *q=&mail.request;
        assert(client.pending==q->sequence);
        FxServiceReply r={.sequence=q->sequence,.result=FX_OK};
        if(stage==ST_PREF_IO) {
            if(prefs.op==P_BIND){ assert(!strcmp((char*)q->data,"card.files")); r.value[0]=44; }
            else {
                FxFileRequest req;
                memcpy(&req,q->data,sizeof req);
                assert(q->arg[1]==44);
                if(q->arg[2]==FX_FILE_OPEN) {
                    assert(!opened && !req.handle);
                    if(!strcmp(req.name,"zflp0000.sel")) {
                        assert(!req.mode); opened=1;
                    } else {
                        assert(!strcmp(req.name,"zflp0001.sel"));
                        if(req.mode==FX_FILE_CREATE_EXCLUSIVE){assert(!written); opened=2;}
                        else if(written) opened=2;
                        else r.result=FX_EMPTY;
                    }
                    r.value[0]=opened;
                } else {
                    assert(opened && req.handle==opened);
                    if(q->arg[2]==FX_FILE_CLOSE) opened=0;
                    else if(q->arg[2]==FX_FILE_READ) {
                        memcpy(r.data,records[opened-1],16); r.bytes=16;
                    } else {
                        assert(q->arg[2]==FX_FILE_WRITE && req.bytes==16 && opened==2);
                        memcpy(records[1],q->data+sizeof req,16);
                        r.value[0]=16; written++;
                    }
                }
            }
        } else if(stage==ST_UI_PEAK) {
            FxUiControl ui; memcpy(&ui,q->data,sizeof ui);
            assert(ui.value==2 && position==1 && loupe_zoom==2);
            loaded++;
        } else if(stage==ST_WRITE_CFG) {
            if(!retry++) r.result=FX_IO;
            else assert(cfg_buf[5]==(changed ? 0u:2u));
        } else if(stage==ST_CALL_TICK) ticks++;
        else if(stage==ST_EVENTS && loaded && ticks>=5 && !changed) {
            FxUiEvent ev={.event=FX_INPUT_CHANGE,.control=UI_PEAK_ID,.value=0};
            r.bytes=sizeof ev;memcpy(r.data,&ev,sizeof ev);changed++;
        }
        mail.reply=r;
    }
    assert(loaded==1 && changed==1 && retry>=3 && ticks>100 && written==1 && !opened);
    assert(prefs.state==PS_SAVED && pref_valid(records[1],16) && records[1][9]==0);
    puts("PASS: SDK simulation, load before menu, initial config retry, autonomous tick, peak OFF saved and verified");
}
