#!/usr/bin/env python3
"""Draws every picture of the three games and writes them as C data.
usage: art.py OUTDIR [ORIGINALS]
ORIGINALS is a folder with your own Windows XP cards.dll, sol.exe, freecell.exe and winmine.exe. With it the
games get Microsoft's cards, icons and sounds. Such a build is for your own device only: do not share it."""
import sys,os,io,struct,wave,array
from PIL import Image,ImageDraw,ImageFont
import pe
H=os.path.dirname(os.path.abspath(__file__)); A=H+'/assets/'
K=(0,0,0); WH=(255,255,255); RED=(224,0,0); GREEN=(0,128,0); T=(255,0,255)
def grid(rows,cols):
    im=Image.new('RGB',(max(map(len,rows)),len(rows)),T)
    for y,r in enumerate(rows):
        for x,c in enumerate(r):
            if c in cols: im.putpixel((x,y),cols[c])
    return im
def paste(im,s,x,y):
    for j in range(s.height):
        for i in range(s.width):
            p=s.getpixel((i,j))
            if p!=T and 0<=x+i<im.width and 0<=y+j<im.height: im.putpixel((x+i,y+j),p)
SUIT={'C':["..###..","..###..","#######","#######","##.#.##","...#...","..###.."],
 'D':["...#...","..###..",".#####.","#######",".#####.","..###..","...#..."],
 'H':[".##.##.","#######","#######","#######",".#####.","..###..","...#..."],
 'S':["...#...","..###..",".#####.","#######","#######",".#.#.#.","..###.."]}
RANK={'A':["..#..",".#.#.",".#.#.","#...#","#####","#...#","#...#"],'2':[".###.","#...#","....#","...#.","..#..",".#...","#####"],'3':[".###.","#...#","....#","..##.","....#","#...#",".###."],
 '4':["...#.","..##.",".#.#.","#..#.","#####","...#.","...#."],'5':["#####","#....","####.","....#","....#","#...#",".###."],'6':[".###.","#....","#....","####.","#...#","#...#",".###."],
 '7':["#####","....#","...#.","...#.","..#..","..#..","..#.."],'8':[".###.","#...#","#...#",".###.","#...#","#...#",".###."],'9':[".###.","#...#","#...#",".####","....#","....#",".###."],
 '10':["#..##.","#.#..#","#.#..#","#.#..#","#.#..#","#.#..#","#..##."],'J':["..###","...#.","...#.","...#.","...#.","#..#.",".##.."],'Q':[".###.","#...#","#...#","#...#","#.#.#","#..#.",".##.#"],'K':["#...#","#..#.","#.#..","##...","#.#..","#..#.","#...#"]}
RANKS=['A','2','3','4','5','6','7','8','9','10','J','Q','K']; SN={'C':'Clubs','D':'Diamonds','H':'Hearts','S':'Spades'}
PIPS={1:[(1,1.5)],2:[(1,0),(1,3)],3:[(1,0),(1,1.5),(1,3)],4:[(0,0),(2,0),(0,3),(2,3)],5:[(0,0),(2,0),(0,3),(2,3),(1,1.5)],6:[(0,0),(2,0),(0,1.5),(2,1.5),(0,3),(2,3)],
 7:[(0,0),(2,0),(0,1.5),(2,1.5),(0,3),(2,3),(1,.75)],8:[(0,0),(2,0),(0,1.5),(2,1.5),(0,3),(2,3),(1,.75),(1,2.25)],
 9:[(x,y) for x in(0,2) for y in range(4)]+[(1,1.5)],10:[(x,y) for x in(0,2) for y in range(4)]+[(1,.5),(1,2.5)]}
def blank(w,h,fill=WH):
    im=Image.new('RGB',(w,h),fill); d=ImageDraw.Draw(im); d.rectangle((0,0,w-1,h-1),outline=K); corners(im); return im
def corners(im):
    w,h=im.size
    for a in(0,1):
        for b in(0,1):
            f=lambda x,y:(x if not a else w-1-x,y if not b else h-1-y)
            for x,y in((0,0),(1,0),(0,1)): im.putpixel(f(x,y),T)
            im.putpixel(f(1,1),K)
