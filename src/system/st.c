/* ST.exe: the start-up helper in the Medion MDPNA 200S image (Windows CE .NET 4.2).
   - shows the taskbar, brings Explorer back if it dies, keeps the pen calibration over a hard reset
   - runs "cmd /setup" once after a hard reset (Start menu entries and file types)
   - runs the first-start setup once after a hard reset (first.c)
   - starts the saved button layout
   - battery on the taskbar. Explorer itself only shows an icon for "plugged in", "charging" and "low", so this
     fills the gap with Microsoft's own battery picture and a percentage. The two check boxes that control it are
     on the Battery page of Control Panel > Power (the image has them in that page; here they are read and set).
   With -DDESKTOP it builds for normal Windows, for testing the battery part. */
#include "ce.h"
#ifdef DESKTOP
#include <stdio.h>
#undef Shell_NotifyIcon
#define Shell_NotifyIcon fakeNotify
static BOOL fakeNotify(DWORD op,NOTIFYICONDATAW*n);
static SYSTEM_POWER_STATUS fake;
#undef GetSystemPowerStatusEx
#define GetSystemPowerStatusEx(p,x) (*(p)=fake,1)
#define HARDCODE L"battery.dat"
#else
void start(HINSTANCE,HINSTANCE,const WCHAR*);
unsigned long long __aeabi_uidivmod(DWORD n,DWORD d){ DWORD q=0,b=1; if(!d) return 0; while(d<n&&!(d>>31)){ d<<=1;b<<=1; } while(b){ if(n>=d){ n-=d;q|=b; } d>>=1;b>>=1; } return (unsigned long long)n<<32|q; }
DWORD __aeabi_uidiv(DWORD n,DWORD d){ return (DWORD)__aeabi_uidivmod(n,d); }
#define HARDCODE L"\\My Flash Disk\\battery.dat"
#endif
/* memset may be called by the compiler itself */
#ifndef DESKTOP
void*memset(void*d,int c,UINT n){ volatile BYTE*p=d; while(n--) *p++=(BYTE)c; return d; }
void __aeabi_memclr(void*d,UINT n){ memset(d,0,n); } void __aeabi_memclr4(void*d,UINT n){ memset(d,0,n); } void __aeabi_memclr8(void*d,UINT n){ memset(d,0,n); }
void*memcpy(void*d,const void*s,UINT n){ volatile BYTE*p=d; const BYTE*q=s; while(n--) *p++=*q++; return d; }
void __aeabi_memcpy(void*d,const void*s,UINT n){ memcpy(d,s,n); } void __aeabi_memcpy4(void*d,const void*s,UINT n){ memcpy(d,s,n); }
#endif

/* ---------------------------------------------------------------- battery */
#define SHOW 1      /* battery picture on the taskbar */
#define PERCENT 2   /* percentage on the taskbar */
#define BOX_SHOW 516
#define BOX_PERCENT 517
#define PAGE_ONLY 518   /* only on the Battery page: "Percentage of power left..." */
static HWND win; static BYTE opt=SHOW|PERCENT; static WORD col[256],mask[16];
static struct{ int shown; HICON ico; } slot[3];

static void px(int x,int y,WORD c){ if((UINT)x<16&&(UINT)y<16){ col[y*16+x]=c; mask[y]=(WORD)(mask[y]&~(0x8000>>x)); } }
static void clear(void){ int i; for(i=0;i<256;i++) col[i]=0; for(i=0;i<16;i++) mask[i]=0xffff; }
static HICON finish(void){ ICONINFO n; HICON h; int i;   /* the screen is 5-6-5 */
#ifdef DESKTOP
  for(i=0;i<256;i++) col[i]=(WORD)((col[i]&31)|(col[i]>>1&0x7fe0));
#endif
  for(i=0;i<16;i++) mask[i]=(WORD)(mask[i]>>8|mask[i]<<8);
  n.fIcon=1; n.xHotspot=n.yHotspot=0; n.hbmMask=CreateBitmap(16,16,1,1,mask); n.hbmColor=CreateBitmap(16,16,1,16,col);
  h=CreateIconIndirect(&n); DeleteObject(n.hbmMask); DeleteObject(n.hbmColor); return h; }
