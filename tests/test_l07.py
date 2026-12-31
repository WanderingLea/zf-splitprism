"""Exercise the controller embedded in the .wlm with simulated camera state."""
from pathlib import Path
import struct,sys
root=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(root))
from tools.build import extract_elf_symbols
from unicorn import Uc, UC_ARCH_ARM64,UC_MODE_ARM,UC_HOOK_CODE
from unicorn.arm64_const import UC_ARM64_REG_X0 as X, UC_ARM64_REG_LR as LR, UC_ARM64_REG_SP as SP, UC_ARM64_REG_PC as PC
assert __debug__
p=root/'build/l07'
code=(p/'stub.bin').read_bytes()
assert code in (p/'zf-splitprism.wlm').read_bytes()
sym=extract_elf_symbols((p/'stub.elf').read_bytes())
binfile=Path(sys.argv[1]).read_bytes()
abi,ver,size,exe,bss,entry,n,crc=struct.unpack_from('<8I',binfile,8)
u=Uc(UC_ARCH_ARM64,UC_MODE_ARM)
def put(a,fmt,*v):u.mem_write(a,struct.pack('<'+fmt,*v))
D=0xa00000000
B=D+0x1000000; C=D+0x20000; A=D+0x2816400
port=B+size-8
u.mem_map(D,0x4000000);u.mem_map(0x40000000,0x1000000)
u.mem_map(0x100000,0x100000);u.mem_write(0x100000,code)
u.mem_write(B,binfile[64:64+size])
put(A,'14IQ',0x5a465354,abi,0,1,1,0,ver,size,exe,bss,n,crc,crc,0,0)
put(A+64,'Q',B)
gui=D+0x3370000;af=D+0x3a09b00
put(gui+0x49d0,'Q',D+0x80000)
put(D+0x3401c20,'Q',D+0x81000)
put(D+0x81000,'4IQ',8,0,1,0,D+0x82000)
put(D+0x82000,'Q',D+0x83000)
put(D+0x83000,'HH',5,0x61d)
put(af,'hh',14,8)
put(gui+0x2b14,'hh',720,480)
put(gui+0x2e84,'H',1)
def point(x,y):put(gui+0x2de6,'6H',0,0,x-8,y-8,x+8,y+8)
point(360,240)
mode=0x40fd93d0;dev=0x4039f1f0
mocks={mode:0,dev:1,0x4034006c:1,0x4039ae04:3,0x4039adc0:1,0x403fc5b0:1,0x403fc5f4:1,0x100000+sym['at_s1e1r']:None}
def ret(u,pc,size,_):
    if mocks[pc]!=None:u.reg_write(X,mocks[pc])
    u.reg_write(PC,u.reg_read(LR))
for pc in mocks:u.hook_add(UC_HOOK_CODE,ret,begin=pc,end=pc)
def tick(op=0,rc=0,now=500):
    for i,v in enumerate([op,C,now,0]):u.reg_write(X+i,v)
    u.reg_write(LR,0x180000);u.reg_write(SP,0x1f0000)
    u.emu_start(0x100000,0x180000,count=20000)
    assert u.reg_read(PC)==0x180000 and u.reg_read(X)==rc,(u.reg_read(PC),u.reg_read(X))
    return struct.unpack('<I',u.mem_read(port,4))[0]
put(C+32,'9I',1,1,0,2,0,1,0,0,0)
show=7<<20
put(A+48,'I',0);assert tick(rc=33)==0
put(A+48,'I',crc)
assert tick()==0x85180200
mocks[mode]=1;assert not tick()&show
mocks[mode]=0;point(180,120);assert tick()&0xfffff==0x40100
point(540,360);tick();assert tick()&0xfffff==0xc0300
put(C+56,'I',1);assert tick()&0xfffff==0x80200
put(af+0x8c,'I',1);assert tick()&(1<<23)
put(af,'hh',20,7);assert not tick()&(1<<23)
put(af,'hh',14,8)
put(D+0x3ccbbbc,'I',1);assert not tick()&show
put(D+0x3ccbbbc,'I',0);assert tick()&show
put(D+0x83000+32,'Q',1);assert not tick()&show
put(D+0x83000+32,'Q',0);assert tick()&show
put(C+64,'I',2);put(D+0x34071a8,'I',1);assert not tick()&show
put(C+64,'I',0);put(C+48,'I',1);assert not tick()&show
mocks[dev]=4;assert tick()&show and tick()&(1<<28)
put(C+32,'I',0);assert not tick()&show
assert tick(1)==0
print("PASS paired ARM64 command, wrong CRC, AF/MF, move, fixed, green, zoom, popup, half, EVF, off, stop")

put(af+0x8c,'I',0)
for style in range(1,7):
 for z in range(4):
    put(C+32,'9I',style,z,0,2,0,2,0,0,0)
    v=tick()
    assert (v>>20)&7==style
    if style<5:assert (v>>24)&15==z*4+2
for val in [17000,-17000]:
    put(D+0x3929f44,'i',val)
    for t in range(500,1200,10):v=tick(now=t)
    assert ((v>>24&15)-8)*val>0
put(D+0x3929f44,'i',2147483647)
assert tick(now=1200)>>24&15==8
print('PASS all presets, zoom encoding, signed defocus and unavailable sample')

# Simulated non-live view, invalid view pointer, and live return.
for j in range(600):
    style=(2,3,1,4,5,6)[j%6]
    mocks[dev]=1 if (j//6)%2 else 4
    put(C+32,'9I',style,1,0,2,0,1,0,0,0)
    mocks[0x4039ae04]=0xffffffff
    assert not tick(now=1300+20*j)&show
    mocks[0x4039ae04]=3
    put(gui+0x49d0,'Q',0)
    assert not tick(now=1305+20*j)&show
    put(gui+0x49d0,'Q',D+0x80000)
    assert (tick(now=1310+20*j)&show)==style<<20
print('PASS 600 non-live/invalid pointer/live cycles across both devices and all styles')
