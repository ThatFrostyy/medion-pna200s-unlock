/* The Windows CE side: window, pen and buttons, saving, sound. No Microsoft SDK is needed. */
#include "g.h"
typedef u16 W; typedef void*H;
typedef struct{H h;U m,w,l,t;I x,y;}MSG; typedef struct{U st;U(*fn)(H,U,U,U);I a,b;H in,ic,cu,bg;const W*mn;const W*cl;}WC; typedef struct{U size;I w,h;W planes,bits;U comp,isz;I xp,yp;U used,imp,mask[3];}BMI; typedef struct{H dc;I e;I r[4];I a,b;u8 x[32];}PS;
int RegisterClassW(WC*); H CreateWindowExW(U,const W*,const W*,U,I,I,I,I,H,H,H,void*); I PeekMessageW(MSG*,H,U,U,U); I GetMessageW(MSG*,H,U,U); I TranslateMessage(MSG*); I DispatchMessageW(MSG*); U DefWindowProcW(H,U,U,U); H BeginPaint(H,PS*); I EndPaint(H,PS*); I SetForegroundWindow(H); I ShowWindow(H,I); I DestroyWindow(H); H SetCapture(H); I ReleaseCapture(void); H FindWindowW(const W*,const W*); U SetTimer(H,U,U,void*); H LoadIconW(H,const W*); U SendMessageW(H,U,U,U); U GetMessagePos(void); I SetWindowPos(H,H,I,I,I,I,U);
H GetDC(H); I ReleaseDC(H,H); H CreateCompatibleDC(H); H CreateDIBSection(H,BMI*,U,void**,H,U); H SelectObject(H,H); I BitBlt(H,I,I,I,I,H,I,I,U); U GetTickCount(void); void GetLocalTime(W*); void Sleep(U); void ExitThread(U); H CreateThread(void*,U,U(*)(void*),void*,U,U*); I SetThreadPriority(H,I); H CreateEventW(void*,I,I,const W*); U WaitForSingleObject(H,U); I EventModify(H,U); void SystemIdleTimerReset(void); I MessageBoxW(H,const W*,const W*,U);
U waveOutOpen(H*,U,const void*,U,U,U); U waveOutPrepareHeader(H,void*,U); U waveOutWrite(H,void*,U); U waveOutReset(H); U waveOutClose(H); U waveOutUnprepareHeader(H,void*,U); H CreateFileW(const W*,U,U,void*,U,U,H); I ReadFile(H,void*,U,U*,void*); I WriteFile(H,const void*,U,U*,void*); I CloseHandle(H);
/* ARMv4 has no divide instruction and there is no C library here */
unsigned long long __aeabi_uidivmod(U n,U d){ U q=0,b=1; if(!d) return 0; while(d<n&&!(d>>31)){ d<<=1;b<<=1; } while(b){ if(n>=d){ n-=d;q|=b; } d>>=1;b>>=1; } return (unsigned long long)n<<32|q; }
U __aeabi_uidiv(U n,U d){ return (U)__aeabi_uidivmod(n,d); }
unsigned long long __aeabi_idivmod(I n,I d){ U a=n<0?-(U)n:(U)n,b=d<0?-(U)d:(U)d; unsigned long long r=__aeabi_uidivmod(a,b); U q=(U)r,m=(U)(r>>32); if((n^d)<0)q=-q; if(n<0)m=-m; return (unsigned long long)m<<32|q; }
I __aeabi_idiv(I n,I d){ return (I)__aeabi_idivmod(n,d); }
void*memcpy(void*d,const void*s,U n){ volatile u8*a=d; const u8*b=s; while(n--) *a++=*b++; return d; }
void*memset(void*d,int c,U n){ volatile u8*a=d; while(n--) *a++=(u8)c; return d; }
void __aeabi_memcpy(void*d,const void*s,U n){ memcpy(d,s,n); } void __aeabi_memcpy4(void*d,const void*s,U n){ volatile U*a=d; const U*b=s; for(;n>=4;n-=4) *a++=*b++; memcpy((void*)a,b,n); } void __aeabi_memcpy8(void*d,const void*s,U n){ __aeabi_memcpy4(d,s,n); }
void __aeabi_memset(void*d,U n,int c){ memset(d,c,n); } void __aeabi_memset4(void*d,U n,int c){ memset(d,c,n); } void __aeabi_memset8(void*d,U n,int c){ memset(d,c,n); } void __aeabi_memclr(void*d,U n){ memset(d,0,n); } void __aeabi_memclr4(void*d,U n){ memset(d,0,n); } void __aeabi_memclr8(void*d,U n){ memset(d,0,n); }
static H win,mem; static I dirty=1,over,down,active=1; static U seed,input;
U now(void){ return GetTickCount(); }
U rnd(void){ seed=seed*1664525u+1013904223u; return (seed>>16)&0x7fff; }
void quit(void){ over=1; } void redraw(void){ dirty=1; } void minimize(void){ ShowWindow(win,6); }
/* Two files used in turn, so a flat battery in the middle of saving can only spoil the newer one */
static W path[64]; static U seq; typedef struct{ U magic,seq,n,sum; }Hd;
static void mkpath(const W*name,I k){ const W*d=L"\\My Flash Disk\\"; I i=0,j; for(;d[i];i++) path[i]=d[i]; for(j=0;name[j];j++) path[i++]=name[j]; path[i++]=(W)('0'+k); path[i++]='.'; path[i++]='d'; path[i++]='a'; path[i++]='t'; path[i]=0; }
static U sum(const void*p,U n,U s){ const u8*b=p; while(n--) s=s*31+*b++; return s; }
I load(const W*name,void*p,U n){ static u8 t[1024]; I k,ok=0; for(k=0;k<2;k++){ Hd h; U r=0; H f; mkpath(name,k); f=CreateFileW(path,0x80000000u,1,0,3,0x80,0); if(f==(H)-1) continue; if(ReadFile(f,&h,sizeof h,&r,0)&&r==sizeof h&&h.magic==0x314D4147&&h.n==n&&n<=sizeof t&&ReadFile(f,t,n,&r,0)&&r==n&&sum(t,n,h.seq)==h.sum&&(!ok||h.seq>seq)){ memcpy(p,t,n); seq=h.seq; ok=1; } CloseHandle(f); } return ok; }
void save(const W*name,void*p,U n){ static u8 t[1040]; Hd h; U r=0; H f; if(n>1024) return; h.magic=0x314D4147; h.seq=++seq; h.n=n; h.sum=sum(p,n,seq); memcpy(t,&h,sizeof h); memcpy(t+sizeof h,p,n); mkpath(name,(I)(seq&1)); f=CreateFileW(path,0x40000000u,0,0,2,0x80,0); if(f==(H)-1) return; WriteFile(f,t,n+sizeof h,&r,0); CloseHandle(f); }
/* ---- sound: a small mixer. Every sound plays to its end, also when another starts or the game is closed. */
I sound_on=1; const Snd*sound_bank; typedef struct{void*d;U len,rec,user;volatile U flags;U loops;void*next;U res;}WH;
#define NB 6
#define NS 1024
static volatile struct{ I s,p; }v[6]; static volatile I aLive,aStop,aQuiet=1; static short pcm[NB][NS]; static WH wh[NB]; static H aEv;
static I mix(short*o){ I i,k,any=0; for(i=0;i<NS;i++) o[i]=0; for(k=0;k<6;k++) if(v[k].s){ const Snd*s=sound_bank+v[k].s-1; I p=v[k].p,n=s->n-p; any=1; if(n>NS) n=NS; for(i=0;i<n;i++){ I a=o[i]+s->d[p+i]; o[i]=(short)(a>32767?32767:a<-32768?-32768:a); } if(p+n>=s->n) v[k].s=0; else v[k].p=p+n; } return any; }
static U audio(void*x){ static const struct{W tag,ch;U rate,bps;W al,bits,cb;}f={1,1,22050,44100,2,16,0}; H o=0; I i,used,tail,idle,stuck; (void)x; SetThreadPriority((H)0x41,0);
  while(!aStop){ for(i=0;i<6&&!v[i].s;i++){} if(i==6){ aQuiet=1; WaitForSingleObject(aEv,500); continue; }
    if(waveOutOpen(&o,0xffffffffu,&f,(U)(unsigned long)aEv,0,0x50000)){ for(i=0;i<6;i++) v[i].s=0; aQuiet=1; Sleep(200); continue; }
    for(i=0;i<NB;i++){ wh[i].d=pcm[i]; wh[i].len=NS*2; wh[i].flags=0; waveOutPrepareHeader(o,&wh[i],sizeof(WH)); } used=tail=idle=stuck=0;
    for(;;){ while(used&&(wh[tail].flags&1)){ used--; tail=(tail+1)%NB; stuck=0; }
      while(used<NB&&idle<40){ i=(tail+used)%NB; if(mix(pcm[i])) idle=0; else idle++; wh[i].flags&=~1u; if(waveOutWrite(o,&wh[i],sizeof(WH))) break; used++; if(aStop&&idle) idle=40; }
      if(!used) break; if(idle>NB) aQuiet=1; if(++stuck>60) break; WaitForSingleObject(aEv,50); }     /* stuck: the device was in standby */
    waveOutReset(o); for(i=0;i<NB;i++) waveOutUnprepareHeader(o,&wh[i],sizeof(WH)); waveOutClose(o); }
  aLive=0; ExitThread(0); return 0; }
