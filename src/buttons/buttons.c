/* Buttons.exe: does the jobs that were given to the side buttons of the Medion MDPNA 200S. It has no window of its own:
   the settings are in Control Panel > Buttons (buttons.cpl). Started with "/auto" it stays in the background,
   started without anything it opens that page. */
#include "buttons.h"
#include "osd.h"
void start(HINSTANCE,HINSTANCE,const WCHAR*);
static const BYTE orig[13]={0xc6,0x75,0x76,0xc3,0xc4,0xc2,0xc5,0xc1,0x86,0x26,0x28,0x25,0x27};
static const char sigEnd[]="K\0E\0Y";
static LAY lay; static volatile BYTE*tab; static volatile DWORD*code; static BYTE down[N],armed[N],cnt[N]; static volatile int stop,stopped,paused,reload; static HWND hidden; static HINSTANCE self;

static void settle(void){ volatile BYTE*p=VirtualAlloc(0,0x10000,0x1000,4); int i,j; if(!p) return;   /* pushes the change out of the cache */
  for(j=0;j<3;j++) for(i=0;i<0x10000;i+=32) (void)p[i];
  VirtualFree((void*)p,0,0x8000); }
/* F6/F7 are muted while those buttons have another job; everything else keeps its harmless factory code */
static void table(BOOL on){ int i; for(i=0;i<9;i++) tab[i]=(BYTE)((on&&(i==1||i==2)&&lay.map[i])?0xc6:orig[i]); settle(); }
/* Medion's driver hands every button and arrow to Windows as a key, and Windows clicks at each key. In the driver this ends with
     bls done / orr r0,r0,#0x2000000 / done: bx lr          (the arrows skip the middle one)
   With 0x1000000 added, which is KEYEVENTF_SILENT, a key stays the same but makes no sound. The branch becomes a nop, so that this
   counts for the arrows too. Only the copy in memory changes. The on-screen keyboard and the stylus keep the clicks of Control Panel */
static const DWORD loud[2]={0x9a000000u,0xe3800402u},mute[2]={0xe1a00000u,0xe3800403u};
static void silent(BOOL on){ const DWORD*n=on?mute:loud; if(!code) return; code[1]=n[1]; code[0]=n[0]; settle(); FlushInstructionCache((HANDLE)0x42,0,0); }
static void findMark(void){ BYTE*p=phys(0x30084000u); volatile DWORD*c; if(!p) return; c=(volatile DWORD*)(p+0xb28);
  if(c[-1]==0xe3500028u&&(c[0]==loud[0]||c[0]==mute[0])&&(c[1]==loud[1]||c[1]==mute[1])&&c[2]==0xe12fff1eu) code=c; }
static BOOL open(void){ BYTE*p=phys(0x30083000u); int i; if(!p) return 0; tab=p+0x27c;    /* the key table of Medion's driver, checked on all sides */
  if(tab[-4]!=0x10||tab[-3]||tab[-2]||tab[-1]) return 0;
  for(i=9;i<13;i++) if(tab[i]!=orig[i]) return 0;
  for(i=0;i<6;i++) if(tab[0x20+i]!=(BYTE)sigEnd[i]) return 0;
  findMark(); return pins(); }

static void key(BYTE k,BOOL up){ /* 4 = KEYEVENTF_SILENT */ keybd_event(k,0,up?6:4,0); }
static void combo(BYTE a,BYTE b){ key(a,0); key(b,0); key(b,1); if(!(held>>(a-0x10)&1)) key(a,1); }
static void run(const WCHAR*f,const WCHAR*a){ PROCESS_INFORMATION p; if(CreateProcessW(f,a,0,0,0,0,0,0,0,&p)){ CloseHandle(p.hThread); CloseHandle(p.hProcess); } }
static void volume(int step){ int x=volumeNow()+step; if(x<0x800) x=0; if(x>0xf7ff) x=0xffff;
  setVolume(x); if(!(lay.opt&O_NOSLIDER)) PostMessageW(hidden,MSG_SLIDER,0,0); }
/* Alt, Ctrl and Shift that stay down until the next press */
static void latch(BYTE k){ BYTE b=(BYTE)(1<<(k-0x10)); held^=b; key(k,!(held&b)); PostMessageW(hidden,MSG_SIGN,0,0); }
static void letGo(void){ BYTE k; for(k=0x10;k<=0x12;k++) if(held>>(k-0x10)&1) latch(k); letgo=0; }
static BOOL eq(const WCHAR*a,const WCHAR*b){ while(*a&&*a==*b){ a++; b++; } return *a==*b; }
static void closeWindow(void){ WCHAR c[40]; HWND w=GetForegroundWindow(); if(!w||!GetClassNameW(w,c,40)) return;
  if(eq(c,L"HHTaskBar")||eq(c,L"DesktopExplorerWindow")||eq(c,L"MS_SIPBUTTON")||eq(c,L"SipWndClass")) return;   /* never the desktop itself */
  PostMessageW(w,WM_CLOSE,0,0); }