/* the cell from Explorer's own battery icon, filled to the level. k black, g grey, c cyan, w white, l light, r red */
static const char cell[16][8]={"       ","       ","  gkg  ","lkkckkl","klgglgk","kwllllk","kwwwwlk","kwwrwlk","kwrrrlk","kwwrwlk","kllwwlk","klllllk","klllllk","klllllk","klllllk","lkkkkkl"};
static HICON cellIcon(int pc){ int x,y,fill=(pc*10+99)/100; clear();
  for(y=0;y<16;y++) for(x=0;x<7;x++){ char c=cell[y][x]; WORD v=0;
    if(c==' ') continue;
    if(y>=5&&y<15&&x>0&&x<6&&c!='r') v=c=='l'?0xC618:0xFFFF;
    else v=c=='g'?0x7BEF:c=='c'?0x07FF:c=='w'?0xFFFF:c=='l'?0xC618:c=='r'?0xF800:0;
    if(y>=5&&y<15&&x>0&&x<6&&c!='r'&&15-y<=fill) v=0x8400;   /* the olive of Microsoft's icon */
    px(x+4,y,v); }
  return finish(); }
static const BYTE dig[10][9]={{14,17,17,17,17,17,17,17,14},{4,12,4,4,4,4,4,4,14},{14,17,1,1,2,4,8,16,31},{14,17,1,1,6,1,1,17,14},{2,6,10,10,18,18,31,2,2},{31,16,16,30,17,1,1,17,14},{6,8,16,30,17,17,17,17,14},{31,1,1,2,2,4,4,4,4},{14,17,17,17,14,17,17,17,14},{14,17,17,17,17,15,1,2,12}};
static const BYTE one[9]={2,6,2,2,2,2,2,2,7},per[9]={12,13,1,2,2,4,4,11,3};
static void glyph(const BYTE*g,int x,int w){ int y,k; for(y=0;y<9;y++) for(k=0;k<w;k++) if(g[y]>>(w-1-k)&1) px(x+k,y+4,0); }
static HICON numIcon(int pc){ clear();
  if(pc>=100){ glyph(one,0,3); glyph(dig[0],4,5); glyph(dig[0],10,5); }
  else { if(pc>=10) glyph(dig[pc/10],0,5); glyph(dig[pc%10],pc>=10?6:4,5); glyph(per,pc>=10?12:10,4); }
  return finish(); }
static WCHAR*add(WCHAR*d,const WCHAR*s){ while(*s) *d++=*s++; *d=0; return d; }
static WCHAR*addn(WCHAR*d,UINT v){ if(v>=100) *d++=(WCHAR)('0'+v/100); if(v>=10) *d++=(WCHAR)('0'+v/10%10); *d++=(WCHAR)('0'+v%10); *d=0; return d; }
/* slot 1 = picture, 2 = number. key 0 = hidden */
static int again;   /* counts seconds, to put the icons back if Explorer restarted */
static void put(int i,int pc,BOOL on){ static NOTIFYICONDATAW n; HICON old=0; int key=on?pc+1:0;
  if(slot[i].shown==key&&(!on||again)) return;
  n.cbSize=sizeof n; n.hWnd=win; n.uID=(UINT)i; n.uFlags=NIF_MESSAGE|NIF_ICON|NIF_TIP; n.uCallbackMessage=WM_APP+1;
  if(!on){ if(slot[i].shown){ Shell_NotifyIcon(NIM_DELETE,&n); if(slot[i].ico) DestroyIcon(slot[i].ico); slot[i].ico=0; slot[i].shown=0; } return; }
  if(slot[i].shown!=key){ old=slot[i].ico; slot[i].ico=i==1?cellIcon(pc):numIcon(pc); slot[i].shown=key; }
  n.hIcon=slot[i].ico; add(addn(add(n.szTip,L"Battery power remaining: "),(UINT)pc),L"%");
  if(!Shell_NotifyIcon(NIM_MODIFY,&n)) Shell_NotifyIcon(NIM_ADD,&n);
  if(old) DestroyIcon(old); }
