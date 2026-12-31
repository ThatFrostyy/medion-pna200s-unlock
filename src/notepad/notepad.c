/* Notepad for Windows CE .NET 4.2 (made for the Medion MDPNA 200S), after the Notepad of Windows 2000.
   Uses the system's own edit box, menu bar, file dialogs and font dialog.
   With -DDESKTOP it builds for normal Windows, for testing. */
#include "ce.h"
#ifdef DESKTOP
#include <commdlg.h>
#define StrMenu(w,m) SetMenu(w,m)
#else
unsigned long long __aeabi_uidivmod(DWORD n,DWORD d){ DWORD q=0,b=1; if(!d) return 0; while(d<n&&!(d>>31)){ d<<=1;b<<=1; } while(b){ if(n>=d){ n-=d;q|=b; } d>>=1;b>>=1; } return (unsigned long long)n<<32|q; }
DWORD __aeabi_uidiv(DWORD n,DWORD d){ return (DWORD)__aeabi_uidivmod(n,d); }
void*memset(void*d,int c,UINT n){ volatile BYTE*p=d; while(n--) *p++=(BYTE)c; return d; }
void __aeabi_memclr(void*d,UINT n){ memset(d,0,n); } void __aeabi_memclr4(void*d,UINT n){ memset(d,0,n); } void __aeabi_memclr8(void*d,UINT n){ memset(d,0,n); }
void*memcpy(void*d,const void*s,UINT n){ BYTE*p=d; const BYTE*q=s; while(n--){ *p++=*q++; __asm__ volatile(""); } return d; }
void __aeabi_memcpy(void*d,const void*s,UINT n){ memcpy(d,s,n); } void __aeabi_memcpy4(void*d,const void*s,UINT n){ memcpy(d,s,n); }
#endif
typedef WCHAR W;
#define PATH 260
#define BIG 1000000          /* largest file, in bytes */
enum{ NEW=1,OPEN,SAVE,SAVEAS,EXIT,UNDO,CUT,COPY,PASTE,DEL,FIND,NEXT,ALL,TIMEDATE,WRAP,FONT,ABOUT };
enum{ ANSI,UTF8,UTF8BOM,UTF16,UTF16BE };
#define ICON 100
#define EDITBOX 200
#define KEY L"Software\\Microsoft\\Notepad"
#define APP L"Notepad"
static HINSTANCE inst; static HWND win,ed,bar,fwin; static HMENU mEdit,mFormat; static HFONT font; static LOGFONTW lf;
static W file[PATH],what[80]; static int kind=ANSI; static BOOL wrap=1,matchcase,up;

static int len(const W*s){ int n=0; while(s[n]) n++; return n; }
static W*add(W*d,const W*s){ while(*s) *d++=*s++; *d=0; return d; }
static void*mem(UINT n){ return LocalAlloc(0x40,n); }
static const W*leaf(const W*p){ const W*l=p; for(;*p;p++) if(*p=='\\') l=p+1; return l; }
static int say(const W*a,const W*b,const W*c,UINT f){ W t[PATH+200]; add(add(add(t,a),b),c); return MessageBoxW(win,t,APP,f); }
static void title(void){ W t[PATH+20]; add(add(t,*file?leaf(file):L"Untitled"),L" - Notepad"); SetWindowTextW(win,t); }

