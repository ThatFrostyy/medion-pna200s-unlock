/* First-start setup, "ST.exe /first": runs once after an installation or a hard reset. Aligns the screen, then shows date and time,
   regional settings and buttons one after another. The settings themselves are Microsoft's own Control Panel pages.
   The clock starts with the best time that is known: the clock itself, the newest file on the SD card, or the date of this image.
   While the Date and Time page is open it also listens to the GPS receiver and takes the exact time from it. */
#include "built.h"                /* BUILT: when the image was made, local time */
#define MARK L"SOFTWARE\\MedionSetup"
#ifndef CARD
#define CARD L"\\Storage Card"
#endif
#define FW 300
#define FH 172
enum{ F_TITLE=10,F_TEXT,F_VALUE,F_STATE,F_CHANGE,F_BACK,F_NEXT,F_CANCEL };
enum{ P_SCREEN,P_CLOCK,P_REGION,P_BUTTONS,P_READY,PAGES };
static HWND fw; static int page_; static HANDLE applet; static volatile int gps; static volatile BOOL hear;     /* gps: 0 off, 1 searching, 2 no receiver, 3 the clock was set */
#define SEC(t) ((unsigned long long)(t).dwHighDateTime<<32|(t).dwLowDateTime)
static BOOL done(void){ HKEY k; if(RegOpenKeyExW(HKEY_LOCAL_MACHINE,MARK,0,0x20019,&k)) return 0; RegCloseKey(k); return 1; }
static void mark(void){ HKEY k; DWORD d; if(!RegCreateKeyExW(HKEY_LOCAL_MACHINE,MARK,0,0,0,0xF003F,0,&k,&d)) RegCloseKey(k); }
/* a time zone from the registry of the device, by its Microsoft name */
static void zone(const WCHAR*name){ TIME_ZONE_INFORMATION z; LONG t[11]; HKEY k,s; DWORD ty,n=sizeof t; int i; BOOL ok; memset(&z,0,sizeof z);
  if(RegOpenKeyExW(HKEY_LOCAL_MACHINE,L"Time Zones",0,0x20019,&k)) return;
  if(!RegOpenKeyExW(k,name,0,0x20019,&s)){ ok=!RegQueryValueExW(s,L"TZI",0,&ty,(BYTE*)t,&n)&&n==44; n=62; if(ok) RegQueryValueExW(s,L"Dlt",0,&ty,(BYTE*)z.DaylightName,&n); RegCloseKey(s);
    if(ok){ for(i=0;name[i]&&i<31;i++) z.StandardName[i]=name[i]; z.Bias=t[0]; z.StandardBias=t[1]; z.DaylightBias=t[2]; memcpy(&z.StandardDate,t+3,16); memcpy(&z.DaylightDate,t+7,16); SetTimeZoneInformation(&z); } }
  RegCloseKey(k); }
/* moves the clock forward to t (local time), never back */
static void atLeast(const FILETIME*t){ SYSTEMTIME s; FILETIME n; GetLocalTime(&s); if(SystemTimeToFileTime(&s,&n)&&CompareFileTime(t,&n)>0&&FileTimeToSystemTime(t,&s)) SetLocalTime(&s); }
static void built(FILETIME*b){ static const SYSTEMTIME s=BUILT; SystemTimeToFileTime(&s,b); }
/* the PC stamps every file that it copies to the card */
static void cardTime(void){ WIN32_FIND_DATAW f; FILETIME best,limit,l; HANDLE h=FindFirstFileW(CARD L"\\*",&f); int i; if(h==INVALID_HANDLE_VALUE) return;
  built(&best); limit=best; limit.dwHighDateTime+=367000;                /* about 5 years: a wrong date on a file is not followed */
  do for(i=0;i<2;i++) if(FileTimeToLocalFileTime(i?&f.ftCreationTime:&f.ftLastWriteTime,&l)&&CompareFileTime(&l,&best)>0&&CompareFileTime(&l,&limit)<0) best=l; while(FindNextFileW(h,&f));
  FindClose(h); atLeast(&best); }

