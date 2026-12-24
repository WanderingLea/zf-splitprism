/* Zf C3.01 page stack. The global holds a pointer, NOT the vector itself.
 * No drawing, clearing or surface takeover without a verified live page. */
static __attribute__((noinline)) int is_clean_liveview(uint32_t view_id, uint32_t view_state, uint32_t *out_layout) {
    uint32_t lm=99u;
    (void)safe_copy_dram(ADDR_APPLV_LAYOUT_MODE,&lm,4u);
    *out_layout=lm;
    if (view_id!=SHOOTING_VIEW_ID || view_state!=1u || (lm!=0u && lm!=10u)) return 0;
    uint64_t ptr=0, top=0;
    struct { uint32_t elem,pad,count,pad2; uint64_t items; } vec;
    struct { uint16_t group,id; uint32_t pad; uint64_t child,unused[2],overlay; } page;
    _Static_assert(sizeof(vec)==24 && sizeof(page)==40,"unexpected page ABI");
    if (!safe_copy_dram(ADDR_PAGE_STACK_VEC,&ptr,8u) || !ptr || (ptr&7u) ||
        !safe_copy_dram(ptr,&vec,24u) || vec.elem!=8u || !vec.count ||
        vec.count>64u || !vec.items || (vec.items&7u) || vec.items>UINT64_MAX-512u ||
        !safe_copy_dram(vec.items+8u*(vec.count-1u),&top,8u) || !top || (top&7u) ||
        !safe_copy_dram(top,&page,40u)) return -1;
    return page.group==5u && page.id==0x61du && !page.child && !page.overlay;
}