/* ---- text in and out ---- */
static BOOL validutf8(const BYTE*b,UINT n){ UINT i=0; int k; BOOL high=0; while(i<n){ BYTE c=b[i++]; if(c<0x80) continue; high=1; k=c>=0xC2&&c<0xE0?1:(c&0xF0)==0xE0?2:c>=0xF0&&c<0xF5?3:-1; if(k<0) return 0; while(k--) if(i>=n||(b[i++]&0xC0)!=0x80) return 0; } return high; }
/* returns the text with \r\n line ends, or 0. *err: 1 = cannot open, 2 = too large, 3 = no memory */
static W*load(const W*p,int*k,int*err){
  HANDLE h=CreateFileW(p,GENERIC_READ,3,0,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,0); DWORD size,got=0,i,n,m; BYTE*b; W*t,*o; *err=1;
  if(h==INVALID_HANDLE_VALUE) return 0;
  size=GetFileSize(h,0); if(size>BIG){ CloseHandle(h); *err=2; return 0; }
  b=mem(size+4); if(!b){ CloseHandle(h); *err=3; return 0; }
  if(size&&!ReadFile(h,b,size,&got,0)){ CloseHandle(h); LocalFree(b); return 0; }
  CloseHandle(h); t=mem((got+2)*2); if(!t){ LocalFree(b); *err=3; return 0; }
  if(got>=2&&b[0]==0xFF&&b[1]==0xFE){ *k=UTF16; n=got/2-1; for(i=0;i<n;i++) t[i]=(W)(b[2+2*i]|b[3+2*i]<<8); }
  else if(got>=2&&b[0]==0xFE&&b[1]==0xFF){ *k=UTF16BE; n=got/2-1; for(i=0;i<n;i++) t[i]=(W)(b[2+2*i]<<8|b[3+2*i]); }
  else { i=got>=3&&b[0]==0xEF&&b[1]==0xBB&&b[2]==0xBF?3:0; *k=i?UTF8BOM:validutf8(b,got)?UTF8:ANSI; n=got-i?(DWORD)MultiByteToWideChar(*k==ANSI?CP_ACP:CP_UTF8,0,(char*)b+i,(int)(got-i),t,(int)got+1):0;
    if(!n&&got-i){ *k=ANSI; n=got; for(i=0;i<got;i++) t[i]=b[i]; } }   /* no UTF-8 table in this system: show the bytes */
  LocalFree(b); for(i=m=0;i<n;i++) if(t[i]=='\n'&&(!i||t[i-1]!='\r')) m++; else if(t[i]=='\r'&&(i+1==n||t[i+1]!='\n')) m++;
  o=mem((n+m+1)*2); if(!o){ LocalFree(t); *err=3; return 0; }
  for(i=m=0;i<n;i++){ W c=t[i]; if(!c) c=' '; if(c=='\n'){ o[m++]='\r'; o[m++]='\n'; } else if(c=='\r'){ o[m++]='\r'; o[m++]='\n'; if(i+1<n&&t[i+1]=='\n') i++; } else o[m++]=c; }
  o[m]=0; LocalFree(t); return o; }
static BOOL store(const W*p){
  int n=GetWindowTextLengthW(ed),k=kind,i; UINT size; W*t=mem((UINT)(n+2)*2); BYTE*b=0; HANDLE h; DWORD put=0; BOOL lost=0,ok;
  if(!t) goto nomem;
  n=GetWindowTextW(ed,t,n+1);
  if(k==ANSI){ for(i=0;i<n&&t[i]<0x80;i++){} if(i<n){ int q=WideCharToMultiByte(CP_ACP,0,t,n,0,0,0,0); W*u; char*c=mem((UINT)q+1); u=mem((UINT)(n+1)*2); if(!c||!u){ LocalFree(t); goto nomem; }
      WideCharToMultiByte(CP_ACP,0,t,n,c,q,0,0); if(MultiByteToWideChar(CP_ACP,0,c,q,u,n+1)!=n) lost=1; else for(i=0;i<n;i++) if(u[i]!=t[i]) lost=1;
      LocalFree(c); LocalFree(u); if(lost) k=UTF16; } }           /* letters outside the normal code page: keep them, as Unicode */
  if(k==UTF16||k==UTF16BE){ size=(UINT)n*2+2; b=mem(size); if(!b){ LocalFree(t); goto nomem; } b[k==UTF16]=0xFE; b[k!=UTF16]=0xFF; for(i=0;i<n;i++){ b[2+2*i+(k!=UTF16)]=(BYTE)t[i]; b[2+2*i+(k==UTF16)]=(BYTE)(t[i]>>8); } }
  else { UINT cp=k==ANSI?CP_ACP:CP_UTF8,o=k==UTF8BOM?3:0; int q=n?WideCharToMultiByte(cp,0,t,n,0,0,0,0):0; size=(UINT)q+o; b=mem(size+1); if(!b){ LocalFree(t); goto nomem; } if(o){ b[0]=0xEF; b[1]=0xBB; b[2]=0xBF; } if(n) WideCharToMultiByte(cp,0,t,n,(char*)b+o,q,0,0); }
  LocalFree(t);
  h=CreateFileW(p,GENERIC_WRITE,0,0,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,0);
  if(h==INVALID_HANDLE_VALUE){ LocalFree(b); say(L"Cannot create the ",p,L" file.\n\nMake sure that the path and filename are correct.",MB_ICONEXCLAMATION); return 0; }
  ok=!size||(WriteFile(h,b,size,&put,0)&&put==size); CloseHandle(h); LocalFree(b);
  if(!ok){ say(L"Not enough free disk space to complete this operation.\n\nDelete one or more files to increase free space, and then try again.",L"",L"",MB_ICONEXCLAMATION); return 0; }
  kind=k; SendMessageW(ed,EM_SETMODIFY,0,0); return 1;
nomem: say(L"Not enough memory available to complete this operation. Quit one or more applications to increase available memory, and then try again.",L"",L"",MB_ICONEXCLAMATION); return 0; }

