import sys,struct

from unicorn import *
from unicorn.arm_const import *
d=open('build/v13.bin','rb').read()
u=Uc(UC_ARCH_ARM,UC_MODE_THUMB|UC_MODE_MCLASS)
u.mem_map(0x8000000,65536);u.mem_map(0x20000000,4096);u.mem_map(0x40000000,0x30000)
u.mem_write(0x8000000,d)
sp,pc=struct.unpack_from('<II',d)
u.reg_write(UC_ARM_REG_SP,sp)
echo=0
t=0
def timer(u,*args):
 global t
 t+=25
 if echo and echo+250<t<echo+3250:u.mem_write(0x40010808,struct.pack('<I',527))
 elif echo:u.mem_write(0x40010808,struct.pack('<I',15))
 u.mem_write(0x40000024,struct.pack('<I',t&65535))
u.hook_add(UC_HOOK_MEM_READ,timer,begin=0x40000024,end=0x40000024)
auto=False;pins=0; samples=[]
def write(u,access,addr,size,value,data):
 global pins,echo
 if value==256 and auto:echo=t
 pins=((pins|value)&~(value>>16))&192
 if (value|(value>>16))&192:samples.append(pins)
u.hook_add(UC_HOOK_MEM_WRITE,write,begin=0x40010810,end=0x40010810)
def run(key,n):
 global pc
 u.mem_write(0x40010808,struct.pack('<I',31-key))
 u.emu_start(pc,0,count=n)
 pc=u.reg_read(UC_ARM_REG_PC)|1
def val(a):return int.from_bytes(u.mem_read(a,4),'little')
run(0,6800000)
assert val(0x40010c00)&0xff00000==0x2200000
for k,di,en in [(1,320,192),(2,544,192),(4,64,128),(8,256,64)]:
 run(k,180000)
 samples.clear();seen=set()
 for i in range(50):
  run(k,1500)
  seen.add(pins)
 assert val(0x40010c10)==di and en in seen,(k,seen,val(0x40010c10))
 assert len(samples)>=100
 duty=[sum(bool(v&m) for v in samples[:100]) for m in (64,128)]
 print(k,duty)
 assert duty=={1:[70,63],2:[70,70],4:[0,70],8:[70,0]}[k]
 run(0,1600000)
 assert pins==0
 print(k,'OK')


auto=True
run(0,1500000)
samples.clear()
run(16,3800000)
print('auto samples',len(samples))
duty=[sum(bool(v&m) for v in samples[-100:]) for m in (64,128)]
print('auto',duty)
assert duty==[60,53]
auto=False;echo=0
run(16,900000)
assert pins==0
samples.clear()
run(16,1600000)
assert not any(samples)
auto=True
run(16,500000)
assert not any(samples)
run(16,2000000)
assert 192 in samples
print("dropout, hold, reacquire OK")
auto=False;echo=0
run(0,10000)
assert pins==0
