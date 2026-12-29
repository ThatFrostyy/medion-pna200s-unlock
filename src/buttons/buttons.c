typedef unsigned short W; typedef unsigned int U; typedef unsigned char B; typedef void*H; typedef int I;
typedef struct{I l,t,r,b;}R; typedef struct{H h;U m,w,l,t;I x,y;}MSG; typedef struct{H dc;I er;R p;I a,b;B r[32];}PS;
typedef struct{U st;U(*fn)(H,U,U,U);I a,b;H in,ic,cu,bg;const W*mn;const W*cl;}WC;
int RegisterClassW(WC*); H CreateWindowExW(U,const W*,const W*,U,I,I,I,I,H,H,H,void*); I GetMessageW(MSG*,H,U,U); I DispatchMessageW(MSG*);
U DefWindowProcW(H,U,U,U); H BeginPaint(H,PS*); I EndPaint(H,PS*); I FillRect(H,R*,H); I DrawTextW(H,const W*,I,R*,U); I DrawEdge(H,R*,U,U);
I InvalidateRect(H,R*,I); void PostQuitMessage(I); I SetForegroundWindow(H); void ExitThread(U); H CreateSolidBrush(U); I SetBkMode(H,I); U SetTextColor(H,U);
I DestroyWindow(H); I MessageBoxW(H,const W*,const W*,U); I ShowWindow(H,I); H FindWindowW(const W*,const W*); I PostMessageW(H,U,U,U);
B*VirtualAlloc(void*,U,U,U); I VirtualCopy(void*,void*,U,U); I VirtualFree(void*,U,U); void Sleep(U);
H CreateThread(void*,U,U(*)(void*),void*,U,U*); I SetThreadPriority(H,I); void keybd_event(B,B,U,U);
U CreateFileW(const W*,U,U,void*,U,U,H); I ReadFile(U,void*,U,U*,void*); I WriteFile(U,const void*,U,U*,void*); I CloseHandle(U);

#define N 8     /* the 8 side buttons; D-pad and its middle press are never touched */
static const B orig[13]={0xc6,0x75,0x76,0xc3,0xc4,0xc2,0xc5,0xc1,0x86,0x26,0x28,0x25,0x27};
static const B sigEnd[6]={'K',0,'E',0,'Y',0};
static const W kFile[]=L"\\My Flash Disk\\buttons.dat", kClass[]=L"MedionButtons2";
typedef struct{const W*n;B v,rep;}J;
static const J jobs[16]={{L"Enter",13,0},{L"Esc",27,0},{L"Tab",9,0},{L"Start",0x5b,0},{L"Page Up",0x21,1},{L"Page Dn",0x22,1},{L"Space",32,0},{L"Ctrl",0x11,0},
 {L"Alt",0x12,0},{L"Shift",0x10,0},{L"Bksp",8,1},{L"Delete",0x2e,1},{L"Home",0x24,0},{L"End",0x23,0},{L"F1",0x70,0},{L"Original",0,0}};
static const W*const bot[3]={L"SAVE + USE",L"Undo all",L"Turn off"};
static B map[N];                    /* 0 = original */
static B down[N],armed[N],cnt[N];   /* poll thread state */
static volatile I sel=-1,edit=1,stop=0,stopped=0;
static volatile B*tab; static volatile U*gpio; static H win,bGrey,bBlue,bWhite,bGreen,bChip;

static I jobOf(B v){ I k; for(k=0;k<15;k++) if(jobs[k].v==v) return k; return 15; }
static U pressed(void){ /* active low: B10,B8,B7 then F2..F6, same order as the driver */
  U b=~gpio[0x14>>2],f=~gpio[0x54>>2]; return (b>>10&1)|(b>>8&1)<<1|(b>>7&1)<<2|(f>>2&31)<<3; }
static void settle(void){ volatile B*p=VirtualAlloc(0,0x10000,0x1000,4); I i,j; if(!p)return;
  for(j=0;j<3;j++) for(i=0;i<0x10000;i+=32) (void)p[i];
  VirtualFree((void*)p,0,0x8000); }
