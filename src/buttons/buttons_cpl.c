/* buttons.cpl: Control Panel > Buttons. A property sheet in the style of Microsoft's own pages, with five tabs:
   Buttons (every button with its job), Options, Keys, Schemes and Test. Buttons.exe does the actual work in the background.
   With -DDESKTOP it builds for normal Windows, with simulated buttons, for testing. */
#include "buttons.h"
#ifdef DESKTOP
#include <commctrl.h>
#include <commdlg.h>
#include <cpl.h>
#else
typedef struct{ DWORD dwSize,dwFlags,dwHelpContext; LPARAM lData; HICON hIcon; WCHAR szName[32],szInfo[64],szHelpFile[128]; }NEWCPLINFOW;
typedef struct{ int idIcon,idName,idInfo; LPARAM lData; }CPLINFO;
typedef struct{ DWORD dwSize,dwFlags; HINSTANCE hInstance; LPCWSTR pszTemplate; HICON hIcon; LPCWSTR pszTitle; void*pfnDlgProc; LPARAM lParam; void*cb; UINT*ref; }PROPSHEETPAGEW;
typedef struct{ DWORD dwSize,dwFlags; HWND hwndParent; HINSTANCE hInstance; HICON hIcon; LPCWSTR pszCaption; UINT nPages,nStartPage; const PROPSHEETPAGEW*ppsp; void*pfnCallback; }PROPSHEETHEADERW;
typedef struct{ DWORD dwSize,dwICC; }INITCOMMONCONTROLSEX;
typedef struct{ HWND hwndFrom; UINT idFrom,code; }NMHDR;
typedef struct{ UINT mask; int fmt,cx; LPWSTR pszText; int cchTextMax,iSubItem,iImage,iOrder; }LVCOLUMNW;
typedef struct{ UINT mask; int iItem,iSubItem; UINT state,stateMask; LPWSTR pszText; int cchTextMax,iImage; LPARAM lParam; int iIndent; }LVITEMW;
typedef struct{ NMHDR hdr; int iItem,iSubItem; UINT uNewState,uOldState,uChanged; POINT p; LPARAM l; }NMLISTVIEW;
#define INT_PTR int
#define WM_INITDIALOG 0x110
#define WM_NOTIFY 0x4E
#define WM_GETDLGCODE 0x87
#define CB_ADDSTRING 0x143
#define CB_GETCURSEL 0x147
#define CB_RESETCONTENT 0x14B
#define CB_SETCURSEL 0x14E
#define CBN_SELCHANGE 1
#define EN_CHANGE 0x300
#define GWL_USERDATA (-21)
#define GWL_STYLE (-16)
#define LVM_GETNEXTITEM 0x100C
#define LVM_ENSUREVISIBLE 0x1013
#define LVM_SETITEMSTATE 0x102B
#define LVM_SETEXTENDEDLISTVIEWSTYLE 0x1036
#define LVM_INSERTITEMW 0x104D
#define LVM_INSERTCOLUMNW 0x1061
#define LVM_SETITEMTEXTW 0x1074
#define LVN_ITEMCHANGED (-101)
#define TBM_GETPOS 0x400
#define TBM_SETPOS 0x405
#define TBM_SETRANGE 0x406
#define PSN_APPLY (-202)
#define DFC_BUTTON 4
#define WM_CTLCOLORSTATIC 0x138
#endif
#define ICON 100
#define PAGE 200          /* an empty dialog. Its size is set to fit the screen, its controls are made here in pixels */
#define WIDTH 300
#define HEIGHT 150
#define ROWS 14
#define PAGES 5
#define P_OPTIONS 1
#define P_HOLDING 2
#define P_LAYOUTS 3
#define P_TEST 4
enum{ LIST=10,NAMEBOX,JOBBOX,PATHBOX,BROWSE,INFO,USE,CLICK,SLIDER,HOLD,REPEAT,DELAY,RATE,SCHEME,APPLY,ABOUT,TEST,NAMELABEL,JOBLABEL,PATHLABEL };
static HINSTANCE inst; static HFONT font; static LAY lay; static int sel; static BOOL busy; static DWORD last,seen0,seenG,seenF; static int ticks;
static WCHAR other[64]; static BOOL placed;
#ifndef DESKTOP
BOOL DllMain(HINSTANCE h,DWORD why,void*r){ if(why==1) inst=h; return 1; }
#endif
static void put(WCHAR*d,const WCHAR*s){ while((*d++=*s++)!=0){} }
static WCHAR*add(WCHAR*d,const WCHAR*s){ while(*s) *d++=*s++; *d=0; return d; }