/* ---- window ---- */
static void area(RECT*r){ if(!GetVis(r)) SystemParametersInfoW(SPI_GETWORKAREA,0,r,0); }
static void layout(void){ RECT r; int t=0; GetClientRect(win,&r);
#ifndef DESKTOP
  if(bar){ SendMessageW(bar,0x421,0,0); t=CommandBar_Height(bar); }
#endif
  if(ed) MoveWindow(ed,0,t,r.right,r.bottom-t,1); }
static void mkedit(const W*t,BOOL dirty){ HWND old=ed; ed=CreateWindowExW(0,L"EDIT",0,WS_CHILD|WS_VISIBLE|WS_VSCROLL|(wrap?0:WS_HSCROLL|ES_AUTOHSCROLL)|ES_MULTILINE|ES_AUTOVSCROLL|ES_NOHIDESEL|ES_WANTRETURN,0,0,10,10,win,(HMENU)EDITBOX,inst,0);
  SendMessageW(ed,EM_SETLIMITTEXT,0x7FFFFFFE,0); SendMessageW(ed,WM_SETFONT,(WPARAM)font,0); if(t) SetWindowTextW(ed,t); SendMessageW(ed,EM_SETMODIFY,dirty,0); if(old) DestroyWindow(old); layout(); SetFocus(ed); }
static void setfont(void){ HFONT o=font; font=CreateFontIndirectW(&lf); if(ed) SendMessageW(ed,WM_SETFONT,(WPARAM)font,1); if(o) DeleteObject(o); }
static void now(void){ SYSTEMTIME s; W a[120],*p; GetLocalTime(&s); GetTimeFormatW(0x400,2,&s,0,a,50); p=a+len(a); *p++=' '; GetDateFormatW(0x400,1,&s,0,p,50); SendMessageW(ed,EM_REPLACESEL,1,(LPARAM)a); }
static BOOL ask(int id);
static BOOL savechanges(void){ int a; if(!SendMessageW(ed,EM_GETMODIFY,0,0)||(!*file&&!GetWindowTextLengthW(ed))) return 1;
  a=say(L"The text in the ",*file?file:L"Untitled",L" file has changed.\n\nDo you want to save the changes?",MB_YESNOCANCEL|MB_ICONEXCLAMATION); if(a==IDCANCEL) return 0; return a==IDNO||ask(SAVE); }
static void clean(void){ *file=0; kind=ANSI; SetWindowTextW(ed,L""); SendMessageW(ed,EM_SETMODIFY,0,0); title(); }
static void openfile(const W*p,BOOL create){ int e,k; W*t=load(p,&k,&e);
  if(!t){ if(e==1&&create){ if(say(L"Cannot find the ",p,L" file.\n\nDo you want to create a new file?",MB_YESNO|MB_ICONEXCLAMATION)==IDYES){ clean(); add(file,p); title(); } }
    else say(e==1?L"Cannot open the ":e==2?L"The ":L"Not enough memory to open the ",p,e==2?L" file is too large for Notepad.":L" file.",MB_ICONEXCLAMATION);
    return; }
  kind=k; add(file,p); SetWindowTextW(ed,t); SendMessageW(ed,EM_SETMODIFY,0,0); title();
  if(t[0]=='.'&&t[1]=='L'&&t[2]=='O'&&t[3]=='G'&&(t[4]=='\r'||!t[4])){ int n=GetWindowTextLengthW(ed); SendMessageW(ed,EM_SETSEL,(WPARAM)n,n); SendMessageW(ed,EM_REPLACESEL,1,(LPARAM)L"\r\n"); now(); SendMessageW(ed,EM_REPLACESEL,1,(LPARAM)L"\r\n"); SendMessageW(ed,EM_SCROLLCARET,0,0); }
  LocalFree(t); }