static void table(I on){ /* F6/F7 are muted while remapped; everything else keeps its harmless factory code */
  I i; for(i=0;i<9;i++) tab[i]=(on&&(i==1||i==2)&&map[i])?0xc6:orig[i]; settle(); }
static B*phys(U a){ B*p=VirtualAlloc(0,0x1000,0x2000,1); return p&&VirtualCopy(p,(void*)(a>>8),0x1000,4|0x200|0x400)?p:0; }
static I open(void){
  B*p=phys(0x30083000u); I i; if(!p) return 0; tab=p+0x27c;
  if(tab[-4]!=0x10||tab[-3]||tab[-2]||tab[-1]) return 0;
  for(i=9;i<13;i++) if(tab[i]!=orig[i]) return 0;
  for(i=0;i<6;i++) if(tab[0x20+i]!=sigEnd[i]) return 0;
  gpio=(volatile U*)phys(0x56000000u); return gpio!=0; }
static void rel(I i){ if(down[i]){ keybd_event(down[i],0,2,0); down[i]=0; } }
static U poll(void*x){
  I i; U p; (void)x; SetThreadPriority((H)0x41,1);
  for(;;){
    Sleep(20); p=stop?0:pressed();
    for(i=0;i<N;i++){
      if(!(p>>i&1)){ rel(i); armed[i]=1; continue; }
      if(!armed[i]) continue;               /* must be seen released first */
      if(edit){ rel(i); armed[i]=0; sel=i; InvalidateRect(win,0,0); continue; }
      if(!map[i]) continue;
      if(!down[i]){ down[i]=map[i]; cnt[i]=0; keybd_event(down[i],0,0,0); }
      else if(jobs[jobOf(down[i])].rep&&++cnt[i]>=25){ cnt[i]=20; keybd_event(down[i],0,0,0); } }
    if(stop){ stopped=1; ExitThread(0); } } }
static void load(void){
  B b[16]; U n=0,h; I i; h=CreateFileW(kFile,0x80000000u,3,0,3,0x80,0); if(h==0xffffffffu) return;
  if(!ReadFile(h,b,4+N,&n,0)) n=0;
  CloseHandle(h);
  if(n!=4+N||b[0]!='B'||b[1]!='T'||b[2]!='N'||b[3]!='2') return;
  for(i=0;i<N;i++) if(b[4+i]&&jobOf(b[4+i])==15) return;
  for(i=0;i<N;i++) map[i]=b[4+i]; }
static I store(void){
  B b[16]; U n=0,h; I i; b[0]='B';b[1]='T';b[2]='N';b[3]='2'; for(i=0;i<N;i++) b[4+i]=map[i];
  h=CreateFileW(kFile,0x40000000u,0,0,2,0x80,0); if(h==0xffffffffu) return 0;
  i=WriteFile(h,b,4+N,&n,0)&&n==4+N; CloseHandle(h); return i; }
static void box(R*r,I l,I t,I w,I h){ r->l=l;r->t=t;r->r=l+w;r->b=t+h; }
static void chip(I i,R*r){ box(r,2+(i&3)*79,24+(i>>2)*25,77,23); }
static void cell(I i,R*r){ box(r,2+(i&3)*79,80+(i>>2)*28,77,26); }
static void bcell(I i,R*r){ if(i==0)box(r,2,198,118,39); else if(i==1)box(r,123,198,96,39); else box(r,222,198,95,39); }
static I in(R*r,I x,I y){ return x>=r->l&&x<r->r&&y>=r->t&&y<r->b; }
static void btn(H dc,R*r,const W*t,H bg,U col){ FillRect(dc,r,bg); DrawEdge(dc,r,5,15); SetTextColor(dc,col); DrawTextW(dc,t,-1,r,0x25); }
static void paint(H w){
  PS ps; R r; I i,s=sel; W t[24]; H dc=BeginPaint(w,&ps);
  box(&r,0,0,320,240); FillRect(dc,&r,bWhite); SetBkMode(dc,1);
  r.b=22; SetTextColor(dc,0); DrawTextW(dc,s<0?L"Press a side button, then tap its job":L"Now tap a job for the blue one",-1,&r,0x25);
  for(i=0;i<N;i++){ const W*n=jobs[jobOf(map[i])].n; I k=3; t[0]=(W)('1'+i);t[1]=':';t[2]=' '; while(*n) t[k++]=*n++; t[k]=0;
    chip(i,&r); btn(dc,&r,t,i==s?bBlue:bChip,i==s?0xffffff:0); }
  for(i=0;i<16;i++){ cell(i,&r); btn(dc,&r,jobs[i].n,s>=0&&jobOf(map[s])==i?bGreen:bGrey,0); }
  for(i=0;i<3;i++){ bcell(i,&r); btn(dc,&r,bot[i],i?bGrey:bBlue,i?0:0xffffff); }
  EndPaint(w,&ps); }