/* ---- names. Which signal belongs to which printed button can only be found out by pressing, so the owner can choose the name */
static const WCHAR*const names[NAMES+1]={0,L"Wheel up",L"Wheel down",L"Wheel press",L"Wrench",L"Back arrow",L"Flag",L"Zoom -",L"Zoom +",L"Extra button"};
static const WCHAR*const plain[ROWS]={L"Side wheel A",L"Side wheel B",L"Side wheel C",L"Side button 1",L"Side button 2",L"Side button 3",L"Side button 4",L"Side button 5",L"Pad up",L"Pad down",L"Pad left",L"Pad right",L"Pad middle",L"Power"};
static const WCHAR*const fixed[ROWS-N]={L"Up arrow",L"Down arrow",L"Left arrow",L"Right arrow",L"Enter",L"Power"};
static const WCHAR*nameOf(int i){ return i<N&&lay.name[i]?names[lay.name[i]]:plain[i]; }
static const WCHAR*jobName(int i){ return i<N?jobs[jobOf(lay.map[i])].n:fixed[i-N]; }

/* ---- controls */
static HWND ctl(HWND p,const WCHAR*cls,const WCHAR*t,DWORD st,int x,int y,int w,int h,int id){
  HWND c=CreateWindowExW(0,cls,t,st|WS_CHILD|WS_VISIBLE|0x04000000,x,y,w,h,p,(HMENU)(UINT_PTR)id,inst,0); SendMessageW(c,WM_SETFONT,(WPARAM)font,0); return c; }   /* 0x04000000: controls are cut out of each other, which Windows CE always does */
#define TABSTOP 0x10000
#define GROUP 0x20000
#define LABEL(t,x,y,w,id) ctl(p,L"STATIC",t,0,x,y,w,14,id)
#define NOTE(t,x,y,w,h,id) ctl(p,L"STATIC",t,0,x,y,w,h,id)
#define COMBO(x,y,w,h,id) ctl(p,L"COMBOBOX",L"",3|WS_VSCROLL|TABSTOP,x,y,w,h,id)
#define CHECK(t,x,y,w,id) ctl(p,L"BUTTON",t,3|TABSTOP,x,y,w,15,id)
#define BUTTON(t,x,y,w,h,id) ctl(p,L"BUTTON",t,TABSTOP,x,y,w,h,id)
#define BOX(t,x,y,w,h) ctl(p,L"BUTTON",t,7,x,y,w,h,-1)
#define SAY(id,m,a,b) SendMessageW(GetDlgItem(p,id),m,(WPARAM)(a),(LPARAM)(b))

static void rowText(HWND p,int i){ LVITEMW t; HWND l=GetDlgItem(p,LIST); if(!l) return;
  memset(&t,0,sizeof t); t.pszText=(LPWSTR)nameOf(i); SendMessageW(l,LVM_SETITEMTEXTW,(WPARAM)i,(LPARAM)&t); t.iSubItem=1; t.pszText=(LPWSTR)jobName(i); SendMessageW(l,LVM_SETITEMTEXTW,(WPARAM)i,(LPARAM)&t); }