/* ---- GPS: a line like $GPRMC,123519,A,4807.038,N,01131.000,E,022.4,084.4,230394,003.1,W*6A */
static int two(const char*p){ return p[0]>='0'&&p[0]<='9'&&p[1]>='0'&&p[1]<='9'?(p[0]-'0')*10+p[1]-'0':-1; }
static int hexd(char c){ return c>='0'&&c<='9'?c-'0':c>='A'&&c<='F'?c-'A'+10:-1; }
/* 0 = no time in it, 1 = a good line without a time yet, 2 = the time (UTC) */
static int rmc(const char*s,SYSTEMTIME*o){ int i,n,x=0,f=0,at[13]; if(s[0]!='$'||s[1]!='G') return 0;
  for(i=1;s[i]&&s[i]!='*';i++){ x^=s[i]; if(s[i]==','&&f<12) at[++f]=i+1; }
  if(s[i]!='*'||hexd(s[i+1])*16+hexd(s[i+2])!=x) return 0;
  if(s[3]!='R'||s[4]!='M'||s[5]!='C'||f<9||s[at[2]]!='A') return 1;
  memset(o,0,sizeof *o); n=two(s+at[1]); i=two(s+at[1]+2); x=two(s+at[1]+4); if(n<0||n>23||i<0||i>59||x<0||x>59) return 1;
  o->wHour=(WORD)n; o->wMinute=(WORD)i; o->wSecond=(WORD)x; n=two(s+at[9]); i=two(s+at[9]+2); x=two(s+at[9]+4); if(n<1||n>31||i<1||i>12||x<0) return 1;
  o->wDay=(WORD)n; o->wMonth=(WORD)i; o->wYear=(WORD)((x>=80?1900:2000)+x); return 2; }
/* old receivers count only 1024 weeks and then show a date that is 19.6 years too early */
static BOOL weeks(SYSTEMTIME*s){ FILETIME f,b; unsigned long long v,w=1024ull*7*24*3600*10000000,m; int i; built(&b); m=SEC(b)-2ull*24*3600*10000000; if(!SystemTimeToFileTime(s,&f)) return 0;
  v=SEC(f); for(i=0;i<3&&v<m;i++) v+=w; if(v<m) return 0;
  f.dwLowDateTime=(DWORD)v; f.dwHighDateTime=(DWORD)(v>>32); return FileTimeToSystemTime(&f,s); }
static DWORD WINAPI gpsThread(void*u){ static const DWORD speed[]={4800,9600,38400,57600,19200}; static char line[128]; char b[64]; COMMTIMEOUTS t; DCB d; HANDLE h; SYSTEMTIME s; DWORD n,i,t0; int k,r,at=0; BOOL good=0; (void)u;
  h=CreateFileW(L"COM2:",GENERIC_READ|GENERIC_WRITE,0,0,OPEN_EXISTING,0,0); if(h==INVALID_HANDLE_VALUE){ gps=2; return 0; }
  t.ReadIntervalTimeout=100; t.ReadTotalTimeoutMultiplier=0; t.ReadTotalTimeoutConstant=300; t.WriteTotalTimeoutMultiplier=0; t.WriteTotalTimeoutConstant=300; SetCommTimeouts(h,&t);
  for(k=0;hear&&gps==1;k++){
    memset(&d,0,sizeof d); d.DCBlength=sizeof d;
    if(GetCommState(h,&d)){ d.BaudRate=speed[k%5]; d.ByteSize=8; d.Parity=0; d.StopBits=0; SetCommState(h,&d); }
    for(t0=GetTickCount(),good=0;hear&&gps==1&&(good||GetTickCount()-t0<2500);){
      n=0; if(!ReadFile(h,b,sizeof b,&n,0)) n=0;
      if(!n) Sleep(50);
      if(good&&GetTickCount()-t0>10000) good=0;             /* it went silent: look again */
      for(i=0;i<n&&gps==1;i++){ if(b[i]=='$') at=0;
        if(b[i]=='\r'||b[i]=='\n'){ line[at]=0; at=0; r=rmc(line,&s); if(r){ good=1; t0=GetTickCount(); }
          if(r==2&&hear&&weeks(&s)&&SetSystemTime(&s)) gps=3; }
        else if(at<(int)sizeof line-1) line[at++]=b[i]; } } }
  CloseHandle(h); if(gps==1) gps=0; return 0; }
static void gpsStart(void){ if(gps==1||gps==3) return; gps=1; hear=1; CloseHandle(CreateThread(0,0,(void*)gpsThread,0,0,0)); }

