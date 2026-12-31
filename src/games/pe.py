"""Reads pictures, icons and sounds out of a Windows program or dll."""
import struct,io
from PIL import Image
def resources(path):
    d=open(path,'rb').read(); u=lambda f,o:struct.unpack_from('<'+f,d,o); p=u('I',0x3c)[0]
    if d[:2]!=b'MZ' or d[p:p+4]!=b'PE\0\0': raise SystemExit(path+' is not a Windows program')
    ns,opt=u('H',p+6)[0],u('H',p+20)[0]; rva=u('I',p+24+(96 if u('H',p+24)[0]==0x10b else 112)+16)[0]
    secs=[u('IIII',p+24+opt+40*i+8) for i in range(ns)]
    off=lambda a:next(r+a-v for vs,v,rs,r in secs if v<=a<v+max(vs,rs)); base=off(rva); out={}
    def walk(o,path):
        n,m=u('HH',base+o+12)
        for i in range(n+m):
            k,v=u('II',base+o+16+8*i)
            if k>>31: q=base+(k&0x7fffffff); k=d[q+2:q+2+2*u('H',q)[0]].decode('utf-16le')
            if v>>31: walk(v&0x7fffffff,path+(k,))
            else: a,s=u('II',base+v); out.setdefault((path+(k,))[:2],d[off(a):off(a)+s])
    walk(0,()); return out
def dib(b):
    hs,_,_,_,bpp=struct.unpack_from('<IiiHH',b); n=struct.unpack_from('<I',b,32)[0] if hs>=40 else 0; pal=(n or (1<<bpp if bpp<=8 else 0))*4 if hs>=40 else (1<<bpp)*3
    return Image.open(io.BytesIO(struct.pack('<2sIII',b'BM',14+len(b),0,14+hs+pal)+b)).convert('RGB')
def bitmaps(path): return {k[1]:dib(v) for k,v in resources(path).items() if k[0]==2}
def waves(path): return {k[1]:v for k,v in resources(path).items() if k[0]=='WAVE'}
def icons(path):
    """The 16 and 32 pixel pictures of the program's first icon, magenta where see-through"""
    r=resources(path); g=r[min((k for k in r if k[0]==14),key=lambda k:str(k[1]))]; n=struct.unpack_from('<H',g,4)[0]; got={}
    for i in range(n):
        w,h,_,_,_,bpp,sz,i_d=struct.unpack_from('<BBBBHHIH',g,6+14*i); b=r[(3,i_d)]
        ico=Image.open(io.BytesIO(struct.pack('<HHHBBBBHHII',0,1,1,w,h,0,0,1,bpp,len(b),22)+b)).convert('RGBA')
        if w in(16,32) and (w not in got or bpp>got[w][0]): got[w]=(bpp,ico)
    out=[]
    for s in(16,32):
        im=(got.get(s) or got.get(48-s))[1]; im=im if im.width==s else im.resize((s,s),Image.LANCZOS); q=Image.new('RGB',(s,s),(255,0,255))
        for y in range(s):
            for x in range(s):
                p=im.getpixel((x,y))
                if p[3]>127: q.putpixel((x,y),p[:3])
        out.append(q)
    return out