static void select(HWND p,int i){ LVITEMW t; HWND l=GetDlgItem(p,LIST); memset(&t,0,sizeof t); t.stateMask=t.state=3; SendMessageW(l,LVM_SETITEMSTATE,(WPARAM)i,(LPARAM)&t); SendMessageW(l,LVM_ENSUREVISIBLE,(WPARAM)i,0); }
/* fills the right half for the selected button */
static void details(HWND p){ BOOL ok=sel<N,prog; int k; busy=1;
  if(ok){ SAY(NAMEBOX,CB_SETCURSEL,lay.name[sel],0); k=jobOf(lay.map[sel]); SAY(JOBBOX,CB_SETCURSEL,k,0); }
  prog=ok&&lay.map[sel]==J_RUN; SetWindowTextW(GetDlgItem(p,PATHBOX),prog?lay.path[sel]:L"");
  for(k=0;k<4;k++) ShowWindow(GetDlgItem(p,k==0?NAMEBOX:k==1?JOBBOX:k==2?NAMELABEL:JOBLABEL),ok?SW_SHOW:SW_HIDE);
  for(k=0;k<3;k++) ShowWindow(GetDlgItem(p,k==0?PATHBOX:k==1?BROWSE:PATHLABEL),prog?SW_SHOW:SW_HIDE);
  SetWindowTextW(GetDlgItem(p,INFO),ok?jobs[jobOf(lay.map[sel])].d:sel==ROWS-1?L"Turns the device on or off. This action cannot be changed.":sel==N+4?L"Selects the highlighted item. This action cannot be changed.":L"Moves the selection. This action cannot be changed.");
  busy=0; }
static void browse(HWND p){ static OPENFILENAMEW o; static WCHAR f[260]; memset(&o,0,sizeof o); f[0]=0; o.lStructSize=sizeof o; o.hwndOwner=GetParent(p); o.lpstrFile=f; o.nMaxFile=260;
  o.lpstrFilter=L"Programs (*.exe)\0*.exe\0Shortcuts (*.lnk)\0*.lnk\0All Files (*.*)\0*.*\0"; o.nFilterIndex=1; o.lpstrTitle=L"Browse";
  if(!GetOpenFileNameW(&o)) return;
  { int k; for(k=0;f[k];k++){} if(k>=PATHLEN){ MessageBoxW(p,L"The path is too long. It cannot have more than 79 characters.",L"Buttons",MB_ICONEXCLAMATION); return; } }
  SetWindowTextW(GetDlgItem(p,PATHBOX),f); }

/* ---- the two ready-made layouts. They go by the name of a button, or by its place while it has no name */
static const BYTE sets[2][NAMES]={{0x21,0x22,9,0x5b,27,0x12,0x11,32,0},{0x26,0x28,13,27,0x11,32,0x12,0x10,0}};
static void scheme(int k){ static const BYTE place[N]={3,1,2,4,5,6,7,8}; int i; for(i=0;i<N;i++) lay.map[i]=k<2?sets[k][(lay.name[i]?lay.name[i]:place[i])-1]:0; }

/* ---- the Test tab: draws the front of the device */
static void lamp(HDC d,int x,int y,int w,int h,const WCHAR*t,BOOL on){ RECT r; r.left=x; r.top=y; r.right=x+w; r.bottom=y+h;
  if(on){ HBRUSH b=CreateSolidBrush(RGB(0,0,128)); FillRect(d,&r,b); DeleteObject(b); } else FillRect(d,&r,(HBRUSH)GetSysColorBrush(15|SYSBIT));
  DrawEdge(d,&r,on?10:5,15); SetTextColor(d,on?RGB(255,255,255):0); if(on){ r.left++; r.top++; } DrawTextW(d,t,-1,&r,0x25); }
static void drawTest(HDC d,const RECT*c){ int i; RECT r=*c; DWORD p=last; HGDIOBJ f;
  FillRect(d,c,(HBRUSH)GetSysColorBrush(15|SYSBIT)); SetBkMode(d,TRANSPARENT); f=SelectObject(d,font);
  for(i=0;i<N;i++) lamp(d,2+(i%2)*94,4+(i/2)*27,90,24,nameOf(i),p>>i&1);
  lamp(d,225,8,34,32,L"Up",p>>8&1); lamp(d,225,76,34,32,L"Down",p>>9&1); lamp(d,189,42,34,32,L"Left",p>>10&1); lamp(d,261,42,34,32,L"Right",p>>11&1); lamp(d,225,42,34,32,L"OK",p>>12&1);
  r.left=2; r.right=c->right-2; r.top=113; r.bottom=127; SetTextColor(d,0); DrawTextW(d,L"Press a button to identify it.",-1,&r,0x24);
  r.top=129; r.bottom=143; DrawTextW(d,other[0]?other:L"Other input signals: none detected",-1,&r,0x24);
  SelectObject(d,f); }
