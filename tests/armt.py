# runs an ARM exe of ours with a small model of the CE API
import struct,json,sys
from unicorn import *; from unicorn.arm_const import *
O=json.load(open(__import__('os').path.dirname(__import__('os').path.abspath(__file__))+'/../src/common/ordinals.json'))
class Run:
    def __init__(s,path,api,cmd=''):
        d=open(path,'rb').read(); pe=struct.unpack_from('<I',d,0x3c)[0]; n=struct.unpack_from('<H',d,pe+6)[0]; o=pe+24; s.uc=u=Uc(UC_ARCH_ARM,UC_MODE_ARM); s.api=api
        B=struct.unpack_from('<I',d,o+28)[0]; u.mem_map(0x10000,0x100000); u.mem_map(0x70000000,0x40000); u.mem_map(0x60000000,0x2000); u.mem_map(0x20000000,0x800000); s.heap=0x20000000
        for i in range(n): vs,rva,rs,rp=struct.unpack_from('<IIII',d,o+224+40*i+8); u.mem_write(B+rva,d[rp:rp+rs])
        it=B+struct.unpack_from('<I',d,o+104)[0]; s.names={}; s.st=[]; s.cls={}
        while s.rd(it+12):
            m=s.astr(B+s.rd(it+12)).lower(); rev={v:k for k,v in O[m].items()}; a=B+s.rd(it+16)
            while s.rd(a): q=0x60000000+4*len(s.names); s.names[q]=rev[s.rd(a)&0xffff]; s.wr(a,q); a+=4
            it+=20
        u.hook_add(UC_HOOK_CODE,s.hook,begin=0x60000000,end=0x60001fff); s.done=0
        c=s.alloc(2*len(cmd)+2); u.mem_write(c,cmd.encode('utf-16le')); r=[0x10000,0,c,5]
        for i,v in enumerate(r): u.reg_write(UC_ARM_REG_R0+i,v)
        u.reg_write(UC_ARM_REG_SP,0x7003f000); u.reg_write(UC_ARM_REG_LR,0x60001ffc); u.mem_write(0x70000000,b'\xaa'*0x100)
        s.log=[]; s.ent=B+struct.unpack_from('<I',d,o+16)[0]
    def go(s): s.uc.emu_start(s.ent,0x60001ffc,count=200_000_000); return s
    def rd(s,a): return struct.unpack('<I',s.uc.mem_read(a,4))[0]
    def wr(s,a,v): s.uc.mem_write(a,struct.pack('<I',v&0xffffffff))
    def astr(s,a):
        b=b''
        while (c:=bytes(s.uc.mem_read(a,1)))!=b'\0': b+=c; a+=1
        return b.decode()
    def ws(s,a):
        if a<0x1000: return a
        b=''
        while (c:=bytes(s.uc.mem_read(a,2)))!=b'\0\0': b+=c.decode('utf-16le','replace'); a+=2
        return b
    def pw(s,a,t): s.uc.mem_write(a,t.encode('utf-16le')+b'\0\0')
    def alloc(s,n): a=s.heap; s.heap+=(n+15)&~7; return a
    def arg(s,i): return s.uc.reg_read(UC_ARM_REG_R0+i) if i<4 else s.rd(s.uc.reg_read(UC_ARM_REG_SP)+4*(i-4))
    def call(s,fn,a,then):   # call back into the program, then run then(result)
        u=s.uc; regs=[u.reg_read(r) for r in (UC_ARM_REG_SP,UC_ARM_REG_LR)]; s.st.append((regs,then)); 
        for i,v in enumerate(a): u.reg_write(UC_ARM_REG_R0+i,v&0xffffffff)
        u.reg_write(UC_ARM_REG_LR,0x60001ff0); u.reg_write(UC_ARM_REG_PC,fn)
    def ret(s,v): s.uc.reg_write(UC_ARM_REG_R0,(v or 0)&0xffffffff); s.uc.reg_write(UC_ARM_REG_PC,s.uc.reg_read(UC_ARM_REG_LR))
    def hook(s,u,a,z,_):
        if a==0x60001ffc: return
        if a==0x60001ff0:
            r=u.reg_read(UC_ARM_REG_R0); (sp,lr),then=s.st.pop(); u.reg_write(UC_ARM_REG_SP,sp); u.reg_write(UC_ARM_REG_LR,lr); s.ret(then(r)); return
        n=s.names[a]; f=getattr(s.api,n,None)
        if n=='ExitThread': u.emu_stop(); s.log.append('exit %d'%s.arg(0)); return
        r=f(s) if f else 1
        if r!='call': s.ret(r)
