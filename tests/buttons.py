"""Runs bin/Buttons.exe as ARM code with stand-ins for Windows and prints what it does with the buttons. Needs unicorn."""
import os,sys; H=os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0,H); import armt; from armt import *; import types,json
armt.O=json.load(open(H+'/../src/common/ordinals.json'))
F={}; L=[]
def api():
    A=types.SimpleNamespace(); return A,(lambda f:setattr(A,f.__name__,f))
def files(reg):
    @reg
    def CreateFileW(s): s.f=s.ws(s.arg(0)); s.w=s.arg(1)>>30&1; return 0xffffffff if not s.w and s.f not in F else 5
    @reg
    def ReadFile(s): d=F[s.f][:s.arg(2)]; s.uc.mem_write(s.arg(1),d); s.wr(s.arg(3),len(d)); return 1
    @reg
    def WriteFile(s): F[s.f]=bytes(s.uc.mem_read(s.arg(1),s.arg(2))); s.wr(s.arg(3),s.arg(2)); L.append(('write',s.f,F[s.f][:32])); return 1
    @reg
    def CreateProcessW(s): L.append(('run',s.ws(s.arg(0)),s.ws(s.arg(1)))); return 1
    @reg
    def VirtualAlloc(s):
        a=(s.heap+4095)&~4095; s.heap=a+((s.arg(1)+4095)&~4095); return a
    @reg
    def VirtualCopy(s):
        d,p=s.arg(0),s.arg(1)
        if p==0x30083000:
            pass
        if p==0x300830: s.tab=d+0x27c; s.uc.mem_write(d+0x278,bytes([0x10,0,0,0])+bytes([0xc6,0x75,0x76,0xc3,0xc4,0xc2,0xc5,0xc1,0x86,0x26,0x28,0x25,0x27])); s.uc.mem_write(d+0x27c+0x20,b'K\0E\0Y\0')
        if p==0x300840: s.code=d+0xb28; s.wr(d+0xb24,0xe3500028); s.wr(d+0xb28,0x9a000000); s.wr(d+0xb2c,CODE[0]); s.wr(d+0xb30,0xe12fff1e)
        if p==0x560000: s.gp=d; gpio(s,0)
        return 1
CODE=[0xe3800402]
def gpio(s,m):   # m = bits as in pressed()
    b=f=g=0xffff
    for i,p in enumerate((10,8,7)): b&=~((m>>i&1)<<p)
    for i in range(5): f&=~((m>>(3+i)&1)<<(2+i))
    d=0
    for k,v in ((8,10),(9,5),(10,6),(11,9)): d|=v if m>>k&1 else 0
    g&=~(d&7); f&=~((d>>3)<<7)
    if d or m>>12&1: g&=~8
    s.wr(s.gp+0x14,b); s.wr(s.gp+0x54,f); s.wr(s.gp+0x64,g)
def resident(first,script,end,cmd='/auto'):
    L.clear(); A,reg=api(); files(reg); T=[0]; F['\\My Flash Disk\\buttons.dat']=first
    @reg
    def CreateFileW(s): s.f=s.ws(s.arg(0)); s.w=0; return 5 if s.f in F else 0xffffffff
    @reg
    def FindWindowW(s): return 0x77 if OLD[0]==1 else 0
    @reg
    def RegisterClassW(s):
        if s.ws(s.rd(s.arg(0)+36))=='MedionButtons3': s.proc=s.rd(s.arg(0)+4)
        return 1
    @reg
    def CreateThread(s): s.th=s.arg(2); return 9
    @reg
    def GetMessageW(s):
        if not hasattr(s,'started'): s.started=1; s.call(s.th,(0,),lambda r:0); return 'call'
        return 0
    @reg
    def Sleep(s):
        T[0]+=s.arg(0)
        for t,m in script:
            if t==T[0]:
                if callable(m): m(s); 
                else: gpio(s,m)
        if T[0] in msgs: w,p=msgs[T[0]]; sp=(9,w,p,0); s.call(s.proc,sp,lambda r:0); return 'call'
        if T[0]>=end: s.uc.emu_stop()
    msgs={t:m for t,m in script if isinstance(m,tuple)}; script=[x for x in script if not isinstance(x[1],tuple)]
    @reg
    def keybd_event(s): L.append((T[0],('up' if s.arg(2)&2 else 'down')+('' if s.arg(2)&4 else ' LOUD'),hex(s.arg(0))))
    @reg
    def waveOutGetVolume(s): s.wr(s.arg(1),0xf000f000); return 0
    @reg
    def waveOutSetVolume(s): L.append((T[0],'vol',hex(s.arg(1)))); return 0
    @reg
    def ShellExecuteEx(s): a=s.arg(0); L.append((T[0],'open',s.ws(s.rd(a+16)),s.rd(a),s.rd(a+28))); return 1
    @reg
    def SipGetInfo(s): s.wr(s.arg(0)+4,1); return 1
    @reg
    def SipShowIM(s): L.append((T[0],'sip',s.arg(0)))
    @reg
    def GetForegroundWindow(s): return 0x50
    @reg
    def GetClassNameW(s): s.pw(s.arg(1),wc[0]); return 5
    @reg
    def PostMessageW(s): L.append((T[0],'post',hex(s.arg(1)))); OLD[0]=2 if hex(s.arg(1))=='0x10' and OLD[0] else OLD[0]; return 1
    @reg
    def SendMessageW(s): L.append((T[0],'ask',hex(s.arg(1)))); return 0
    @reg
    def DestroyWindow(s): s.call(s.proc,(9,2,0,0),lambda r:0); return 'call'
    @reg
    def PlaySoundW(s): L.append((T[0],'sound',s.ws(s.arg(0)),hex(s.arg(2))))
    @reg
    def MessageBeep(s): L.append((T[0],'BEEP'))
    @reg
    def FlushInstructionCache(s): L.append((T[0],'code',hex(s.rd(s.code)),hex(s.rd(s.code+4)))); return 1
    @reg
    def DefWindowProcW(s): return 0
    r=Run(H+'/../bin/Buttons.exe',A,cmd); r.go(); print(*L,r.log,'table',bytes(r.uc.mem_read(r.tab,13)).hex() if hasattr(r,'tab') else None,sep='\n  ')
