import struct
EX=[0,0,0,0]
for i in range(1,18): EX+= [i,i]
EX=EX[:36]+[17]*14
PB=[0]
for e in EX: PB.append(PB[-1]+(1<<e))
class Bits:
    def __init__(s,d): s.d=d+b'\0'*8; s.p=0; s.v=0; s.n=0
    def need(s,n):
        while s.n<n: s.v=(s.v<<16)|(s.d[s.p]|s.d[s.p+1]<<8) if s.p+1<len(s.d) else s.v<<16; s.p+=2; s.n+=16
    def get(s,n):
        if n==0:return 0
        s.need(n); s.n-=n; r=s.v>>s.n; s.v&=(1<<s.n)-1; return r
def mk(lens):
    code=0; t={}
    for l in range(1,17):
        for i,x in enumerate(lens):
            if x==l: t[(l,code)]=i; code+=1
        code<<=1
    return t
def sym(b,t):
    c=0
    for l in range(1,17):
        c=c<<1|b.get(1)
        if (l,c) in t: return t[(l,c)]
    raise ValueError('huff')
def rl(b,lens,a,z):
    pt=mk([b.get(4) for _ in range(20)]); i=a
    while i<z:
        c=sym(b,pt)
        if c<17: lens[i]=(lens[i]-c)%17; i+=1
        elif c==17:
            for _ in range(b.get(4)+4): lens[i]=0; i+=1
        elif c==18:
            for _ in range(b.get(5)+20): lens[i]=0; i+=1
        else:
            n=b.get(1)+4; c=sym(b,pt); v=(lens[i]-c)%17
            for _ in range(n): lens[i]=v; i+=1
def dec(src,n,wb=32):
    slots=wb; b=Bits(bytes(src)); fs=b.get(32) if b.get(1) else 0
    main=[0]*(256+8*slots); ln=[0]*249; R=[1,1,1]; out=bytearray()
    while len(out)<n:
        bt=b.get(3); bl=b.get(24); end=len(out)+bl
        if bt==3:
            if b.n==0: b.need(16)
            b.p-=2*(b.n//16); b.n=0;b.v=0
            R=list(struct.unpack_from('<III',b.d,b.p)); b.p+=12
            out+=b.d[b.p:b.p+bl]; b.p+=bl+(bl&1); continue
        assert bt in(1,2),bt
        if bt==2: al=mk([b.get(3) for _ in range(8)])
        rl(b,main,0,256); rl(b,main,256,len(main)); rl(b,ln,0,249); mt=mk(main); lt=mk(ln)
        while len(out)<end:
            s=sym(b,mt)
            if s<256: out.append(s); continue
            s-=256; L=s&7; sl=s>>3
            if L==7: L+=sym(b,lt)
            L+=2
            if sl<3:
                o=R[sl]; R[sl]=R[0]; R[0]=o
            else:
                e=EX[sl]
                if bt==2 and e>=3: v=b.get(e-3)<<3; v+=sym(b,al)
                else: v=b.get(e)
                o=PB[sl]+v-2; R=[o,R[0],R[1]]
            assert 0<o<=len(out),(o,len(out))
            for _ in range(L): out.append(out[-o])
    assert len(out)==n
    if fs and n>10:
        i=0
        while i<n-10:
            if out[i]==0xE8:
                a=struct.unpack_from('<i',out,i+1)[0]
                if -i<=a<fs: struct.pack_into('<i',out,i+1,a-i if a>=0 else a+fs)
                i+=5
            else: i+=1
    return bytes(out)
def cedec(d,wb=32):
    d=bytes(d); g=lambda i:d[3*i]|d[3*i+1]<<8|d[3*i+2]<<16
    tot=g(0); np=(tot+4095)//4096; out=b''; st=3*(np+1)
    for i in range(np):
        en=g(i+1); want=min(4096,tot-len(out)); pg=d[st:en]
        if len(pg)==want: out+=pg
        elif en==st: out+=b'\0'*want
        else:
            z,u,c,u2=struct.unpack_from('<IIII',pg); assert u==want
            out+=dec(pg[20:16+c],u,wb)
        st=en
    return out
def sect(img,ptr,psize,vsize):
    o=img.o(ptr); return img.d[o:o+psize]