static LRESULT CALLBACK testProc(HWND w,UINT m,WPARAM a,LPARAM b){ PAINTSTRUCT ps; RECT r; HDC d,x; HBITMAP o; HGDIOBJ q;
  switch(m){
  case WM_ERASEBKGND: return 1;
  case WM_GETDLGCODE: return 4;                       /* keep the arrows and Enter, so that testing them does not leave the page */
  case WM_KEYDOWN: case WM_CHAR: return 0;
  case WM_LBUTTONDOWN: SetFocus(w); return 0;
  case WM_PAINT: d=BeginPaint(w,&ps); GetClientRect(w,&r); x=CreateCompatibleDC(d); o=CreateCompatibleBitmap(d,r.right,r.bottom); q=SelectObject(x,o);
    drawTest(x,&r); BitBlt(d,0,0,r.right,r.bottom,x,0,0,SRCCOPY); SelectObject(x,q); DeleteObject(o); DeleteDC(x); EndPaint(w,&ps); return 0; }
  return DefWindowProcW(w,m,a,b); }
/* input pins that this program does not know. F0 is Power, G4 the screen, G12-G15 the touch panel */
static BOOL strange(void){ DWORD f=PINF&0x02,g=PING&0x0FE0; WCHAR*o; int i; BOOL n=0;
  if(!seen0){ seen0=1; seenF=f; seenG=g; other[0]=0; return 0; }
  f^=seenF; g^=seenG; if(!(f|g)) return 0;
  o=add(other,L"Other input signals: ");
  for(i=0;i<2;i++) if(f>>i&1){ *o++='F'; *o++=(WCHAR)('0'+i); *o++=' '; n=1; }
  for(i=5;i<12;i++) if(g>>i&1){ *o++='G'; if(i>9) *o++='1'; *o++=(WCHAR)('0'+i%10); *o++=' '; n=1; }
  *o=0; return n; }

/* ---- the three pages */
static void pageButtons(HWND p){ int i; LVCOLUMNW c; LVITEMW t; HWND l;
  LABEL(L"Press a device button, or select it from the list.",6,2,290,-1);
  l=ctl(p,L"SysListView32",L"",1|4|8|0x8000|WS_BORDER|TABSTOP,6,18,172,98,LIST); SendMessageW(l,LVM_SETEXTENDEDLISTVIEWSTYLE,0x20,0x20);
  memset(&c,0,sizeof c); c.mask=2|4|8; c.cx=80; c.pszText=(LPWSTR)L"Button"; SendMessageW(l,LVM_INSERTCOLUMNW,0,(LPARAM)&c); c.cx=72; c.iSubItem=1; c.pszText=(LPWSTR)L"Action"; SendMessageW(l,LVM_INSERTCOLUMNW,1,(LPARAM)&c);
  busy=1; for(i=0;i<ROWS;i++){ memset(&t,0,sizeof t); t.mask=1; t.iItem=i; t.pszText=(LPWSTR)nameOf(i); SendMessageW(l,LVM_INSERTITEMW,0,(LPARAM)&t); rowText(p,i); } busy=0;
  LABEL(L"&Name:",186,14,110,NAMELABEL); COMBO(186,27,110,130,NAMEBOX); LABEL(L"&Action:",186,50,110,JOBLABEL); COMBO(186,63,110,130,JOBBOX);
  LABEL(L"&Program:",186,86,110,PATHLABEL); ctl(p,L"EDIT",L"",WS_BORDER|ES_AUTOHSCROLL|TABSTOP,186,99,88,18,PATHBOX); BUTTON(L"...",276,99,20,18,BROWSE);
  NOTE(L"",6,120,290,28,INFO);
  SAY(NAMEBOX,CB_ADDSTRING,0,L"(none)"); for(i=1;i<=NAMES;i++) SAY(NAMEBOX,CB_ADDSTRING,0,names[i]);
  for(i=0;i<JOBS;i++) SAY(JOBBOX,CB_ADDSTRING,0,jobs[i].n);
  SAY(PATHBOX,EM_SETLIMITTEXT,PATHLEN-1,0); select(p,sel); details(p); SetFocus(l); }
