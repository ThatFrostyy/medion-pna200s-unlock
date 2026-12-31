#!/usr/bin/env python3
"""Builds cmd.exe for Windows CE 4.2 on ARMv4. Needs clang, lld, and llvm, no Microsoft SDK.
usage: build.py OUT.exe [ID=file.ico ...]     (ordinals.json holds the coredll.dll export numbers of the device)"""
import sys,os,re,json,struct,subprocess,tempfile
H=os.path.dirname(os.path.abspath(__file__)); BASE=0x10000
ORD=json.load(open(H+'/ordinals.json'))
def run(*a): return subprocess.check_output(a,text=True)
al=lambda n,a:(n+a-1)&~(a-1)
def rsrc(rva,icons):
    """icon groups -> .rsrc section"""
    res={3:{},14:{}}; k=1
    for gid,f in icons:
        d=open(f,'rb').read(); n=struct.unpack_from('<H',d,4)[0]; g=struct.pack('<HHH',0,1,n)
        for i in range(n):
            w,h,c,r,pl,bc,sz,off=struct.unpack_from('<BBBBHHII',d,6+16*i); hd=d[off:off+sz]; pl,bc=struct.unpack_from('<HH',hd,12)
            res[3][k]=hd; g+=struct.pack('<BBBBHHIH',w,h,16 if bc==4 else 0,0,1,bc,sz,k); k+=1
        res[14][gid]=g
    D=lambda n:struct.pack('<IIHHHH',0,0,0,0,0,n); S=0x80000000
    types=[(t,sorted(v.items())) for t,v in sorted(res.items())]; items=[x for _,v in types for x in v]
    p1=16+8*len(types); lang=p1+sum(16+8*len(v) for _,v in types); ent=lang+24*len(items); data=ent+16*len(items)
    o=D(len(types)); q=p1
    for t,v in types: o+=struct.pack('<II',t,S|q); q+=16+8*len(v)
    j=0
    for t,v in types:
        o+=D(len(v))
        for i,_ in v: o+=struct.pack('<II',i,S|lang+24*j); j+=1
    for j in range(len(items)): o+=D(1)+struct.pack('<II',0x409,ent+16*j)
    e=b=b''; pos=data
    for _,d in items: e+=struct.pack('<IIII',rva+pos,len(d),0,0); d=d.ljust(al(len(d),4),b'\0'); b+=d; pos+=len(d)
    return o+e+b
def main(out):
    src=open(H+'/ce.h').read(); src=src[src.index('#else'):]
    c=open(H+'/cmd.c').read()
    decl=set(re.findall(r'\b([A-Z]\w+|waveOut\w+)\(',src))|{'GetDlgItem'}
    names=sorted(n for n in decl if n in ORD and re.search(r'\b%s\b'%n,c+src[src.index('static BOOL SetEvent'):]))
    with tempfile.TemporaryDirectory() as t:
        p=lambda n:os.path.join(t,n)
        s='.syntax unified\n.arm\n.section .text.stubs,"ax"\n'+''.join(f'.global {n}\n{n}:\n ldr ip,1f\n ldr pc,[ip]\n1: .word iat_{n}\n' for n in names)
        s+='.section .imp,"aw"\n.global imports\nimports:\n .word ilt-0x10000,0,0,dll-0x10000,iat-0x10000\n .word 0,0,0,0,0\nilt:\n'
        w=''.join(f' .word 0x80000000+{ORD[n]}\n' for n in names); s+=w+' .word 0\n.global iat\niat:\n'+''.join(f'iat_{n}: .word 0x80000000+{ORD[n]}\n' for n in names)+' .word 0\n.global iatend\niatend:\ndll: .asciz "COREDLL.dll"\n.balign 4\n'
        open(p('i.s'),'w').write(s)
        open(p('l.ld'),'w').write('SECTIONS { . = 0x11000; .text : { *(.text .text.*) *(.rodata .rodata.*) *(.imp) *(.data .data.*) . = ALIGN(4); } .bss (NOLOAD) : { bss0 = .; *(.bss .bss.* COMMON) . = ALIGN(4); bss1 = .; } /DISCARD/ : { *(.ARM.*) *(.comment) *(.note*) } }')
        F='--target=armv4-none-eabi -marm -Os -ffreestanding -fno-builtin -fshort-wchar -fno-pic -fno-stack-protector -fno-unwind-tables -fno-asynchronous-unwind-tables -mno-unaligned-access -ffunction-sections -Wall -Wextra -Wno-misleading-indentation -Wno-unused-parameter -Wno-unused-function -Wno-missing-field-initializers -Wframe-larger-than=9000'.split()
        run('clang',*F,'-c',H+'/cmd.c','-o',p('a.o')); run('clang','--target=armv4-none-eabi','-c',p('i.s'),'-o',p('i.o'))
        run('ld.lld','--gc-sections','-T',p('l.ld'),'-e','start',p('a.o'),p('i.o'),'-o',p('a.elf'),'-u','imports')
        run('llvm-objcopy','-O','binary','--only-section=.text',p('a.elf'),p('a.bin')); code=open(p('a.bin'),'rb').read()
        sym={l.split()[2]:int(l.split()[0],16) for l in run('llvm-nm',p('a.elf')).splitlines() if len(l.split())==3}
    al=lambda n,a:(n+a-1)&~(a-1)
    vs=sym['bss1']-0x11000; raw=al(len(code),512); rv=0x1000+al(vs,4096); rs=rsrc(rv,[(int(x.split('=')[0]),x.split('=')[1]) for x in sys.argv[2:]]); rraw=al(len(rs),512)
    h=bytearray(0x400); h[:2]=b'MZ'; struct.pack_into('<I',h,0x3c,0x80); pe=0x80
    struct.pack_into('<4sHHIIIHH',h,pe,b'PE\0\0',0x1C0,2,0,0,0,224,0x10F); o=pe+24
    struct.pack_into('<HBBIIIIII',h,o,0x10B,6,20,raw,rraw,0,sym['start']-BASE,0x1000,rv)
    struct.pack_into('<IIIHHHHHHIIIIHH',h,o+28,BASE,0x1000,0x200,4,0,1,0,4,20,0,rv+al(len(rs),4096),0x400,0,9,0)
    struct.pack_into('<IIIIII',h,o+72,0x80000,0x1000,0x100000,0x1000,0,16)
    struct.pack_into('<II',h,o+96+8,sym['imports']-BASE,40); struct.pack_into('<II',h,o+96+16,rv,len(rs)); struct.pack_into('<II',h,o+96+96,sym['iat']-BASE,sym['iatend']-sym['iat'])
    struct.pack_into('<8sIIIIIIHHI',h,o+224,b'.text',vs,0x1000,raw,0x400,0,0,0,0,0xE0000020)
    struct.pack_into('<8sIIIIIIHHI',h,o+264,b'.rsrc',len(rs),rv,rraw,0x400+raw,0,0,0,0,0x40000040)
    d=bytes(h)+code.ljust(raw,b'\0')+rs.ljust(rraw,b'\0'); open(out,'wb').write(d); print(out,len(d),'bytes,',len(names),'imports, image',rv+al(len(rs),4096))
main(sys.argv[1])