static U proc(H w,U m,U wp,U lp){
  R r; I i,x,y;
  switch(m){
  case 0x0f: paint(w); return 0;
  case 0x14: return 1;
  case 0x8001: edit=1; sel=-1; ShowWindow(w,5); SetForegroundWindow(w); InvalidateRect(w,0,0); return 0;
  case 0x201:
    x=(short)(lp&0xffff); y=(short)(lp>>16);
    for(i=0;i<N;i++){ chip(i,&r); if(in(&r,x,y)) sel=i; }
    if(sel>=0) for(i=0;i<16;i++){ cell(i,&r); if(in(&r,x,y)) map[sel]=jobs[i].v; }
    bcell(1,&r); if(in(&r,x,y)) for(i=0;i<N;i++) map[i]=0;
    InvalidateRect(w,0,0);
    bcell(0,&r); if(in(&r,x,y)){
      if(!store()) MessageBoxW(w,L"The buttons work now, but the layout could not be saved.",L"Buttons",0);
      table(1); ShowWindow(w,0); edit=0; return 0; }
    bcell(2,&r); if(in(&r,x,y)) DestroyWindow(w);
    return 0;
  case 0x10: DestroyWindow(w); return 0;
  case 2: stop=1; for(i=0;i<50&&!stopped;i++) Sleep(20);
    table(0); PostQuitMessage(0); return 0;
  }
  return DefWindowProcW(w,m,wp,lp); }
void start(H inst,H prev,const W*cmd){
  WC c; MSG m; H w; I quiet=0; (void)prev;
  w=FindWindowW(kClass,0); if(w){ PostMessageW(w,0x8001,0,0); ExitThread(0); }
  if(cmd) for(;*cmd;cmd++) if(cmd[0]=='/'&&cmd[1]=='a') quiet=1;
  if(!open()){ if(!quiet) MessageBoxW(0,L"Could not reach the buttons. Nothing was changed.",L"Buttons",0); ExitThread(0); }
  keybd_event(0x12,0,2,0); keybd_event(0x11,0,2,0); keybd_event(0x10,0,2,0);  /* free anything stuck */
  load(); table(quiet); edit=!quiet;
  bGrey=CreateSolidBrush(0xc8d0d4); bBlue=CreateSolidBrush(0x803000); bWhite=CreateSolidBrush(0xffffff); bGreen=CreateSolidBrush(0x80e080); bChip=CreateSolidBrush(0xf8e8d8);
  c.st=0;c.fn=proc;c.a=c.b=0;c.in=inst;c.ic=c.cu=c.bg=0;c.mn=0;c.cl=kClass; RegisterClassW(&c);
  win=w=CreateWindowExW(8,kClass,L"Buttons",quiet?0x80000000u:0x90000000u,0,0,320,240,0,0,inst,0);
  if(!w){ table(0); ExitThread(0); }
  if(!quiet) SetForegroundWindow(w);
  CreateThread(0,0,poll,0,0,0);
  while(GetMessageW(&m,0,0,0)>0) DispatchMessageW(&m);
  ExitThread(0); for(;;); }
