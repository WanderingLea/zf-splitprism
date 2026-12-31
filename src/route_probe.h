/* C 3.01 only. Fixed, aligned RAM words. No queue traversal or pointer following.
 * Indices 0..14 match PROBE_FIELDS in read_trace.py. */
#ifndef SP_PROBE_WORD
static int probe_word(uint64_t va, uint32_t *v) {
    if (!safe_can_read_dram(va,4u)) return 0;
    *v=*(volatile const uint32_t *)(uintptr_t)va;
    return 1;
}
#define SP_PROBE_WORD probe_word
#endif

static void sp_probe(SpFrame *log) {
    static const uint32_t offsets[] = {
        0x02926408, 0x03cc0c6c, 0x03cc0c74, 0x03cc0c78, 0x03cc0c80, 0x03cc0c84,
        0x03c78a48, 0x03c78de8, 0x03c7ec88, 0x03c7ec8c, 0x03c7ecf4, 0x03c7ecf8,
        0x03f2bc74, 0x04b6778c, 0x02926408
    };
    uint32_t words[21];
    words[0]=log->scene; words[1]=log->state; words[2]=log->decision; words[3]=log->zoom;
    words[4]=words[20]=0u;
    uint32_t armed;
    if (SP_PROBE_WORD(UINT64_C(0xa04b66c4c), &armed)) {
        words[4]=1u<<15;
        words[20]=armed&255u;
    }
    _Static_assert(sizeof words==sizeof *log && sizeof offsets==15*4,"probe schema");
    for (unsigned i=0;i<15;i++) {
        uint32_t v;
        words[5+i]=0u;
        if (SP_PROBE_WORD(UINT64_C(0xa00000000)+offsets[i], &v)) {
            words[4]|=1u<<i;
            words[5+i]=v;
        }
    }
    for (unsigned i=0;i<sizeof words;i++) ((uint8_t *)log)[i]=((const uint8_t *)words)[i];
}