static void battery(void){ SYSTEM_POWER_STATUS s; int pc; BOOL known,ac; static int last=-1,same;
  if(!GetSystemPowerStatusEx(&s,1)) return;
  ac=s.ACLineStatus==1; known=s.BatteryLifePercent<=100&&!(s.BatteryFlag&8)&&!(s.BatteryFlag&128); pc=known?s.BatteryLifePercent:0;
  /* the level must read the same twice, so that a load peak does not make it jump */
  if(pc==last) same=1; else { last=pc; if(same){ same=0; return; } }
  if(++again>=30) again=0;
  put(2,pc,known&&(opt&PERCENT));
  put(1,pc,known&&!ac&&!(s.BatteryFlag&6)&&(opt&SHOW)); }   /* Explorer shows its own icon on external power and when low */

static void loadopt(void){ BYTE b[4]; DWORD n=0; HANDLE h=CreateFileW(HARDCODE,GENERIC_READ,3,0,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,0); if(h==INVALID_HANDLE_VALUE) return;
  if(ReadFile(h,b,4,&n,0)&&n==4&&b[0]=='B'&&b[1]=='A'&&b[2]=='1') opt=b[3]&3; CloseHandle(h); }
static void saveopt(void){ BYTE b[4]; DWORD n=0; HANDLE h=CreateFileW(HARDCODE,GENERIC_WRITE,0,0,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,0); if(h==INVALID_HANDLE_VALUE) return;
  b[0]='B'; b[1]='A'; b[2]='1'; b[3]=opt; WriteFile(h,b,4,&n,0); CloseHandle(h); }
/* the two check boxes on the Battery page. Returns 1 while Power Properties is open */
static BOOL page(void){ static HWND seen; HWND s=FindWindowW(0,L"Power Properties"),p,a=0,b=0; BYTE o;
  if(!s){ seen=0; return 0; }
  for(p=GetWindow(s,GW_CHILD);p;p=GetWindow(p,GW_HWNDNEXT)) if(GetDlgItem(p,PAGE_ONLY)&&(a=GetDlgItem(p,BOX_SHOW))!=0&&(b=GetDlgItem(p,BOX_PERCENT))!=0) break;
  if(!p){ seen=0; return 1; }
  if(a!=seen){ SendMessageW(a,BM_SETCHECK,opt&SHOW?1:0,0); SendMessageW(b,BM_SETCHECK,opt&PERCENT?1:0,0); seen=a; return 1; }
  o=(BYTE)((SendMessageW(a,BM_GETCHECK,0,0)==1?SHOW:0)|(SendMessageW(b,BM_GETCHECK,0,0)==1?PERCENT:0));
  if(!IsWindow(a)||!IsWindow(b)) return 1;            /* closed while asking */
  if(o!=opt){ opt=o; saveopt(); battery(); battery(); }
  return 1; }

#ifndef DESKTOP
#include "first.c"
/* ---------------------------------------------------------------- start-up helper */
static const WCHAR kFile[]=L"\\My Flash Disk\\config.sys";
static const char kDefault[]="456,632 768,1036 168,1036 156,256 768,264";
#define MAXC 50
static void run(const WCHAR*f,const WCHAR*a){ PROCESS_INFORMATION p; if(CreateProcessW(f,a,0,0,0,0,0,0,0,&p)){ CloseHandle(p.hThread); CloseHandle(p.hProcess); } }
/* calibration text from the registry -> plain ascii; returns length, 0 if unusable */
static int regcal(char*o){
  WCHAR b[128]; HKEY k; DWORD t=0,n=sizeof b-4; int i;
  if(RegOpenKeyExW(HKEY_LOCAL_MACHINE,L"HARDWARE\\DEVICEMAP\\TOUCH",0,0,&k)) return 0;
  i=RegQueryValueExW(k,L"CalibrationData",0,&t,(BYTE*)b,&n); RegCloseKey(k);
  if(i||t!=1||n<2||n>sizeof b-4) return 0;
  b[n/2]=0;
  for(i=0;b[i];i++){ WCHAR c=b[i]; if(i>=MAXC||!((c>='0'&&c<='9')||c==','||c==' '||c=='-')) return 0; o[i]=(char)c; }
  o[i]=0; return i>=19?i:0; }