static void once(int i){ SIPINFO s; SHELLEXECUTEINFOW x;
  switch(lay.map[i]){
  case J_VOLUP: volume(0x1555); break;
  case J_VOLDN: volume(-0x1555); break;
  case J_SIP: memset(&s,0,sizeof s); s.cbSize=sizeof s; SipShowIM(SipGetInfo(&s)&&(s.fdwFlags&1)?0:1); break;
  case J_SWITCH: combo(0x12,9); break;
  case J_CLOSE: closeWindow(); break;
  case J_COPY: combo(0x11,'C'); break;
  case J_PASTE: combo(0x11,'V'); break;
  case J_CPL: run(L"\\Windows\\control.exe",L""); break;
  case J_RUN: if(lay.path[i][0]){ memset(&x,0,sizeof x); x.cbSize=sizeof x; x.fMask=0x400; x.lpFile=lay.path[i]; x.nShow=SW_SHOWNORMAL; ShellExecuteEx(&x); } break; } }
static void act(int i){ BYTE k=lay.map[i]; if((lay.opt&O_HOLD)&&k>=0x10&&k<=0x12) latch(k); else if(lay.map[i]<J_NOTHING) key(down[i]=lay.map[i],0); else once(i); }
static void rel(int i){ if(down[i]){ key(down[i],1); down[i]=0; } }
static DWORD WINAPI poll(void*x){ int i; DWORD p,was=0; (void)x; SetThreadPriority((HANDLE)0x41,1);
  for(;;){
    Sleep(20);
    if((letgo||stop||paused||reload)&&held) letGo();
    letgo=0;
    if(reload){ for(i=0;i<N;i++) rel(i); load(&lay); clicks=lay.opt&O_CLICK; table(1); reload=0; paused=0; for(i=0;i<N;i++) armed[i]=0; }
    if(paused) paused--;
    p=stop||paused?0:pressed(); if(clicks&&(p&~was)) click();
    was=p;
    for(i=0;i<N;i++){
      if(!(p>>i&1)){ rel(i); armed[i]=!paused; continue; }   /* must be seen released first */
      if(!armed[i]||!lay.map[i]) continue;
      if(armed[i]==1){ armed[i]=2; cnt[i]=0; act(i); }
      else if((lay.opt&O_REPEAT)&&(jobs[jobOf(lay.map[i])].f&REP)&&++cnt[i]>=delays[lay.delay]){ cnt[i]=(BYTE)(delays[lay.delay]>rates[lay.rate]?delays[lay.delay]-rates[lay.rate]:0); act(i); } }
    if(stop){ stopped=1; ExitThread(0); } } }
static LRESULT proc(HWND w,UINT m,WPARAM wp,LPARAM lp){ int i;
  switch(m){
  case MSG_RELOAD: reload=1; return 0;
  case MSG_VERSION: return BUTTONS_VERSION;
  case MSG_SLIDER: showSlider(self); return 0;
  case MSG_SIGN: showSign(self); return 0;
  case MSG_PAUSE: paused=wp?100:0; return 0;
  case WM_CLOSE: DestroyWindow(w); return 0;
  case WM_DESTROY: stop=1; for(i=0;i<50&&!stopped;i++) Sleep(20);
    silent(0); table(0); PostQuitMessage(0); return 0; }
  return DefWindowProcW(w,m,wp,lp); }
void start(HINSTANCE inst,HINSTANCE prev,const WCHAR*cmd){ WNDCLASSW c; MSG m; BOOL quiet=0; int i; HWND w; (void)prev;
  if(cmd) for(;*cmd;cmd++) if(cmd[0]=='/'&&cmd[1]=='a') quiet=1;
  if(!quiet) run(L"\\Windows\\ctlpnl.exe",L"buttons.cpl,0,0");
  if(!quiet) ExitThread(0);
  if((w=FindWindowW(SERVICE,0))!=0){ if(SendMessageW(w,MSG_VERSION,0,0)>=BUTTONS_VERSION) ExitThread(0);
    PostMessageW(w,WM_CLOSE,0,0); for(i=0;i<50&&FindWindowW(SERVICE,0);i++) Sleep(100);     /* an older one is running: this one takes its place */
    if(i==50) ExitThread(1);
    Sleep(600); }
  if(!open()) ExitThread(1);                                  /* not this device: nothing is changed */
  if(!load(&lay)||lay.on!='2') ExitThread(0);
  key(0x12,1); key(0x11,1); key(0x10,1);                      /* free anything stuck */
  clicks=lay.opt&O_CLICK; table(1); silent(1);
  memset(&c,0,sizeof c); c.lpfnWndProc=proc; c.hInstance=inst; c.lpszClassName=SERVICE; RegisterClassW(&c);
  self=inst; osdOpen(inst); hidden=CreateWindowExW(0,SERVICE,L"",WS_POPUP,0,0,1,1,0,0,inst,0);
  if(!hidden){ silent(0); table(0); ExitThread(1); }
  CloseHandle(CreateThread(0,0,poll,0,0,0));
  while(GetMessageW(&m,0,0,0)>0) DispatchMessageW(&m);
  ExitThread(0); }
