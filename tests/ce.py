import struct
REG=[(0x8c000000,0x17c128,0x248),(0x8c240000,0x528,0x17c370),(0x8c241000,0xe0cec0,0x17c898)]
class Img:
    def __init__(s,p): s.d=bytearray(open(p,'rb').read())
    def o(s,va):
        for a,l,f in REG:
            if a<=va<a+l: return va-a+f
        raise KeyError(hex(va))
    def u(s,va,n=1):
        r=struct.unpack_from('<%dI'%n,s.d,s.o(va)); return r if n>1 else r[0]
    def st(s,va):
        o=s.o(va); return s.d[o:s.d.index(0,o)].decode('latin1')
    def hdr(s,base):
        h=s.u(base+0x44); v=s.u(h,21); return h,v
    def mods(s,base):
        h,v=s.hdr(base); out=[]
        for i in range(v[4]):
            e=h+84+32*i; m=s.u(e,8); out.append((s.st(m[4]),e,m))
        return out
    def files(s,base):
        h,v=s.hdr(base); out=[]
        t=h+84+32*v[4]
        for i in range(v[12]):
            e=t+28*i; m=s.u(e,7); out.append((s.st(m[5]),e,m))
        return out
    def modsize(s,m):
        # returns list of (name-less) sections: vsize,rva,psize,dataptr,realaddr,flags
        e32=m[5]; n=s.u(e32)&0xffff
        o=[s.u(m[6]+24*i,6) for i in range(n)]
        return o
