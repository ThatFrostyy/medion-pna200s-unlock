#!/usr/bin/env python3
"""Plays the three finished programs in the emulator. usage: test.py EXEDIR SYMDIR SHOTDIR"""
import sys,os,struct,heapq,itertools
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
from emu import Emu
EX=dict(Solitaire="sol",FreeCell="freecell",Minesweeper="winmine"); X,Y,Z=sys.argv[1:4]; only=sys.argv[4:]; os.makedirs(Z,exist_ok=True); D='\\My Flash Disk\\'
def new(n,**k): e=Emu(f'{X}/{EX[n]}.exe',f'{Y}/{n}.sym',**k); e.step(300); return e
def ok(c,s): print(('ok   ' if c else 'FAIL ')+s,flush=True); return c
def V(e,n):
    a=e.sym[n]; z=min(4,min(v for v in e.sym.values() if v>a)-a); return int.from_bytes(e.mem(n,z),'little',signed=z==4)
def menu(e,y,x=12): e.tap(x,24,100); e.tap(x+15,y,100)
RK='A23456789TJQK'; SU='CDHS'; red=lambda c:c&3 in(1,2)
# ------------------------------------------------------------------ FreeCell
def fc(e): b=e.mem('g',8+160+8); return [list(b[8+20*i:8+20*i+b[i]]) for i in range(8)],list(b[168:172]),list(b[172:176])
def select(e,n):
    menu(e,58)
    if e.mem('D',4)==b'\0'*4: ok(0,'select dialog')
    for _ in range(7): e.tap(75+17+2*34+17,33+74+44+11,20)
    for ch in str(n): i='1234567890<'.index(ch); e.tap(75+17+i%4*34+17,33+74+i//4*22+11,20)
    e.tap(75+48,33+156,100)
def solve(cols):
    def norm(c,f,h): return (tuple(sorted(c)),tuple(sorted(f)),h)
    def auto(c,f,h):
        c=[list(x) for x in c]; f=list(f); h=list(h); go=1
        while go:
            go=0
            for src in c+[[x] for x in f]:
                if src:
                    k=src[-1]; r,s=k>>2,k&3; opp=(0,3) if red(k) else (1,2)
                    if h[s]==r and (r<=1 or min(h[o] for o in opp)>=r): h[s]+=1; go=1; (src.pop() if any(src is x for x in c) else f.remove(k)); break
        return tuple(map(tuple,c)),tuple(f),tuple(h)
    def H(c,f,h):
        v=4*(52-sum(h))+2*len(f)-3*sum(not x for x in c)
        for x in c:
            for i in range(1,len(x)):
                if min(a>>2 for a in x[:i])<x[i]>>2: v+=2
        return v
    st=(tuple(map(tuple,cols)),(),(0,0,0,0)); n=itertools.count(); q=[(0,next(n),st,None)]; seen={norm(*st)}; 
    while q and len(seen)<40000:
        _,_,(c,f,h),path=heapq.heappop(q)
        if sum(h)==52:
            o=[]
            while path: o.append(path[1]); path=path[0]
            return o[::-1]
        mv=[]
        for i,x in list(enumerate(c))+[(8,(k,)) for k in f]:
            if not x: continue
            k=x[-1]; c2=list(c); f2=list(f); 
            if i<8: c2[i]=x[:-1]
            else: f2.remove(k)
            if h[k&3]==k>>2: h2=list(h); h2[k&3]+=1; mv.append(((i,k,'H'),c2,f2,h2))
            emp=0
            for j in range(8):
                if j==i: continue
                if not c[j]:
                    if emp or (i<8 and len(x)==1): continue
                    emp=1
                elif not(red(c[j][-1])!=red(k) and (c[j][-1]>>2)==(k>>2)+1): continue
                c3=list(c2); c3[j]=c3[j]+(k,); mv.append(((i,k,j),c3,f2,h))
            if i<8 and len(f)<4: mv.append(((i,k,'F'),c2,f2+[k],h))
        for m,a,b,d in mv:
            s=auto(a,b,d); t=norm(*s)
            if t not in seen: seen.add(t); heapq.heappush(q,(H(*s),next(n),s,(path,m)))
def freecell():
    e=new('FreeCell'); e.shot(Z+'/fc1.png'); select(e,1); c,_,_=fc(e)
    rows=[' '.join(RK[x[r]>>2]+SU[x[r]&3] for x in c if r<len(x)) for r in range(7)]
    ok(rows[0]=='JD 2D 9H JC 5D 7H 7C 5H' and rows[1]=='KD KC 9S 5S AD QC KH 3H' and rows[6]=='6S 9C 2H 6H','game #1 is the same deal as Microsoft game #1')
    # illegal move message, peek, double tap
    e.tap(20,TOPY(e,c,0)); e.tap(60,TOPY(e,c,1)); e.shot(Z+'/fc_bad.png'); ok(V(e,'D')!=0,'illegal move shows the message'); e.key(27)
    e.down(100,125); e.step(500); e.shot(Z+'/fc_peek.png'); ok(V(e,'peekc')==2,'holding a covered card shows it'); e.up(100,125)
    e.tap(20,TOPY(e,c,0),50); e.tap(20,TOPY(e,c,0),300); ok(fc(e)[1].count(255)==3,'double tap goes to a free cell'); menu(e,31+4+16*5+7*2+8+0); ok(fc(e)[1].count(255)==4,'undo')
    won=0
    for game in(1,7,25904,5,100,164,3,9):
        if won>1: break
        if game!=1 or won: select(e,game); 
        c,f,h=fc(e); sol=solve(c)
        if not sol: print('no solution found for',game); continue
        for k,(i,card,to) in enumerate(sol):
            c,f,h=fc(e); src=next((j for j in range(8) if c[j] and c[j][-1]==card),None); a=(20+40*src,TOPY(e,c,src)) if src is not None else (18+36*f.index(card),50)
            if to=='H': b=(None,None); j=next((q for q in range(4) if h[q]!=255 and h[q]&3==card&3),None); j=j if j is not None else h.index(255); b=(194+36*j,50)
            elif to=='F': b=(18+36*f.index(255),50)
            else: b=None
            if b is None: # to a column: find it by contents
                tgt=[j for j in range(8) if (c[j] and red(c[j][-1])!=red(card) and c[j][-1]>>2==(card>>2)+1)]
                # solver columns keep their order, so 'to' is the real column
                j=to; b=(20+40*j,TOPY(e,c,j))
            e.tap(*a,30); e.tap(*b,30)
            if V(e,'D') and V(e,'pend')>=0 and to not in('H','F') and not c[to]: e.shot(Z+'/fc_col.png'); e.tap(160,69+60,30)       # Move single card
            for _ in range(60):
                e.step(100)
                if not V(e,'autom'): break
            c2,f2,h2=fc(e); al=sum(c2,[])+[x for x in f2 if x!=255]; al+=[r*4+(x&3) for x in h2 if x!=255 for r in range((x>>2)+1)]
            if sorted(al)!=list(range(52)): ok(0,'cards lost'); return
            if game==1 and k==len(sol)//2: e.shot(Z+'/fc_mid.png')
        w=V(e,'king'); won+=w; ok(w==1,f'game #{game} played to a win with {len(sol)} moves'); e.shot(Z+'/fc_win.png'); e.key(27)
    # set up a table by hand: K Q J 10 of alternating colours in column 1, column 2 empty, column 3 holds a red ace
    def table(cols,free): e.u.mem_write(e.sym['g'],bytes(len(x) for x in cols)+b''.join(bytes(x).ljust(20,b'\0') for x in cols)+bytes(free)+b'\xff'*4)
    select(e,1); C=lambda r,s:(r-1)*4+s; rest=[c for c in range(52) if c not in(C(13,0),C(12,1),C(11,0),C(10,1),C(9,0),C(13,3))]; T=[[C(12,1),C(11,0),C(10,1),C(9,0)],[C(13,3)],[],rest[:10],rest[10:20],rest[20:30],rest[30:40],rest[40:]]
    T[7]=T[7]+[C(13,0)]; table(T,[255]*4); c=T; e.tap(20,TOPY(e,c,0),30); e.tap(60,TOPY(e,c,1),300); ok(fc(e)[0][1]==[C(13,3),C(12,1),C(11,0),C(10,1),C(9,0)] ,'four cards move together onto a king')
    table(T,[255]*4); e.tap(20,TOPY(e,c,0),30); e.tap(100,110,200); e.shot(Z+'/fc_col.png'); e.tap(160,69+36,300); ok(len(fc(e)[0][2])==4,'move column to an empty column')
    U=[list(x) for x in T]; U[2]=[U[3].pop()]; F=[U[3].pop() for _ in range(3)]; table(U,F+[255]); e.tap(20,TOPY(e,U,0),30); e.tap(60,TOPY(e,U,1),300); e.shot(Z+'/fc_few.png'); ok(V(e,'D')!=0 and len(fc(e)[0][0])==4,'not enough free space is explained'); e.key(27)
    e.u.mem_write(e.sym['o']+4,b'\0'); lose=[[C(r,s) for r in rs] for rs,s in(([2,3,4,5,6,7],0),([2,3,4,5,6,7],1),([2,3,4,5,6,7],2),([2,3,4,5,6,7],3),([8,9,10,11,12],0),([8,9,10,11,12],1),([8,9,10,11,12],2),([8,9,10,11,12,13],3))]
    lose[0]=[C(1,1)]+lose[0]; lose[1]=[C(1,0)]+lose[1]; lose[2]=[C(1,3)]+lose[2]; lose[3]=[C(1,2),C(12,3)]+lose[3]; lose[7]=[C(8,3),C(9,3),C(10,3),C(11,3),C(13,3)]; lose[4].append(C(13,0)); lose[5].append(C(13,1)); x=lose[4].pop(); lose[4]=lose[4]+[x]; f=[C(13,2),255,255,255]
    f=[C(13,2),lose[4].pop(0),lose[5].pop(0),255]; lose[7].append(lose[6].pop(0)); lose[6]=[lose[6][-1]]+lose[6][:-1]; table(lose,f); ok(sorted(sum(lose,[])+f[:3])==list(range(52)),'(losing table is a full pack)'); q=lose[7][-1]; e.tap(300,TOPY(e,lose,7),30); e.tap(18+36*3,50,1500); e.shot(Z+'/fc_lose.png'); print('   lose shown:',V(e,'D')!=0,'playing',V(e,'playing')); e.key(27)
    ok(any(k.startswith(D+'FreeCell') for k in e.files),'statistics saved'); menu(e,31+2+48+7+8); e.shot(Z+'/fc_stat.png'); e.key(27); e.tap(311,8); ok(e.over==1,'closes'); g=new('FreeCell',files=e.files); menu(g,31+2+48+7+8); g.shot(Z+'/fc_stat2.png')
def TOPY(e,c,j):
    n=len(c[j]); s=15
    while n>1 and (n-1)*s>240-88-51: s-=1
    return 88+(max(n,1)-1)*s+25
# ------------------------------------------------------------------ Solitaire
def sol(e): b=e.mem('g',13*26+20); return [(b[26*i],b[26*i+1],list(b[26*i+2:26*i+2+b[26*i]])) for i in range(13)],struct.unpack('<4i',b[340:356]),b[356],b[357]
def cyy(p,i,q):
    n,up,_=q[p]; dn=n-up; room=240-14-(31+56+8)-56-2; d,u=3,11
    if up>1:
        while dn*d+(up-1)*u>room and d>1 and u<9: d-=1
        while dn*d+(up-1)*u>room and u>4: u-=1
        while dn*d+(up-1)*u>room and d>1: d-=1
    return 95+(i*d if i<dn else dn*d+(i-dn)*u)
def cx(p): return 4+45*p if p<2 else 139+45*(p-2) if p<6 else 4+45*(p-6)
def solitaire():
    e=new('Solitaire'); e.shot(Z+'/sol1.png'); e.tap(20,60); q,_,fan,_=sol(e); ok(q[1][0]==3 and fan==3,'draw three'); e.shot(Z+'/sol_fan.png')
    menu(e,31+2+16+7+8); ok(sol(e)[0][1][0]==0,'undo'); menu(e,31+2+16+7+24); e.shot(Z+'/sol_deck.png'); e.tap(16+10+45*4+20,31+24+30,100); e.tap(16+108,31+160,100); ok(V(e,'o')==4,'card back changed')
    menu(e,31+2+16+7+40); e.shot(Z+'/sol_opt.png'); e.tap(55+20,45+45,50); e.tap(55+60,45+132,100); ok(struct.unpack('<2i',e.mem('o',8))[1]==1,'draw one'); wins=0; deals=0; bad=0
    while wins<1 and deals<60:
        deals+=1; idle=0
        for step in range(400):
            q,(sc,ps,tm,_),fan,w=sol(e); al=sorted(sum((x[2] for x in q),[]))
            if al!=list(range(52)): bad=1; break
            if w: break
            mv=None
            for p in range(6,13):
                if q[p][0] and not q[p][1]: mv=('tap',cx(p)+20,cyy(p,q[p][0]-1,q)+28); break
            if not mv:
                for p in [1]+list(range(6,13)):
                    if q[p][0]:
                        c=q[p][2][-1]
                        for t in range(2,6):
                            if (q[t][0]==0 and c>>2==0) or (q[t][0] and q[t][2][-1]&3==c&3 and q[t][2][-1]>>2==(c>>2)-1): mv=('dbl',cx(p)+20,(35 if p==1 else cyy(p,q[p][0]-1,q))+20); break
                    if mv: break
            if not mv:
                for p in [*range(6,13),1]:
                    if not q[p][0]: continue
                    i=q[p][0]-q[p][1] if p>5 else q[p][0]-1; c=q[p][2][i]
                    for t in range(6,13):
                        if t==p: continue
                        if (not q[t][0] and c>>2==12 and (p==1 or i>0)) or (q[t][0] and q[t][1] and red(q[t][2][-1])!=red(c) and q[t][2][-1]>>2==(c>>2)+1): mv=('drag',cx(p)+20,(35 if p==1 else cyy(p,i,q))+4,cx(t)+20,(cyy(t,q[t][0]-1,q)+6) if q[t][0] else 99); break
                    if mv: break
            if mv: idle=0
            else:
                idle+=1
                if idle>30: break
                mv=('tap',20,60)
            if mv[0]=='drag':
                e.drag(*mv[1:])
                if deals==1 and not os.path.exists(Z+'/sol_drag.png'):
                    pass
            elif mv[0]=='dbl': e.tap(*mv[1:],20); e.tap(*mv[1:],20)
            else: e.tap(*mv[1:],20)
            if sol(e)[0]==q and mv[0]!='tap': bad=2; print('move did nothing',mv,q); break
        if bad: break
        if sol(e)[3]: wins+=1; print('  won deal',deals,'score',sol(e)[1][0],'time',tm); e.step(2500); e.shot(Z+'/sol_win.png'); t=0
        else:
            if deals==3: e.shot(Z+'/sol_mid.png')
            menu(e,31+2+8)
    ok(not bad and wins,f'played {deals} deals by pen, one to a win, no card ever lost')
    for _ in range(300):
        e.step(500)
        if V(e,'D'): break
    ok(V(e,'D')!=0,'bouncing cards finish and ask Deal Again'); e.shot(Z+'/sol_again.png'); e.key(13); ok(sol(e)[3]==0,'dealt again')
    e.key(0x27); e.key(0x28); e.key(0x27); e.key(13); e.shot(Z+'/sol_keys.png'); e.q.append((0x10,0,0)); e.step(100); ok(e.over==1 and e.cap==0,'closes'); g=new('Solitaire',files=e.files); ok(struct.unpack('<2i',g.mem('o',8))==(4,1),'choices remembered')
# ------------------------------------------------------------------ Minesweeper
def mb(e,W,H): b=e.mem('b',720); return [[b[y*30+x] for x in range(W)] for y in range(H)]
def mines():
    e=new('Minesweeper'); P=lambda x,y:(V(e,'bx')+x*V(e,'cs')-V(e,'ox')+V(e,'cs')//2,V(e,'by')+y*V(e,'cs')-V(e,'oy')+V(e,'cs')//2); e.tap(*P(4,4)); b=mb(e,9,9); ok(b[4][4]&3==2 and sum(v&1 for r in b for v in r)==10,'first tap opens a safe square, 10 mines')
    m=[(x,y) for y in range(9) for x in range(9) if b[y][x]&1]; e.down(*P(*m[0])); e.step(600); ok(mb(e,9,9)[m[0][1]][m[0][0]]&4,'holding puts a flag'); e.up(*P(*m[0])); ok(mb(e,9,9)[m[0][1]][m[0][0]]&6==4,'and letting go keeps it'); e.step(200)
    e.tap(162+12,V(e,'hy')+18); e.tap(*P(*m[1])); ok(mb(e,9,9)[m[1][1]][m[1][0]]&4,'flag button'); e.shot(Z+'/mine_beg.png'); e.tap(162+12,V(e,'hy')+18)
    # chord on a number whose mines are all flagged
    for q in m[2:]: e.down(*P(*q)); e.step(600); e.up(*P(*q))
    n=0
    while V(e,'state')==1 and n<80:
        b=mb(e,9,9); t=next(((x,y) for y in range(9) for x in range(9) if b[y][x]&2 and any(0<=x+i<9 and 0<=y+j<9 and not b[y+j][x+i]&7 for i in(-1,0,1) for j in(-1,0,1))),None)
        if t is None: t=next((x,y) for y in range(9) for x in range(9) if not b[y][x]&7)
        e.tap(*P(*t),100); n+=1
    ok(V(e,'state')==2 and n>0,f'won, last squares opened by {n} taps on numbers'); e.shot(Z+'/mine_name.png')
    for ch in'FROSTY': i='ABCDEFGHIJKLMNOPQRSTUVWXYZ0123< '.index(ch); e.tap(42+8+22*(i%10)+11,28+73+20*(i//10)+10,20)
    e.tap(42+118,28+168,200); e.shot(Z+'/mine_best.png'); ok(b'FROSTY' in b''.join(v for v in e.files.values() if isinstance(v,bytes)),'best time saved with the name'); e.key(27)
    e.step(4000); ok(e.wavs and all(c==0 for _,c in e.wavs) and e.audio_open==0,f'{len(e.wavs)} sound runs, none cut short, sound device released')
    menu(e,31+2+16+7+40); e.shot(Z+'/mine_exp.png'); ok(V(e,'W')==30 and V(e,'M')==99,'expert'); e.tap(*P(15,8)); b=mb(e,30,16); ok(sum(v&1 for r in b for v in r)==99,'99 mines')
    menu(e,31+2+16+14+64+48+8); ok(V(e,'cs')==16,'large squares'); e.shot(Z+'/mine_big.png'); sb=V(e,'by')+V(e,'vh')+6; e.drag(V(e,'bx')+30,sb,V(e,'bx')+290,sb); e.shot(Z+'/mine_big2.png'); ok(V(e,'ox')>100,'scroll bar')
    q=next((x,y) for y in range(16) for x in range(30) if b[y][x]&1 and 0<=x*16-V(e,'ox')<280 and 0<=y*16-V(e,'oy')<100); a0=len(e.wavs); e.tap(*P(*q),50); ok(V(e,'state')==3,'mine ends the game'); e.shot(Z+'/mine_lost.png'); e.tap(311,8,0); e.step(6000)
    ok(e.over==1 and e.wavs and e.wavs[-1][1]==0 and len(e.wavs[-1][0])>=2.7*44100,'closing right after the bang: the whole sound still plays')
    e=new('Minesweeper',files={'nodisk':1}); e.tap(V(e,'bx')+4,V(e,'by')+4); menu(e,31+2+16+7+24); e.shot(Z+'/mine_int.png'); menu(e,31+2+16+7+56); e.tap(58+112+42,52+22+10,50); e.tap(58+112+42,52+22+10,50)
    e.shot(Z+'/mine_cus.png'); ok(V(e,'chh')==22,'typing a new size replaces the old one'); e.key(27); e.key(0x28); e.key(0x28); e.key(0x20); ok(mb(e,16,16)[1][0]&4,'D-pad and Space put a flag'); [e.key(0x26) for _ in range(2)]; e.key(0x86); ok(V(e,'flagmode')==1,'D-pad reaches the flag button'); e.shot(Z+'/mine_keys.png')
def windows():
    for n in EX:
        e=new(n); e.pen(0x201,100,8); [e.pen(0x200,100+7*i,8+5*i) for i in range(1,11)]; e.pen(0x202,170,58); a=e.at; e.pen(0x201,170,58); e.pen(0x200,-400,500); b=e.at; e.pen(0x202,-400,500); e.pen(0x201,b[0]+270,b[1]+8); e.pen(0x200,273,12); e.pen(0x202,273,12)
        ok(a==(70,50) and b==(-260,196) and e.at==(0,0) and e.cap==0,f'{n}: the window follows the pen, stays reachable, and snaps back to the full screen {a} {b} {e.at}')
        # tap along the menu bar until a menu's first item opens a dialog
        for X in range(20,140,6):
            e.tap(X,24,60); e.tap(X+8,31+2+8,60)
            if V(e,'D'): break
            e.key(27)
        d0=(V(e,'dx'),V(e,'dy')); c=(d0[0]+60,d0[1]+9); e.down(*c); e.move(c[0]-30,c[1]+25); e.up(c[0]-30,c[1]+25); d1=(V(e,'dx'),V(e,'dy')); e.shot(f'{Z}/drag_{n}.png'); D=V(e,'D'); e.key(27); ok(D and d1==(d0[0]-30,max(0,d0[1]+25)) and not V(e,'D') and e.at==(0,0),f'{n}: a dialog can be dragged {d0} {d1}')
for f in(windows,freecell,solitaire,mines):
    if not only or f.__name__ in only: print(f.__name__); f()
