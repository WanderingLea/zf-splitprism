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
    unsigned busy=0, loaded=0, ticks=0, changed=0, written=0, opened=0, retry=0;
    unsigned ids=0, focus_sent=0,details_sent=0,summary_seen=0,details_seen=0;
    for(unsigned i=0;i<550;i++) {
        api.time_ms+=10;
        assert(!fenestra_module_entry(&api.base));
        if(!client.pending) continue;
        FxServiceRequest *q=&mail.request;
        assert(client.pending==q->sequence);
        FxServiceReply r={.sequence=q->sequence,.result=FX_OK};
        if(stage>=ST_UI_PAGE && stage<=ST_UI_ROW) {
            FxUiControl row;memcpy(&row,q->data,sizeof(row));
            assert(row.id && row.id<=16 && !(ids&(1u<<row.id)));
            ids|=1u<<row.id;
            if(stage==ST_UI_HALF) {
                assert(row.id==UI_HALF && row.parent==UI_PAGE_ID && row.kind==FX_UI_CHOICE);
                assert(!strcmp(row.label,"Half hide") && row.value==0);
            }
            if(stage==ST_UI_LOG) {
                assert(row.id==UI_SD_LOG && row.kind==FX_UI_ACTION && row.parent==UI_PAGE_ID);
                assert(!strcmp(row.label,"Start SD log"));
            }
            if(stage==ST_UI_DIAG) {
                assert(row.kind==FX_UI_PAGE && row.parent==UI_PAGE_ID && row.id==UI_DIAG_ID);
                assert(!strcmp(row.label,"Diagnostics"));
            }
            if(stage==ST_UI_ROW) assert(row.parent==UI_DIAG_ID && row.kind==FX_UI_ACTION);
        }
        if(stage==ST_SYNC_ROW && diag_row==4 && focus_sent) {
            FxUiControl row;memcpy(&row,q->data,sizeof(row));
            if(diag_details) {assert(!strcmp(row.label,"OK Live"));details_seen++;}
            else {assert(!strcmp(row.label,"OK Details"));summary_seen++;}
        }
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
        } else if(stage==ST_UI_QUERY && busy<40 && !cfg_dirty) {
            assert(ticks>busy);
            r.result=FX_BUSY;
            busy++;
        } else if(stage==ST_UI_PEAK) {
            FxUiControl ui; memcpy(&ui,q->data,sizeof ui);
            assert(ui.value==2 && position==1 && loupe_zoom==2);
            loaded++;
        } else if(stage==ST_WRITE_CFG) {
            if(!retry++) { assert(!loaded); assert(cfg_buf[5]==2u); r.result=FX_IO; }
            else assert(cfg_buf[5]==(changed ? 0u:2u));
        } else if(stage==ST_CALL_TICK) ticks++;
        else if(stage==ST_EVENTS && loaded && ticks>=5 && !changed) {
            FxUiEvent ev={.event=FX_INPUT_CHANGE,.control=UI_PEAK_ID,.value=0};
            r.bytes=sizeof ev;memcpy(r.data,&ev,sizeof ev);changed++;
        }
        if (stage==ST_EVENTS && written && prefs.state==PS_SAVED && !details_sent) {
            FxUiEvent ev={0};
            if(!focus_sent) { ev.event=FX_INPUT_FOCUS;ev.control=UI_DIAG_ID;focus_sent=1; }
            else if(summary_seen) { ev.event=FX_INPUT_ACTIVATE;ev.control=UI_DIAG_LAST;details_sent=1; }
            r.bytes=sizeof ev;memcpy(r.data,&ev,sizeof ev);
        }
        mail.reply=r;
    }
    assert(busy==40 && loaded==1 && changed==1 && retry>=3 && ticks>100 && written==1 && !opened);
    assert(prefs.state==PS_SAVED && pref_valid(records[1],16) && records[1][9]==0);
    assert(ids==0x1fffe && summary_seen && details_seen);
    ctrl_snap.last_pause=0x070000ffu;
    ctrl_snap.recovery=(SpTargetRecovery){.contact=2,.losses=99,.repairs=98};
    ctrl_snap.prev_pause=0x010000ffu;
    ctrl_snap.zoom.result=SP_Z_REOPEN;
    ctrl_snap.zoom.starts=ctrl_snap.zoom.ends=1;
    ctrl_snap.zoom.early=1;
    ctrl_snap.ui_last=(5u<<27)|(4u<<24)|(1u<<10)|(31u<<5)|19u;
    ctrl_snap.ui_prev=(1u<<24)|(17u<<16)|(9u<<11);
    ctrl_snap.seen=35u;
    ctrl_snap.probe_dev[0]=ctrl_snap.probe_dev[1]=1;
    ctrl_snap.probe[0][1]=ctrl_snap.probe[1][1]=1024|(682u<<16);
    for(diag_details=0;diag_details<4;diag_details++) {
        for(diag_row=0;diag_row<5;diag_row++) {
            if(diag_row==2 || diag_row==1) continue;
            client.pending=0;
            assert(submit_ui(&api,ST_SYNC_ROW)==FX_OK);
            FxUiControl line;
            memcpy(&line,mail.request.data,sizeof(line));
            assert(line.parent==UI_DIAG_ID && line.kind==FX_UI_ACTION);
            assert(strlen(line.label)<=12 && strlen(line.text)<=12);
            printf("%-12s | %s\n",line.label,line.text);
            if (!diag_details && diag_row==0) assert(!strcmp(line.text,"M0 +1 -1"));
            if (diag_details==1 && diag_row==0) assert(!strcmp(line.text,"V19 T31 S35"));
            if (!diag_details && diag_row==3) {
                assert(!strcmp(line.label,"P7 A0L0 H2"));
                assert(!strcmp(line.text,"F255 R98/99"));
            }
            if (diag_details>=2 && diag_row==3) assert(!strcmp(line.text,"1024x682"));
        }
    }
    puts("PASS: native Diagnostics child, open refresh, sizes, counters, P7 and both HUD snapshots");
    puts("PASS: SDK simulation, load before menu, initial config retry, autonomous tick, peak OFF saved and verified");
}