OLD=[0]; wc=['Doom']
def lay(m,on=b'2',opt=1,delay=2,rate=2,path={}):
    d=b'BTN'+on+bytes(m)+bytes([3,opt,delay,rate])+bytes(8)
    for i in range(8): d+=path.get(i,'').encode('utf-16le').ljust(160,b'\0')
    return d
if __name__=='__main__':
    print('no argument'); resident(b'',[],100,'')
    print('old file: hold wheel up, then Alt'); resident(b'BTN2'+bytes([9,0x21,0x22,0x5b,0x1b,0x12,0x11,0x20]),[(100,2),(900,0),(1000,1<<5),(1400,0),(1500,1<<8|1<<3),(1600,0)],1700)
    print('new jobs'); wc[0]='Doom'; resident(lay([0xf1,0xf3,0xf4,0xf5,0xf6,0xf8,0xf9,0xf0],opt=2,path={6:'\\Storage Card\\Doom.exe'}),[(100*(i+1),1<<i if i<8 else 0) for i in range(9)],1100)
    print('pause, reload, close'); wc[0]='HHTaskBar'
    def other(s): F['\\My Flash Disk\\buttons.dat']=lay([0,0x0d,0,0xf5,0,0,0,0],delay=4,rate=4)
    resident(lay([13]+[0]*7),[(100,(0x8003,1)),(200,1),(300,0),(2500,1),(2600,0),(2700,other),(2720,(0x8002,0)),(2800,1),(2900,2),(3000,0),(3100,8),(3200,0)],3300)
    print('hold on/off: Alt press, press; Ctrl, then tap sign (letgo) via pause; volume with slider and without')
    m=[0x12,0x11,0xf4,0xf1,0,0,0,0]
    resident(lay(m,opt=5),[(100,1),(200,0),(300,1),(400,0),(500,2),(600,0),(700,1),(800,0),(900,4),(1000,0),(1100,(0x8006,0)),(1200,(0x8003,1)),(1300,(0x8006,0)),(3500,8),(3600,0),(3700,(0x8005,0)),(3800,1),(3900,0),(4000,(16,0))],4200)
    resident(lay([0xf2]+[0]*7,opt=9),[(100,1),(1000,0)],1100)
    print('an older helper is running'); OLD[0]=1; resident(lay([13]+[0]*7),[(100,0)],1500)

    OLD[0]=0
    print('volume with the sound off, then on'); resident(lay([0xf1]+[0]*7,opt=0),[(100,1),(200,0),(300,(16,0))],2500); resident(lay([0xf1]+[0]*7,opt=2),[(100,1),(200,0),(300,(16,0))],2500)
    print('another driver: must stay as it is'); CODE[0]=0xe3800403^0x10; resident(lay([13]+[0]*7),[(100,1),(200,0),(300,(16,0))],2500)
    print('arrows and middle, sound on, then off'); CODE[0]=0xe3800402
    for o in (2,0): resident(lay([0]*8,opt=o),[(100,1<<8),(200,0),(300,1<<12),(400,0),(500,1),(600,0),(700,(16,0))],2500)
