"""Everything that the program loader of Windows CE checks: processor, version, and that every imported function exists in the image."""
import sys,struct; IMG=sys.argv[1]; sys.argv=['x','x','x',IMG]; sys.path.insert(0,__import__('os').path.dirname(__import__('os').path.abspath(__file__)))
import md,pefile
r=md.r; R=0x8c241000; bad=0; mods={n.lower() for b in(0x8c000000,R) for n,e,m in r.mods(b)}; X={}
def exp(n):
    if n not in X:
        vb,ent,segs,e32=md.load(n); u=struct.unpack_from('<II',e32,32)
        def rd(o,k):
            for s in segs:
                if s[0]<=o<s[0]+max(s[1],len(s[6])): return s[6][o-s[0]:o-s[0]+k]
        d=struct.unpack('<10I',rd(u[0],40)); base,nf,nn=d[4],d[5],d[6]; f=struct.unpack('<%dI'%nf,rd(d[7],4*nf)); o=struct.unpack('<%dH'%nn,rd(d[9],2*nn)); names={rd(p,64).split(b'\0')[0]:base+i for p,i in zip(struct.unpack('<%dI'%nn,rd(d[8],4*nn)),o)}
        X[n]=({base+i for i,a in enumerate(f) if a},names)
    return X[n]
for n,e,m in r.files(R):
    if n.lower().endswith(('.exe','.cpl','.dll')):
        d=bytes(r.d[r.o(m[6]):r.o(m[6])+m[4]])
        if d[:2]!=b'MZ': continue
        p=pefile.PE(data=d); H=p.OPTIONAL_HEADER; k=0; err=[]
        if p.FILE_HEADER.Machine not in(0x1c0,0x1c2): err.append('machine %x'%p.FILE_HEADER.Machine)
        if (H.MajorSubsystemVersion,H.MinorSubsystemVersion)>(4,20) or H.Subsystem!=9: err.append('subsystem %d %d.%d'%(H.Subsystem,H.MajorSubsystemVersion,H.MinorSubsystemVersion))
        for i in getattr(p,'DIRECTORY_ENTRY_IMPORT',[]):
            dll=i.dll.decode().lower()
            if dll not in mods: err.append('no '+dll); continue
            o,nm=exp(dll)
            for x in i.imports:
                k+=1
                if (x.ordinal not in o) if x.import_by_ordinal else (x.name not in nm): err.append((dll,x.ordinal or x.name))
        print('OK ' if not err else 'BAD',n,k,'imports',H.MajorSubsystemVersion,H.MinorSubsystemVersion,'attr',m[0]&7,err); bad+=bool(err)
sys.exit(bad)
