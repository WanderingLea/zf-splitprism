"""Offline decoder for the L07 on-demand RAM snapshot."""
import struct,zlib,csv,sys
from pathlib import Path
from collections import Counter
from statistics import median
def parse(data):
    if len(data)<64:raise ValueError('short header')
    magic,hz,last,n,missing,crc=struct.unpack_from('<6I',data)
    if magic!=0x37304c5a or not hz or n!=min(last,1024) or len(data)!=64+44*n or zlib.crc32(data[64:])!=crc:
        raise ValueError('bad L07 header, size, frequency or CRC')
    rows=[]
    for i,(seq,t,w,flags,grade,cost,fp,redirect,bypass,cmd) in enumerate(struct.iter_unpack('<IQ8I',data[64:])):
        if not seq:continue
        if seq!=last-n+i+1 or flags&3>2:raise ValueError('invalid sequence or flags')
        state=flags&3
        live=bool(cmd>>31)
        style=(cmd>>20)&7;aux=(cmd>>24)&15;on=bool(style)
        reason=('no_link' if not live else
                'show' if on else 'page_zoom_hold' if cmd&(1<<30) else
                'non_mf' if cmd&(1<<27) else 'no_point' if cmd&(1<<26) else 'disabled')
        why=(flags>>6)&15
        cause=['none','lut_unavailable','warmup','stream_gap','previous_unusable','uv_invalid',
               'duplicate','shadow_busy','scratch_unavailable','retention_lost','fingerprint_changed']
        rows.append(dict(skip_reason=cause[why] if why<len(cause) else 'unknown',
            path="copy" if flags&(1<<15) else "lut3d",age_2ms_sat31=(flags>>10)&31,control=reason,dev=('EVF' if cmd&(1<<28) else 'LCD/other') if live else '',
            x=(cmd&1023)*4 if on else '',y=((cmd>>10)&1023)*4 if on else '',
            style=['off','pip','patch','bubble','loupe','split','micro','invalid'][style],
            shift=aux-8 if style in (5,6) else '', zoom=[1.5,2,3,4][aux>>2] if 0<style<5 else 2 if on else '',
            fixed=(cmd>>29)&1 if live else '',peak=aux&3 if 0<style<5 else '',
            green=(cmd>>23)&1 if on else '',seq=seq,tick=t,ms=round(t*1000/hz,3),width=w&65535,height=w>>16,
            format='NV12' if flags&4 else 'NV16',state=['skip','plain','loupe'][state],
            slot=(flags>>3)&7 if state else '',grade_us=round(grade*1e6/hz,2) if grade else '',
            loupe_us=round(cost*1e6/hz,2) if state else '',sample_hash=f'{fp:08x}' if state else '',
            redirects_total=redirect,producer_stale=bypass,sticky_flags=hex(flags>>16)))
    if len(rows)+missing!=n:raise ValueError('missing count')
    return rows,missing
def decode(path):
    rows,missing=parse(path.read_bytes())
    print(Counter(r['control'] for r in rows),Counter(r['skip_reason'] for r in rows))
    print("path / size / style / result",Counter((r["path"],r["width"],r["height"],r["style"],r["state"]) for r in rows))
    print(path,Counter(r['state'] for r in rows),'missing',missing)
    if not rows:return
    with path.with_suffix('.csv').open('w',newline='') as f:
        w=csv.DictWriter(f,fieldnames=rows[0]);w.writeheader();w.writerows(rows)
    active=[r for r in rows if r['state']=='loupe']
    if active:
        for key in ['grade_us','loupe_us']:
            a=sorted(r[key] for r in active)
            print(key,'median/p95/max',median(a),a[(95*len(a)-1)//100],a[-1])
        if len(active)>1:
            print('software publication gap ms median/max',end=' ')
            gaps=[b['ms']-a['ms'] for a,b in zip(active,active[1:])]
            print(round(median(gaps),3),round(max(gaps),3))
if __name__=='__main__':
    for path in sys.argv[1:]:decode(Path(path))