void play(I s){ I k; if(!sound_on||!sound_bank) return; if(!aEv){ aEv=CreateEventW(0,0,0,0); aLive=1; if(!aEv||!CreateThread(0,0,audio,0,0,0)){ aLive=0; sound_on=0; return; } } for(k=0;k<6;k++) if(!v[k].s){ v[k].p=0; aQuiet=0; v[k].s=s+1; break; } EventModify(aEv,3); }
/* ---- window */
static void show(H dc){ BitBlt(dc,0,0,SW,SH,mem,0,0,0x00CC0020); }
static void paint(void){ dirty=0; noclip(); g_draw(); ui_draw(); }
static I keyOf(U k){ switch(k){ case 0x25:return K_L;case 0x26:return K_U;case 0x27:return K_R;case 0x28:return K_D;case 13:case 0x86:return K_OK;case 27:return K_ESC;case 0x12:case 0x79:return K_ALT;case 32:case 9:case 0x11:return K_CHAR+' ';case 0x71:return K_NEW;case 8:return K_DEL; } if((k>='0'&&k<='9')||(k>='A'&&k<='Z')) return K_CHAR+(I)k; return 0; }
/* dragging the window by its title bar. Screen positions, because the window moves under the pen */
static I moving,wx,wy,px,py;
static void place(I x,I y){ if(x<60-SW) x=60-SW; if(x>SW-60) x=SW-60; if(y<0) y=0; if(y>SH-44) y=SH-44; if(x!=wx||y!=wy){ wx=x; wy=y; SetWindowPos(win,0,x,y,0,0,0x15); } }
static void drag(void){ U p=GetMessagePos(); place(wx+(short)p-px,wy+(short)(p>>16)-py); px=(short)p; py=(short)(p>>16); }
static U proc(H w,U m,U wp,U lp){ PS ps; H dc; I x=(short)(lp&0xffff),y=(short)(lp>>16),k; static U okT; static U okV;
  switch(m){
  case 0x201:case 0x203: input=now(); if(!active){ active=1; SetForegroundWindow(w); } SetCapture(w); down=1; if(!busy()&&ui_title(x,y)){ U p=GetMessagePos(); px=(short)p; py=(short)(p>>16); moving=1; return 0; } if(!ui_down(x,y)) g_down(x,y); return 0;
  case 0x200: if(moving) drag(); else if(down){ if(!ui_move(x,y)) g_move(x,y); } return 0;
  case 0x202: if(moving){ drag(); moving=down=0; ReleaseCapture(); if(wx>-10&&wx<10&&wy<10) place(0,0); return 0; } if(down)   /* close to the full screen: exactly full screen */
   { down=0; ReleaseCapture(); input=now(); if(!ui_up(x,y)) g_up(x,y); } return 0;
  case 0x100:case 0x104: input=now(); k=keyOf(wp); if(!k) break; if(k==K_OK){ if(wp!=okV&&input-okT<150) return 0; okV=wp; okT=input; if(lp&0x40000000) return 0; } if(!ui_key(k)) g_key(k); return 0;   /* the D-pad may send two codes for one press */
  case 0x101:case 0x105: if(keyOf(wp)) return 0; break;
  case 0x08: active=0; if(moving){ moving=down=0; ReleaseCapture(); } if(down){ down=0; ReleaseCapture(); g_up(-1,-1); } return 0;
  case 0x07: active=1; redraw(); return 0;
  case 0x0f: if(dirty) paint(); dc=BeginPaint(w,&ps); show(dc); EndPaint(w,&ps); return 0;
  case 0x14: return 1; case 0x113: return 0;
  case 0x10: quit(); return 0; }
  return DefWindowProcW(w,m,wp,lp); }