def index(im,s,r):
    c=RED if s in'DH' else K; d=ImageDraw.Draw(im); g=grid(RANK[r],{'#':c}); d.rectangle((2,2,4+g.width+7,9),fill=WH)
    paste(im,g,3,3); paste(im,grid(SUIT[s],{'#':c}),4+g.width,3)
def front(s,n,w,h,orig):
    r=RANKS[n-1]; c=RED if s in'DH' else K
    if orig:
        im=orig['card'][(s,n)].resize((w,h),Image.LANCZOS); d=ImageDraw.Draw(im); d.rectangle((0,0,w-1,h-1),outline=K); corners(im); index(im,s,r); return im
    im=blank(w,h); p=grid(SUIT[s],{'#':c}); y0=12; y1=h-10
    if n<=10:
        if n==1: paste(im,p.resize((14,14),0),(w-14)//2,(h-14)//2+3)
        else:
            for a,b in PIPS[n]:
                q=p if b<=1.5 else p.transpose(Image.FLIP_TOP_BOTTOM); x=[w//8,(w-7)//2,w-7-w//8][a]; paste(im,q,x,round(y0+(y1-y0)*b/3))
    else:
        src=Image.open(f"{A}cards/{SN[s]}_{['Jack','Queen','King'][n-11]}.bmp").convert('RGB'); ImageDraw.Draw(src).rectangle((2,2,20,18),fill=WH); src=src.crop((6,5,66,56))
        t=src.resize((w-6,h-15),Image.LANCZOS); im.paste(t,(3,12)); ImageDraw.Draw(im).rectangle((2,11,w-3,h-3),outline=(0,0,128))
    index(im,s,r); return im
def backs(w,h,orig):
    if orig: return [fin(b.resize((w,h),Image.LANCZOS)) for b in orig['back']]
    out=[]
    def new(c): im=Image.new('RGB',(w,h),c); return im,ImageDraw.Draw(im)
    for a,b in(((0,0,168),(120,160,255)),((168,0,0),(255,150,150))):          # woven
        im,d=new(WH)
        for y in range(3,h-3):
            for x in range(3,w-3): im.putpixel((x,y),a if (x+y)%6<2 or (x-y)%6<2 else (b if (x+y)%6==4 and (x-y)%6 in(3,4) else WH))
        d.rectangle((2,2,w-3,h-3),outline=a); out.append(im)
    im,d=new((0,96,160))                                                        # fish
    fish=grid(["..###...#",".#####.##","#W#######",".#####.##","..###...#"],{'#':(255,200,0),'W':K})
    for j in range(7):
        for i in range(-1,5): f=fish if j%2 else fish.transpose(Image.FLIP_LEFT_RIGHT); paste(im,f,i*13+(6 if j%2 else 0),3+j*8)
    out.append(im)
    im,d=new((0,0,0)); rose=grid(["..##..",".#oo#.","#o##o#","#o#o#.",".#oo#.","..##g.","...ggg","..g..."],{'#':(230,40,60),'o':(255,140,150),'g':(40,170,60)})   # roses
    for j in range(8):
        for i in range(-1,6): paste(im,rose,i*10+(5 if j%2 else 0),1+j*8)
    out.append(im)
    im,d=new((130,205,255)); d.rectangle((0,h*6//10,w,h),fill=(0,90,190)); d.ellipse((w-16,5,w-6,15),fill=(255,230,0)); d.ellipse((-10,h-15,w-4,h+18),fill=(245,220,140))   # beach
    for i in range(24): d.point((w//3+i//5,h-14-i),fill=(120,70,20)); d.point((w//3+1+i//5,h-14-i),fill=(150,90,30))
    cx,cy=w//3+5,h-38
    for ex,ey in((-12,4),(-9,-5),(2,-8),(12,-4),(12,6),(-5,9)): d.line((cx,cy,cx+ex//2,cy+ey//2-2,cx+ex,cy+ey),fill=(0,140,40),width=2)
    out.append(im)
    im,d=new((16,16,72)); d.ellipse((w-17,5,w-6,16),fill=(255,255,200))                        # castle at night
    for x,y in((6,6),(14,12),(20,4),(9,19),(30,22)): d.point((x,y),fill=WH)
    g=(96,96,120); d.polygon(((0,h),(0,h-10),(w//2,h-18),(w,h-10),(w,h)),fill=(10,50,20)); d.rectangle((9,h-34,w-10,h-14),fill=g)
    for x,t in((6,42),(w-14,42),(w//2-4,50)):
        d.rectangle((x,h-t,x+7,h-14),fill=(120,120,144)); d.polygon(((x-1,h-t),(x+8,h-t),(x+3,h-t-9)),fill=(150,30,40)); d.rectangle((x+3,h-t+4,x+4,h-t+7),fill=(255,220,80))
    d.rectangle((w//2-3,h-22,w//2+2,h-14),fill=(60,30,10)); out.append(im)
    im,d=new((60,60,60)); m=w//2; d.rectangle((3,3,w-4,h-4),fill=(0,110,110)); s=(190,190,200)     # robot
    d.rectangle((m-8,9,m+7,21),fill=s); d.rectangle((m-5,12,m-3,14),fill=(255,0,0)); d.rectangle((m+2,12,m+4,14),fill=(255,0,0)); d.rectangle((m-4,17,m+3,18),fill=K); d.line((m,4,m,8),fill=s); d.point((m,3),fill=(255,255,0))
    d.rectangle((m-10,23,m+9,39),fill=s); d.rectangle((m-6,26,m+5,33),fill=(20,20,60)); d.line((m-5,31,m-2,28,m+1,31,m+4,27),fill=(0,255,0)); d.rectangle((m-14,24,m-12,36),fill=s); d.rectangle((m+11,24,m+13,36),fill=s)
    d.rectangle((m-7,40,m-3,h-7),fill=s); d.rectangle((m+2,40,m+6,h-7),fill=s); out.append(im)
    im,d=new((255,250,230))                                                     # shells
    sh=grid(["..###..",".#o#o#.","#o#o#o#","#o#o#o#",".#o#o#.","..###..","...#..."],{'#':(190,90,60),'o':(255,190,150)})
    for j in range(8):
        for i in range(-1,6): paste(im,sh,i*10+(5 if j%2 else 0),2+j*8)
    out.append(im)
    for n in(3,4,9,12): out.append(Image.open(f'{A}cards/Background_{n}.bmp').convert('RGB').resize((w,h),Image.LANCZOS))
    return [fin(b) for b in out]
def fin(im):
    im=im.copy(); d=ImageDraw.Draw(im); d.rectangle((0,0,im.width-1,im.height-1),outline=K); d.rectangle((1,1,im.width-2,im.height-2),outline=WH); corners(im); return im
def slots(w,h):
    out=[]
    for k in range(3):                       # empty place, X (no more turns), O (turn the pack over)
        im=Image.new('RGB',(w,h),GREEN); d=ImageDraw.Draw(im); d.rectangle((0,0,w-1,h-1),outline=K); corners(im); m=w//2; n=h//2; r=w//3
        if k==1: d.line((m-r,n-r,m+r,n+r),fill=(255,0,0),width=4); d.line((m+r,n-r,m-r,n+r),fill=(255,0,0),width=4)
        if k==2: d.ellipse((m-r,n-r,m+r,n+r),outline=(0,255,0),width=3)
        out.append(im)
    return out
KING=["......Y..Y..Y......","......YY.YY.YY.....","......YYYYYYYY.....","......YRYBYRYY.....","......YYYYYYYY.....",".....HFFFFFFFHH....",".....FFFFFFFFHHH...","....FKKFFKKFFHHH...","....FBWFFBWFFHHH...",
 "...FFFFFFFFFFHHH...","..FFFFFFFFFFFHHH...","...FFFFFFFFFFHHH...","....HHHHHHFFHHHH...","....HRRRRHHFHHHH...","....HHHHHHHHHHH....",".....HHHHHHHHH.....","....RRHHHHHHRRR....","...RRRRHHHRRRRRR...","..RRYRRRRRRRYRRRR..",".RRRYRRRYRRRYRRRRR."]
def kings():
    c={'Y':(255,220,0),'R':(200,0,0),'B':(0,0,200),'F':(255,200,150),'H':(140,80,20),'K':K,'W':WH}
    l=grid(KING,c); smile=grid(KING[:12]+["....HHFFFFFHHHHH...","....HRWWWRHFHHHH...","....HHRRRHHHHHH...."]+KING[15:],c); return [l,l.transpose(Image.FLIP_LEFT_RIGHT),smile]
# ---------------------------------------------------------------- Minesweeper
G=(192,192,192); DG=(128,128,128)
NC=[(0,0,255),(0,128,0),(255,0,0),(0,0,128),(128,0,0),(0,128,128),K,DG]
N16=[["..##","." "###","####","..##","..##","..##","..##","######"],["#######.","########","##...###","....###.","..####..","####....","########","########"],["#######.","########",".....###","..#####.","..#####.",".....###","########","#######."],
 ["..###.##","..###.##",".###..##",".#######","########",".....###",".....###",".....###"],["########","########","###.....","#######.","########",".....###","########","#######."],[".######.","#######.","###.....","#######.","########","###..###","########",".######."],
 ["########","########",".....###","....###.","....###.","...###..","...###..","..###..."],[".######.","########","###..###",".######.",".######.","###..###","########",".######."]]
N16[0]=["...##...","..###...",".####...","...##...","...##...","...##...",".######.",".######."]
MINE=[".......K.......",".......K.......",".....KKKKK.....","...K.KKKKK.K...","....KKKKKKK....","...KKKKKKKKK...","..KKKWWKKKKKK..","..KKKWWKKKKKK..","KKKKKKKKKKKKKKK","..KKKKKKKKKKK..","...KKKKKKKKK...","....KKKKKKK....","...K.KKKKK.K...",".....KKKKK.....",".......K......."][1:]
FLAG=["....RR..","..RRRR..",".RRRRR..","..RRRR..","....RR..",".....K..",".....K..","...KKKK.",".KKKKKKK",".KKKKKKK"]
QM=["..KKKK..",".KK..KK.",".KK..KK.","....KK..","...KK...","...KK...","........","...KK...","...KK..."]
MINE8=["....K....",".K.KKK.K.","..KKKKK..",".KKWKKKK.","KKKKKKKKK",".KKKKKKK.","..KKKKK..",".K.KKK.K.","....K...."]
FLAG8=["...RR.","..RRR.",".RRRR.","...RR.","....K.","..KKK.",".KKKKK"]
QM8=[".KKK.","K...K","...K.","..K..",".....","..K.."]
def tiles(s):
    """0-8 open with that number, 9 closed, 10 flag, 11 question, 12 mine, 13 the mine that blew up, 14 wrong flag, 15 pressed question"""
    def openc(bg=G): im=Image.new('RGB',(s,s),bg); d=ImageDraw.Draw(im); d.line((0,0,s-1,0),fill=DG); d.line((0,0,0,s-1),fill=DG); return im
    def closed():
        im=Image.new('RGB',(s,s),G)
        for k in range(2 if s>=14 else 1):
            d=ImageDraw.Draw(im); d.line((k,s-1-k,s-1-k,s-1-k),fill=DG); d.line((s-1-k,k,s-1-k,s-1-k),fill=DG); d.line((k,k,s-2-k,k),fill=WH); d.line((k,k,k,s-2-k),fill=WH)
        return im
    big=s>=14; c={'K':K,'R':(255,0,0),'W':WH}; mid=lambda im,g:(paste(im,g,(s-g.width+1)//2,(s-g.height+1)//2),im)[1]
    out=[openc()]
    for n in range(8): out.append(mid(openc(),grid(N16[n] if big else RANK[str(n+1)] if n else ["..#..",".##..","..#..","..#..","..#..","..#..",".###."],{'#':NC[n]})))
    m=grid(MINE if big else MINE8,c); f=grid(FLAG if big else FLAG8,c); q=grid(QM if big else QM8,c)
    if big: m=m.crop((1,0,14,13))
    x=mid(openc(),m); d=ImageDraw.Draw(x); d.line((2,2,s-2,s-2),fill=(255,0,0),width=2 if big else 1); d.line((s-2,2,2,s-2),fill=(255,0,0),width=2 if big else 1)
    return out+[closed(),mid(closed(),f),mid(closed(),q),mid(openc(),m),mid(openc((255,0,0)),m),x,mid(openc(),q)]
def faces():
    """0 smile, 1 oh, 2 dead, 3 sunglasses, 4 flag button"""
    out=[]
    for k in range(5):
        im=Image.new('RGB',(17,17),T); d=ImageDraw.Draw(im)
        if k==4: paste(im,grid(FLAG,{'K':K,'R':(255,0,0)}),4,4); out.append(im); continue
        d.ellipse((0,0,16,16),fill=(255,255,0),outline=K); P=lambda *p:[im.putpixel(q,K) for q in p]
        if k in(0,1): P((5,5),(6,5),(5,6),(6,6),(10,5),(11,5),(10,6),(11,6))
        if k in(0,3): P((4,10),(5,11),(6,12),(7,12),(8,12),(9,12),(10,12),(11,11),(12,10))
        if k==1: d.ellipse((6,9,10,13),outline=K)
        if k==2:
            for x in(4,10): P((x,4),(x+2,4),(x+1,5),(x,6),(x+2,6))
            P((4,13),(5,12),(6,11),(7,11),(8,11),(9,11),(10,11),(11,12),(12,13))
        if k==3: d.rectangle((3,5,7,7),fill=K); d.rectangle((9,5,13,7),fill=K); d.line((2,5,14,5),fill=K); P((1,6),(15,6),(1,7),(15,7))
        out.append(im)
    return out
def leds():
    seg=["abcdef","bc","abged","abgcd","fgbc","afgcd","afgedc","abc","abcdefg","abcdfg","g",""]; out=[]
    for s in seg:
        im=Image.new('RGB',(13,23),K); d=ImageDraw.Draw(im)
        for k in"abcdefg":
            c=(255,0,0) if k in s else (80,0,0)
            for i in range(3):
                l={'a':(2+i,1+i,10-i,1+i),'d':(2+i,21-i,10-i,21-i),'f':(1+i,2+i,1+i,10-i),'e':(1+i,12+i,1+i,20-i),'b':(11-i,2+i,11-i,10-i),'c':(11-i,12+i,11-i,20-i),'g':(2+(i!=1),10+i,10-(i!=1),10+i)}[k]
                if k in s: d.line(l,fill=c)
                else:
                    for x in range(l[0],l[2]+1):
                        for y in range(l[1],l[3]+1):
                            if (x+y)&1: im.putpixel((x,y),c)
        out.append(im)
    return out
# ---------------------------------------------------------------- program icons
def icons():
    r={}
    def cards2(sz,a,b):
        im=Image.new('RGB',(sz,sz),T); f=[front(s,n,41,56,None) for s,n in(a,b)]
        if sz==32: # small cards drawn for the size
            d=ImageDraw.Draw(im)
            for (s,n),x,y in((a,2,1),(b,11,6)):
                c=RED if s in'DH' else K; q=Image.new('RGB',(19,25),WH); e=ImageDraw.Draw(q); e.rectangle((0,0,18,24),outline=K)
                for p in((0,0),(18,0),(0,24),(18,24)): q.putpixel(p,T)
                paste(q,grid(RANK[RANKS[n-1]],{'#':c}),2,2); g=grid(SUIT[s],{'#':c}); paste(q,g,9,2) if n>1 else 0; paste(q,g.resize((11,11),Image.NEAREST),4,11); paste(im,q,x,y)
        else:
            for (s,n),x,y in((a,1,0),(b,6,4)):
                c=RED if s in'DH' else K; q=Image.new('RGB',(10,12),WH); ImageDraw.Draw(q).rectangle((0,0,9,11),outline=K); paste(q,grid(SUIT[s],{'#':c}),2,3); paste(im,q,x,y)
        return im
    r['Solitaire']=[cards2(z,('S',1),('H',1)) for z in(16,32)]
    def fc(z):
        im=Image.new('RGB',(z,z),T); k=grid(KING,{'Y':(255,220,0),'R':(200,0,0),'B':(0,0,200),'F':(255,200,150),'H':(140,80,20),'K':K,'W':WH})
        d=ImageDraw.Draw(im)
        if z==32: d.rectangle((3,1,28,30),fill=WH,outline=K); paste(im,k,6,9); paste(im,grid(RANK['K'],{'#':RED}),5,3); paste(im,grid(SUIT['H'],{'#':RED}),19,3)
        else: d.rectangle((1,0,14,15),fill=WH,outline=K); paste(im,k.resize((14,14),Image.NEAREST),1,1)
        return im
    r['FreeCell']=[fc(16),fc(32)]
    def mn(z):
        im=Image.new('RGB',(z,z),T); m=grid(MINE,{'K':K,'W':WH}).crop((0,0,15,14))
        if z==16:
            im=Image.new('RGB',(16,16),G); d=ImageDraw.Draw(im); d.line((0,15,15,15),fill=DG); d.line((15,0,15,15),fill=DG); d.line((0,0,14,0),fill=WH); d.line((0,0,0,14),fill=WH); paste(im,m.crop((1,0,14,13)),1,1); return im
        d=ImageDraw.Draw(im)
        for a,b in((0,0),(1,1)): d.line((15+a,1,15+a,30),fill=K); d.line((1,15+b,30,15+b),fill=K)
        d.line((5,5,26,26),fill=K,width=3); d.line((26,5,5,26),fill=K,width=3); d.ellipse((5,5,26,26),fill=(40,40,40),outline=K); d.ellipse((9,9,15,15),fill=DG); d.ellipse((10,10,13,13),fill=WH); return im
    r['Minesweeper']=[mn(16),mn(32)]; return r
# ---------------------------------------------------------------- your own Windows XP files
def originals(d):
    if not d: return None
    f={k.lower():os.path.join(d,k) for k in os.listdir(d)}; o={'icon':{},'snd':{}}
    c=pe.bitmaps(f['cards.dll']); o['card']={(s,n):c[i*13+n] for i,s in enumerate('CDHS') for n in range(1,14)}
    o['back']=[c[i] for i in range(54,66) if i in c]
    for n,x in(('Solitaire','sol.exe'),('FreeCell','freecell.exe'),('Minesweeper','winmine.exe')):
        if x in f: o['icon'][n]=pe.icons(f[x])
    if 'winmine.exe' in f: o['snd']=pe.waves(f['winmine.exe'])
    return o
# ---------------------------------------------------------------- C output
def wav(data):
    w=wave.open(io.BytesIO(data)); n,sw,rate=w.getnchannels(),w.getsampwidth(),w.getframerate(); b=w.readframes(w.getnframes())
    v=[x*256 for x in(y-128 for y in b)] if sw==1 else list(array.array('h',b)); v=[sum(v[i:i+n])//n for i in range(0,len(v)-n+1,n)]
    if rate==44100: v=[(v[i]+v[i+1])//2 for i in range(0,len(v)-1,2)]
    elif rate!=22050: v=[v[int(i*rate/22050)] for i in range(int(len(v)*22050/rate))]
    pk=max(map(abs,v)) or 1; g=min(24000/pk,4); v=[int(x*g) for x in v]; m=min(200,len(v)); 
    for i in range(m): v[-1-i]=v[-1-i]*i//m      # no click at the end
    return v
def emit(path,groups,sounds=()):
    ims=[i for _,l in groups for i in l]; big=Image.new('RGB',(sum(i.width for i in ims),max(i.height for i in ims)),K); x=0
    for i in ims:
        q=i.copy(); px=q.load()
        for b in range(q.height):
            for a in range(q.width):
                if px[a,b]==T: px[a,b]=K
        big.paste(q,(x,0)); x+=i.width
    fixed=[K,WH,RED,GREEN,G,DG,(255,0,0),(255,255,0),(0,255,0),(0,0,128)]
    cols=big.getcolors(1<<20)
    if len(cols)>255: pq=big.quantize(255-len(fixed),method=Image.MEDIANCUT); p=pq.getpalette()[:(255-len(fixed))*3]; pal=fixed+[tuple(p[i:i+3]) for i in range(0,len(p),3)]
    else: pal=[c for _,c in cols]
    cache={}
    def near(c):
        if c not in cache: cache[c]=1+min(range(len(pal)),key=lambda k:sum((a-b)**2 for a,b in zip(pal[k],c)))
        return cache[c]
    o=['#include "g.h"','const u16 pal[256]={0,'+','.join(str((r>>3)<<11|(g>>2)<<5|b>>3) for r,g,b in pal)+'};']
    for n,l in groups:
        for k,i in enumerate(l): o.append(f'static const u8 {n}_{k}[]={{'+','.join('0' if p==T else str(near(p)) for p in i.getdata())+'};')
        o.append(f'const Img {n}[]={{'+','.join(f'{{{i.width},{i.height},{n}_{k}}}' for k,i in enumerate(l))+f'}}; const int n_{n}={len(l)};')
    if sounds:
        for k,v in enumerate(sounds): o.append(f'static const short snd_{k}[]={{'+','.join(map(str,v))+'};')
        o.append('const Snd snds[]={'+','.join(f'{{{len(v)},snd_{k}}}' for k,v in enumerate(sounds))+'};')
    open(path,'w').write('\n'.join(o)+'\n')
def font(path):
    o=['#include "g.h"']
    for k,f in enumerate(('tahoma','tahomabd')):
        F=ImageFont.truetype(A+f'fonts/{f}.ttf',11); w=[];r=[]
        for c in range(32,127):
            adv=max(2,round(F.getlength(chr(c)))); im=Image.new('1',(16,13)); ImageDraw.Draw(im).text((0,0),chr(c),font=F,fill=1); w.append(adv); r+=[sum(im.getpixel((x,y))!=0 and 1<<x for x in range(16)) for y in range(13)]
        o.append(f'static const u8 w{k}[]={{{",".join(map(str,w))}}}; static const u16 r{k}[]={{{",".join(map(str,r))}}};')
    o.append('const u8*const fontw[2]={w0,w1}; const u16*const fontr[2]={r0,r1};'); open(path,'w').write('\n'.join(o)+'\n')
def main(out,orig=None):
    os.makedirs(out,exist_ok=True); o=originals(orig); ic=icons()
    if o: ic.update(o['icon'])
    cs=lambda w,h:[front(s,n,w,h,o) for n in range(1,14) for s in 'CDHS']
    small=lambda n:('a_icon',ic[n][:1]) ; big=lambda n:('a_icon32',ic[n][1:2])
    emit(out+'/d_solitaire.c',[('a_card',cs(41,56)),('a_back',backs(41,56,o)),('a_slot',slots(41,56)),small('Solitaire'),big('Solitaire')])
    emit(out+'/d_freecell.c',[('a_card',cs(36,50)),('a_king',kings()),small('FreeCell'),big('FreeCell')])
    R=lambda n:open(A+f'sounds/{n}.wav','rb').read(); s=o['snd'] if o else {}
    snd=[R('box'),R('flag'),R('question'),s.get(434,R('explode')),s.get(433,R('win'))]
    emit(out+'/d_minesweeper.c',[('a_t16',tiles(16)),('a_t10',tiles(10)),('a_face',faces()),('a_led',leds()),small('Minesweeper'),big('Minesweeper')],[wav(b) for b in snd])
    font(out+'/d_font.c'); return ic
if __name__=='__main__':
    ic=main(*sys.argv[1:])
