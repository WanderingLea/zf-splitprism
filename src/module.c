#define SP_MAIN 1
/* zf-splitprism.wlm L06 -- control only. Rendering belongs to the paired LUT plugin.
 * Target: Nikon Zf (C 3.01, Fenestra ABI 1).
 */
#include "fenestra_sdk.h"
#include "fenestra_translation.h"
#include "fenestra_machine.h"
#include "fenestra_resources.h"
#include "loupe_prefs.h"
#include "zf_splitprism_shared.h"
#include "zf_splitprism_stub.h"

#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC optimize ("no-inline-functions-called-once")
#endif

#define PREFLIGHT_COUNT 9u
static const uint64_t preflight_vas[PREFLIGHT_COUNT] = {
    UINT64_C(0x403a129c), /* native_global_surface */
    UINT64_C(0x4039ae04), /* native_view_id */
    UINT64_C(0x40252e8c), /* vgClear */
    UINT64_C(0x40329164), /* gui_bind_target */
    UINT64_C(0x4034bd24), /* native_graphics_backing_rectangle */
    UINT64_C(0x4039f1f0), /* evf_dev_check (1=LCD, 4=EVF) */
    UINT64_C(0x40fd93d0), /* property_get (0x1f25 -> FocusMode) */
    UINT64_C(0x403fc5b0), /* focus_box_div_x */
    UINT64_C(0x403fc5f4), /* focus_box_div_y */
};
static const uint32_t preflight_vals[PREFLIGHT_COUNT] = {
    UINT32_C(0xd28d1f08),
    UINT32_C(0xb9405400),
    UINT32_C(0xd2842608),
    UINT32_C(0xd29dfd08),
    UINT32_C(0xf81e0ff4),
    UINT32_C(0xd28d1508),
    UINT32_C(0xf81f0ffe),
    UINT32_C(0xf81f0ffe),
    UINT32_C(0xf81f0ffe),
};

enum {
    UI_PAGE_ID = 1u,
    UI_MODE_ID = 2u,
    UI_ZOOM_ID = 3u,
    UI_SENS_ID = 4u,
    UI_STATUS_ID = 5u, UI_DISPLAY_ID, UI_PEAK_ID, UI_POSITION_ID, UI_CAL_ID, UI_CLEAR_ID, UI_GUARD_ID,
    UI_DIAG_ID, UI_DIAG_FIRST, UI_HALF=UI_DIAG_FIRST, UI_SD_LOG=UI_DIAG_FIRST+1u, UI_DIAG_LAST=UI_DIAG_FIRST+3u
};

#define CHUNK_BYTES      FX_SERVICE_BYTES
#define CAVE_PAGE_COUNT  ((ZF_SPLITPRISM_STUB_BYTES + 0xfffu) >> 12)
#define EVENTS_PERIOD_MS 80u
#define IDLE_PERIOD_MS   100u

enum {
    ST_OPEN_TRANS = 0u,
    ST_OPEN_MACH,
    ST_OPEN_MEM,
    ST_PROBE_CAVE_R,
    ST_PROBE_CAVE_W,


    ST_READ_RECT_ORIG,
    ST_PREFLIGHT_PROBE,
    ST_PREFLIGHT_READ,
    ST_ALLOC_SHM,
    ST_DECL_CAVE_TBL,
    ST_OPEN_CAVE_TBL,
    ST_UPLOAD_STUB,
    ST_CLEAN_STUB,
    ST_SYNC_STUB,
    ST_DECL_STUB_FN,
    ST_OPEN_STUB_FN,
    ST_PREF_IO,
    ST_UI_QUERY,
    ST_UI_PAGE,
    ST_UI_MODE,
    ST_UI_LOG, ST_UI_HALF,
    ST_UI_ZOOM,
    ST_UI_SENS,
    ST_UI_DISPLAY, ST_UI_PEAK, ST_UI_POSITION, ST_UI_CAL, ST_UI_CLEAR, ST_UI_GUARD,
    ST_UI_DIAG, ST_UI_ROW,
    ST_IDLE,
    ST_QUEUE27, ST_EVENTS,
    ST_WRITE_CFG,
    ST_CALL_TICK,
    ST_READ_STATUS,
    ST_SYNC_STATUS, ST_SYNC_ROW, ST_LOG_READ, ST_LOG_IO,
    ST_STOP_HIDE,
    ST_STOP_FREE,
    ST_DISABLED
};

static FxSdkClient client;
static uint32_t q27_count[2],q27_long[2],q27_sum[2],q27_start,q27_fault,q27_skip,q27_direct;
static uint32_t last_reply, have_reply, pairs, gaps, waits, calls, max_wait, max_call;
static void measure_pair(uint32_t start, uint32_t end, int good) {
    uint32_t wait=start-last_reply, call=end-start;
    if(good && have_reply && wait<10000u && call<10000u && pairs<999999u) {
        ++pairs;
        gaps+=wait+call>=30u;
        waits+=wait>=30u;
        calls+=call>=30u;
        if(wait>max_wait) max_wait=wait;
        if(call>max_call) max_call=call;
    }
    last_reply=end;
    have_reply=good ? 1u : 0u;
}
static uint32_t stage, stopping, stop_start, preflight_err, ui_caps, ui_done;
static uint32_t ui_retries, resume_ui, diag_row, diag_details, tick_started, diag_missing;
static uint32_t sub_idx, upload_off, probe_page;

static uint64_t trans_handle, mach_handle, mem_handle;
_Static_assert(sizeof(ZfSplitCtrl)<=4096u,"controller page");
static uint64_t pa_cave;
static uint64_t cave_tbl_handle, stub_fn_handle;
static uint64_t shm_handle, shm_va;

static uint32_t mode = 0u; /* L06 first launch: explicit opt-in */
static uint32_t loupe_zoom = ZF_SP_ZOOM_2_0X;
static uint32_t sensitivity = ZF_SP_SENS_NORMAL;
static uint32_t cfg_dirty = 1u;
static uint32_t cfg_reset = 0u;
static uint32_t status_dirty = 0u;
static uint64_t next_tick_ms = 0u;
static uint64_t next_events_ms = 0u;

static ZfSplitCtrl ctrl_snap;
static uint32_t cfg_failed, tick_failed, read_failed;
static uint32_t cfg_buf[9];
static uint32_t display, peak=1u, position, cal_action, guard, half_hide;
static SpPrefs prefs;
static uint64_t save_at;
static uint32_t load_attempts, cfg_attempts;
static uint64_t cfg_retry_at;

