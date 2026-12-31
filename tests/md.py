import sys; sys.path.insert(0,__import__('os').path.dirname(__import__('os').path.abspath(__file__)))
from ce import *; import lzx
from capstone import *
r=Img(sys.argv[3])
def load(name):
    for b in(0x8c000000,0x8c241000):
        for n,e,m in r.mods(b):
            if n.lower()==name.lower():
                e32=r.d[r.o(m[5]):r.o(m[5])+112]; cnt,fl,ent,vb=struct.unpack_from('<HHII',e32); segs=[]
                for vs,rva,ps,ptr,ra,f in r.modsize(m):
                    raw=bytes(r.d[r.o(ptr):r.o(ptr)+min(ps,vs)]) if ps else b''
                    if f&0x2000 and ps<vs: raw=lzx.cedec(raw)
                    segs.append((rva,vs,ps,ptr,ra,f,raw))
                return vb,ent,segs,e32
def exports(name):
    vb,ent,segs,e32=load(name)
    def rd(rva,n):
        for s in segs:
            if s[0]<=rva<s[0]+len(s[6]): return s[6][rva-s[0]:rva-s[0]+n]
    u=struct.unpack_from('<18I',e32,0); 
    return vb,segs,u
if __name__=='__main__':
    vb,ent,segs,e32=load(sys.argv[1]); print('vbase',hex(vb),'entry',hex(ent),e32.hex())
    for s in segs: print('sec rva %x vs %x ps %x ptr %x real %x fl %x'%s[:6])