static int same(const char*a,const char*b){ while(*a&&*a==*b){a++;b++;} while(*a==' ')a++; while(*b==' ')b++; return *a==*b; }
static void readsaved(char*o){
  BYTE b[64]; DWORD n=0,i; HANDLE h; o[0]=0;
  h=CreateFileW(kFile,GENERIC_READ,3,0,OPEN_EXISTING,0x80,0); if(h==INVALID_HANDLE_VALUE) return;
  if(!ReadFile(h,b,60,&n,0)) n=0;
  CloseHandle(h);
  if(n<5||n>60||b[0]!=0x55||b[1]!=0xAA||b[2]!=0x55||b[3]!=0xAA) return;
  for(i=4;i<n&&b[i]&&i<4+MAXC;i++) o[i-4]=(char)b[i];
  o[i-4]=0; }
static void save(const char*s){
  BYTE b[64]; DWORD n=0,i; HANDLE h; for(i=0;i<64;i++) b[i]=0;
  b[0]=0x55;b[1]=0xAA;b[2]=0x55;b[3]=0xAA;
  for(i=0;s[i];i++) b[4+i]=(BYTE)s[i];
  h=CreateFileW(kFile,GENERIC_READ|GENERIC_WRITE,3,0,OPEN_ALWAYS,0x80,0); if(h==INVALID_HANDLE_VALUE) return;
  WriteFile(h,b,64,&n,0); CloseHandle(h); }
/* a button layout that is switched on */
static BOOL layout(void){ BYTE b[4]; DWORD n=0; HANDLE h=CreateFileW(L"\\My Flash Disk\\buttons.dat",GENERIC_READ,3,0,OPEN_EXISTING,0x80,0); if(h==INVALID_HANDLE_VALUE) return 0;
  if(!ReadFile(h,b,4,&n,0)) n=0;
  CloseHandle(h); return n==4&&b[0]=='B'&&b[1]=='T'&&b[2]=='N'&&b[3]=='2'; }
static char cur[64],saved[64],prev[64]; static int show=10,missing,starts,tick,setup=5,btn=8;
static void second(void){ HWND w=FindWindowW(L"HHTaskBar",0); int i;
  tick++;
  if(w){ missing=0; if(show){ show--; ShowWindow(w,8); } }
  else if(++missing>=20&&starts<5){ starts++; missing=0; show=10; run(L"\\Windows\\explorer.exe",0); } /* desktop really is gone: bring it back */
  if(setup&&w&&!--setup) { run(L"\\Windows\\cmd.exe",L"/setup"); if(!done()) run(L"\\Windows\\ST.exe",L"/first"); }   /* Start menu entries and the first-start setup, once after a hard reset */
  if(btn&&w&&!--btn&&layout()) run(L"\\Windows\\Buttons.exe",L"/auto");
  if(tick==8){ if(!saved[0]) readsaved(saved); loadopt(); }
  if(tick>8&&w&&!show) battery();
  if(tick>=1000000) tick=9;
  if(tick>=10&&tick%5==0&&regcal(cur)){
    /* must be stable on two checks, not the factory default, and new */
    if(same(cur,prev)&&!same(cur,kDefault)&&!same(cur,saved)){ save(cur); readsaved(saved); if(!same(cur,saved)){ i=0; do saved[i]=cur[i]; while(cur[i++]); } }
    i=0; do prev[i]=cur[i]; while(cur[i++]); } }
#endif

static LRESULT CALLBACK proc(HWND w,UINT m,WPARAM wp,LPARAM lp){
  if(m==WM_APP+1){
#ifndef DESKTOP
    if(lp==WM_LBUTTONDBLCLK) run(L"\\Windows\\ctlpnl.exe",L"power.cpl,power,1");   /* the same call that Explorer's own battery icon makes */
#endif
    return 0; }
  return DefWindowProcW(w,m,wp,lp); }