/* the file dialogs: OPEN, SAVEAS, and SAVE (which only asks for a name the first time) */
static BOOL ask(int id){ OPENFILENAMEW o; W p[PATH]; BOOL ok;
  if(id==SAVE&&*file) return store(file);
  p[0]=0; if(id!=OPEN&&*file) add(p,file); else add(p,id==OPEN?L"":L"*.txt");
  if(id!=OPEN&&!*file) p[0]=0;
  memset(&o,0,sizeof o); o.lStructSize=sizeof o; o.hwndOwner=win; o.hInstance=inst; o.lpstrFilter=L"Text Documents (*.txt)\0*.txt\0All Files (*.*)\0*.*\0"; o.nFilterIndex=1; o.lpstrFile=p; o.nMaxFile=PATH; o.lpstrDefExt=L"txt";
  o.lpstrTitle=id==OPEN?L"Open":L"Save As"; o.Flags=id==OPEN?OFN_HIDEREADONLY|0x1000:OFN_OVERWRITEPROMPT|OFN_HIDEREADONLY;
  ok=id==OPEN?GetOpenFileNameW(&o):GetSaveFileNameW(&o); SetFocus(ed); if(!ok) return 0;
  if(id==OPEN){ openfile(p,0); return 1; }
  if(!store(p)) return 0;
  add(file,p); title(); return 1; }

/* ---- Find ---- */
static W low(W c){ return matchcase?c:(W)(UINT_PTR)CharLowerW((LPWSTR)(UINT_PTR)c); }
static void find(void){ int n=GetWindowTextLengthW(ed),m=len(what),i,k,hit=-1; DWORD a=0,b=0; W*t; if(!m) return;
  t=mem((UINT)(n+2)*2); if(!t) return;
  n=GetWindowTextW(ed,t,n+1); SendMessageW(ed,EM_GETSEL,(WPARAM)&a,(LPARAM)&b);
  for(i=up?(int)a-1:(int)b;i>=0&&i+m<=n;i+=up?-1:1){ for(k=0;k<m&&low(t[i+k])==low(what[k]);k++){} if(k==m){ hit=i; break; } }
  if(up&&hit<0) for(i=(int)a-m<n-m?(int)a-m:n-m;i>=0;i--){ for(k=0;k<m&&low(t[i+k])==low(what[k]);k++){} if(k==m){ hit=i; break; } }
  LocalFree(t);
  if(hit<0){ W s[120]; add(add(add(s,L"Cannot find \""),what),L"\""); MessageBoxW(fwin?fwin:win,s,APP,MB_ICONINFORMATION); return; }
  SendMessageW(ed,EM_SETSEL,(WPARAM)hit,hit+m); SendMessageW(ed,EM_SCROLLCARET,0,0); }
static HWND ctl(const W*c,const W*t,DWORD s,int x,int y,int w,int h,int id){ HWND e=CreateWindowExW(0,c,t,WS_CHILD|WS_VISIBLE|s,x,y,w,h,fwin,(HMENU)(UINT_PTR)id,inst,0); return e; }
static LRESULT CALLBACK fproc(HWND w,UINT m,WPARAM wp,LPARAM lp){
  switch(m){
  case WM_COMMAND: { int id=LOWORD(wp);
    if(id==10&&HIWORD(wp)==0x300){ W t[80]; GetWindowTextW((HWND)lp,t,80); EnableWindow(GetDlgItem(w,1),*t!=0); }
    if(id==1){ GetWindowTextW(GetDlgItem(w,10),what,80); matchcase=SendMessageW(GetDlgItem(w,11),BM_GETCHECK,0,0)==1; up=SendMessageW(GetDlgItem(w,12),BM_GETCHECK,0,0)==1; find(); }
    if(id==2) DestroyWindow(w);
    return 0; }
  case WM_CLOSE: DestroyWindow(w); return 0;
  case WM_DESTROY: fwin=0; SetFocus(ed); return 0; }
  return DefWindowProcW(w,m,wp,lp); }
