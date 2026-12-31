#!/usr/bin/env python3
"""Builds a program for Windows CE 4.2 on ARMv4. Needs clang, lld and llvm, no Microsoft SDK.
usage: build.py SOURCE.c OUT.exe [ID=file.ico|file.dlg ...]   a program
       build.py --dll SOURCE.c OUT.cpl [ID=file.ico ...]  a DLL that exports CPlApplet
ordinals.json holds the export numbers of the DLLs in the device's own ROM."""
import sys,os,re,json,struct,subprocess,tempfile
H=os.path.dirname(os.path.abspath(__file__))
ORD=json.load(open(H+'/ordinals.json'))
al=lambda n,a:(n+a-1)&~(a-1)
def run(*a): return subprocess.check_output(a,text=True)
def rsrc(rva,icons):
    """icon groups and .dlg templates -> .rsrc section"""
    res={3:{},5:{},14:{}}; k=1
    for gid,f in icons:
        d=open(f,'rb').read()
        if f.endswith('.dlg'): res[5][gid]=d; continue
        n=struct.unpack_from('<H',d,4)[0]; g=struct.pack('<HHH',0,1,n)
        for i in range(n):
            w,h,c,r,pl,bc,sz,off=struct.unpack_from('<BBBBHHII',d,6+16*i); hd=d[off:off+sz]; pl,bc=struct.unpack_from('<HH',hd,12)
            res[3][k]=hd; g+=struct.pack('<BBBBHHIH',w,h,16 if bc==4 else 0,0,1,bc,sz,k); k+=1
        res[14][gid]=g
    res={t:v for t,v in res.items() if v}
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
def link(c,imp,base,dll,t):
    p=lambda n:os.path.join(t,n)
    s='.syntax unified\n.arm\n'
    for names in imp.values(): s+=''.join(f'.section .text.stub.{n},"ax"\n.global {n}\n{n}:\n ldr ip,1f\n ldr pc,[ip]\n1: .word iat_{n}\n' for n in names)
    s+='.section .imp,"aw"\n.global imports\nimports:\n'
    for i,m in enumerate(imp): s+=f' .word ilt{i}-{base},0,0,dll{i}-{base},iat{i}-{base}\n'
    s+=' .word 0,0,0,0,0\n.global importsend\nimportsend:\n'
    for i,(m,names) in enumerate(imp.items()): s+=f'ilt{i}:\n'+''.join(f' .word 0x80000000+{ORD[m][n]}\n' for n in names)+' .word 0\n'
    s+='.global iat\niat:\n'
    for i,(m,names) in enumerate(imp.items()): s+=f'iat{i}:\n'+''.join(f'iat_{n}: .word 0x80000000+{ORD[m][n]}\n' for n in names)+' .word 0\n'
    s+='.global iatend\niatend:\n'+''.join(f'dll{i}: .asciz "{m}"\n' for i,m in enumerate(imp))+'.balign 4\n'
    if dll: s+=f'.global exports\nexports:\n .word 0,0,0,en-{base},1,1,1,ef-{base},ea-{base},eo-{base}\nef: .word CPlApplet-{base}\nea: .word es-{base}\neo: .short 0\nes: .asciz "CPlApplet"\nen: .asciz "{dll}"\n.balign 4\n.global exportsend\nexportsend:\n'
    open(p('i.s'),'w').write(s)
    open(p('l.ld'),'w').write('SECTIONS { . = %d; .text : { *(.text .text.*) *(.rodata .rodata.*) *(.imp) *(.data .data.*) . = ALIGN(4); } .bss (NOLOAD) : { bss0 = .; *(.bss .bss.* COMMON) . = ALIGN(4); bss1 = .; } /DISCARD/ : { *(.ARM.*) *(.comment) *(.note*) } }'%(base+0x1000))
    run('clang','--target=armv4-none-eabi','-c',p('i.s'),'-o',p('i.o'))
    run('ld.lld','--gc-sections','-T',p('l.ld'),'-e','CPlApplet' if dll else 'start',p('a.o'),p('i.o'),'-o',p('a.elf'),*('-u imports'+(' -u exports -u DllMain' if dll else '')).split())
    run('llvm-objcopy','-O','binary','--only-section=.text',p('a.elf'),p('a.bin'))
    return open(p('a.bin'),'rb').read(),{l.split()[2]:int(l.split()[0],16) for l in run('llvm-nm',p('a.elf')).splitlines() if len(l.split())==3}