static HWND window(HINSTANCE in){ WNDCLASSW c; memset(&c,0,sizeof c); c.lpfnWndProc=proc; c.hInstance=in; c.lpszClassName=L"MedionTray"; RegisterClassW(&c);
  return CreateWindowExW(0,L"MedionTray",L"",WS_POPUP,0,0,1,1,0,0,in,0); }
#ifndef DESKTOP
void start(HINSTANCE in,HINSTANCE prev,const WCHAR*cmd){ MSG m; HWND w=0; DWORD t; BOOL open=0; (void)prev;
  for(;cmd&&*cmd;cmd++) if(cmd[0]=='/'&&cmd[1]=='f'){ firstStart(in); ExitThread(0); }
  while(!w){ Sleep(1000); second(); if(tick>3&&FindWindowW(L"HHTaskBar",0)) w=window(in); }
  win=w; t=GetTickCount(); SetTimer(w,1,500,0);
  while(GetMessageW(&m,0,0,0)>0){
    if(m.message!=WM_TIMER){ DispatchMessageW(&m); continue; }
    { BOOL o=page(); if(o!=open){ open=o; SetTimer(w,1,o?100:500,0); } }
    if(GetTickCount()-t>=1000){ t=GetTickCount(); second(); } } 
  ExitThread(0); }
#else
/* test: st.exe  draws every icon enlarged and reads the check boxes of a window called "Power Properties" */
static HDC sheetdc; static int col0;
static BOOL fakeNotify(DWORD op,NOTIFYICONDATAW*n){ FILE*f=_wfopen(L"st.log",L"a"); fprintf(f,"%lu id%u %ls\n",op,n->uID,op==NIM_DELETE?L"":n->szTip); fclose(f); if(op!=NIM_DELETE&&sheetdc) DrawIconEx(sheetdc,col0*36+(n->uID==1?18:0),n->uID==1?4:4,n->hIcon,16,16,0,0,3); return 1; }
int wmain(void){ int i; HWND s,p; HANDLE h; DWORD n; static BYTE t[4096]; MSG m; HDC d; RECT r={0,0,340,24}; DWORD t0;
  WNDCLASSW c={0}; c.lpfnWndProc=DefWindowProcW; c.lpszClassName=L"sheet"; c.hbrBackground=(HBRUSH)(COLOR_BTNFACE+1); RegisterClassW(&c); window(0);
  s=CreateWindowExW(0,L"sheet",L"Power Properties",WS_POPUP|WS_VISIBLE,0,30,330,200,0,0,0,0);
  h=CreateFileW(L"page.bin",GENERIC_READ,3,0,3,0,0); ReadFile(h,t,sizeof t,&n,0); CloseHandle(h); p=CreateDialogIndirectParamW(0,(LPCDLGTEMPLATEW)t,s,0,0); ShowWindow(p,5); SetDlgItemTextW(p,505,L"71%");
  sheetdc=d=GetDC(0); FillRect(d,&r,(HBRUSH)(COLOR_BTNFACE+1));
  loadopt(); fake.ACLineStatus=0; fake.BatteryFlag=1;
  { static const BYTE v[]={100,85,71,57,42,28,14,0}; for(i=0;i<8;i++){ col0=i; again=0; fake.BatteryLifePercent=v[i]; battery(); battery(); } }
  t0=GetTickCount(); for(i=0;GetTickCount()-t0<6000;){ while(PeekMessageW(&m,0,0,0,1)) DispatchMessageW(&m); page(); Sleep(50);
    if(i==0&&GetTickCount()-t0>2000){ i=1; SendDlgItemMessageW(p,BOX_PERCENT,BM_CLICK,0,0); }
    if(i==1&&GetTickCount()-t0>4000){ i=2; fake.ACLineStatus=1; battery(); battery(); fake.BatteryFlag=8; fake.BatteryLifePercent=0; battery(); battery(); fake.ACLineStatus=0; fake.BatteryFlag=1; fake.BatteryLifePercent=57; battery(); battery(); } }
  return opt; }
#endif