static void pageOptions(HWND p){
  CHECK(L"&Enable custom button actions",8,8,284,USE); NOTE(L"If this is cleared, all buttons use their factory functions.",25,24,268,28,-1);
  CHECK(L"&Show the volume slider when the volume changes",8,60,284,SLIDER);
  CHECK(L"&Play a sound when a button is pressed",8,86,284,CLICK);
  SAY(USE,BM_SETCHECK,lay.on=='2',0); SAY(SLIDER,BM_SETCHECK,lay.opt&O_NOSLIDER?0:1,0); SAY(CLICK,BM_SETCHECK,lay.opt&O_CLICK?1:0,0); }
static void pageHolding(HWND p){
  CHECK(L"&Lock Alt, Ctrl and Shift when pressed",8,8,284,HOLD); NOTE(L"Press once to lock the key. Press again to release it.",25,24,268,28,-1);
  CHECK(L"&Repeat the action while a button is held down",8,60,284,REPEAT);
  LABEL(L"Repeat delay:",25,84,120,-1); LABEL(L"Long",25,104,26,-1); ctl(p,L"msctls_trackbar32",L"",TABSTOP|1,52,101,66,26,DELAY); LABEL(L"Short",120,104,28,-1);
  LABEL(L"Repeat rate:",162,84,120,-1); LABEL(L"Slow",162,104,28,-1); ctl(p,L"msctls_trackbar32",L"",TABSTOP|1,192,101,66,26,RATE); LABEL(L"Fast",261,104,28,-1);
  SAY(DELAY,TBM_SETRANGE,1,4<<16); SAY(RATE,TBM_SETRANGE,1,4<<16); SAY(DELAY,TBM_SETPOS,1,lay.delay); SAY(RATE,TBM_SETPOS,1,lay.rate);
  SAY(HOLD,BM_SETCHECK,lay.opt&O_HOLD?1:0,0); SAY(REPEAT,BM_SETCHECK,lay.opt&O_REPEAT?1:0,0);
  EnableWindow(GetDlgItem(p,DELAY),lay.opt&O_REPEAT); EnableWindow(GetDlgItem(p,RATE),lay.opt&O_REPEAT); }
static const WCHAR*const about[3]={
  L"Wheel: Page Up, Page Down, Tab. Wrench: Start menu. Back arrow: Esc. Flag: Alt. Zoom -: Ctrl. Zoom +: Spacebar.",
  L"Wheel: Up arrow, Down arrow, Enter. Wrench: Esc. Back arrow: Ctrl. Flag: Spacebar. Zoom -: Alt. Zoom +: Shift.",
  L"Restores the factory functions of all buttons."};
static void pageLayouts(HWND p){ HWND c;
  NOTE(L"A scheme assigns actions to all side buttons at once.",8,6,286,14,-1);
  LABEL(L"&Scheme:",8,32,46,-1); c=COMBO(56,28,110,90,SCHEME); BUTTON(L"&Apply Scheme",176,28,100,20,APPLY); NOTE(about[0],8,58,286,42,ABOUT);
  NOTE(L"Name your buttons on the Buttons tab before you apply a scheme.",8,112,286,28,-1);
  SendMessageW(c,CB_ADDSTRING,0,(LPARAM)L"Standard"); SendMessageW(c,CB_ADDSTRING,0,(LPARAM)L"Games"); SendMessageW(c,CB_ADDSTRING,0,(LPARAM)L"Factory default"); SendMessageW(c,CB_SETCURSEL,0,0); }
static HWND page[PAGES];
static void refresh(void){ int i; if(!page[0]) return; for(i=0;i<N;i++) rowText(page[0],i); details(page[0]); }
static void bit(HWND p,int id,int b,BOOL inverse){ BOOL on=SAY(id,BM_GETCHECK,0,0)==1; lay.opt=(BYTE)(on!=inverse?lay.opt|b:lay.opt&~b); }
static void readOptions(void){ HWND p=page[P_OPTIONS];
  if(p){ lay.on=SAY(USE,BM_GETCHECK,0,0)==1?'2':'0'; bit(p,CLICK,O_CLICK,0); bit(p,SLIDER,O_NOSLIDER,1); }
  if((p=page[P_HOLDING])==0) return;
  bit(p,HOLD,O_HOLD,0); bit(p,REPEAT,O_REPEAT,0);
  lay.delay=(BYTE)(SAY(DELAY,TBM_GETPOS,0,0)&7); lay.rate=(BYTE)(SAY(RATE,TBM_GETPOS,0,0)&7); if(lay.delay>4) lay.delay=2; if(lay.rate>4) lay.rate=2; }
