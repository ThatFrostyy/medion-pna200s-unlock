"""Patch of Microsoft's Battery page: the two "since" lines become the two taskbar check boxes."""
import struct
def patch(d):
    d=bytearray(d); n,=struct.unpack_from('<H',d,8); al=lambda o:(o+3)&~3; done=[]
    def sz(o):
        if struct.unpack_from('<H',d,o)[0]==0xffff: return o+4
        while d[o:o+2]!=b'\0\0': o+=2
        return o+2
    o=sz(sz(sz(18)))
    if struct.unpack_from('<I',d,0)[0]&0x40: o=sz(o+2)
    for i in range(n):
        o=al(o); idn,=struct.unpack_from('<H',d,o+16); c=o+18; t=sz(c); e=sz(t)
        new={516:'Show &battery on the taskbar',517:'Show battery &percentage on the taskbar'}.get(idn)
        if new:
            y={516:60,517:70}[idn]; struct.pack_into('<II4h',d,o,0x50010003,0,20,y,236,10); assert d[c:c+4]==b'\xff\xff\x82\0'; d[c+2]=0x80
            k=(e-t)//2-1; assert len(new)<=k,(new,k); d[t:e-2]=new.ljust(k).encode('utf-16le'); done.append(idn)
        if idn in(503,504): struct.pack_into('<I',d,o,struct.unpack_from('<I',d,o)[0]&~0x10000000); done.append(idn)
        if idn in(518,505): struct.pack_into('<h',d,o+10,52)
        o=e+2+struct.unpack_from('<H',d,e)[0]
    assert sorted(done)==[503,504,516,517]; return bytes(d)