static void current_record(uint8_t *r) {
    pref_encode(r,mode,loupe_zoom,sensitivity,display,peak,position,guard);
    r[12]=(uint8_t)half_hide;
    r[15]=pref_check(r);
}
static FxResult submit_pref(const FxServiceModule *api) {
    if (prefs.op==P_BIND) return fx_sdk_open(&client,api,"card.files",1u);
    struct { FxFileRequest r; uint8_t bytes[16]; } packet={0};
    uint32_t op=FX_FILE_CLOSE, size=(uint32_t)sizeof(packet.r);
    packet.r.handle=prefs.handle;
    switch(prefs.op) {
    case P_FIND: case P_LOAD: case P_CREATE: case P_VERIFY:
        op=FX_FILE_OPEN;
        packet.r.mode=prefs.op==P_CREATE ? FX_FILE_CREATE_EXCLUSIVE : FX_FILE_READ_ONLY;
        pref_name(packet.r.name,prefs.slot);
        break;
    case P_READ: case P_CHECK: op=FX_FILE_READ; packet.r.bytes=16u; break;
    case P_WRITE:
        op=FX_FILE_WRITE; packet.r.bytes=16u; size+=16u;
        for(uint32_t i=0;i<16u;++i)packet.bytes[i]=prefs.record[i];
        break;
    default: break;
    }
    return fx_sdk_platform(&client,api,FX_BIND_CALL,prefs.files,op,0u,&packet,size);
}

static void copy_str(char *d, uint32_t cap, const char *s) {
    uint32_t i = 0u;
    while (s && s[i] && i + 1u < cap) { d[i] = s[i]; ++i; }
    if (cap) d[i] = '\0';
}
#include "card_trace.h"

static uint32_t append_str(char *d, uint32_t pos, uint32_t cap, const char *s) {
    while (s && *s && pos + 1u < cap) d[pos++] = *s++;
    if (cap) d[pos] = '\0';
    return pos;
}

static uint32_t append_i32(char *d, uint32_t pos, uint32_t cap, int32_t v) {
    uint32_t uv;
    if (v < 0) {
        if (pos + 1u < cap) d[pos++] = '-';
        uv = (uint32_t)(-(v + 1)) + 1u;
    } else {
        uv = (uint32_t)v;
    }
    char tmp[12];
    uint32_t k = 0u;
    do { tmp[k++] = (char)('0' + (uv % 10u)); uv /= 10u; } while (uv && k < sizeof(tmp));
    while (k && pos + 1u < cap) d[pos++] = tmp[--k];
    if (cap) d[pos] = '\0';
    return pos;
}

static int valid_dram_pa(uint64_t par, uint64_t va, uint64_t *out) {
    if (par == UINT64_MAX || (par & 1u)) return 0;
    uint64_t pa = (par & ZF_SP_PAR_PA_MASK) | (va & UINT64_C(0xfff));
    if (pa < ZF_SP_DRAM_MIN || pa >= ZF_SP_DRAM_MAX - 0x1000u) return 0;
    *out = pa;
    return 1;
}

static __attribute__((noinline)) FxResult do_translate(const FxServiceModule *api, uint64_t addr, uint64_t tmode) {
    const uint64_t a[8] = { addr, tmode, 0u, 0u, 0u, 0u, 0u, 0u };
    return fx_sdk_platform(&client, api, FX_BIND_CALL, trans_handle, 0u, 0u, a, sizeof(a));
}

static __attribute__((noinline)) FxResult do_machine(const FxServiceModule *api, uint32_t op, uint64_t addr, uint64_t val, uint32_t bytes) {
    FxMachineRequest r = { .address = addr, .value = val, .bytes = bytes, .reserved = 0u };
    return fx_sdk_platform(&client, api, FX_BIND_CALL, mach_handle, op, 0u, &r, sizeof(r));
}

#ifdef SP_LAB
static uint32_t lab_last,lab_record;
#endif
static __attribute__((noinline)) FxResult call_stub(const FxServiceModule *api, uint32_t op) {
    tick_started=(uint32_t)api->time_ms;
#ifdef SP_LAB
    lab_record=op==ZF_SP_OP_TICK && trace.state==LOG_ACTIVE && tick_started-lab_last>=53u;
#endif
    const uint64_t a[8] = { op, shm_va, api->time_ms,
#ifdef SP_LAB
        lab_record
#else
        op==ZF_SP_OP_TICK && trace.state==LOG_ACTIVE
#endif
        ? trace.count+1u : 0u, 0u, 0u, 0u, 0u };
    return fx_sdk_platform(&client, api, FX_BIND_CALL, stub_fn_handle, 0u, 0u, a, sizeof(a));
}

/* Native full-page child. Three rows plus SD logging and half-press controls
 * fit the inline window. Both columns must fit the camera, regardless
 * of how much text the wire protocol accepts. */