static void finddlg(void){ RECT r; int w=300,h=96; HWND e; if(fwin){ SetForegroundWindow(fwin); return; } area(&r);
  fwin=CreateWindowExW(8,L"NotepadFind",L"Find",WS_POPUP|WS_CAPTION|WS_SYSMENU,r.left+(r.right-r.left-w)/2,r.bottom-h-2,w,h,win,0,inst,0); if(!fwin) return;
  ctl(L"STATIC",L"Find what:",0,6,9,64,16,20); e=ctl(L"EDIT",what,WS_BORDER|0x10000|ES_AUTOHSCROLL,72,6,136,20,10);
  ctl(L"BUTTON",L"Find Next",0x10001,214,5,76,22,1); ctl(L"BUTTON",L"Cancel",0x10000,214,31,76,22,2);
  SendMessageW(ctl(L"BUTTON",L"Match case",0x10003,6,40,92,18,11),BM_SETCHECK,matchcase,0); SendMessageW(ctl(L"BUTTON",L"Up",0x30009,108,40,44,18,12),BM_SETCHECK,up,0); SendMessageW(ctl(L"BUTTON",L"Down",0x9,154,40,56,18,13),BM_SETCHECK,!up,0);
  EnableWindow(GetDlgItem(fwin,1),*what!=0); ShowWindow(fwin,SW_SHOW); SetFocus(e); SendMessageW(e,EM_SETSEL,0,-1); }

/* ---- settings, in the same place as on Windows 2000 ---- */
static DWORD get(HKEY k,const W*n,DWORD d){ DWORD t=0,v=0,s=4; return !RegQueryValueExW(k,n,0,&t,(BYTE*)&v,&s)&&t==4?v:d; }
static void settings(BOOL save){ HKEY k; DWORD d;
  if(save){ if(RegCreateKeyExW(HKEY_CURRENT_USER,KEY,0,0,0,0,0,&k,&d)) return; d=(DWORD)wrap; RegSetValueExW(k,L"fWrap",0,4,(BYTE*)&d,4); d=(DWORD)-lf.lfHeight; RegSetValueExW(k,L"lfHeight",0,4,(BYTE*)&d,4); d=(DWORD)lf.lfWeight; RegSetValueExW(k,L"lfWeight",0,4,(BYTE*)&d,4);
    d=lf.lfItalic; RegSetValueExW(k,L"lfItalic",0,4,(BYTE*)&d,4); RegSetValueExW(k,L"lfFaceName",0,1,(BYTE*)lf.lfFaceName,(DWORD)(len(lf.lfFaceName)+1)*2); RegCloseKey(k); return; }
  memset(&lf,0,sizeof lf); lf.lfHeight=-12; lf.lfWeight=400; add(lf.lfFaceName,L"Courier New");
  if(RegOpenKeyExW(HKEY_CURRENT_USER,KEY,0,0x20019,&k)) return;
  wrap=get(k,L"fWrap",1)!=0; d=get(k,L"lfHeight",12); if(d>=6&&d<=72) lf.lfHeight=-(int)d; lf.lfWeight=(LONG)get(k,L"lfWeight",400); lf.lfItalic=(BYTE)get(k,L"lfItalic",0);
  { W n[32]; DWORD t=0,s=sizeof n-2; memset(n,0,sizeof n); if(!RegQueryValueExW(k,L"lfFaceName",0,&t,(BYTE*)n,&s)&&t==1&&*n) add(lf.lfFaceName,n); } RegCloseKey(k); }