/* ---- the window */
static const struct{ const WCHAR*title,*text,*file,*args; }first[PAGES]={
 {L"Welcome to Windows CE",L"Setup prepares your device for use.\n\nFirst, align the screen. Tap Next, and then tap the center of each cross that appears.",0,0},
 {L"Date and Time",L"Make sure that the date, time and time zone are correct. Tap Change to correct them.",L"\\Windows\\ctlpnl.exe",L"clock.cpl"},
 {L"Regional Settings",L"Select how dates, times, numbers and currency are displayed. Tap Change to select another region.",L"\\Windows\\ctlpnl.exe",L"intll.cpl,0,0"},
 {L"Buttons",L"Assign actions to the side buttons, such as volume or right-click. Tap Change to assign them now.",L"\\Windows\\ctlpnl.exe",L"buttons.cpl,0,0"},
 {L"Setup is complete",L"Your device is ready to use.\n\nTo change these settings later, open Control Panel.",0,0}};
static void text(int id,const WCHAR*s){ WCHAR o[200]; HWND c=GetDlgItem(fw,id); GetWindowTextW(c,o,200); { const WCHAR*a=o,*b=s; while(*a&&*a==*b){ a++; b++; } if(*a!=*b) SetWindowTextW(c,s); } }     /* no flicker when nothing changes */
static void values(void){ WCHAR v[200],t[90]; TIME_ZONE_INFORMATION z; WCHAR*p=v; int i; v[0]=0;
  if(page_==P_CLOCK){ GetDateFormatW(0x400,2,0,0,t,90); p=add(p,t); GetTimeFormatW(0x400,2,0,0,t,90); p=add(add(p,L"\n"),t); i=(int)GetTimeZoneInformation(&z); z.StandardName[31]=0; z.DaylightName[31]=0; p=add(add(p,L"\n"),i==2?z.DaylightName:z.StandardName); }
  if(page_==P_REGION){ GetLocaleInfoW(0x400,2,t,90); p=add(p,t); GetDateFormatW(0x400,1,0,0,t,90); p=add(add(p,L"\nShort date: "),t); GetLocaleInfoW(0x400,0x14,t,90); p=add(add(p,L"\nCurrency symbol: "),t); }
  text(F_VALUE,v);
  text(F_STATE,page_!=P_CLOCK?L"":gps==1?L"Waiting for the time from GPS...":gps==3?L"The time was set by GPS.":L""); }
static void go(int k){ page_=k; if(k!=P_CLOCK) hear=0;
  ShowWindow(GetDlgItem(fw,F_VALUE),first[k].file?SW_SHOW:SW_HIDE); ShowWindow(GetDlgItem(fw,F_STATE),k==P_CLOCK?SW_SHOW:SW_HIDE); MoveWindow(GetDlgItem(fw,F_TEXT),12,32,276,first[k].file?30:96,1);
  text(F_TITLE,first[k].title); text(F_TEXT,first[k].text); ShowWindow(GetDlgItem(fw,F_CHANGE),first[k].file?SW_SHOW:SW_HIDE); EnableWindow(GetDlgItem(fw,F_BACK),k>0&&k<P_READY); EnableWindow(GetDlgItem(fw,F_CANCEL),k<P_READY);
  SetWindowTextW(GetDlgItem(fw,F_NEXT),k==P_READY?L"Finish":L"&Next >");
  if(k==P_CLOCK){ cardTime(); gpsStart(); }
  values(); SetFocus(GetDlgItem(fw,F_NEXT)); }
static void next(void){ if(page_==P_SCREEN){ TouchCalibrate(); SetForegroundWindow(fw); InvalidateRect(fw,0,1); }
  if(page_==P_READY) DestroyWindow(fw); else go(page_+1); }
static void change(void){ PROCESS_INFORMATION p; if(applet||!first[page_].file) return;
  if(page_==P_CLOCK) hear=0;                              /* from now on the owner decides */
  if(!CreateProcessW(first[page_].file,first[page_].args,0,0,0,0,0,0,0,&p)){ MessageBoxW(fw,L"The settings could not be opened. You can open them later in Control Panel.",L"Windows CE Setup",MB_ICONEXCLAMATION); return; }
  CloseHandle(p.hThread); applet=p.hProcess; }
