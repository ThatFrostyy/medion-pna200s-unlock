"""Runs the device's own "open this program" code (coredll.dll, from ShellExecuteEx) for every program that the Start menu can open,
with the file marks of an image. usage: shellrun.py IMAGE. A program that Windows would refuse makes it fail."""
import sys,struct; IMG=sys.argv[1]; sys.argv=['x','x','x',IMG]; sys.path.insert(0,__import__('os').path.dirname(__import__('os').path.abspath(__file__)))
import md
from unicorn import *; from unicorn.arm_const import *
vb,ent,segs,e32=md.load('coredll.dll'); r=md.r; R=0x8c241000
attr={n.lower():m[0]&0xff for n,e,m in list(r.files(R))+list(r.mods(R))}
def run(cmd):
    u=Uc(UC_ARCH_ARM,UC_MODE_ARM); pages=set()
    def m(a,n):
        for p in range(a>>12,(a+n+4095)>>12):
            if p not in pages: u.mem_map(p<<12,4096); pages.add(p)
    for s in segs:
        for b in {vb+s[0],s[4]}: m(b,max(s[1],len(s[6]))); u.mem_write(b,s[6])
    m(0x7000000,0x20000); m(0x7100000,0x2000); m(0xffffc000,0x1000)
    u.mem_write(0x7100000,cmd.encode('utf-16le')+b'\0\0'); out={}
    def ws(p):
        o=''
        while True:
            c=struct.unpack('<H',u.mem_read(p,2))[0]
            if not c: return o
            o+=chr(c); p+=2
    def ret(v): u.reg_write(UC_ARM_REG_R0,v&0xffffffff); u.reg_write(UC_ARM_REG_PC,u.reg_read(UC_ARM_REG_LR))
    def hook(u,a,n,x):
        if a==0x1f390f0:
            p=ws(u.reg_read(UC_ARM_REG_R0)); f=p.lower().replace('\\windows\\',''); ret(attr.get(f,0xffffffff) if p.lower().startswith('\\windows\\') else 0xffffffff)
        elif a==0x1f316b4: out['error']=u.reg_read(UC_ARM_REG_R0); ret(0)
        elif a in CP: out['start']=(ws(u.reg_read(UC_ARM_REG_R0)),ws(u.reg_read(UC_ARM_REG_R1)) if u.reg_read(UC_ARM_REG_R1) else ''); u.emu_stop()
        elif a==0x7101000: u.emu_stop()
    u.hook_add(UC_HOOK_CODE,hook); u.reg_write(UC_ARM_REG_SP,0x701f000); u.reg_write(UC_ARM_REG_R0,0); u.reg_write(UC_ARM_REG_R1,0x7100000); u.reg_write(UC_ARM_REG_LR,0x7101000)
    u.emu_start(0x1f5931c,0,count=2000000); return out
CP=(0x1f3611c,)
W='\\Windows\\'
cmds=[W+x for x in ('cmd.exe','regedit.exe','notepad.exe','sol.exe','freecell.exe','winmine.exe','Buttons.exe','explorer.exe','control.exe','notepad.exe "\\Windows\\Quick Guide.txt"','notepad.exe "\\Storage Card\\a b.txt"','cmd.exe /k "\\Storage Card\\x.bat"')]
bad=0
for c in cmds:
    if c[9:].split()[0].lower() not in attr: continue                # not in this image (an extra)
    o=run(c); ok='start' in o; bad+=not ok; print('OK    ' if ok else 'REFUSED',c,'->',o)
sys.exit('%d programs would not open'%bad if bad else 0)