void start(H inst){ WC c; MSG m; static BMI bi; H dc,bmp,ic; void*bits=0; I n,anim=0; U last=0; static W t[8];
  if((win=FindWindowW(g_wname,0))!=0){ SetForegroundWindow((H)((U)win|1)); ExitThread(0); }
  ic=LoadIconW(inst,(const W*)1); c.st=0;c.fn=proc;c.a=c.b=0;c.in=inst;c.ic=ic;c.cu=c.bg=0;c.mn=0;c.cl=g_wname; RegisterClassW(&c);
  bi.size=40;bi.w=SW;bi.h=-SH;bi.planes=1;bi.bits=16;bi.comp=3;bi.isz=SW*SH*2;bi.mask[0]=0xF800;bi.mask[1]=0x7E0;bi.mask[2]=0x1F;
  dc=GetDC(0); mem=CreateCompatibleDC(dc); bmp=CreateDIBSection(dc,&bi,0,&bits,0,0); ReleaseDC(0,dc); if(!mem||!bmp||!bits){ MessageBoxW(0,L"Not enough memory.",g_wname,0); ExitThread(0); }
  SelectObject(mem,bmp); fb=bits; GetLocalTime(t); seed=GetTickCount()*2654435761u^((U)t[6]<<16|t[5]<<8|t[4])^((U)t[3]<<20|t[7]); rnd(); rnd(); g_init(); paint();
  win=CreateWindowExW(8,g_wname,g_wname,0x90000000u,0,0,SW,SH,0,0,inst,0); if(!win) ExitThread(0); SendMessageW(win,0x80,0,(U)(unsigned long)ic); SetForegroundWindow(win); SetTimer(win,1,100,0); input=now();
  while(!over){ if(anim&&active){ while(PeekMessageW(&m,0,0,0,1)) DispatchMessageW(&m); Sleep(15); } else{ if(GetMessageW(&m,0,0,0)<=0) break; DispatchMessageW(&m); while(PeekMessageW(&m,0,0,0,1)) DispatchMessageW(&m); }
    if(over) break; if(active) anim=g_tick(); if(active&&g_playing()&&now()-last>5000&&now()-input<180000){ last=now(); SystemIdleTimerReset(); }   /* no sleeping while you think, for 3 minutes */
    if((dirty||anim)&&active){ paint(); dc=GetDC(win); show(dc); ReleaseDC(win,dc); } }
  ShowWindow(win,0); if(aLive){ for(n=0;n<100&&!aQuiet;n++) Sleep(50); aStop=1; EventModify(aEv,3); for(n=0;n<40&&aLive;n++) Sleep(25); } DestroyWindow(win); ExitThread(0); for(;;); }