static LRESULT CALLBACK firstProc(HWND w,UINT m,WPARAM wp,LPARAM lp){ PAINTSTRUCT ps; RECT r; HDC d;
  switch(m){
  case WM_PAINT: d=BeginPaint(w,&ps); r.left=0; r.right=FW; r.top=136; r.bottom=138; DrawEdge(d,&r,6,2); EndPaint(w,&ps); return 0;
  case WM_LBUTTONDOWN: if(page_==P_SCREEN) next(); return 0;   /* the screen may be so far off that Next cannot be hit */
  case WM_TIMER: if(applet&&WaitForSingleObject(applet,0)==0){ CloseHandle(applet); applet=0; SetForegroundWindow(w); }
    values(); return 0;
  case WM_COMMAND: switch(LOWORD(wp)){ case 1: case F_NEXT: next(); break; case F_BACK: if(page_>0) go(page_-1); break; case F_CHANGE: change(); break; case 2: case F_CANCEL: if(page_<P_READY) DestroyWindow(w); break; } return 0;
  case WM_CLOSE: DestroyWindow(w); return 0;
  case WM_DESTROY: hear=0; KillTimer(w,1); mark(); PostQuitMessage(0); return 0; }
  return DefWindowProcW(w,m,wp,lp); }
static HWND part(const WCHAR*c,const WCHAR*t,DWORD st,int x,int y,int w,int h,int id,HFONT f,HINSTANCE in){ HWND k=CreateWindowExW(0,c,t,st|WS_CHILD|WS_VISIBLE|0x04000000,x,y,w,h,fw,(HMENU)(UINT_PTR)id,in,0); SendMessageW(k,WM_SETFONT,(WPARAM)f,0); return k; }
static void firstStart(HINSTANCE in){ WNDCLASSW c; MSG m; RECT a,r; LOGFONTW l; HFONT f,b; FILETIME t; int i; static const WCHAR n[]=L"Tahoma"; DWORD st=WS_POPUP|WS_CAPTION|WS_SYSMENU;
  if(done()||FindWindowW(L"MedionFirst",0)) return;
  zone(L"Central Europe Standard Time"); built(&t); atLeast(&t);
  memset(&c,0,sizeof c); c.lpfnWndProc=firstProc; c.hInstance=in; c.hbrBackground=(HBRUSH)GetSysColorBrush(15|SYSBIT); c.lpszClassName=L"MedionFirst"; RegisterClassW(&c);
  memset(&l,0,sizeof l); l.lfHeight=-11; l.lfWeight=400; for(i=0;n[i];i++) l.lfFaceName[i]=n[i]; f=CreateFontIndirectW(&l); l.lfHeight=-15; l.lfWeight=700; b=CreateFontIndirectW(&l);
  r.left=r.top=0; r.right=FW; r.bottom=FH; AdjustWindowRectEx(&r,st,0,0); r.right-=r.left; r.bottom-=r.top;
  if(!SystemParametersInfoW(SPI_GETWORKAREA,0,&a,0)){ a.left=a.top=0; a.right=GetSystemMetrics(0); a.bottom=GetSystemMetrics(1); }
  fw=CreateWindowExW(0,L"MedionFirst",L"Windows CE Setup",st,(a.left+a.right-r.right)/2,(a.top+a.bottom-r.bottom)/2,r.right,r.bottom,0,0,in,0); if(!fw) return;
  part(L"STATIC",L"",0,12,8,276,20,F_TITLE,b,in); part(L"STATIC",L"",0,12,32,276,30,F_TEXT,f,in); part(L"STATIC",L"",0,24,64,264,43,F_VALUE,f,in);
  part(L"BUTTON",L"&Change...",0x10000,8,144,66,22,F_CHANGE,f,in); part(L"BUTTON",L"< &Back",0x10000,110,144,58,22,F_BACK,f,in); part(L"BUTTON",L"&Next >",0x10001,168,144,58,22,F_NEXT,f,in); part(L"BUTTON",L"Cancel",0x10000,234,144,58,22,F_CANCEL,f,in);
  part(L"STATIC",L"",0,24,114,264,14,F_STATE,f,in);
  go(P_SCREEN); ShowWindow(fw,SW_SHOW); SetForegroundWindow(fw); SetFocus(GetDlgItem(fw,F_NEXT)); SetTimer(fw,1,500,0);
  while(GetMessageW(&m,0,0,0)>0) if(!IsDialogMessageW(fw,&m)){ TranslateMessage(&m); DispatchMessageW(&m); } }