def main(a):
    dll=a[0]=='--dll'; a=a[dll:]; src,out=a[:2]; icons=[(int(x.split('=')[0]),x.split('=')[1]) for x in a[2:]]
    name=os.path.basename(out) if dll else None; BASE=0x10000000 if dll else 0x10000
    c=open(src).read()
    for _ in range(3): c=re.sub(r'#include "(?!ce\.h)(\w+\.[ch])"',lambda m:open(os.path.join(os.path.dirname(os.path.abspath(src)),m[1])).read(),c); h=open(H+'/ce.h').read(); h=h[h.index('#else'):] if 'ce.h' in c else ''
    text=c+(h[h.index('static BOOL SetEvent'):] if h else '')
    decl=set(re.findall(r'\b([A-Za-z]\w+)\(',h or c)); imp={}
    for m in ORD:
        n=sorted(n for n in decl if n in ORD[m] and re.search(r'\b%s\('%n,text) and not any(n in v for v in imp.values()) and not re.search(r'\bstatic [^;={}()]*\b%s\('%n,text))
        if n: imp[m]=n
    with tempfile.TemporaryDirectory() as t:
        F='--target=armv4-none-eabi -marm -Os -ffreestanding -fno-builtin -fshort-wchar -fno-pic -fno-stack-protector -fno-unwind-tables -fno-asynchronous-unwind-tables -mno-unaligned-access -ffunction-sections -fdata-sections -Wall -Wextra -Wno-misleading-indentation -Wno-unused-parameter -Wno-unused-function -Wno-missing-field-initializers -Wframe-larger-than=9000'.split()
        run('clang',*F,'-I',H,'-I',os.path.dirname(os.path.abspath(src)),'-c',src,'-o',os.path.join(t,'a.o'))
        code,sym=link(c,imp,BASE,name,t)
        rel=b''
        if dll:
            other,_=link(c,imp,BASE+0x1000000,name,t); pages={}
            for o in range(0,len(code),4):
                x,y=struct.unpack_from('<I',code,o)[0],struct.unpack_from('<I',other,o)[0]
                if x!=y:
                    assert y-x==0x1000000,hex(o); pages.setdefault((o+0x1000)&~4095,[]).append(o&4095)
            for pg,l in sorted(pages.items()):
                l=[0x3000|x for x in l]+[0]*(len(l)%2); rel+=struct.pack('<II',pg,8+2*len(l))+struct.pack('<%dH'%len(l),*l)
    vs=sym['bss1']-BASE-0x1000; secs=[(b'.text',vs,0x1000,code,0xE0000020)]; nx=0x1000+al(vs,4096); rs=(0,0); rl=(0,0)
    if icons: r=rsrc(nx,icons); secs.append((b'.rsrc',len(r),nx,r,0xC0000040 if any(f.endswith('.dlg') for _,f in icons) else 0x40000040)); rs=(nx,len(r)); nx+=al(len(r),4096)
    if rel: secs.append((b'.reloc',len(rel),nx,rel,0x42000040)); rl=(nx,len(rel)); nx+=al(len(rel),4096)
    h=bytearray(0x400); h[:2]=b'MZ'; struct.pack_into('<I',h,0x3c,0x80); pe=0x80; raw=al(len(code),512)
    struct.pack_into('<4sHHIIIHH',h,pe,b'PE\0\0',0x1C0,len(secs),0,0,0,224,0x210E if dll else 0x10F); o=pe+24
    ent=sym['DllMain' if dll else 'start']-BASE
    struct.pack_into('<HBBIIIIII',h,o,0x10B,6,20,raw,0,0,ent,0x1000,0x1000)
    struct.pack_into('<IIIHHHHHHIIIIHH',h,o+28,BASE,0x1000,0x200,4,0,1,0,4,20,0,nx,0x400,0,9,0)
    struct.pack_into('<IIIIII',h,o+72,0x40000,0x1000,0x100000,0x1000,0,16); d=o+96
    if dll: struct.pack_into('<II',h,d,sym['exports']-BASE,sym['exportsend']-sym['exports'])
    struct.pack_into('<II',h,d+8,sym['imports']-BASE,sym['importsend']-sym['imports']); struct.pack_into('<II',h,d+16,*rs); struct.pack_into('<II',h,d+40,*rl); struct.pack_into('<II',h,d+96,sym['iat']-BASE,sym['iatend']-sym['iat'])
    pos=0x400; body=b''
    for i,(n,v,rva,dat,fl) in enumerate(secs):
        r=al(len(dat),512); struct.pack_into('<8sIIIIIIHHI',h,o+224+40*i,n,v,rva,r,pos,0,0,0,0,fl); body+=dat.ljust(r,b'\0'); pos+=r
    open(out,'wb').write(bytes(h)+body); print(out,pos,'bytes,',{m:len(v) for m,v in imp.items()})
main(sys.argv[1:])