static void command(int id){ CHOOSEFONTW c;
  switch(id){
  case NEW: if(savechanges()) clean(); break;
  case OPEN: if(savechanges()) ask(OPEN); break;
  case SAVE: case SAVEAS: ask(id); break;
  case EXIT: PostMessageW(win,WM_CLOSE,0,0); break;
  case UNDO: SendMessageW(ed,EM_UNDO,0,0); break;
  case CUT: SendMessageW(ed,WM_CUT,0,0); break;
  case COPY: SendMessageW(ed,WM_COPY,0,0); break;
  case PASTE: SendMessageW(ed,WM_PASTE,0,0); break;
  case DEL: SendMessageW(ed,WM_CLEAR,0,0); break;
  case ALL: SendMessageW(ed,EM_SETSEL,0,-1); break;
  case FIND: finddlg(); break;
  case NEXT: if(*what) find(); else finddlg(); break;
  case TIMEDATE: now(); break;
  case WRAP: { int n=GetWindowTextLengthW(ed); W*t=mem((UINT)(n+2)*2); if(!t) break; GetWindowTextW(ed,t,n+1); wrap=!wrap; mkedit(t,SendMessageW(ed,EM_GETMODIFY,0,0)!=0); LocalFree(t); CheckMenuItem(mFormat,WRAP,wrap?MF_CHECKED:0); settings(1); break; }
  case FONT: memset(&c,0,sizeof c); c.lStructSize=sizeof c; c.hwndOwner=win; c.lpLogFont=&lf; c.Flags=1|0x40; if(ChooseFontW(&c)){ if(lf.lfHeight>0) lf.lfHeight=-lf.lfHeight; setfont(); settings(1); } SetFocus(ed); break;
  case ABOUT: MessageBoxW(win,L"Notepad\nfor Windows CE .NET\n\nWritten for the Medion MDPNA 200S.",L"About Notepad",MB_ICONINFORMATION); break; } }
static void grey(void){ DWORD a=0,b=0; BOOL clip=0; int i; static const BYTE s[]={CUT,COPY,DEL}; SendMessageW(ed,EM_GETSEL,(WPARAM)&a,(LPARAM)&b);
  for(i=0;i<3;i++) EnableMenuItem(mEdit,s[i],a!=b?0:MF_GRAYED);
  EnableMenuItem(mEdit,UNDO,SendMessageW(ed,EM_CANUNDO,0,0)?0:MF_GRAYED);
  if(OpenClipboard(win)){ clip=GetClipboardData(CF_UNICODETEXT)!=0; CloseClipboard(); } EnableMenuItem(mEdit,PASTE,clip?0:MF_GRAYED); }
static HMENU menu(void){ static const struct{ BYTE id; const W*t; }it[]={
  {0,L"&File"},{NEW,L"&New\tCtrl+N"},{OPEN,L"&Open...\tCtrl+O"},{SAVE,L"&Save\tCtrl+S"},{SAVEAS,L"Save &As..."},{255,0},{EXIT,L"E&xit"},
  {0,L"&Edit"},{UNDO,L"&Undo\tCtrl+Z"},{255,0},{CUT,L"Cu&t\tCtrl+X"},{COPY,L"&Copy\tCtrl+C"},{PASTE,L"&Paste\tCtrl+V"},{DEL,L"De&lete\tDel"},{255,0},{FIND,L"&Find...\tCtrl+F"},{NEXT,L"Find &Next\tF3"},{255,0},{ALL,L"Select &All\tCtrl+A"},{TIMEDATE,L"Time/&Date\tF5"},
  {0,L"F&ormat"},{WRAP,L"&Word Wrap"},{FONT,L"&Font..."},{0,L"&Help"},{ABOUT,L"&About Notepad"}};
  HMENU m=CreateMenu(),p=0; UINT i; for(i=0;i<sizeof it/sizeof*it;i++) if(!it[i].id){ p=CreatePopupMenu(); if(it[i].t[1]=='E') mEdit=p; if(it[i].t[1]=='&') mFormat=p; AppendMenuW(m,MF_POPUP,(UINT_PTR)p,it[i].t); } else AppendMenuW(p,it[i].id==255?MF_SEPARATOR:MF_STRING,it[i].id==255?0:it[i].id,it[i].t);
  CheckMenuItem(mFormat,WRAP,wrap?MF_CHECKED:0); return m; }