static void run(const WCHAR*f,const WCHAR*a){ PROCESS_INFORMATION p; if(CreateProcessW(f,a,0,0,0,0,0,0,0,&p)){ CloseHandle(p.hThread); CloseHandle(p.hProcess); } }
#ifdef PROGRAM
/* without flashing: the new helper comes with this program. It is copied, because the card goes away when the device is off */
static const WCHAR*helper(void){ static const WCHAR to[]=L"\\My Flash Disk\\ButtonsHelper.exe"; static WCHAR f[280]; int i,k=0; HANDLE h;
  i=(int)GetModuleFileNameW(0,f,260); while(i&&f[i-1]!='\\') i--;
  for(;L"ButtonsHelper.exe"[k];k++) f[i+k]=L"ButtonsHelper.exe"[k];
  f[i+k]=0; if(CopyFileW(f,to,0)) return to; h=CreateFileW(f,GENERIC_READ,3,0,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,0); if(h==INVALID_HANDLE_VALUE) return to;
  CloseHandle(h); return f; }    /* the copy is in use by an older helper: run the one on the card */
#else
static const WCHAR*helper(void){ return L"\\Windows\\Buttons.exe"; }
#endif
static void commit(HWND p){ HWND s; readOptions();
  if(!store(&lay)){ MessageBoxW(p,L"The settings could not be saved. Make sure that there is enough free space in My Flash Disk.",L"Buttons",MB_ICONEXCLAMATION); return; }
  s=FindWindowW(SERVICE,0);
  if(lay.on!='2'){ if(s) PostMessageW(s,WM_CLOSE,0,0); }
  else if(s&&SendMessageW(s,MSG_VERSION,0,0)>=BUTTONS_VERSION) PostMessageW(s,MSG_RELOAD,0,0);
  else run(helper(),L"/auto"); }          /* takes the place of an older one by itself */
#ifdef DESKTOP
static BOOL front(HWND p){ (void)p; return 1; }
#else
static BOOL front(HWND p){ HWND f=GetForegroundWindow(); return f&&f==GetParent(p); }
#endif
/* every 50 ms while a page is on the screen */
static void tick(HWND p,int k){ DWORD now,down; int i; HWND s;
  if(!IsWindowVisible(p)||!front(p)||!pins()){ last=0; return; }
  if(++ticks%10==1&&(s=FindWindowW(SERVICE,0))!=0) PostMessageW(s,MSG_PAUSE,1,0);
  now=pressed(); down=now&~last;
  if(k==P_TEST){ BOOL o=strange(); if(now!=last||o){ last=now; InvalidateRect(GetDlgItem(p,TEST),0,0); } return; }
  last=now; if(k==0) for(i=0;i<N;i++) if(down>>i&1){ select(p,i); break; } }