static const char *device_name(uint32_t dev) {
    return dev==4u ? "EVF" : dev==1u ? "LCD" : dev==2u ? "HD" : "-";
}
static void field(char *out, const char *prefix, uint32_t value) {
    uint32_t n=0;
    while (n<FX_UI_TEXT-1u && out[n]) ++n;
    n=append_str(out,n,FX_UI_TEXT,prefix);
    append_i32(out,n,FX_UI_TEXT,(int32_t)value);
}
static void hud_row(FxUiControl *r, uint32_t v, int previous) {
    char *l=r->label,*t=r->text;
    if (!v) copy_str(l,FX_UI_TEXT,previous ? "Previous" : "Latest");
    else {
        uint32_t n=append_str(l,0,FX_UI_TEXT,previous ? "-" : "");
        uint32_t a=(v>>16)&255u, dev=(v>>24)&7u;
        const char *name=device_name(dev);
        if (previous && a>=10u && ((v>>11)&31u)>=10u && (v>>27)>=10u)
            name=dev==4u ? "E" : "L";
        n=append_str(l,n,FX_UI_TEXT,name);
        if (a==255u) append_str(l,n,FX_UI_TEXT,"A?");
        else field(l,"A",a);
        field(l,"L",(v>>11)&31u);
        field(l,"N",v>>27);
        field(t,(v&1024u) ? "V" : "!V",v&31u);
        field(t," T",(v>>5)&31u);
    }
    if (previous) field(t," E",ctrl_snap.zoom.early);
    else field(t," S",ctrl_snap.seen);
}
static void diagnostic_row(FxUiControl *r, uint32_t row) {
    char *l=r->label,*t=r->text;
    r->parent=UI_DIAG_ID;
    r->id=row==0u ? UI_STATUS_ID : UI_DIAG_FIRST+row-1u;
    r->kind=FX_UI_ACTION;
    if (!diag_details && row<4u) {
        if(!row) {
            field(l,"Q47 Cap ",!!(ui_caps&FX_UI_CAP_QUEUE));
            field(t,"Fail ",q27_fault);
            field(t," Direct ",q27_count[0]);
        } else if(row==1u) {
            field(l,"Quiet ",q27_count[1]);
            field(t,"L ",q27_long[1]);
        } else if(row==2u) {
            field(l,"Pairs ",pairs);
            field(t,"Gap30 ",gaps);
        } else {
            field(l,"Wait30 ",waits); field(l," Max ",max_wait);
            field(t,"Call30 ",calls); field(t," Max ",max_call);
        }
        return;
    }
    if (row==4u) {
        static const char state[][10]={"Default","Loaded","Saving","Saved","SD err","Recover"};
        copy_str(l,FX_UI_TEXT,diag_details==3u ? "OK Summary" : diag_details==2u ? "OK Zoom" : diag_details ? "OK Live" : "OK Details");
#ifdef SP_MAIN
        copy_str(t,FX_UI_TEXT,"Q27 ");
#else
        copy_str(t,FX_UI_TEXT,"7.17 ");
#endif
        append_str(t,5u,FX_UI_TEXT,state[prefs.state<=PS_RECOVERED ? prefs.state : PS_ERROR]);
    } else if (diag_details==1u) hud_row(r,row ? ctrl_snap.ui_prev : ctrl_snap.ui_last,row!=0u);
    else if (diag_details) {
        uint32_t z=diag_details-2u, unit=row%2u, wh=ctrl_snap.probe[z][unit];
        uint32_t n=append_str(l,0,FX_UI_TEXT,device_name(ctrl_snap.probe_dev[z]));
        append_str(l,n,FX_UI_TEXT,z ? " Zoom" : " LV");
        field(l," ",unit);
        if (!wh) copy_str(t,FX_UI_TEXT,"-");
        else {
            field(t,unit && ctrl_snap.same_source[z] ? "=" : "",wh&65535u);
            field(t,"x",wh>>16);
        }
    } else if (row==0u) {
        static const char step[][12]={"Ready","Zoom","Settle","MF box","Sample",
                                         "Binding","Read fail","Drawing","Back","Reopen"};
        const SpZoomGate *z=&ctrl_snap.zoom;
        const char *err=preflight_err ? "Preflight" : cfg_failed ? "Config" :
            tick_failed ? "Tick" : read_failed ? "Read" : mode==0u ? "Off" : 0;
        if (err) copy_str(l,FX_UI_TEXT,err);
        else {
            field(l,"Z",z->result);
            append_str(l,2u,FX_UI_TEXT," ");
            append_str(l,3u,FX_UI_TEXT,step[z->result<10u ? z->result : 0u]);
        }
        copy_str(t,FX_UI_TEXT,z->live==2u ? "M?" : z->live ? "M1" : "M0");
        field(t," +",z->starts%1000u);
        field(t," -",z->ends%1000u);
    } else if (row<=2u) hud_row(r,row==1u ? ctrl_snap.ui_last : ctrl_snap.ui_prev,row==2u);
    else {
        uint32_t v=ctrl_snap.last_pause;
        if (v) {
            field(l,"P",v>>24);
            field(l," A",(v>>16)&255u);
            field(l,"L",(v>>8)&255u);
            field(t,"F",v&255u);
            if ((v>>24)==7u) {
                const SpTargetRecovery *s=&ctrl_snap.recovery;
                field(l," H",s->contact);
                field(t," R",s->repairs%100u);
                field(t,"/",s->losses%100u);
            } else field(t," Prev P",ctrl_snap.prev_pause>>24);
        } else {
            static const char why[][12]={"Waiting","Not live","Inactive","Layout","Page","Not MF",
                                            "Display","Surface","Draw error","No sample","Draw sent","No MF box"};
            copy_str(l,FX_UI_TEXT,ctrl_snap.page_unknown ? "Page unknown" :
                     why[ctrl_snap.progress<=11u ? ctrl_snap.progress : 0u]);
            if (ctrl_snap.draw_error) field(t,"Err ",ctrl_snap.draw_error&65535u);
            else copy_str(t,FX_UI_TEXT,ctrl_snap.cal_status==1u ? "Cal OK" :
                     ctrl_snap.cal_status==2u ? "Cal rejected" : device_name(ctrl_snap.diag_dev));
        }
    }
}

