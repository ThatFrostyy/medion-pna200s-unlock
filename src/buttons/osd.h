/* The two small windows of Buttons.exe: the volume slider at the right side of the screen, and the sign that
   shows which of Alt, Ctrl and Shift is being held. They never take the input away from the program in front. */
#define SLW 46
#define SLH 160
#define TOPSPOT 34                /* the groove: from here down to TOPSPOT+GROOVE */
#define GROOVE 96
#define SHOWTIME 1800
#define SIGNH 20
static HWND slider,sign; static HFONT osdFont; static BOOL dragging,moved; static int gx,gy; static volatile BYTE held; static volatile BOOL letgo;   /* held: bit 0 Shift, 1 Ctrl, 2 Alt */
static volatile BOOL clicks; static void click(void){ PlaySoundW(L"\\Windows\\menusel.wav",0,0x20003); }
static int volumeNow(void){ DWORD v=0; return waveOutGetVolume(0,&v)?0:(int)(v&0xffff); }
static void setVolume(int x){ if(x<0) x=0; if(x>0xffff) x=0xffff; waveOutSetVolume(0,(DWORD)x<<16|(DWORD)x); }
static RECT box(int l,int t,int r,int b){ RECT c; c.left=l; c.top=t; c.right=r; c.bottom=b; return c; }
static void numText(WCHAR*o,int n){ if(n>99) *o++='1'; if(n>9) *o++=(WCHAR)('0'+n/10%10); *o++=(WCHAR)('0'+n%10); *o++='%'; *o=0; }
static void bar(HDC d,int l,int t,int r,int b,COLORREF c){ RECT q=box(l,t,r,b); HBRUSH h=CreateSolidBrush(c); FillRect(d,&q,h); DeleteObject(h); }
static void drawSlider(HDC d,int v){ RECT r=box(0,0,SLW,SLH); WCHAR t[8]; int i,y=TOPSPOT+GROOVE-(int)((DWORD)v*GROOVE/0xffff),m=SLW/2;
  FillRect(d,&r,(HBRUSH)GetSysColorBrush(15|SYSBIT)); DrawEdge(d,&r,5,15);
  r=box(2,5,SLW-2,20); DrawTextW(d,L"Volume",-1,&r,0x25);
  for(i=0;i<=6;i++){ int k=TOPSPOT+i*GROOVE/6; bar(d,m-14,k,m-10,k+1,RGB(0,0,0)); bar(d,m+10,k,m+14,k+1,RGB(0,0,0)); }
  if(y<TOPSPOT+GROOVE) bar(d,m-1,y,m+1,TOPSPOT+GROOVE,RGB(0,0,128));
  r=box(m-2,TOPSPOT-2,m+2,TOPSPOT+GROOVE+2); DrawEdge(d,&r,10,15);
  r=box(m-9,y-5,m+9,y+6); FillRect(d,&r,(HBRUSH)GetSysColorBrush(15|SYSBIT)); DrawEdge(d,&r,5,15);
  numText(t,(int)(((DWORD)v*100+0x7fff)/0xffff)); r=box(2,SLH-21,SLW-2,SLH-5); DrawTextW(d,t,-1,&r,0x25); }
static void signText(WCHAR*o){ static const WCHAR*const n[3]={L"Alt",L"Ctrl",L"Shift"}; int i,k=0; const WCHAR*s;
  for(i=0;i<3;i++) if(held>>(2-i)&1){ if(k++){ *o++=' '; *o++='+'; *o++=' '; } for(s=n[i];*s;) *o++=*s++; }
  for(s=L" locked (tap to release)";*s;) *o++=*s++;
  *o=0; }
static void drawSign(HDC d,int w){ RECT r=box(0,0,w,SIGNH); WCHAR t[48]; HBRUSH b=CreateSolidBrush(RGB(255,255,225)),k; signText(t); FillRect(d,&r,b); DeleteObject(b);     /* the colours of a tooltip */
  k=CreateSolidBrush(0); r=box(0,0,w,1); FillRect(d,&r,k); r=box(0,SIGNH-1,w,SIGNH); FillRect(d,&r,k); r=box(0,0,1,SIGNH); FillRect(d,&r,k); r=box(w-1,0,w,SIGNH); FillRect(d,&r,k); DeleteObject(k);
  r=box(2,1,w-2,SIGNH-1); DrawTextW(d,t,-1,&r,0x25); }