static void useJobs(void){ lay.on='2'; if(page[P_OPTIONS]) SendMessageW(GetDlgItem(page[P_OPTIONS],USE),BM_SETCHECK,1,0); }
static INT_PTR CALLBACK pageProc(HWND p,UINT m,WPARAM wp,LPARAM lp){ int k=PAGES-1; RECT r,a; HWND s; while(k>=0&&p!=page[k]) k--;
  switch(m){
  case WM_INITDIALOG: k=(int)((const PROPSHEETPAGEW*)lp)->lParam; page[k]=p;
    if(k==0) pageButtons(p); else if(k==P_OPTIONS) pageOptions(p); else if(k==P_HOLDING) pageHolding(p); else if(k==P_LAYOUTS) pageLayouts(p); else { ctl(p,L"MedionButtonTest",L"",TABSTOP,2,2,WIDTH-4,HEIGHT-4,TEST); seen0=0; }
    SetTimer(p,1,50,0); PostMessageW(p,WM_APP,0,0); return k!=0;
  case WM_APP: if(placed) return 1; placed=1; s=GetParent(p); GetWindowRect(s,&r);        /* once, in the middle of the space above the taskbar. After that it stays where it is dragged */
    if(!SystemParametersInfoW(SPI_GETWORKAREA,0,&a,0)) return 1;
    wp=0; { int x=a.left+(a.right-a.left-(r.right-r.left))/2,y=a.top+(a.bottom-a.top-(r.bottom-r.top))/2; if(x<a.left) x=a.left; if(y<a.top) y=a.top; if(x!=r.left||y!=r.top) MoveWindow(s,x,y,r.right-r.left,r.bottom-r.top,1); }
    return 1;
  case WM_TIMER: if(k>=0) tick(p,k); return 1;
  case WM_DESTROY: KillTimer(p,1); if(k>=0) page[k]=0; return 0;
  case WM_NOTIFY: { const NMHDR*n=(const NMHDR*)lp;
    if(n->code==(UINT)PSN_APPLY){ static DWORD t; DWORD now=GetTickCount(); if(!t||now-t>1000){ t=now; commit(p); } SetWindowLongW(p,0,0); return 1; }   /* every page is told, once is enough */
    if(n->code==(UINT)LVN_ITEMCHANGED&&!busy){ const NMLISTVIEW*v=(const NMLISTVIEW*)lp; if((v->uNewState&2)&&!(v->uOldState&2)&&v->iItem>=0&&v->iItem<ROWS){ sel=v->iItem; details(p); } }
    return 0; }
  case WM_COMMAND: if(busy||k<0) return 0;
    if(k==0&&sel<N) switch(LOWORD(wp)){
    case NAMEBOX: if(HIWORD(wp)==CBN_SELCHANGE){ int i,v=(int)SAY(NAMEBOX,CB_GETCURSEL,0,0); if(v<0) break;
        if(v&&v<NAMES) for(i=0;i<N;i++) if(i!=sel&&lay.name[i]==v){ lay.name[i]=0; rowText(p,i); }      /* one button has that name, the newest choice wins */
        lay.name[sel]=(BYTE)v; rowText(p,sel); } break;
    case JOBBOX: if(HIWORD(wp)==CBN_SELCHANGE){ int v=(int)SAY(JOBBOX,CB_GETCURSEL,0,0); if(v<0) break; lay.map[sel]=jobs[v].v; useJobs(); rowText(p,sel); details(p); } break;
    case PATHBOX: if(HIWORD(wp)==EN_CHANGE&&lay.map[sel]==J_RUN) GetWindowTextW(GetDlgItem(p,PATHBOX),lay.path[sel],PATHLEN); break;
    case BROWSE: browse(p); break; }
    if(k==P_HOLDING||k==P_LAYOUTS) switch(LOWORD(wp)){
    case REPEAT: { BOOL on=SAY(REPEAT,BM_GETCHECK,0,0)==1; EnableWindow(GetDlgItem(p,DELAY),on); EnableWindow(GetDlgItem(p,RATE),on); } break;
    case SCHEME: if(HIWORD(wp)==CBN_SELCHANGE){ int v=(int)SAY(SCHEME,CB_GETCURSEL,0,0); if(v>=0) SetWindowTextW(GetDlgItem(p,ABOUT),about[v]); } break;
    case APPLY: { int v=(int)SAY(SCHEME,CB_GETCURSEL,0,0); if(v<0) break; scheme(v); useJobs(); refresh();
        MessageBoxW(GetParent(p),v==2?L"The factory functions have been restored. Tap OK to save the change.":L"The scheme has been applied. Tap OK to save the change.",L"Buttons",MB_ICONINFORMATION); } break; }
    return 0; }
  return 0; }

