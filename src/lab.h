/* Experimental builds use the unused HUD scratch, never a firmware buffer. */
typedef struct {
    uint32_t flags,t[7],change,prior_key;
    uint32_t last_token,rotations,submits,reuses;
} SpLab;
#define SP_LAB_PTR ((SpLab *)(void *)(shm+ZF_SP_SHM_HUD_OFF))
#ifdef SP_FLOW_TEST
static uint32_t lab_clock(void) { return 0; }
static uint32_t lab_hz(void) { return 0; }
#else
static uint32_t lab_clock(void) {
    uint64_t v;
    __asm__ volatile("isb; mrs %0, cntvct_el0":"=r"(v)::"memory");
    return (uint32_t)v;
}
static uint32_t lab_hz(void) {
    uint64_t v;
    __asm__ volatile("mrs %0, cntfrq_el0":"=r"(v));
    return (uint32_t)v;
}
#endif
#define SP_STAMP(i) do { if(log) { SP_LAB_PTR->t[i]=lab_clock(); SP_LAB_PTR->flags|=1u<<(i); } } while(0)
static void sp_lab_report(SpFrame *log,SpLab *l) {
    uint32_t w[21];
    w[0]=log->scene;w[1]=log->state;w[2]=log->decision;w[3]=log->zoom;
    w[4]=l->flags|(SP_LAB<<8);w[5]=lab_hz();
    for(unsigned i=0;i<6;i++)w[6+i]=l->t[i+1]-l->t[i];
    w[12]=l->rotations;w[13]=l->submits;w[14]=l->reuses;
    /* Common input description only. Never follow addresses or save image data. */
    for(unsigned i=0;i<5;i++){
        static const uint32_t offset[]={8,0x14,0x20,0x24,8};
        uint64_t addr=UINT64_C(0xa02926400)+offset[i];
        w[15+i]=0;
#ifdef SP_FLOW_TEST
        (void)addr;
#else
        if(safe_can_read_dram(addr,4u)){
            w[15+i]=*(volatile const uint32_t *)(uintptr_t)addr;
            w[4]|=1u<<(16+i);
        }
#endif
    }
    w[20]=0;
#ifndef SP_FLOW_TEST
    if(safe_can_read_dram(UINT64_C(0xa03c96e54),4u)){
        w[20]=*(volatile const uint32_t *)(uintptr_t)UINT64_C(0xa03c96e54);
        w[4]|=1u<<21;
    }
#endif
    for(unsigned i=0;i<sizeof w;i++) ((uint8_t *)log)[i]=((uint8_t *)w)[i];
}