static __attribute__((noinline)) FxResult submit_ui(const FxServiceModule *api, uint32_t st) {
    FxUiControl c = {
        .abi = FX_PLATFORM_ABI,
        .bytes = (uint32_t)sizeof(c),
        .flags = FX_UI_VISIBLE | FX_UI_ENABLED
    };
    if (st == ST_UI_PAGE) {
        c.id = UI_PAGE_ID;
        c.kind = FX_UI_PAGE;
        if (ui_caps & FX_UI_CAP_ROOT) c.flags |= FX_UI_ROOT;
        copy_str(c.label, sizeof(c.label), "L06 MF PiP");
#ifdef SP_MAIN
        copy_str(c.text, sizeof(c.text), "L06 | requires ZFLUT L06 Mode 1");
#else
        copy_str(c.text, sizeof(c.text), "Nikon K2 optical loupe and split v7.17");
#endif
    } else if (st == ST_UI_MODE) {
        c.id = UI_MODE_ID;
        c.parent = UI_PAGE_ID;
        c.kind = FX_UI_CHOICE;
        c.option_count = 7u;
        c.value = mode;
        if (preflight_err) c.flags &= ~(uint32_t)FX_UI_ENABLED;
        copy_str(c.label, sizeof(c.label), "Screen mode");
        copy_str(c.text, sizeof(c.text), "EXP: not recommended, 2x only");
        copy_str(c.options[0],sizeof(c.options[0]),"Off");
        copy_str(c.options[1],sizeof(c.options[1]),"MF PiP");
        copy_str(c.options[2],sizeof(c.options[2]),"MF Small Patch");
        copy_str(c.options[3],sizeof(c.options[3]),"MF Bubble");
        copy_str(c.options[4],sizeof(c.options[4]),"MF Loupe Zoom");
        copy_str(c.options[5],sizeof(c.options[5]),"Split EXP - not recommended");
        copy_str(c.options[6],sizeof(c.options[6]),"Microprism EXP - not advised");
    } else if (st==ST_SYNC_STATUS) {
        c.id=UI_SD_LOG; c.parent=UI_PAGE_ID; c.kind=FX_UI_ACTION;
        copy_str(c.label,FX_UI_TEXT,"L06 logs in LUT menu");
        c.flags &= ~(uint32_t)FX_UI_ENABLED;
    } else if (st==ST_UI_LOG) {
        c.id=UI_SD_LOG;
        c.parent=UI_PAGE_ID;
        c.kind=FX_UI_ACTION;
#ifdef SP_LAB
        static const char titles[][16]={"","Base log","Fast log","Detail log","Bubble log"};
        copy_str(c.label,FX_UI_TEXT,trace.state==LOG_ACTIVE ? "Stop lab log" : titles[SP_LAB]);
#elif defined(SP_ROUTE_PROBE)
        copy_str(c.label,FX_UI_TEXT,trace.state==LOG_ACTIVE ? "Stop route log" : "Start route log");
#else
        copy_str(c.label,FX_UI_TEXT,trace.state==LOG_ACTIVE ? "Stop SD log" : "Start SD log Q47");
#endif
        if (trace.error) copy_str(c.text,FX_UI_TEXT,"SD error");
        else if (trace.state==LOG_ACTIVE) trace_name(c.text);
        else copy_str(c.text,FX_UI_TEXT,trace.ending==2u ? "Limit saved" : trace.ending ? "Saved" : "Off");
    } else if (st==ST_UI_HALF) {
        c.id=UI_HALF; c.parent=UI_PAGE_ID; c.kind=FX_UI_CHOICE;
        c.option_count=2u; c.value=half_hide;
        copy_str(c.label,FX_UI_TEXT,"Half hide");
        copy_str(c.options[0],sizeof(c.options[0]),"Off");
        copy_str(c.options[1],sizeof(c.options[1]),"On");
    } else if (st == ST_UI_ZOOM) {
        c.id = UI_ZOOM_ID;
        c.parent = UI_PAGE_ID;
        c.kind = FX_UI_CHOICE;
        c.option_count = ZF_SP_ZOOM_COUNT;
        c.value = loupe_zoom;
        if (preflight_err) c.flags &= ~(uint32_t)FX_UI_ENABLED;
        copy_str(c.label, sizeof(c.label), "Loupe zoom");
        copy_str(c.text, sizeof(c.text), "PiP, Patch, Bubble and Loupe");
        copy_str(c.options[0], sizeof(c.options[0]), "1.5x");
        copy_str(c.options[1], sizeof(c.options[1]), "2.0x");
        copy_str(c.options[2], sizeof(c.options[2]), "3.0x");
        copy_str(c.options[3], sizeof(c.options[3]), "4.0x");
    } else if (st == ST_UI_SENS) {
        c.id = UI_SENS_ID;
        c.parent = UI_PAGE_ID;
        c.kind = FX_UI_CHOICE;
        c.option_count = ZF_SP_SENS_COUNT;
        c.value = sensitivity;
        if (preflight_err) c.flags &= ~(uint32_t)FX_UI_ENABLED;
        copy_str(c.label, sizeof(c.label), "Split sens");
        copy_str(c.text, sizeof(c.text), "Split-prism throw sensitivity");
        copy_str(c.options[0], sizeof(c.options[0]), "Normal");
        copy_str(c.options[1], sizeof(c.options[1]), "High");
        copy_str(c.options[2], sizeof(c.options[2]), "Low");
    } else if (st == ST_UI_DISPLAY || st == ST_UI_PEAK || st == ST_UI_POSITION) {
        c.parent = UI_PAGE_ID;
        c.kind = FX_UI_CHOICE;
        c.option_count = 3u;
        if (preflight_err) c.flags &= ~(uint32_t)FX_UI_ENABLED;
        if (st == ST_UI_DISPLAY) {
            c.id = UI_DISPLAY_ID;
            c.value = display;
            copy_str(c.label, sizeof(c.label), "Display");
            copy_str(c.options[0], sizeof(c.options[0]), "Both");
            copy_str(c.options[1], sizeof(c.options[1]), "EVF Only");
            copy_str(c.options[2], sizeof(c.options[2]), "LCD Only");
        } else if (st == ST_UI_PEAK) {
            c.id = UI_PEAK_ID;
            c.value = peak;
            copy_str(c.label, sizeof(c.label), "Loupe peaking");
            copy_str(c.options[0], sizeof(c.options[0]), "Off");
            copy_str(c.options[1], sizeof(c.options[1]), "Normal");
            copy_str(c.options[2], sizeof(c.options[2]), "High");
        } else {
            c.id = UI_POSITION_ID;
            c.value = position;
            c.option_count = 2u;
            copy_str(c.label, sizeof(c.label), "Loupe position");
            copy_str(c.options[0], sizeof(c.options[0]), "Follow");
            copy_str(c.options[1], sizeof(c.options[1]), "Fixed center");
        }
    } else if (st == ST_UI_CAL || st == ST_UI_CLEAR || st == ST_UI_GUARD) {
        c.parent = UI_PAGE_ID;
        if (preflight_err) c.flags &= ~(uint32_t)FX_UI_ENABLED;
        if (st == ST_UI_GUARD) {
            c.id = UI_GUARD_ID;
            c.kind = FX_UI_CHOICE;
            c.option_count = 2u;
            c.value = guard;
            copy_str(c.label, sizeof(c.label), "Box guard");
            copy_str(c.options[0], sizeof(c.options[0]), "Auto");
            copy_str(c.options[1], sizeof(c.options[1]), "Off");
        } else {
            c.kind = FX_UI_ACTION;
            c.id = st == ST_UI_CAL ? UI_CAL_ID : UI_CLEAR_ID;
            copy_str(c.label, sizeof(c.label), st == ST_UI_CAL ? "Set center Y" : "Reset center Y");
        }
    } else if (st==ST_UI_DIAG) {
        c.id=UI_DIAG_ID;
        c.parent=UI_PAGE_ID;
        c.kind=FX_UI_PAGE;
        copy_str(c.label,sizeof(c.label),"Diagnostics");
    } else diagnostic_row(&c,diag_row);
    return fx_sdk_ui(&client, api, &c);
}

static __attribute__((noinline)) void fail_preflight(void) {
    preflight_err = 1u;
    stage = ui_done ? ST_SYNC_STATUS : ST_UI_QUERY;
}

static __attribute__((noinline)) void begin_stop(uint64_t now) {
    stopping = 1u;
    if (prefs.handle) { prefs.op=P_ABORT; stage=ST_PREF_IO; return; }
    if (trace.state==LOG_ACTIVE) {
        trace_finish(now,3u);
        if (trace.frames_pending) { stage=ST_LOG_READ; return; }
        trace_prepare();
    }
    if (trace.handle && trace.state!=LOG_OFF) {
        if (trace.state!=LOG_FLUSH) trace.state=LOG_CLOSE;
        stage=ST_LOG_IO;return;
    }
    if (stub_fn_handle && shm_va) stage = ST_STOP_HIDE;
    else if (mem_handle && shm_handle) stage = ST_STOP_FREE;
    else stage = ST_DISABLED;
}