/* how many dialog units make our size: that depends on the font of the device */
static void size(void){ void*f=FindResourceW(inst,(LPCWSTR)PAGE,(LPCWSTR)5); SHORT*t; HWND d; RECT r; DWORD old;
  if(!f||!(t=(SHORT*)LoadResource(inst,f))) return;
  VirtualProtect(t,18,0x40,&old);
  t[7]=t[8]=1000; ((DWORD*)t)[0]&=~WS_VISIBLE; d=CreateDialogIndirectParamW(inst,(const void*)t,0,0,0); r.left=r.top=0; r.right=r.bottom=1000;
  if(!d||!MapDialogRect(d,&r)||r.right<500||r.bottom<500){ r.right=1500; r.bottom=1625; }
  if(d) DestroyWindow(d);
  ((DWORD*)t)[0]|=WS_VISIBLE; t[7]=(SHORT)((WIDTH*1000+(DWORD)r.right-1)/(DWORD)r.right); t[8]=(SHORT)((HEIGHT*1000+(DWORD)r.bottom-1)/(DWORD)r.bottom); }
static int CALLBACK sheetProc(HWND w,UINT m,LPARAM l){ (void)w; if(m==2) *(DWORD*)l&=~WS_POPUP; return 0; }     /* like Microsoft's own pages */
static void sheet(int start){ static PROPSHEETPAGEW q[PAGES]; static PROPSHEETHEADERW h; static const WCHAR*const title[PAGES]={L"Buttons",L"Options",L"Keys",L"Schemes",L"Test"}; LOGFONTW lf; WNDCLASSW c; INITCOMMONCONTROLSEX x; int i; HWND s;
  if((s=FindWindowW(0,L"Buttons Properties"))!=0){ SetForegroundWindow(s); return; }
  x.dwSize=sizeof x; x.dwICC=0x1|0x4|0x8; InitCommonControlsEx(&x);
  memset(&lf,0,sizeof lf); lf.lfHeight=-11; lf.lfWeight=400; put(lf.lfFaceName,L"Tahoma"); font=CreateFontIndirectW(&lf);
  memset(&c,0,sizeof c); c.lpfnWndProc=testProc; c.hInstance=inst; c.lpszClassName=L"MedionButtonTest"; RegisterClassW(&c);
  load(&lay); sel=0; last=0; placed=0; size();
  memset(q,0,sizeof q); memset(&h,0,sizeof h);
  for(i=0;i<PAGES;i++){ q[i].dwSize=sizeof q[i]; q[i].dwFlags=8; q[i].hInstance=inst; q[i].pszTemplate=(LPCWSTR)PAGE; q[i].pszTitle=title[i]; q[i].pfnDlgProc=(void*)pageProc; q[i].lParam=i; }
  h.dwSize=sizeof h; h.dwFlags=4|8|0x100; h.hInstance=inst; h.pszCaption=L"Buttons"; h.nPages=PAGES; h.nStartPage=(UINT)(start>=0&&start<PAGES?start:0); h.ppsp=q; h.pfnCallback=(void*)sheetProc;
  PropertySheetW(&h);
  if((s=FindWindowW(SERVICE,0))!=0) PostMessageW(s,MSG_PAUSE,0,0);
  UnregisterClassW(L"MedionButtonTest",inst); DeleteObject(font); }

LONG CALLBACK CPlApplet(HWND w,UINT msg,LPARAM a,LPARAM b){ NEWCPLINFOW*n=(NEWCPLINFOW*)b; CPLINFO*i=(CPLINFO*)b; (void)w;
  switch(msg){
  case 1: return 1;                    /* CPL_INIT */
  case 2: return 1;                    /* CPL_GETCOUNT */
  case 3: i->idIcon=ICON; i->idName=i->idInfo=0; i->lData=ICON; return 0;
  case 8: memset(n,0,sizeof *n);
    n->dwSize=sizeof *n; n->lData=ICON;   /* Explorer loads its picture with the number in lData */
    n->hIcon=LoadIconW(inst,(LPCWSTR)ICON); put(n->szName,L"Buttons"); put(n->szInfo,L"Changes settings for the device buttons"); return 0;
  case 5: sheet((int)((DWORD)a>>16)); return 0; }   /* CPL_DBLCLK, with the number of the tab in the upper half */
  return 0; }

#ifdef PROGRAM   /* the same page as a program that can be started from anywhere (buttons_page.c) */
void start(HINSTANCE);
void start(HINSTANCE h){ inst=h; sheet(0); ExitThread(0); }
#endif