static void paint(HWND w){ PAINTSTRUCT p; RECT r; HDC d=BeginPaint(w,&p),x; HBITMAP m; HGDIOBJ q,f; GetClientRect(w,&r); x=CreateCompatibleDC(d); m=CreateCompatibleBitmap(d,r.right,r.bottom); q=SelectObject(x,m); f=SelectObject(x,osdFont);
  SetBkMode(x,TRANSPARENT); SetTextColor(x,0); if(w==slider) drawSlider(x,volumeNow()); else drawSign(x,r.right);
  BitBlt(d,0,0,r.right,r.bottom,x,0,0,SRCCOPY); SelectObject(x,f); SelectObject(x,q); DeleteObject(m); DeleteDC(x); EndPaint(w,&p); }
static LRESULT CALLBACK osdProc(HWND w,UINT m,WPARAM wp,LPARAM lp){ int x=(SHORT)LOWORD(lp),y=(SHORT)HIWORD(lp); RECT r;
  switch(m){
  case WM_ERASEBKGND: return 1;
  case WM_PAINT: paint(w); return 0;
  case 0x21: return 3;                                       /* WM_MOUSEACTIVATE: stay in the background */
  case WM_TIMER: KillTimer(w,1); if(!dragging) ShowWindow(w,SW_HIDE); return 0;
  case WM_LBUTTONDOWN: dragging=1; moved=0; gx=x; gy=y; SetCapture(w);   /* falls into the next one: the slider jumps to the finger */
  case WM_MOUSEMOVE: if(!dragging) return 0;
    if(w==slider){ y=TOPSPOT+GROOVE-y; if(y<0) y=0; if(y>GROOVE) y=GROOVE; setVolume(y*0xffff/GROOVE); InvalidateRect(w,0,0); return 0; }
    x-=gx; y-=gy; if(!moved&&x*x+y*y<36) return 0;
    moved=1; GetWindowRect(w,&r); MoveWindow(w,r.left+x,r.top+y,r.right-r.left,r.bottom-r.top,1); return 0;
  case WM_LBUTTONUP: if(!dragging) return 0;
    dragging=0; ReleaseCapture(); if(w==slider){ if(clicks) click(); SetTimer(w,1,SHOWTIME,0); } else if(!moved) letgo=1;
    return 0; }
  return DefWindowProcW(w,m,wp,lp); }
static void area(RECT*a){ if(!SystemParametersInfoW(SPI_GETWORKAREA,0,a,0)||a->right<=a->left) *a=box(0,0,GetSystemMetrics(0),GetSystemMetrics(1)); }
static HWND popup(HINSTANCE i,int x,int y,int w,int h){ return CreateWindowExW(8|0x08000000,L"MedionButtonsOsd",L"",WS_POPUP,x,y,w,h,0,0,i,0); }     /* on top, never active */
static void osdOpen(HINSTANCE i){ WNDCLASSW c; LOGFONTW f; int k; static const WCHAR n[]=L"Tahoma"; memset(&c,0,sizeof c); c.lpfnWndProc=osdProc; c.hInstance=i; c.lpszClassName=L"MedionButtonsOsd"; RegisterClassW(&c);
  memset(&f,0,sizeof f); f.lfHeight=-11; f.lfWeight=400; for(k=0;n[k];k++) f.lfFaceName[k]=n[k]; osdFont=CreateFontIndirectW(&f); }
static void front(HWND w){ SetWindowPos(w,(HWND)-1,0,0,0,0,1|2|16|0x40); InvalidateRect(w,0,0); UpdateWindow(w); }     /* shown above everything, not activated */
static void showSlider(HINSTANCE i){ RECT a; if(!slider){ area(&a); slider=popup(i,a.right-SLW-4,a.top+(a.bottom-a.top-SLH)/2,SLW,SLH); } if(!slider) return;
  front(slider); SetTimer(slider,1,SHOWTIME,0); }
static void showSign(HINSTANCE i){ RECT a,r; WCHAR t[48]; HDC d; HGDIOBJ f; int w; if(!held){ if(sign) ShowWindow(sign,SW_HIDE); return; }
  if(!sign){ area(&a); sign=popup(i,a.left+4,a.bottom-SIGNH-4,100,SIGNH); } if(!sign) return;       /* bottom left, just above the taskbar */
  signText(t); d=GetDC(sign); f=SelectObject(d,osdFont); r=box(0,0,0,0); DrawTextW(d,t,-1,&r,0x420); SelectObject(d,f); ReleaseDC(sign,d); w=r.right+14;
  GetWindowRect(sign,&r); MoveWindow(sign,r.left,r.top,w,SIGNH,1); front(sign); }