static LRESULT CALLBACK proc(HWND w,UINT m,WPARAM wp,LPARAM lp){ RECT r;
  switch(m){
  case WM_CREATE: win=w;
#ifdef DESKTOP
    StrMenu(w,menu());
#else
    bar=CommandBar_Create(inst,w,1); CommandBar_InsertMenubarEx(bar,0,(LPWSTR)menu(),0);
#endif
    mkedit(0,0); return 0;
  case WM_SIZE: layout(); return 0;
  case WM_SETFOCUS: SetFocus(ed); return 0;
  case WM_SETTINGCHANGE: if(wp==224&&GetVis(&r)) MoveWindow(w,r.left,r.top,r.right-r.left,r.bottom-r.top,1); break;   /* on-screen keyboard shown or hidden */
  case WM_INITMENUPOPUP: grey(); break;
  case WM_COMMAND: if(LOWORD(wp)==EDITBOX){ if(HIWORD(wp)==0x500) MessageBoxW(w,L"There is not enough memory for more text.",APP,MB_ICONEXCLAMATION); return 0; } command(LOWORD(wp)); return 0;
  case WM_CLOSE: if(savechanges()) DestroyWindow(w); return 0;
  case WM_DESTROY: PostQuitMessage(0); return 0; }
  return DefWindowProcW(w,m,wp,lp); }
static BOOL keys(MSG*m){ int id=0; if(m->message!=WM_KEYDOWN) return 0;
  if(fwin&&(m->hwnd==fwin||GetParent(m->hwnd)==fwin)) return 0;
  if(m->wParam==VK_F3) id=NEXT; else if(m->wParam==VK_F5) id=TIMEDATE;
  else if(GetKeyState(VK_CONTROL)<0&&GetKeyState(VK_MENU)>=0) switch(m->wParam){ case 'N': id=NEW; break; case 'O': id=OPEN; break; case 'S': id=SAVE; break; case 'F': id=FIND; break; case 'A': id=ALL; break; }
  if(!id) return 0;
  command(id); return 1; }
static int go(HINSTANCE h,const W*cmd){ WNDCLASSW c; MSG m; RECT r; W p[PATH]; int i=0; W q=' ';
  inst=h; settings(0); setfont();
  memset(&c,0,sizeof c); c.lpfnWndProc=proc; c.hInstance=h; c.hIcon=LoadIconW(h,(LPCWSTR)ICON); c.lpszClassName=L"Notepad"; RegisterClassW(&c);
  c.lpfnWndProc=fproc; c.hIcon=0; c.hbrBackground=CreateSolidBrush(RGB(0xd4,0xd0,0xc8)); c.lpszClassName=L"NotepadFind"; RegisterClassW(&c);
#ifndef DESKTOP
  InitCommonControls();
#endif
  area(&r); if(!CreateWindowExW(0,L"Notepad",L"Untitled - Notepad",WS_VISIBLE|WS_CAPTION|WS_SYSMENU|WS_CLIPCHILDREN,r.left,r.top,r.right-r.left,r.bottom-r.top,0,0,h,0)) return 1;
  SendMessageW(win,WM_SETICON,0,(LPARAM)LoadImageW(h,(LPCWSTR)ICON,IMAGE_ICON,16,16,0));
  if(cmd){ while(*cmd==' ') cmd++; if(*cmd=='"'){ q='"'; cmd++; } else q=0; while(*cmd&&*cmd!=q&&i<PATH-1) p[i++]=*cmd++; while(i&&p[i-1]==' ') i--; p[i]=0; if(i) openfile(p,1); }
  while(GetMessageW(&m,0,0,0)>0){ if(keys(&m)||(fwin&&IsDialogMessageW(fwin,&m))) continue; 
#ifndef DESKTOP
    if(IsCommandBarMessage(bar,&m)) continue;
#endif
    TranslateMessage(&m); DispatchMessageW(&m); }
  return 0; }
#ifdef DESKTOP
int WINAPI wWinMain(HINSTANCE h,HINSTANCE p,LPWSTR cmd,int n){ (void)p; (void)n; return go(h,cmd); }
#else
void start(HINSTANCE h,HINSTANCE p,const W*cmd){ ExitThread((DWORD)go(h,cmd)); for(;;); }
#endif
