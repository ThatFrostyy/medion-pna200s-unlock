#!/usr/bin/env python3
"""Builds sol.exe, freecell.exe and winmine.exe for Windows CE 4.2 on ARMv4. Needs clang, lld, llvm and Pillow.
usage: build.py OUTDIR [ORIGINALS]     ORIGINALS: see art.py"""
import sys,os,re,json,struct,subprocess,tempfile
import art
H=os.path.dirname(os.path.abspath(__file__)); BASE=0x10000; ORD=json.load(open(H+'/ordinals.json')); T=art.T
run=lambda *a:subprocess.check_output(a,text=True); al=lambda n,a:(n+a-1)&~(a-1)
def icon(im):
    z=im.width; row=al(z*3,4); mrow=al(z//8,4); xor=b'';mask=b''
    for y in range(z-1,-1,-1):
        r=[im.getpixel((x,y)) for x in range(z)]; xor+=b''.join(bytes((0,0,0) if p==T else p[::-1]) for p in r).ljust(row,b'\0'); mask+=bytes(sum((r[x+b]==T)<<(7-b) for b in range(8)) for x in range(0,z,8)).ljust(mrow,b'\0')
    return struct.pack('<IiiHHIIiiII',40,z,z*2,1,24,0,len(xor)+len(mask),0,0,0,0)+xor+mask
def rsrc(rva,ims):
    ic=[(im.width,icon(im)) for im in ims]; grp=struct.pack('<HHH',0,1,2)+b''.join(struct.pack('<BBBBHHIH',s,s,0,0,1,24,len(d),i+1) for i,(s,d) in enumerate(ic)); items=[ic[0][1],ic[1][1],grp]
    D=lambda n:struct.pack('<IIHHHH',0,0,0,0,0,n); E=lambda i,o:struct.pack('<II',i,o); S=0x80000000; lang=88; ent=lang+3*24; data=ent+3*16
    o=D(2)+E(3,S|32)+E(14,S|64)+D(2)+E(1,S|lang)+E(2,S|lang+24)+D(1)+E(1,S|lang+48)
    for i in range(3): o+=D(1)+E(0x409,ent+16*i)
    pos=data;b=b'';e=b''
    for d in items: e+=struct.pack('<IIII',rva+pos,len(d),0,0); d=d.ljust(al(len(d),4),b'\0'); b+=d; pos+=len(d)
    return o+e+b
F='--target=armv4-none-eabi -marm -Os -ffreestanding -fno-builtin -fshort-wchar -fno-pic -fno-stack-protector -fno-unwind-tables -fno-asynchronous-unwind-tables -mno-unaligned-access -ffunction-sections -fdata-sections -fwrapv -Wall -Wextra -Wno-misleading-indentation -Wno-unused-parameter -Wno-dangling-else -Wno-parentheses -Wframe-larger-than=3000'.split()
def exe(name,ims,tmp,out):
    p=lambda n:os.path.join(tmp,n); src=open(H+'/ce.c').read(); names=sorted(n for n in set(re.findall(r'\b(\w+)\(',src)) if n in ORD and not n.startswith('mem'))
    s='.syntax unified\n.arm\n.section .text.stubs,"ax"\n'+''.join(f'.global {n}\n{n}:\n ldr ip,1f\n ldr pc,[ip]\n1: .word iat_{n}\n' for n in names)+'.section .imp,"aw"\n.global imports\nimports:\n .word ilt-0x10000,0,0,dll-0x10000,iat-0x10000\n .word 0,0,0,0,0\nilt:\n'
    s+=''.join(f' .word 0x80000000+{ORD[n]}\n' for n in names)+' .word 0\n.global iat\niat:\n'+''.join(f'iat_{n}: .word 0x80000000+{ORD[n]}\n' for n in names)+' .word 0\n.global iatend\niatend:\ndll: .asciz "COREDLL.dll"\n.balign 4\n'
    open(p('i.s'),'w').write(s); open(p('l.ld'),'w').write('SECTIONS { . = 0x11000; .text : { *(.text .text.*) *(.rodata .rodata.*) *(.imp) *(.data .data.*) . = ALIGN(4); } .bss (NOLOAD) : { *(.bss .bss.* COMMON) . = ALIGN(4); bss1 = .; } /DISCARD/ : { *(.ARM.*) *(.comment) *(.note*) } }')
    g=name.lower(); objs=[]
    for f in(H+'/ce.c',H+'/ui.c',H+f'/{g}.c',p(f'd_{g}.c'),p('d_font.c')): o=p(os.path.basename(f)+'.o'); run('clang',*F,'-I',H,'-c',f,'-o',o); objs.append(o)
    run('clang','--target=armv4-none-eabi','-c',p('i.s'),'-o',p('i.o')); run('ld.lld','--gc-sections','-T',p('l.ld'),'-e','start',*objs,p('i.o'),'-o',p('a.elf'),'-u','imports'); run('llvm-objcopy','-O','binary','--only-section=.text',p('a.elf'),p('a.bin'))
    code=open(p('a.bin'),'rb').read(); sym={l.split()[2]:int(l.split()[0],16) for l in run('llvm-nm',p('a.elf')).splitlines() if len(l.split())==3}
    vs=sym['bss1']-0x11000; raw=al(len(code),512); rv=0x1000+al(vs,4096); rs=rsrc(rv,ims); rraw=al(len(rs),512); h=bytearray(0x400); h[:2]=b'MZ'; struct.pack_into('<I',h,0x3c,0x80); pe=0x80
    struct.pack_into('<4sHHIIIHH',h,pe,b'PE\0\0',0x1C0,2,0,0,0,224,0x10F); o=pe+24; struct.pack_into('<HBBIIIIII',h,o,0x10B,6,20,raw,rraw,0,sym['start']-BASE,0x1000,rv)
    struct.pack_into('<IIIHHHHHHIIIIHH',h,o+28,BASE,0x1000,0x200,4,0,1,0,4,20,0,rv+al(len(rs),4096),0x400,0,9,0); struct.pack_into('<IIIIII',h,o+72,0x10000,0x1000,0x100000,0x1000,0,16)
    struct.pack_into('<II',h,o+96+8,sym['imports']-BASE,40); struct.pack_into('<II',h,o+96+16,rv,len(rs)); struct.pack_into('<II',h,o+96+96,sym['iat']-BASE,sym['iatend']-sym['iat'])
    struct.pack_into('<8sIIIIIIHHI',h,o+224,b'.text',vs,0x1000,raw,0x400,0,0,0,0,0xE0000020); struct.pack_into('<8sIIIIIIHHI',h,o+264,b'.rsrc',len(rs),rv,rraw,0x400+raw,0,0,0,0,0x40000040)
    d=bytes(h)+code.ljust(raw,b'\0')+rs.ljust(rraw,b'\0'); file=dict(Solitaire='sol',FreeCell='freecell',Minesweeper='winmine')[name]+'.exe'; open(f'{out}/{file}','wb').write(d); print(file,len(d),'bytes, memory',rv+al(len(rs),4096)); json.dump(sym,open(f'{tmp}/{name}.sym','w'))
def main(out,orig=None,keep=None):
    os.makedirs(out,exist_ok=True)
    with tempfile.TemporaryDirectory() as t:
        t=keep or t; os.makedirs(t,exist_ok=True); ic=art.main(t,orig)
        for n in('Solitaire','FreeCell','Minesweeper'): exe(n,ic[n],t,out)
if __name__=='__main__': main(*sys.argv[1:])