int fenestra_module_entry(const FxModuleServices *base) {
    if (!base || base->bytes != sizeof(FxServiceModule)) return 1;
    const FxServiceModule *api = (const FxServiceModule *)base;
    if (api->service_abi != FX_SERVICE_ABI) return 2;
    const uint32_t req = FX_SDK_MENU | FX_SDK_BINDING | FX_SDK_NATIVE | FX_SDK_MEMORY;
    if ((api->capabilities & req) != req) return 0;

    const uint64_t now = api->time_ms;
    if (api->event == FX_EVENT_STOP && !stopping) { stopping = 1u; stop_start = 1u; }
    if (stop_start && !client.pending) { stop_start = 0u; begin_stop(now); }

    if (client.pending) {
        FxServiceReply reply;
        FxResult taken = fx_sdk_take(&client, api, &reply);
        if (taken == FX_BUSY) return 0;
        if (taken != FX_OK) { stage = ST_DISABLED; return 0; }
        /* fx_sdk_take consumed this reply. Fall through to the submission
           switch on the next invocation to retry the same operation. */
        if(stage==ST_CALL_TICK)
            measure_pair(tick_started,(uint32_t)now,reply.result==FX_OK && !reply.value[0] && mode!=ZF_SP_MODE_OFF);
        uint32_t duration=(uint32_t)now-transport_start;
        if(stage==ST_LOG_IO || stage==ST_LOG_READ) {
            transport_flags|=stage==ST_LOG_READ ? 64u : 128u;
            log_ms+=duration;
        } else if(stage==ST_EVENTS) {
            transport_flags|=16u;
            if(q27_direct) transport_flags|=32u;
            poll_ms+=duration;
        }
        if(stage==ST_QUEUE27) {
            queue_ms+=duration;
            FxUiQueueInfo info={0};
            if(reply.result==FX_OK && reply.bytes==sizeof(info))
                for(uint32_t i=0;i<sizeof(info);i++) ((uint8_t *)&info)[i]=reply.data[i];
            if(info.abi!=1u || info.bytes!=sizeof(info) || !info.capacity ||
               info.count>info.capacity || info.pending_cancel>2u) {
                transport_flags|=8u;
                ++q27_fault;
                q27_skip=32u;
                stage=ST_EVENTS;
            } else if(info.count || info.pending_cancel) {
                transport_flags|=4u;
                stage=ST_EVENTS;
            } else {
                uint32_t d=(uint32_t)now-q27_start;
                transport_flags|=2u;
                if(q27_count[1]<9999u && d<10000u) {
                    q27_count[1]++;q27_sum[1]+=d;q27_long[1]+=d>=30u;
                }
                next_events_ms=now+EVENTS_PERIOD_MS;
                stage=ST_IDLE;
            }
            if(stop_start){stop_start=0u;begin_stop(now);}
            goto dispatch27;
        }
        if(stage==ST_EVENTS && q27_direct && reply.result==FX_EMPTY) {
            uint32_t d=(uint32_t)now-q27_start;
            if(q27_count[0]<9999u && d<10000u) {
                q27_count[0]++;q27_sum[0]+=d;q27_long[0]+=d>=30u;
            }
        }
        if (reply.result == FX_BUSY) {
            if (stage==ST_LOG_READ || stage==ST_LOG_IO) {
                if (++trace.busy>=3u) {
                    trace_fail();
                    stage=trace.state==LOG_OFF ? ST_IDLE : ST_LOG_IO;
                    if (stopping && stage==ST_IDLE) begin_stop(now);
                }
                return 0;
            }
            /* An unready menu service must not block live view. */
            if (stage == ST_EVENTS) {
                next_events_ms = now + EVENTS_PERIOD_MS;
                stage = ST_IDLE;
            } else if ((stage==ST_SYNC_STATUS || stage==ST_SYNC_ROW ||
                       stage==ST_UI_DIAG || stage==ST_UI_ROW) && ++ui_retries>=3u) {
                /* A busy child page must not block the root log action or
                   monopolize input polling. Retry on the next focus. */
                ui_retries=status_dirty=0u;
                if (stage==ST_UI_DIAG) diag_missing=1u;
                ui_done=1u;
                stage=ST_IDLE;
            } else if (((stage >= ST_UI_QUERY && stage <= ST_UI_ROW) || stage==ST_SYNC_ROW || stage==ST_SYNC_STATUS) &&
                       !preflight_err && stub_fn_handle && !cfg_dirty && !stopping) {
                resume_ui = stage;
                stage = ST_CALL_TICK;
            }
            return 0;
        }
        const int ok = (reply.result == FX_OK);

        if ((stage>=ST_UI_PAGE && stage<=ST_UI_ROW) || stage==ST_SYNC_STATUS || stage==ST_SYNC_ROW) {
            if (!ok && ui_retries++<2u) return 0;
            ui_retries=0u;
        }
        switch (stage) {
        case ST_LOG_READ:
            if (!ok || reply.value[0]!=sizeof(trace.frames)) trace_fail();
            else trace_prepare();
            stage=trace.state==LOG_ACTIVE ? ST_IDLE : ST_LOG_IO;
            break;
        case ST_LOG_IO:
            trace_reply(&reply,now);
            if (trace.state==LOG_ACTIVE || trace.state==LOG_OFF) {
                stage=ST_IDLE;
                if (stopping) begin_stop(now);
            }
            break;
        case ST_OPEN_TRANS:
            if (ok && reply.value[0]) { trans_handle = reply.value[0]; stage = ST_OPEN_MACH; }
            else fail_preflight();
            break;
        case ST_OPEN_MACH:
            if (ok && reply.value[0]) { mach_handle = reply.value[0]; stage = ST_OPEN_MEM; }
            else fail_preflight();
            break;
        case ST_OPEN_MEM:
            if (ok && reply.value[0]) { mem_handle = reply.value[0]; probe_page = 0u; stage = ST_PROBE_CAVE_R; }
            else fail_preflight();
            break;
        case ST_PROBE_CAVE_R: {
            uint64_t va = ZF_SP_CAVE_VA + ((uint64_t)probe_page << 12);
            uint64_t pa = 0u;
            if (ok && valid_dram_pa(reply.value[0], va, &pa)) {
                if (probe_page == 0u) pa_cave = pa;
                else if (pa != pa_cave + ((uint64_t)probe_page << 12)) { fail_preflight(); break; }
                stage = ST_PROBE_CAVE_W;
            } else fail_preflight();
            break;
        }
        case ST_PROBE_CAVE_W: {
            uint64_t exp_pa = pa_cave + ((uint64_t)probe_page << 12);
            uint64_t pa = 0u;
            if (ok && valid_dram_pa(reply.value[0], exp_pa, &pa) && pa == exp_pa) {
                if (++probe_page < CAVE_PAGE_COUNT) stage = ST_PROBE_CAVE_R;
                else stage = ST_READ_RECT_ORIG;
            } else fail_preflight();
            break;
        }
        case ST_READ_RECT_ORIG: {
            uint32_t w = (uint32_t)reply.value[0];
            if (ok && w == ZF_SP_RECT_ORIG_INSN) {
                sub_idx = 0u;
                stage = ST_PREFLIGHT_PROBE;
            } else fail_preflight();
            break;
        }
        case ST_PREFLIGHT_PROBE: {
            uint64_t pa = 0u;
            if (ok && valid_dram_pa(reply.value[0], preflight_vas[sub_idx], &pa)) stage = ST_PREFLIGHT_READ;
            else fail_preflight();
            break;
        }
        case ST_PREFLIGHT_READ:
            if (!ok || (uint32_t)reply.value[0] != preflight_vals[sub_idx]) fail_preflight();
            else if (++sub_idx < PREFLIGHT_COUNT) stage = ST_PREFLIGHT_PROBE;
            else stage = ST_ALLOC_SHM;
            break;
        case ST_ALLOC_SHM:
            if (ok && reply.value[0] && reply.value[1]) {
                shm_handle = reply.value[0];
                shm_va = reply.value[1];
                stage = ST_DECL_CAVE_TBL;
            } else fail_preflight();
            break;
        case ST_DECL_CAVE_TBL:
            if (ok || reply.result == FX_STATE) stage = ST_OPEN_CAVE_TBL;
            else fail_preflight();
            break;
        case ST_OPEN_CAVE_TBL:
            if (ok && reply.value[0]) {
                cave_tbl_handle = reply.value[0];
                upload_off = 0u;
                stage = ST_UPLOAD_STUB;
            } else fail_preflight();
            break;
        case ST_UPLOAD_STUB:
            if (!ok) { fail_preflight(); break; }
            upload_off += CHUNK_BYTES;
            if (upload_off >= ZF_SPLITPRISM_STUB_BYTES) stage = ST_CLEAN_STUB;
            break;
        case ST_CLEAN_STUB:
            if (ok) stage = ST_SYNC_STUB; else fail_preflight();
            break;
        case ST_SYNC_STUB:
            if (ok) stage = ST_DECL_STUB_FN; else fail_preflight();
            break;
        case ST_DECL_STUB_FN:
            if (ok || reply.result == FX_STATE) stage = ST_OPEN_STUB_FN;
            else fail_preflight();
            break;
        case ST_OPEN_STUB_FN:
            if (ok && reply.value[0]) {
                stub_fn_handle = reply.value[0];
                if(api->capabilities & FX_SDK_FILES){ prefs.op=P_BIND; stage=ST_PREF_IO; }
                else {prefs.state=PS_ERROR;stage=ST_IDLE;}
            } else fail_preflight();
            break;
        case ST_PREF_IO:
            pref_reply(&prefs,ok,reply.result==FX_EMPTY || (uint32_t)reply.value[3]==0x80000010u,
                       reply.value[0],reply.data,reply.bytes);
            if (prefs.op!=P_DONE) break;
            if (stopping) { begin_stop(now); break; }
            if (!ui_done) {
                if (prefs.state==PS_ERROR && !prefs.valid && load_attempts++<2u && !prefs.handle && !prefs.next) {
                    prefs=(SpPrefs){0}; prefs.op=P_BIND; break;
                }
                if (prefs.valid) {
                    mode=prefs.last[5];
                    loupe_zoom=prefs.last[6]; sensitivity=prefs.last[7];
                    display=prefs.last[8]; peak=prefs.last[9]; position=prefs.last[10]; guard=prefs.last[11]; half_hide=prefs.last[12];
                }
                stage=ST_IDLE; /* Apply loaded preferences before menu setup. */
            } else {
                trace_record(now,REC_PREF,(uint32_t)reply.result,prefs.state,prefs.slot);
                stage=ST_SYNC_STATUS;
            }
            break;

        case ST_UI_QUERY:
            if (ok && reply.bytes == sizeof(FxUiInfo)) {
                FxUiInfo info;
                for (uint32_t i = 0u; i < sizeof(info); ++i) ((uint8_t *)&info)[i] = reply.data[i];
                if (info.abi == 1u && info.bytes == sizeof(info)) ui_caps = info.capabilities;
            }
            stage = ST_UI_PAGE;
            break;
        case ST_UI_PAGE:   stage = ST_UI_MODE; break;
        case ST_UI_MODE:   stage = ST_UI_HALF; break;
        case ST_UI_LOG:    stage = ST_UI_HALF; break;
        case ST_UI_HALF:   stage = ST_UI_ZOOM; break;
        case ST_UI_ZOOM:   stage = ST_UI_DISPLAY; break;
        case ST_UI_SENS: stage = ST_UI_DISPLAY; break;
        case ST_UI_DISPLAY: stage = ST_UI_PEAK; break;
        case ST_UI_PEAK: stage = ST_UI_POSITION; break;
        case ST_UI_POSITION: ui_done=1u; status_dirty=0u; stage=ST_IDLE; next_tick_ms=now; next_events_ms=now+100u; break;
        case ST_UI_CAL: stage = ST_UI_CLEAR; break;
        case ST_UI_CLEAR: stage = ST_UI_GUARD; break;
        case ST_UI_GUARD: stage = ST_UI_DIAG; break;
        case ST_UI_DIAG:
            diag_missing=!ok;
            if (!ok) { ui_done=1u;status_dirty=0u;stage=ST_IDLE;break; }
            diag_row=0u;stage=ST_UI_ROW;break;
        case ST_UI_ROW:
            diag_row+=diag_row==0u ? 3u : 1u;
            if (diag_row<5u) break;
            ui_done=1u; stage=ST_IDLE; next_tick_ms=now; next_events_ms=now+100u;
            break;

        case ST_EVENTS:
            stage = ST_IDLE;
            next_events_ms = now + EVENTS_PERIOD_MS;
            if (ok && reply.bytes == sizeof(FxUiEvent)) {
                uint8_t before[16]; current_record(before);
                FxUiEvent ev;
                for (uint32_t i = 0u; i < sizeof(ev); ++i) ((uint8_t *)&ev)[i] = reply.data[i];
                trace_record(now,REC_INPUT,ev.event,ev.control,ev.value);
                if (ev.event==FX_INPUT_CHANGE && ev.control==UI_HALF && ev.value<2u) {
                    half_hide=ev.value;
                    cfg_dirty=1u;
                } else if (ev.event == FX_INPUT_CHANGE && ev.control == UI_MODE_ID && ev.value < 7u && !preflight_err) {
                    mode = ev.value;
                    cfg_reset = 1u;
                    cfg_dirty = 1u;
                    status_dirty = 1u;
                    next_tick_ms = 0u;
                } else if (ev.event == FX_INPUT_CHANGE && ev.control == UI_ZOOM_ID && ev.value < ZF_SP_ZOOM_COUNT && !preflight_err) {
                    loupe_zoom = ev.value;
                    cfg_dirty = 1u;
                    next_tick_ms = 0u;
                } else if (ev.event == FX_INPUT_CHANGE && ev.control == UI_SENS_ID && ev.value < ZF_SP_SENS_COUNT && !preflight_err) {
                    sensitivity = ev.value;
                    cfg_dirty = 1u;
                    cfg_reset = 1u;
                    next_tick_ms = 0u;
                } else if (!preflight_err && ev.event == FX_INPUT_CHANGE &&
                           ev.control >= UI_DISPLAY_ID && ev.control <= UI_POSITION_ID &&
                           ev.value < (ev.control == UI_POSITION_ID ? 2u : 3u)) {
                    if (ev.control == UI_DISPLAY_ID) display = ev.value;
                    else if (ev.control == UI_PEAK_ID) peak = ev.value;
                    else position = ev.value;
                    cfg_dirty = 1u;
                } else if (!preflight_err && ev.event == FX_INPUT_ACTIVATE &&
                           (ev.control == UI_CAL_ID || ev.control == UI_CLEAR_ID)) {
                    cal_action = ev.control == UI_CAL_ID ? 1u : 2u;
                    status_dirty = cfg_dirty = 1u;
                } else if (!preflight_err && ev.event == FX_INPUT_CHANGE && ev.control == UI_GUARD_ID && ev.value < 2u) {
                    guard = ev.value;
                    cfg_dirty = 1u;
                } else if (ev.event==FX_INPUT_FOCUS && (ev.control==UI_DIAG_ID || ev.control==UI_PAGE_ID)) {
                    diag_details=0u;
                    status_dirty=1u;
                } else if (ev.event==FX_INPUT_ACTIVATE && (ev.control==UI_STATUS_ID ||
                           (ev.control>=UI_DIAG_FIRST && ev.control<=UI_DIAG_LAST))) {
                    if (ev.control==UI_DIAG_LAST) diag_details=(diag_details+1u)%4u;
                    status_dirty=1u;
                }
                uint8_t after[16]; current_record(after);
                if (!pref_same(before,after)) {
                    cfg_attempts=0u; cfg_retry_at=0u;
                    if (prefs.valid && pref_same(after,prefs.last)) {
                        save_at=0u; prefs.state=PS_LOADED;
                    } else {
                        save_at=now+750u;
                        prefs.state=PS_PENDING;
                    }
                }
            }
            break;

        case ST_WRITE_CFG:
            trace_record(now,REC_CONFIG,(uint32_t)reply.result,cfg_buf[3],cal_action);
            cfg_failed = !ok;
            if (!ok) status_dirty = 1u;
            cfg_dirty = !ok;
            if (ok) { cfg_reset=cal_action=cfg_attempts=0u; cfg_retry_at=0u; }
            else { cfg_retry_at=now+(cfg_attempts++<3u ? 60u : 1000u); }
            stage = ok && trace.state!=LOG_ACTIVE ? ST_CALL_TICK : ST_IDLE;
            break;
        case ST_CALL_TICK:
#ifdef SP_LAB
            if (lab_record) lab_last=tick_started;
            if (lab_record || !ok || reply.value[0]==0xffu)
#endif
            trace_record(now,ok && reply.value[0]!=0xffu ? REC_TICK : REC_ERROR,
                         (uint32_t)reply.result,(uint32_t)reply.value[0],(uint32_t)now-tick_started);
            tick_failed = !ok;
            next_tick_ms = (mode == ZF_SP_MODE_OFF) ? (now + IDLE_PERIOD_MS) : now+5u;
            if (resume_ui) { stage = resume_ui; resume_ui = 0u; }
            else stage = status_dirty && ui_done ? ST_READ_STATUS : ST_IDLE;
            break;
        case ST_READ_STATUS:
            read_failed = !ok;
            stage=ST_SYNC_STATUS;
            break;
        case ST_SYNC_STATUS:
            status_dirty=0u;stage=ST_IDLE;break;
        case ST_SYNC_ROW:
            diag_row+=diag_row==0u ? 3u : 1u;
            if (diag_row<5u) break;
            status_dirty=0u;
            stage=ST_IDLE;
            break;

        case ST_STOP_HIDE:
            stage = (mem_handle && shm_handle) ? ST_STOP_FREE : ST_DISABLED;
            break;
        case ST_STOP_FREE:
            shm_handle = 0u; shm_va = 0u;
            stage = ST_DISABLED;
            break;
        default:
            stage = ST_IDLE;
            break;
        }
        if (stop_start && !client.pending) { stop_start = 0u; begin_stop(now); }
    }

dispatch27:
    if (stage == ST_DISABLED || client.pending) return 0;

    if (stage==ST_CALL_TICK && trace.state==LOG_ACTIVE && trace.count>=SP_TRACE_BATCH-1u)
        stage=ST_IDLE;
    if (stage == ST_IDLE) {
        if (trace.state==LOG_ACTIVE && trace.seq>=SP_LOG_LIMIT-1u) trace_finish(now,2u);
        if (trace.state!=LOG_OFF && trace.state!=LOG_ACTIVE) stage=ST_LOG_IO;
        else if (trace.state==LOG_ACTIVE && (trace.ending || trace.count>=SP_TRACE_BATCH-1u ||
                 (trace.count && now>=trace.flush_at))) {
            if (trace.frames_pending) stage=ST_LOG_READ;
            else { trace_prepare(); stage=ST_LOG_IO; }
        } else if (!preflight_err && stub_fn_handle && cfg_dirty && now>=cfg_retry_at) {
            cfg_buf[0] = mode; cfg_buf[1] = loupe_zoom; cfg_buf[2] = sensitivity; cfg_buf[3] = cfg_reset | 2u;
            cfg_buf[4] = display; cfg_buf[5] = peak; cfg_buf[6] = position;
            cfg_buf[7] = cal_action; cfg_buf[8] = guard | (half_hide<<1);
            stage = ST_WRITE_CFG;
        } else if (!ui_done) {
            if (!preflight_err && cfg_dirty && cfg_attempts && cfg_attempts<=3u) return 0;
            stage = ST_UI_QUERY;
        } else if (save_at && now>=save_at && !stopping) {
            save_at=0u;
            if (!prefs.files || prefs.next>=65536u) { prefs.state=PS_ERROR; stage=ST_SYNC_STATUS; }
            else {
                current_record(prefs.record);
                prefs.slot=prefs.next; prefs.op=P_CREATE; stage=ST_PREF_IO;
            }
        } else if (now >= next_events_ms) {
            q27_start=(uint32_t)now;
            uint32_t probe=(ui_caps&FX_UI_CAP_QUEUE) && !q27_skip;
            q27_direct=!probe;
            stage=probe ? ST_QUEUE27 : ST_EVENTS;
            if(q27_skip) --q27_skip;
        } else if (!preflight_err && stub_fn_handle && now >= next_tick_ms) {
            stage = ST_CALL_TICK;
        } else if (status_dirty) {
            stage = stub_fn_handle ? ST_READ_STATUS : ST_SYNC_STATUS;
        } else {
            return 0;
        }
    }

    transport_start=(uint32_t)now;
    switch (stage) {
    case ST_LOG_READ:
        (void)fx_sdk_memory_module(&client,api,mem_handle,shm_handle,SP_TRACE_OFF,
                                   trace.frames,(uint32_t)sizeof(trace.frames),1u);
        break;
    case ST_LOG_IO: (void)trace_io(api);break;
    case ST_PREF_IO:         (void)submit_pref(api); break;
    case ST_OPEN_TRANS:      (void)fx_sdk_open(&client, api, "core.translation", 1u); break;
    case ST_OPEN_MACH:       (void)fx_sdk_open(&client, api, "core.machine", 1u); break;
    case ST_OPEN_MEM:        (void)fx_sdk_open(&client, api, "core.memory", 1u); break;
    case ST_PROBE_CAVE_R:
        (void)do_translate(api, ZF_SP_CAVE_VA + ((uint64_t)probe_page << 12), FX_TRANSLATE_EL1_READ);
        break;
    case ST_PROBE_CAVE_W:
        (void)do_translate(api, pa_cave + ((uint64_t)probe_page << 12), FX_TRANSLATE_EL1_WRITE);
        break;
    case ST_READ_RECT_ORIG:  (void)do_machine(api, FX_MACHINE_READ, ZF_SP_RECT_DRAW_VA, 0u, 4u); break;
    case ST_PREFLIGHT_PROBE: (void)do_translate(api, preflight_vas[sub_idx], FX_TRANSLATE_EL1_READ); break;
    case ST_PREFLIGHT_READ:  (void)do_machine(api, FX_MACHINE_READ, preflight_vas[sub_idx], 0u, 4u); break;
    case ST_ALLOC_SHM:       (void)fx_sdk_memory_allocate(&client, api, mem_handle, 4096u, 1u); break;
    case ST_DECL_CAVE_TBL: {
        FxBindingInfo b = {
            .kind = FX_BIND_TABLE, .abi = FX_CALL_BYTES, .version = 1u,
            .flags = FX_BIND_READ | FX_BIND_WRITE, .capabilities = FX_SDK_NATIVE,
            .bytes = ZF_SPLITPRISM_STUB_BYTES, .address = pa_cave
        };
        copy_str(b.name, sizeof(b.name), "zf.c301.splitprism.cave");
        (void)fx_sdk_declare(&client, api, &b);
        break;
    }
    case ST_OPEN_CAVE_TBL:   (void)fx_sdk_open(&client, api, "zf.c301.splitprism.cave", 1u); break;
    case ST_UPLOAD_STUB: {
        uint32_t rem = ZF_SPLITPRISM_STUB_BYTES - upload_off;
        uint32_t n = rem > CHUNK_BYTES ? CHUNK_BYTES : rem;
        (void)fx_sdk_platform(&client, api, FX_BIND_STORE, cave_tbl_handle, upload_off, n,
                              zf_splitprism_stub + upload_off, n);
        break;
    }
    case ST_CLEAN_STUB:      (void)do_machine(api, FX_MACHINE_CLEAN, pa_cave, 0u, ZF_SPLITPRISM_STUB_BYTES); break;
    case ST_SYNC_STUB:       (void)do_machine(api, FX_MACHINE_INSTRUCTIONS, ZF_SP_CAVE_VA, 0u, ZF_SPLITPRISM_STUB_BYTES); break;
    case ST_DECL_STUB_FN: {
        FxBindingInfo b = {
            .kind = FX_BIND_FUNCTION, .abi = FX_CALL_U64_8, .version = 1u,
            .capabilities = FX_SDK_NATIVE, .address = ZF_SP_CAVE_VA
        };
        copy_str(b.name, sizeof(b.name), "zf.c301.splitprism.fn");
        (void)fx_sdk_declare(&client, api, &b);
        break;
    }
    case ST_OPEN_STUB_FN:    (void)fx_sdk_open(&client, api, "zf.c301.splitprism.fn", 1u); break;
    case ST_UI_QUERY:        (void)fx_sdk_ui_query(&client, api, 0u); break;
    case ST_UI_PAGE:
    case ST_UI_MODE:
    case ST_UI_LOG:
    case ST_UI_HALF:
    case ST_UI_ZOOM:
    case ST_UI_SENS:
    case ST_UI_DISPLAY:
    case ST_UI_PEAK:
    case ST_UI_POSITION:
    case ST_UI_CAL:
    case ST_UI_CLEAR:
    case ST_UI_GUARD:
    case ST_UI_DIAG:
    case ST_UI_ROW:
    case ST_SYNC_STATUS:
    case ST_SYNC_ROW:
        (void)submit_ui(api,stage);break;
    case ST_QUEUE27:         (void)fx_sdk_ui_queue(&client,api,0u);break;
    case ST_EVENTS:          (void)fx_sdk_events(&client, api); break;
    case ST_WRITE_CFG:
        (void)fx_sdk_memory_module(&client, api, mem_handle, shm_handle,
                                   (uint32_t)__builtin_offsetof(ZfSplitCtrl, cfg_mode),
                                   cfg_buf, (uint32_t)sizeof(cfg_buf), 0u);
        break;
    case ST_CALL_TICK:       (void)call_stub(api, ZF_SP_OP_TICK); break;
    case ST_READ_STATUS:
        (void)fx_sdk_memory_module(&client, api, mem_handle, shm_handle, ZF_SP_SHM_CTRL_OFF,
                                   &ctrl_snap, (uint32_t)sizeof(ctrl_snap), 1u);
        break;
    case ST_STOP_HIDE:       (void)call_stub(api, ZF_SP_OP_HIDE); break;
    case ST_STOP_FREE:       (void)fx_sdk_memory_release(&client, api, mem_handle, shm_handle, 0u); break;
    default: break;
    }
    return 0;
}
