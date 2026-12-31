"""Runs a game .exe on an emulated ARM processor with a small stand-in for the Windows CE functions it calls."""
import sys,struct,json,os
from unicorn import *; from unicorn.arm_const import *
from PIL import Image
H=os.path.dirname(os.path.abspath(__file__)); NAME={v:k for k,v in json.load(open(H+'/../ordinals.json')).items()}
class Done(Exception): pass
class Emu:
    def __init__(s,exe,sym=None,files=None,t0=5000):
        d=open(exe,'rb').read(); u=s.u=Uc(UC_ARCH_ARM,UC_MODE_ARM); u.ctl_set_cpu_model(UC_CPU_ARM_926); pe=struct.unpack_from('<I',d,0x3c)[0]; n=struct.unpack_from('<H',d,pe+6)[0]; o=pe+24
        entry,=struct.unpack_from('<I',d,o+16); size,=struct.unpack_from('<I',d,o+56); u.mem_map(0x10000,(size+0xffff)&~0xfff)
        for i in range(n): vs,va,rs,rp=struct.unpack_from('<IIII',d,o+224+40*i+8); u.mem_write(0x10000+va,d[rp:rp+min(rs,vs)])
        for a,z in((0x2000000,0x100000),(0x3000000,0x40000),(0x4000000,0x10000),(0x5000000,0x1000)): u.mem_map(a,z)
        s.t=t0; s.q=[]; s.files=files if files is not None else {}; s.h={}; s.nh=100; s.sym=json.load(open(sym)) if sym else {}; s.timer=None; s.timers=0; s.wnd=0; s.over=0; s.calls={}; s.shown=0; s.th=None; s.playing=[]; s.wavs=[]; s.maxstep=0; s.min=0; s.cap=0; s.audio_open=0
        imp,=struct.unpack_from('<I',d,o+104); ilt,_,_,_,iat=struct.unpack('<5I',u.mem_read(0x10000+imp,20)); s.fn=[]; i=0
        while True:
            v,=struct.unpack('<I',u.mem_read(0x10000+ilt+4*i,4))
            if not v: break
            s.fn.append(NAME[v&0xffff]); u.mem_write(0x10000+iat+4*i,struct.pack('<I',0x4000000+16*i)); i+=1
        u.mem_write(0x4000000,b'\xfe\xff\xff\xea'*0x4000); u.hook_add(UC_HOOK_CODE,s.api,begin=0x4000000,end=0x4000000+16*i)
        u.reg_write(UC_ARM_REG_SP,0x20ff000); u.reg_write(UC_ARM_REG_R0,0x77); s.pc=0x10000+entry; s.main=None; s.slept=0; s.thread=None; s.cur='main'; s.why=None
    def r(s,i): return s.u.reg_read([UC_ARM_REG_R0,UC_ARM_REG_R1,UC_ARM_REG_R2,UC_ARM_REG_R3][i]) if i<4 else struct.unpack('<I',s.u.mem_read(s.u.reg_read(UC_ARM_REG_SP)+4*(i-4),4))[0]
    def w(s,a,*v): s.u.mem_write(a,struct.pack('<%dI'%len(v),*[x&0xffffffff for x in v]))
    def ws(s,a):
        o=''
        while True:
            c,=struct.unpack('<H',s.u.mem_read(a,2)); a+=2
            if not c: return o
            o+=chr(c)
    def ctx(s): return s.u.context_save()
    def api(s,u,addr,size,_):
        n=s.fn[(addr-0x4000000)//16]; s.calls[n]=s.calls.get(n,0)+1; s.a0=u.reg_read(UC_ARM_REG_R0); f=getattr(s,'f_'+n,None); v=f() if f else 1
        if v=='jump': u.reg_write(UC_ARM_REG_PC,s.proc); return
        if v=='again': u.reg_write(UC_ARM_REG_R0,s.a0); u.emu_stop(); return
        u.reg_write(UC_ARM_REG_R0,(v or 0)&0xffffffff); u.reg_write(UC_ARM_REG_PC,u.reg_read(UC_ARM_REG_LR))
        if s.why: u.emu_stop()
    # --- functions
    def f_FindWindowW(s): return 0
    def f_GetTickCount(s): return s.t
    def f_CreateDIBSection(s): s.w(s.r(3),0x3000000); return 5
    def f_CreateWindowExW(s): s.wnd=9; s.style=s.r(3); s.title=s.ws(s.r(2)); s.q.append((15,0,0)); return 9
    def f_RegisterClassW(s): s.proc=struct.unpack('<I',s.u.mem_read(s.r(0)+4,4))[0]; return 1
    def f_GetLocalTime(s): s.u.mem_write(s.r(0),struct.pack('<8H',2026,12,3,30,22,7,s.t//1000%60,s.t%1000)); return 1
    def f_SetTimer(s): s.timer=s.r(2); s.tnext=s.t+s.timer; return 1
    def f_BitBlt(s): s.shown+=1; s.screen=bytes(s.u.mem_read(0x3000000,320*240*2)); return 1
    def f_ShowWindow(s):
        if s.r(1)==6: s.min=1
        return 1
    def f_SetCapture(s): s.cap+=1; return 0
    def f_ReleaseCapture(s): s.cap-=1; return 1
    def get(s):
        if s.timer and s.t>=s.tnext: s.q.append((0x113,1,0)); s.tnext=s.t+s.timer
        if not s.q: return 0
        m=s.q.pop(0); s.w(s.r(0),9,m[0],m[1],m[2],s.t,0,0); s.mp=m[3] if len(m)>3 else m[2]; return 1
    mp=0; at=(0,0)
    def f_GetMessagePos(s): return s.mp
    def f_SetWindowPos(s): s.at=tuple(v-(v>>31<<32) for v in (s.r(2),s.r(3))); return 1
    def f_PeekMessageW(s): return s.get()
    def f_GetMessageW(s):
        if s.get(): return 1
        s.why='wait'; s.t=s.t; u=s.u; u.reg_write(UC_ARM_REG_R0,0); return 'again'
    def f_DispatchMessageW(s):   # a real call: the window procedure returns to the caller itself
        _,m,w,l=struct.unpack('<4I',s.u.mem_read(s.r(0),16)); u=s.u; u.reg_write(UC_ARM_REG_R0,9); u.reg_write(UC_ARM_REG_R1,m); u.reg_write(UC_ARM_REG_R2,w); u.reg_write(UC_ARM_REG_R3,l); return 'jump'
    def f_Sleep(s): s.slept=s.r(0); s.why='sleep'; return 0
    def f_WaitForSingleObject(s): s.why='twait'; s.tw=s.r(1); return 0
    def f_ExitThread(s): s.why='exit' if s.cur=='main' else 'texit'; return 0
    def f_CreateThread(s): s.newthread=s.r(2); return 3
    def f_CreateFileW(s):
        n=s.ws(s.r(0)); wr=s.r(1)==0x40000000
        if s.files.get('nodisk') or (not wr and n not in s.files): return -1
        if wr: s.files[n]=b''
        s.nh+=1; s.h[s.nh]=[n,0]; return s.nh
    def f_ReadFile(s): h=s.h[s.r(0)]; b=s.files[h[0]][h[1]:h[1]+s.r(2)]; h[1]+=len(b); s.u.mem_write(s.r(1),b) if b else 0; s.w(s.r(3),len(b)); return 1
    def f_WriteFile(s): h=s.h[s.r(0)]; b=bytes(s.u.mem_read(s.r(1),s.r(2))); s.files[h[0]]+=b; s.w(s.r(3),len(b)); return 1
    def f_CloseHandle(s): return 1
    def f_waveOutOpen(s): s.w(s.r(0),44); s.audio_open+=1; s.playing=[]; s.pcm=b''; s.aend=s.t; return 0
    def f_waveOutPrepareHeader(s): return 0
    def f_waveOutUnprepareHeader(s): return 0
    def f_waveOutWrite(s):
        a=s.r(1); p,n=struct.unpack('<II',s.u.mem_read(a,8)); s.pcm+=bytes(s.u.mem_read(p,n)); s.aend=max(s.aend,s.t)+n/44.1; s.playing.append((s.aend,a)); return 0
    def f_waveOutReset(s): s.cut=max(0,s.aend-s.t); return 0
    def f_waveOutClose(s): s.wavs.append((s.pcm,s.cut)); s.audio_open-=1; return 0
    # --- running
    def go(s):
        s.why=None; n=0
        while not s.why:
            s.u.emu_start(s.pc,0xffffffff,count=80000000); s.pc=s.u.reg_read(UC_ARM_REG_PC)
            if not s.why: raise Exception('stuck at %x'%s.pc)
    def step(s,ms):
        """let time pass"""
        end=s.t+ms
        while s.t<=end and not s.over:
            if s.main is None or s.t>=s.mt or (s.why0=='wait' and (s.q or s.t>=s.tnext)):
                if s.main: s.u.context_restore(s.main); s.pc=s.mpc
                s.cur='main'; s.go(); s.why0=s.why; s.main=s.ctx(); s.mpc=s.back(); s.mt=s.t+(max(1,s.slept) if s.why=='sleep' else 10**9)
                if s.why=='exit': s.over=1; return
                if getattr(s,'newthread',None): s.thread=('new',s.newthread); s.newthread=None; s.tt=s.t
            if s.thread:
                for p in s.playing[:]:
                    if p[0]<=s.t: f,=struct.unpack('<I',s.u.mem_read(p[1]+16,4)); s.w(p[1]+16,f|1); s.playing.remove(p); s.tt=s.t
                if s.t>=s.tt or s.ev:
                    s.ev=0
                    if s.thread[0]=='new': s.u.reg_write(UC_ARM_REG_SP,0x2040000); s.pc=s.thread[1]
                    else: s.u.context_restore(s.thread[0]); s.pc=s.thread[1]
                    s.cur='audio'; s.go()
                    if s.why=='texit': s.thread=None
                    else: s.thread=(s.ctx(),s.back()); s.tt=s.t+max(1,s.slept if s.why=='sleep' else s.tw)
            s.t+=5
    ev=0
    def f_EventModify(s): s.ev=1; return 1
    def back(s): return s.u.reg_read(UC_ARM_REG_PC)
    # --- the person
    def pen(s,m,x,y):   # x,y on the screen; the window may have moved
        X,Y=s.at; s.q.append((m,1,s.pos(x-X,y-Y),s.pos(x,y))); s.step(20)
    def pos(s,x,y): return (y&0xffff)<<16|(x&0xffff)
    def down(s,x,y): s.q.append((0x201,1,s.pos(x,y))); s.step(20)
    def move(s,x,y): s.q.append((0x200,1,s.pos(x,y))); s.step(20)
    def up(s,x,y): s.q.append((0x202,0,s.pos(x,y))); s.step(20)
    def tap(s,x,y,wait=600): s.down(x,y); s.up(x,y); s.step(wait)
    def drag(s,a,b,c,d): s.down(a,b); s.move((a+c)//2,(b+d)//2); s.move(c,d); s.up(c,d); s.step(100)
    def key(s,k): s.q.append((0x100,k,1)); s.q.append((0x101,k,0xc0000001)); s.step(200)
    def shot(s,path=None):
        b=s.screen; im=Image.frombuffer('RGB',(320,240),b,'raw','BGR;16',0,1)
        if path: im.save(path)
        return im
    def mem(s,name,n): return bytes(s.u.mem_read(s.sym[name],n))
