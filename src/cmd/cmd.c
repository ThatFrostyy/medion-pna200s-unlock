/* cmd.exe: a command prompt for Windows CE 4.2 devices that were built without one.
   It has its own console window, because these devices have no console driver. */
#include "ce.h"
#include <stdarg.h>
typedef WCHAR W; typedef unsigned char B; typedef unsigned int U;
#define NEL(a) ((int)(sizeof(a)/sizeof((a)[0])))
#define PMAX 520
#define LMAX 4096
#define ROWS 512
#define COLS 100
#define VERS L"1.0"

/* ------------------------------------------------------------------ small library */
#ifndef DESKTOP
void*memset(void*d,int c,unsigned long n){ volatile B*p=d; while(n--) *p++=(B)c; return d; }
void*memcpy(void*d,const void*s,unsigned long n){ volatile B*p=d; const B*q=s; while(n--) *p++=*q++; return d; }
void*memmove(void*d,const void*s,unsigned long n){ volatile B*p=d; const B*q=s; if(p<q) while(n--) *p++=*q++; else while(n--) p[n]=q[n]; return d; }
unsigned long long __aeabi_uidivmod(U n,U d){ U q=0,b=1; if(!d) return 0; while(d<n&&!(d>>31)){ d<<=1;b<<=1; } while(b){ if(n>=d){ n-=d;q|=b; } d>>=1;b>>=1; } return (unsigned long long)n<<32|q; }
U __aeabi_uidiv(U n,U d){ return (U)__aeabi_uidivmod(n,d); }
int __aeabi_idiv(int a,int b){ U q=__aeabi_uidiv(a<0?0u-(U)a:(U)a,b<0?0u-(U)b:(U)b); return (a^b)<0?(int)(0u-q):(int)q; }
unsigned long long __aeabi_idivmod(int a,int b){ int q=__aeabi_idiv(a,b); return (unsigned long long)(U)(a-q*b)<<32|(U)q; }
void __aeabi_memcpy(void*d,const void*s,unsigned long n){ memcpy(d,s,n); }
void __aeabi_memcpy4(void*d,const void*s,unsigned long n){ memcpy(d,s,n); }
void __aeabi_memclr(void*d,unsigned long n){ memset(d,0,n); }
void __aeabi_memclr4(void*d,unsigned long n){ memset(d,0,n); }
#else
#include <string.h>
#endif
static int wl(const W*s){ int n=0; while(s[n]) n++; return n; }
static W*wcp(W*d,const W*s){ while((*d=*s++)!=0) d++; return d; }
static void wcpn(W*d,const W*s,int max){ int i; for(i=0;i<max-1&&s[i];i++) d[i]=s[i]; d[i]=0; }
static void wct(W*d,const W*s,int max){ int n=wl(d); if(n<max) wcpn(d+n,s,max-n); }
static W low(W c){ if(c>='A'&&c<='Z') return (W)(c+32); if((c>=0xC0&&c<=0xDE&&c!=0xD7)||(c>=0x410&&c<=0x42F)) return (W)(c+32); if(c>=0x400&&c<=0x40F) return (W)(c+80); if(c>=0x100&&c<0x138&&!(c&1)) return (W)(c+1); if(c>=0x139&&c<0x148&&(c&1)) return (W)(c+1); if(c>=0x14A&&c<0x178&&!(c&1)) return (W)(c+1); if(c>=0x179&&c<0x17E&&(c&1)) return (W)(c+1); return c; }
static int wcmpi(const W*a,const W*b){ while(*a&&low(*a)==low(*b)){ a++;b++; } return (int)low(*a)-(int)low(*b); }
static int wcmps(const W*a,const W*b){ while(*a&&*a==*b){ a++;b++; } return (int)*a-(int)*b; }
static int pre(const W*s,const W*p){ while(*p){ if(low(*s)!=low(*p)) return 0; s++;p++; } return 1; }
static const W*wfind(const W*s,const W*k,int ci){ int i; if(!*k) return s; for(;*s;s++){ for(i=0;k[i]&&(ci?low(s[i])==low(k[i]):s[i]==k[i]);i++){} if(!k[i]) return s; } return 0; }
static const W*rch(const W*s,W c){ const W*r=0; for(;*s;s++) if(*s==c) r=s; return r; }
static int sp(W c){ return c==' '||c=='\t'; }
static int dig(W c){ return c>='0'&&c<='9'; }
static const W*skip(const W*s){ while(sp(*s)) s++; return s; }
static void rtrim(W*s){ int n=wl(s); while(n&&(sp(s[n-1])||s[n-1]=='\r'||s[n-1]=='\n')) s[--n]=0; }
static int num(const W*s,int*v){ int n=0,neg=0; U r=0; if(*s=='-'){ neg=1; s++; } if(s[0]=='0'&&low(s[1])=='x'){ for(s+=2;;s++,n++){ W c=low(*s); if(dig(c)) r=r*16+(U)(c-'0'); else if(c>='a'&&c<='f') r=r*16+(U)(c-'a'+10); else break; } } else for(;dig(*s);s++,n++) r=r*10+(U)(*s-'0'); *v=neg?-(int)r:(int)r; return n>0&&!*s; }
static void*mem(U n){ B*p=LocalAlloc(0x40,n); return p; }
static void fre(void*p){ if(p) LocalFree(p); }
static W*dup(const W*s){ W*p=mem((U)(wl(s)+1)*2); if(p) wcp(p,s); return p; }
static W*utow(W*d,U v,int base){ W t[12]; int n=0; do{ int r=(int)(v%(U)base); t[n++]=(W)(r<10?'0'+r:'a'+r-10); v/=(U)base; }while(v); while(n) *d++=t[--n]; *d=0; return d; }
/* %s %c %d %u %x with width, '-' and '0' flags */
static int vfm(W*o,int max,const W*f,va_list a){ int n=0; while(*f&&n<max-1){ int left=0,zero=0,w=0,l,i; W t[16]; const W*s=t;
  if(*f!='%'){ o[n++]=*f++; continue; } f++; if(*f=='%'){ o[n++]=*f++; continue; }
  for(;;f++) if(*f=='-') left=1; else if(*f=='0') zero=1; else break;
  if(*f=='*'){ w=va_arg(a,int); f++; } else while(dig(*f)) w=w*10+(*f++-'0');
  switch(*f){ case 's': s=va_arg(a,const W*); if(!s) s=L"(null)"; break; case 'c': t[0]=(W)va_arg(a,int); t[1]=0; break; case 'x': utow(t,va_arg(a,U),16); break; case 'u': utow(t,va_arg(a,U),10); break;
    case 'd': { int v=va_arg(a,int); if(v<0){ t[0]='-'; utow(t+1,0u-(U)v,10); } else utow(t,(U)v,10); break; } default: t[0]=*f; t[1]=0; }
  if(*f) f++; l=wl(s); if(!left) for(i=l;i<w&&n<max-1;i++) o[n++]=(W)(zero?'0':' '); for(i=0;i<l&&n<max-1;i++) o[n++]=s[i]; if(left) for(i=l;i<w&&n<max-1;i++) o[n++]=' '; }
  o[n]=0; return n; }
static int fm(W*o,int max,const W*f,...){ va_list a; int n; va_start(a,f); n=vfm(o,max,f,a); va_end(a); return n; }

/* ------------------------------------------------------------------ console window */
static HINSTANCE inst; static HWND win; static HFONT font,uifont; static CRITICAL_SECTION cs; static HANDLE evLine,evKey;
static W scr[ROWS][COLS]; static B att[ROWS][COLS];
static int cl,cx,vt,vr=14,vc=52,cw=6,chh=12,fsize=11,wide=300,follow=1; /* cursor line/column, first visible line, rows, columns */
static volatile int pend,brk,quit,waitKey,editing; static volatile W keyc;
static W ed[1024]; static int el,ep,al,ac; /* line being typed, length, position, where it starts */
static W hist[64][256]; static int hn,hp; static int selA=-1,selB=-1,seldrag; /* selection in cells: line*COLS+col */
static const COLORREF pal[16]={0x000000,0x800000,0x008000,0x808000,0x000080,0x800080,0x008080,0xC0C0C0,0x808080,0xFF4040,0x40FF40,0xFFFF40,0x4040FF,0xFF40FF,0x40FFFF,0xFFFFFF};
static int cbg=0,cfg=7; static B cura=0x80; /* 0x80 = default colour, else palette index */
static W title[128]=L"Command Prompt";
#define BARH 20
static void clrline(int n){ int i; W*s=scr[n%ROWS]; for(i=0;i<COLS;i++){ s[i]=' '; att[n%ROWS][i]=0x80; } }
static void kick(void){ if(!pend){ pend=1; PostMessageW(win,WM_APP+1,0,0); } }
static void nl(void){ cx=0; cl++; clrline(cl); }
static void putch(W c){ if(c=='\n'){ nl(); return; } if(c=='\r'){ cx=0; return; } if(c==8){ if(cx) cx--; return; } if(c=='\t'){ do putch(' '); while(cx%8&&cx<vc); return; } if(c==7){ MessageBeep(0); return; } if(c<32) c='.';
  if(cx>=vc) nl(); scr[cl%ROWS][cx]=c; att[cl%ROWS][cx]=cura; cx++; }
static void conw(const W*s,int n){ int i; EnterCriticalSection(&cs); for(i=0;i<n;i++) putch(s[i]); LeaveCriticalSection(&cs); kick(); }
static void edraw(void){ int i,l0=al; W c; B k=cura; if(al<cl-ROWS+20) return; for(i=l0+1;i<=cl;i++) clrline(i); cl=l0; cx=ac; for(i=ac;i<COLS;i++) scr[cl%ROWS][i]=' '; cura=15; for(i=0;i<el;i++){ c=ed[i]; putch(c<32?(W)'?':c); } cura=k; if(cx>=vc) nl(); }
static void layout(void){ RECT r; int v; GetClientRect(win,&r); vc=(r.right-2)/cw; if(vc>COLS) vc=COLS; if(vc<20) vc=20; v=(r.bottom-BARH)/chh; vr=v<2?2:v; wide=r.right; follow=1; }
static void setfont(void){ LOGFONTW f; TEXTMETRICW t; HDC dc=GetDC(win); HGDIOBJ o; if(font) DeleteObject(font); memset(&f,0,sizeof f); f.lfHeight=-fsize; f.lfWeight=400; f.lfPitchAndFamily=0x31; f.lfCharSet=1; wcp(f.lfFaceName,L"Courier New"); font=CreateFontIndirectW(&f);
  o=SelectObject(dc,font); GetTextMetricsW(dc,&t); cw=t.tmAveCharWidth; chh=t.tmHeight; if(cw<4) cw=4; SelectObject(dc,o); ReleaseDC(win,dc); layout(); }
static void bars(void){ SCROLLINFO s; int lo=cl-ROWS+vr+2; if(lo<0) lo=0; if(follow){ vt=cl-vr+1; } if(vt<lo) vt=lo; if(vt>cl-vr+1) vt=cl-vr+1; if(vt<0) vt=0; memset(&s,0,sizeof s); s.cbSize=sizeof s; s.fMask=15; s.nMin=lo; s.nMax=cl; s.nPage=(UINT)vr; s.nPos=vt; SetScrollInfo(win,SB_VERT,&s,1); }
static const W*const btn[6]={L"Keyb",L"Tab",L"Prev",L"Next",L"Stop",L"Menu"};
static void bcell(int i,RECT*r){ RECT c; GetClientRect(win,&c); r->left=c.right*i/6; r->right=c.right*(i+1)/6; r->top=c.bottom-BARH; r->bottom=c.bottom; }
static HBRUSH bgrey,bback; static int bbackc=-1;
static void paint(HWND w){ PAINTSTRUCT ps; RECT r,c; HDC dc=BeginPaint(w,&ps); int y,x,x2,i,dx[COLS],a=selA,b=selB; HGDIOBJ o; if(a>b){ i=a;a=b;b=i; }
  GetClientRect(w,&c); if(bbackc!=cbg){ if(bback) DeleteObject(bback); bback=CreateSolidBrush(pal[cbg]); bbackc=cbg; } for(i=0;i<COLS;i++) dx[i]=cw;
  EnterCriticalSection(&cs); o=SelectObject(dc,font); SetBkMode(dc,OPAQUE);
  for(y=0;y<vr;y++){ int n=vt+y; W*s=scr[n%ROWS]; B*t=att[n%ROWS]; r.top=y*chh; r.bottom=r.top+chh; if(r.bottom<=ps.rcPaint.top||r.top>=ps.rcPaint.bottom) continue;
    if(n>cl){ r.left=0;r.right=c.right; FillRect(dc,&r,bback); continue; }
    for(x=0;x<vc;x=x2){ int cell=n*COLS+x,sel=a>=0&&a!=b&&cell>=a&&cell<b,cur=editing&&0,k; COLORREF fg,bg; (void)cur; for(x2=x+1;x2<vc&&t[x2]==t[x];x2++){ k=n*COLS+x2; if((a>=0&&a!=b&&k>=a&&k<b)!=sel) break; }
      fg=t[x]&0x80?pal[cfg]:pal[t[x]==15&&cbg==15?0:t[x]&15]; bg=pal[cbg]; if(sel){ COLORREF q=fg; fg=bg; bg=q; } SetTextColor(dc,fg); SetBkColor(dc,bg); r.left=x?1+x*cw:0; r.right=1+x2*cw; ExtTextOutW(dc,1+x*cw,r.top,ETO_OPAQUE|4,&r,s+x,(UINT)(x2-x),dx); }
    r.left=1+vc*cw; r.right=c.right; if(r.left<r.right) FillRect(dc,&r,bback); }
  r.top=vr*chh; r.bottom=c.bottom-BARH; r.left=0; r.right=c.right; if(r.top<r.bottom) FillRect(dc,&r,bback);
  if(editing){ int p=ac+ep,ln=al+p/vc,co=p%vc; if(ln>=vt&&ln<vt+vr){ W ch=scr[ln%ROWS][co]; r.left=1+co*cw; r.right=r.left+cw; r.top=(ln-vt)*chh; r.bottom=r.top+chh; SetTextColor(dc,pal[cbg]); SetBkColor(dc,pal[cfg]); ExtTextOutW(dc,r.left,r.top,ETO_OPAQUE|4,&r,&ch,1,dx); } }
  LeaveCriticalSection(&cs); SelectObject(dc,uifont); SetBkMode(dc,TRANSPARENT); SetTextColor(dc,0);
  for(i=0;i<6;i++){ bcell(i,&r); FillRect(dc,&r,bgrey); DrawEdge(dc,&r,5,15); DrawTextW(dc,btn[i],-1,&r,0x25); }
  SelectObject(dc,o); EndPaint(w,&ps); }
static void seted(const W*s){ wcpn(ed,s,NEL(ed)); el=ep=wl(ed); edraw(); }
static void ins(const W*s){ int n=wl(s),i; if(el+n>=NEL(ed)-1) return; for(i=el;i>=ep;i--) ed[i+n]=ed[i]; for(i=0;i<n;i++) ed[ep+i]=s[i]; el+=n; ep+=n; edraw(); }
static void complete(int); static int tabn; static W tabbase[PMAX]; static int tabat;
static void setclip(const W*s,int n){ W*p=LocalAlloc(0,(U)(n+1)*2); if(!p) return; memcpy(p,s,(U)n*2); p[n]=0; if(OpenClipboard(win)){ EmptyClipboard(); if(!SetClipboardData(CF_UNICODETEXT,p)) LocalFree(p); CloseClipboard(); } else LocalFree(p); }
static void copysel(int all){ int a=selA,b=selB,i,l,n=0; W*o; if(a>b){ i=a;a=b;b=i; } if(all||a<0||a==b){ l=cl-ROWS+1; if(l<0) l=0; a=l*COLS; b=(cl+1)*COLS; } if(b-a>ROWS*COLS) a=b-ROWS*COLS; o=mem((U)(b-a+ROWS*2+4)*2); if(!o) return; EnterCriticalSection(&cs);
  for(l=a/COLS;l<=(b-1)/COLS;l++){ int s=l==a/COLS?a%COLS:0,e=l==(b-1)/COLS?(b-1)%COLS+1:COLS,k; for(k=e;k>s&&scr[l%ROWS][k-1]==' ';k--){} for(i=s;i<k;i++) o[n++]=scr[l%ROWS][i]; if(l<(b-1)/COLS){ o[n++]='\r'; o[n++]='\n'; } }
  LeaveCriticalSection(&cs); setclip(o,n); fre(o); }
static void paste(void){ W*p; if(!OpenClipboard(win)) return; p=GetClipboardData(CF_UNICODETEXT); if(p){ W t[512]; int i,n=0; for(i=0;p[i]&&n<511;i++){ if(p[i]=='\r'||p[i]=='\n'){ if(n) break; continue; } t[n++]=p[i]=='\t'?(W)' ':p[i]; } t[n]=0; if(editing) ins(t); } CloseClipboard(); }
static void enter(void){ if(!editing) return; if(el){ int i,k=-1; for(i=0;i<hn;i++) if(!wcmps(hist[i],ed)) k=i; if(k<0&&hn==NEL(hist)) k=0; if(k>=0){ for(i=k;i<hn-1;i++) wcp(hist[i],hist[i+1]); hn--; } if(el<256) wcp(hist[hn++],ed); } hp=hn; ep=el; edraw(); editing=0; nl(); SetEvent(evLine); }
static void history(int d){ if(!editing) return; if(d<0&&hp>0) hp--; else if(d>0&&hp<hn) hp++; else return; seted(hp<hn?hist[hp]:L""); }
static void dobreak(void){ brk=1; if(waitKey){ keyc=3; SetEvent(evKey); } if(editing){ EnterCriticalSection(&cs); ep=el; edraw(); putch('^'); putch('C'); nl(); el=ep=0; ed[0]=0; editing=0; LeaveCriticalSection(&cs); SetEvent(evLine); } }
static int kb;
static void keyb(int on){ kb=on<0?!kb:on; SipShowIM(kb?1:0); }
static void fit(HWND w){ RECT r,v; SystemParametersInfoW(SPI_GETWORKAREA,0,&r,0); if(GetVis(&v)&&v.bottom<r.bottom&&v.bottom>r.top+80) r.bottom=v.bottom; { static RECT last[2]; RECT*l=&last[w!=win]; if(l->bottom==r.bottom&&l->right==r.right) return; *l=r; }
#ifdef DESKTOP
  if(r.right>320){ r.left=0;r.top=0;r.right=320;r.bottom=214; }
#endif
  MoveWindow(w,r.left,r.top,r.right-r.left,r.bottom-r.top,1); }
static void menu(void){ HMENU m=CreatePopupMenu(); RECT r,q; int c; AppendMenuW(m,MF_STRING,1,L"Copy"); AppendMenuW(m,MF_STRING,2,L"Copy All"); AppendMenuW(m,MF_STRING,3,L"Paste"); AppendMenuW(m,MF_SEPARATOR,0,0); AppendMenuW(m,MF_STRING,4,L"Larger Font"); AppendMenuW(m,MF_STRING,5,L"Smaller Font"); AppendMenuW(m,MF_STRING,6,L"Clear Screen"); AppendMenuW(m,MF_SEPARATOR,0,0); AppendMenuW(m,MF_STRING,7,L"Help"); AppendMenuW(m,MF_STRING,8,L"Exit");
  GetWindowRect(win,&r); GetClientRect(win,&q); c=TrackPopupMenuEx(m,TPM_RETURNCMD|TPM_BOTTOMALIGN|TPM_RIGHTALIGN,r.right-2,r.bottom-BARH-2,win,0); DestroyMenu(m);
  EnterCriticalSection(&cs); switch(c){ case 1: copysel(0); selA=selB=-1; break; case 2: copysel(1); break; case 3: paste(); break; case 4: if(fsize<20) fsize+=2; setfont(); if(editing) edraw(); break; case 5: if(fsize>8) fsize-=2; setfont(); if(editing) edraw(); break; case 6: if(editing){ seted(L"cls"); enter(); } break; case 7: if(editing){ seted(L"help"); enter(); } break; case 8: PostMessageW(win,WM_CLOSE,0,0); } LeaveCriticalSection(&cs); kick(); }
static void bpress(int i){ switch(i){ case 0: keyb(-1); break; case 1: complete(1); break; case 2: history(-1); break; case 3: history(1); break; case 4: dobreak(); break; case 5: menu(); break; } }
static int cellat(int lp){ int x=((short)LOWORD(lp)-1)/cw,y=(short)HIWORD(lp)/chh; if(x<0)x=0; if(x>vc)x=vc; if(y<0)y=0; if(y>=vr)y=vr-1; if(vt+y>cl) y=cl-vt; return (vt+y)*COLS+x; }
static LRESULT CALLBACK proc(HWND w,UINT m,WPARAM wp,LPARAM lp){ int i; RECT r;
  switch(m){
  case WM_PAINT: paint(w); return 0;
  case WM_ERASEBKGND: return 1;
  case WM_SIZE: if(font){ EnterCriticalSection(&cs); i=vc; layout(); if(editing&&i!=vc) edraw(); LeaveCriticalSection(&cs); bars(); InvalidateRect(w,0,0); } return 0;
  case WM_SETTINGCHANGE: fit(w); return 0;
  case WM_TIMER: fit(w); return 0;
  case WM_APP+1: pend=0; bars(); InvalidateRect(w,0,0); return 0;
  case WM_APP+3: SetWindowTextW(w,title); return 0;
  case WM_APP+4: EnterCriticalSection(&cs); if(wp){ int k; cbg=(int)wp>>4&15; k=(int)wp&15; cfg=k; } else setfont(); LeaveCriticalSection(&cs); kick(); return 0;
  case WM_APP+5: keyb((int)wp); return 0;
  case WM_VSCROLL: { SCROLLINFO s; memset(&s,0,sizeof s); s.cbSize=sizeof s; s.fMask=0x17; GetScrollInfo(w,SB_VERT,&s); follow=0; switch(LOWORD(wp)){ case 0: vt--; break; case 1: vt++; break; case 2: vt-=vr-1; break; case 3: vt+=vr-1; break; case 4: case 5: vt=s.nTrackPos; break; } if(vt>=cl-vr+1) follow=1; bars(); InvalidateRect(w,0,0); return 0; }
  case WM_LBUTTONDOWN: for(i=0;i<6;i++){ bcell(i,&r); if((short)LOWORD(lp)>=r.left&&(short)LOWORD(lp)<r.right&&(short)HIWORD(lp)>=r.top){ EnterCriticalSection(&cs); if(i==5){ LeaveCriticalSection(&cs); menu(); return 0; } bpress(i); LeaveCriticalSection(&cs); kick(); return 0; } }
    selA=selB=cellat((int)lp); seldrag=1; SetCapture(w); SetFocus(w); kick(); return 0;
  case WM_MOUSEMOVE: if(seldrag){ selB=cellat((int)lp); kick(); } return 0;
  case WM_LBUTTONUP: if(seldrag){ seldrag=0; ReleaseCapture(); if(selA==selB) selA=selB=-1; kick(); } return 0;
  case WM_KEYDOWN: if(waitKey&&(wp==0x26||wp==0x28||wp==0x22)){ keyc=' '; SetEvent(evKey); return 0; } EnterCriticalSection(&cs); i=1; if(wp!=0x11&&wp!=0x10&&wp!=9) follow=1;
    switch(wp){ case 0x26: history(-1); break; case 0x28: history(1); break; case 0x25: if(ep) ep--; break; case 0x27: if(ep<el) ep++; break; case 0x24: ep=0; break; case 0x23: ep=el; break; case 0x2e: if(editing&&ep<el){ int k; for(k=ep;k<el;k++) ed[k]=ed[k+1]; el--; edraw(); } break;
      case 0x21: vt-=vr-1; follow=0; break; case 0x22: vt+=vr-1; follow=vt>=cl-vr+1; break; default: i=0; } LeaveCriticalSection(&cs); if(i) kick(); return 0;
  case WM_CHAR: { W c=(W)wp; if(c==3){ if(selA>=0&&selA!=selB){ copysel(0); selA=selB=-1; kick(); } else dobreak(); return 0; } if(waitKey){ keyc=c; SetEvent(evKey); return 0; } if(!editing) return 0; EnterCriticalSection(&cs); follow=1; if(c!=9) tabn=0;
      if(c==13) enter(); else if(c==8){ if(ep){ int k; for(k=--ep;k<el;k++) ed[k]=ed[k+1]; el--; edraw(); } } else if(c==27) seted(L""); else if(c==9) complete(GetKeyState(0x10)<0?-1:1); else if(c==22) paste(); else if(c>=32){ W t[2]; t[0]=c; t[1]=0; ins(t); }
      LeaveCriticalSection(&cs); kick(); return 0; }
  case WM_SETFOCUS: if(kb) SipShowIM(1); return 0;
  case WM_CLOSE: quit=1; brk=1; keyb(0); DestroyWindow(w); return 0;
  case WM_DESTROY: PostQuitMessage(0); return 0; }
  return DefWindowProcW(w,m,wp,lp); }

/* ------------------------------------------------------------------ output and input */
typedef struct sink{ int type; HANDLE h; W*b; int n,cap; }SINK; /* 0 console, 1 file, 2 memory, 3 nowhere */
static SINK con,*out=&con; static const W*in; static int inlen,inpos; static int errlev,nulerr; static int cp=1250;
static void buf(SINK*k,const W*s,int n){ if(k->n+n+1>k->cap){ int c=k->cap*2+n+512; W*p=mem((U)c*2); if(!p) return; if(k->b){ memcpy(p,k->b,(U)k->n*2); fre(k->b); } k->b=p; k->cap=c; } memcpy(k->b+k->n,s,(U)n*2); k->n+=n; k->b[k->n]=0; }
static void fput(HANDLE h,const W*s,int n){ char t[772]; int i=0,k; U d; while(i<n){ k=0; while(i<n&&k<764){ U c=s[i++]; if(c=='\n'&&(i<2||s[i-2]!='\r')) t[k++]='\r'; if(c<0x80) t[k++]=(char)c; else if(c<0x800){ t[k++]=(char)(0xC0|c>>6); t[k++]=(char)(0x80|(c&63)); } else { t[k++]=(char)(0xE0|c>>12); t[k++]=(char)(0x80|(c>>6&63)); t[k++]=(char)(0x80|(c&63)); } } if(!WriteFile(h,t,(DWORD)k,(DWORD*)&d,0)||d!=(U)k){ brk=1; return; } } }
static void emit(const W*s,int n){ if(out->type==1) fput(out->h,s,n); else if(out->type==2) buf(out,s,n); else if(!out->type) conw(s,n); }
static void ps(const W*s){ emit(s,wl(s)); }
static void pf(const W*f,...){ static W t[1400]; W*p=t; va_list a; int n; va_start(a,f); n=vfm(p,NEL(t),f,a); va_end(a); emit(p,n); }
static void col(int c){ cura=c<0?0x80:(B)c; }
static void er(const W*f,...){ W t[700]; va_list a; int n; errlev=1; if(nulerr) return; va_start(a,f); n=vfm(t,NEL(t)-1,f,a); va_end(a); t[n++]='\n'; col(12); conw(t,n); col(-1); }
static void oserr(const W*what){ DWORD e=GetLastError(); const W*s=0; switch(e){ case 2: s=L"File not found"; break; case 3: s=L"Path not found"; break; case 5: s=L"Access denied, read-only or part of the ROM"; break; case 18: s=L"No files found"; break; case 32: s=L"In use by another program"; break; case 80: case 183: s=L"Already exists"; break; case 112: s=L"Disk full"; break; case 145: s=L"Folder is not empty"; break; case 123: s=L"The variable name is not valid."; break; case 193: s=L"Not a program for this device"; break; case 1155: s=L"No program opens this type of file"; break; case 14: case 8: s=L"Not enough storage is available to process this command."; break; case 19: s=L"Write protected"; break; }
  if(s) er(L"%s: %s",what,s); else er(L"%s: error %u",what,e); }
static W getkey(void){ W c; ResetEvent(evKey); waitKey=1; WaitForSingleObject(evKey,0xffffffffu); waitKey=0; c=keyc; return c; }
static int readline(const W*prompt,W*o,int max){ conw(prompt,wl(prompt)); EnterCriticalSection(&cs); if(cx>vc-8&&cx>20) nl(); al=cl; ac=cx; el=ep=0; ed[0]=0; hp=hn; follow=1; ResetEvent(evLine); editing=1; LeaveCriticalSection(&cs); kick(); WaitForSingleObject(evLine,0xffffffffu); wcpn(o,ed,max); return !quit; }
static int yes(const W*f,const W*a,int*all){ W t[600],k; if(all&&*all) return 1; fm(t,NEL(t),f,a); for(;;){ conw(t,wl(t)); { const W*q=all?L" (Yes/No/All)? ":L" (Yes/No)? "; conw(q,wl(q)); } k=low(getkey()); if(k==3||quit){ conw(L"\n",1); brk=1; return 0; } if(k>=32){ conw(&k,1); } conw(L"\n",1); if(k=='y'||k=='d') return 1; if(k=='n'||k==27) return 0; if(k=='a'&&all){ *all=1; return 1; } } }
/* whole text file as 16-bit text: UTF-16, UTF-8 or the chcp code page */
static B*loadraw(const W*p,U*n){ HANDLE h=CreateFileW(p,GENERIC_READ,3,0,OPEN_EXISTING,0,0); B*b; U s; DWORD d=0; if(h==INVALID_HANDLE_VALUE) return 0; s=GetFileSize(h,0); if(s>0x600000u){ CloseHandle(h); return 0; } b=mem(s+4); if(b&&(!ReadFile(h,b,s,&d,0)||d!=s)){ fre(b); b=0; } CloseHandle(h); if(n) *n=s; return b; }
static int isutf8(const B*b,U n){ U i=0; int k,any=0; while(i<n){ B c=b[i++]; if(c<0x80) continue; k=c>=0xC2&&c<0xE0?1:c>=0xE0&&c<0xF0?2:0; if(!k) return 0; any=1; while(k--){ if(i>=n||(b[i]&0xC0)!=0x80) return 0; i++; } } return any; }
static W*loadtext(const W*p,int*len,int*kind){ U n,i,o=0; B*b=loadraw(p,&n); W*w; if(kind) *kind=0; if(!b) return 0;
  if(n>=2&&b[0]==0xFF&&b[1]==0xFE){ w=mem(n+2); if(w){ memcpy(w,b+2,n-2); o=n/2-1; } if(kind) *kind=2; }
  else { w=mem(n*2+2); if(w){ i=n>=3&&b[0]==0xEF&&b[1]==0xBB&&b[2]==0xBF?3:0; if(i||isutf8(b,n)){ if(kind) *kind=1; while(i<n){ U c=b[i++]; if(c>=0xE0&&i+1<n){ c=(c&15)<<12|(U)(b[i]&63)<<6|(U)(b[i+1]&63); i+=2; } else if(c>=0xC0&&i<n){ c=(c&31)<<6|(U)(b[i]&63); i++; } w[o++]=(W)c; } }
      else { int k=n?MultiByteToWideChar((UINT)cp,0,(char*)b,(int)n,w,(int)n):0; if(!k&&n) k=MultiByteToWideChar(CP_ACP,0,(char*)b,(int)n,w,(int)n); o=(U)k; } } }
  fre(b); if(w){ w[o]=0; if(len) *len=(int)o; } return w; }

/* ------------------------------------------------------------------ variables and paths */
static W*vars[128]; static W cwd[PMAX]=L"\\";
static const W*getv(const W*n){ int i,k=wl(n); static W t[PMAX]; SYSTEMTIME s; for(i=0;i<NEL(vars);i++) if(vars[i]&&pre(vars[i],n)&&vars[i][k]=='=') return vars[i]+k+1;
  if(!wcmpi(n,L"CD")) return cwd; if(!wcmpi(n,L"ERRORLEVEL")){ fm(t,30,L"%d",errlev); return t; } if(!wcmpi(n,L"RANDOM")){ static U r; r=r*1103515245u+12345u+GetTickCount(); utow(t,r>>16&0x7fff,10); return t; }
  if(!wcmpi(n,L"DATE")){ GetLocalTime(&s); GetDateFormatW(0x400,1,&s,0,t,60); return t; } if(!wcmpi(n,L"TIME")){ GetLocalTime(&s); fm(t,30,L"%02d:%02d:%02d",s.wHour,s.wMinute,s.wSecond); return t; } return 0; }
static void setv(const W*n,const W*v){ int i,k=wl(n),f=-1; for(i=0;i<NEL(vars);i++){ if(!vars[i]){ if(f<0) f=i; } else if(pre(vars[i],n)&&vars[i][k]=='='){ fre(vars[i]); vars[i]=0; if(f<0) f=i; } } if(!v||!*v) return; if(f<0){ er(L"Out of environment space."); return; } vars[f]=mem((U)(k+wl(v)+2)*2); if(vars[f]){ W*p=wcp(vars[f],n); *p++='='; wcp(p,v); } }
/* makes a full path: applies the current folder, "." and "..", and removes quotes */
static W*full(const W*s,W*o){ W t[PMAX]; int i=0,n=0,k; if(*s!='\\'&&*s!='/') { wcpn(t,cwd,PMAX); if(t[wl(t)-1]!='\\') wct(t,L"\\",PMAX); } else t[0]=0; k=wl(t); for(;*s&&k<PMAX-1;s++) if(*s!='"') t[k++]=*s=='/'?(W)'\\':*s; t[k]=0;
  while(t[i]){ int a; while(t[i]=='\\') i++; a=i; while(t[i]&&t[i]!='\\') i++; k=i-a; if(!k) break; if(k==1&&t[a]=='.') continue; if(k==2&&t[a]=='.'&&t[a+1]=='.'){ while(n&&o[n-1]!='\\') n--; if(n) n--; continue; } o[n++]='\\'; memcpy(o+n,t+a,(U)k*2); n+=k; } if(!n) o[n++]='\\'; o[n]=0; return o; }
static int isroot(const W*p){ return p[0]=='\\'&&!p[1]; }
static DWORD attr(const W*p){ return isroot(p)?16:GetFileAttributesW(p); }
static int isdir(const W*p){ DWORD a=attr(p); return a!=0xffffffffu&&(a&16); }
static int exists(const W*p){ return attr(p)!=0xffffffffu; }
static int wild(const W*s){ for(;*s;s++) if(*s=='*'||*s=='?') return 1; return 0; }
static void join(W*o,const W*d,const W*f){ wcpn(o,d,PMAX); if(!*o||o[wl(o)-1]!='\\') wct(o,L"\\",PMAX); wct(o,f,PMAX); }
static void split(const W*p,W*dir,W*name){ const W*r=rch(p,'\\'); int n=r?(int)(r-p):0; if(n>PMAX-1) n=PMAX-1; memcpy(dir,p,(U)n*2); dir[n]=0; if(!n) wcp(dir,L"\\"); wcpn(name,r?r+1:p,PMAX); }
static int match(const W*s,const W*p){ if(!*p) return !*s; if(*p=='*'){ while(p[1]=='*') p++; if(!wcmps(p,L"*.*")) return 1; for(;;s++){ if(match(s,p+1)) return 1; if(!*s) return 0; } } return *s&&(*p=='?'||low(*s)==low(*p))&&match(s+1,p+1); }
/* sorted folder listing */
typedef struct{ W name[260]; DWORD at,size; FILETIME t; }ENT;
typedef struct{ ENT**e; int n,cap; }LIST;
static int skipdot(const W*n){ return n[0]=='.'&&(!n[1]||(n[1]=='.'&&!n[2])); }
static void lfree(LIST*l){ int i; for(i=0;i<l->n;i++) fre(l->e[i]); fre(l->e); l->e=0; l->n=l->cap=0; }
static int ecmp(ENT*a,ENT*b,int ord){ int d=(int)(b->at&16)-(int)(a->at&16),r=0; if(ord!='x'&&d) return d; if(ord=='s') r=a->size<b->size?1:a->size>b->size?-1:0; else if(ord=='d') r=a->t.dwHighDateTime!=b->t.dwHighDateTime?(a->t.dwHighDateTime<b->t.dwHighDateTime?1:-1):a->t.dwLowDateTime<b->t.dwLowDateTime?1:a->t.dwLowDateTime>b->t.dwLowDateTime?-1:0; return r?r:wcmpi(a->name,b->name); }
static int list(const W*dir,const W*pat,LIST*l,int ord){ WIN32_FIND_DATAW*f=mem(sizeof*f); W*p=mem(PMAX*2); HANDLE h; int i,g; l->e=0;l->n=l->cap=0; if(!f||!p) return 0; join(p,dir,L"*"); h=FindFirstFileW(p,f);
  if(h!=INVALID_HANDLE_VALUE){ do{ ENT*e; if(skipdot(f->cFileName)||!match(f->cFileName,pat)) continue; if(l->n==l->cap){ int c=l->cap?l->cap*2:32; ENT**q=mem((U)c*sizeof*q); if(!q) break; if(l->e){ memcpy(q,l->e,(U)l->n*sizeof*q); fre(l->e); } l->e=q; l->cap=c; } e=mem(sizeof*e); if(!e) break; wcpn(e->name,f->cFileName,260); e->at=f->dwFileAttributes; e->size=f->nFileSizeLow; e->t=f->ftLastWriteTime; l->e[l->n++]=e; }while(!brk&&FindNextFileW(h,f)); FindClose(h); }
  for(g=l->n/2;g>0;g/=2) for(i=g;i<l->n;i++){ ENT*x=l->e[i]; int j=i; while(j>=g&&ecmp(l->e[j-g],x,ord)>0){ l->e[j]=l->e[j-g]; j-=g; } l->e[j]=x; }
  fre(f); fre(p); return l->n; }
/* arguments: quoted words, /options */
typedef struct{ W b[LMAX]; W*v[64]; int n; W o[24][24]; int on; }ARGS;
static ARGS*args(const W*s){ ARGS*a=mem(sizeof*a); int k=0,q=0; if(!a) return 0; while(*(s=skip(s))){ int start=k,isq=*s=='"'; if(a->n>=64) break; while(*s&&k<LMAX-2&&(q||!sp(*s))){ if(*s=='"') q=!q; else a->b[k++]=*s; if(!q&&!isq&&s[1]=='/'&&a->b[start]=='/'){ s++; break; } s++; } q=0; a->b[k++]=0; if(a->b[start]=='/'&&!isq){ if(a->on<24) wcpn(a->o[a->on++],a->b+start+1,24); } else a->v[a->n++]=a->b+start; } return a; }
static int opt(ARGS*a,const W*o){ int i; for(i=0;i<a->on;i++) if(!wcmpi(a->o[i],o)) return 1; return 0; }

/* ------------------------------------------------------------------ commands: files */
typedef void(*FN)(const W*);
static void need(const W*c){ er(L"The syntax of the command is incorrect. Type: help %s",c); }
static void ftime(const FILETIME*t,W*o){ FILETIME l; SYSTEMTIME s; int n; FileTimeToLocalFileTime(t,&l); o[0]=0; if(!FileTimeToSystemTime(&l,&s)) return; n=GetDateFormatW(0x400,0,&s,L"dd.MM.yyyy",o,20); if(n>0) fm(o+wl(o),12,L" %02d:%02d",s.wHour,s.wMinute); }
static void c_cd(const W*s){ W p[PMAX]; s=skip(s); if(low(s[0])=='/'&&low(s[1])=='d') s=skip(s+2); if(!*s){ pf(L"%s\n",cwd); return; } full(s,p); rtrim(p); if(!isdir(p)){ er(L"The system cannot find the path specified: %s",p); return; } { W d[PMAX],n[PMAX]; /* use the real upper and lower case */ if(!isroot(p)){ LIST l; split(p,d,n); if(list(d,n,&l,0)==1){ join(p,d,l.e[0]->name); } lfree(&l); } } wcp(cwd,p); }
static int pgl; static int page(int on){ if(!on||out->type||++pgl<vr-1) return !brk; pgl=0; ps(L"-- More --"); { W k=getkey(); ps(L"\r          \r"); if(k==3||k==27||low(k)=='q') brk=1; } return !brk; }
static U dfiles,ddirs,dbytes,dkb;
static void dirone(const W*d,const W*pat,ARGS*a,int ord){ LIST l; int i,b=opt(a,L"b"),s=opt(a,L"s"),w=opt(a,L"w"),p=opt(a,L"p"),all=opt(a,L"a")||opt(a,L"ah"),onlyd=opt(a,L"ad"),x=0; U nf=0,nb=0; W t[40]; list(d,pat,&l,ord);
  if(!b&&(l.n||!s)){ pf(L"\n %s\n\n",d); page(p);page(p);page(p); }
  for(i=0;i<l.n&&!brk;i++){ ENT*e=l.e[i]; if((e->at&(FILE_ATTRIBUTE_HIDDEN|4))==FILE_ATTRIBUTE_HIDDEN&&!all) continue; if(onlyd&&!(e->at&16)) continue; if(e->at&16) ddirs++; else { nf++; nb+=e->size; dkb+=e->size>>10; dbytes+=e->size&1023; }
    if(b){ if(s) pf(L"%s%s%s\n",d,isroot(d)?L"":L"\\",e->name); else pf(L"%s\n",e->name); page(p); }
    else if(w){ int n=wl(e->name)+(e->at&16?2:0),cwid=vc/2-1; if(x&&(n>cwid||x>cwid+1)){ ps(L"\n"); x=0; page(p); } if(e->at&16) pf(L"[%s]",e->name); else ps(e->name); if(x==0&&n<=cwid){ for(;n<=cwid;n++) ps(L" "); x=cwid+1; } else { ps(L"\n"); x=0; page(p); } }
    else { ftime(&e->t,t); if(e->at&16) pf(L"%s  <DIR>     ",t); else pf(L"%s %10u ",t,e->size); if(e->at&16&&!out->type) col(11); pf(L"%s",e->name); col(-1); ps(L"\n"); page(p); } }
  if(x) ps(L"\n"); if(!b&&(nf||!s)) pf(L"%27u bytes, %u files\n",nb,nf); dfiles+=nf; lfree(&l);
  if(s&&!brk){ list(d,L"*",&l,0); for(i=0;i<l.n&&!brk;i++) if(l.e[i]->at&16){ W*q=mem(PMAX*2); if(q){ join(q,d,l.e[i]->name); if(wl(q)<PMAX-40) dirone(q,pat,a,ord); fre(q); } } lfree(&l); } }
static int freekb(const W*p,U*f,U*t){ ULARGE_INTEGER a,b,c; if(!GetDiskFreeSpaceExW(p,&a,&b,&c)) return 0; *f=a.LowPart>>10|a.HighPart<<22; *t=b.LowPart>>10|b.HighPart<<22; return 1; }
static void c_dir(const W*s){ ARGS*a=args(s); W p[PMAX],d[PMAX],n[PMAX]; int i=0,ord='n'; if(!a) return; if(opt(a,L"os")||opt(a,L"o:s")) ord='s'; if(opt(a,L"od")||opt(a,L"o:d")) ord='d'; pgl=0; dfiles=ddirs=dbytes=dkb=0;
  do{ full(a->n?a->v[i]:L".",p); if(isdir(p)){ wcp(d,p); wcp(n,L"*"); } else { split(p,d,n); if(!isdir(d)){ er(L"The system cannot find the path specified: %s",d); break; } if(!wild(n)&&!opt(a,L"s")&&!exists(p)){ er(L"File Not Found: %s",p); break; } } dirone(d,n,a,ord); }while(++i<a->n&&!brk);
  if(!opt(a,L"b")&&!brk&&!errlev){ U f,t; if(opt(a,L"s")) pf(L"\n Total: %u files, %u KB, %u folders\n",dfiles,dkb+(dbytes>>10),ddirs); if(freekb(d,&f,&t)) pf(L"%27u KB free\n",f); } fre(a); }
static int mkpath(W*p){ int i; if(isdir(p)) return 1; for(i=1;p[i];i++) if(p[i]=='\\'){ p[i]=0; if(!isdir(p)&&!CreateDirectoryW(p,0)){ p[i]='\\'; return 0; } p[i]='\\'; } return CreateDirectoryW(p,0)!=0; }
static void c_md(const W*s){ ARGS*a=args(s); W p[PMAX]; int i; if(!a) return; if(!a->n) need(L"md"); for(i=0;i<a->n;i++){ full(a->v[i],p); if(exists(p)) er(L"A file or folder already exists: %s",p); else if(!mkpath(p)) oserr(p); } fre(a); }
static int deltree(const W*p){ LIST l; int i,ok=1; W*q=mem(PMAX*2); if(!q) return 0; list(p,L"*",&l,0); for(i=0;i<l.n&&!brk;i++){ join(q,p,l.e[i]->name); if(l.e[i]->at&16) ok&=deltree(q); else { if(l.e[i]->at&1) SetFileAttributesW(q,FILE_ATTRIBUTE_NORMAL); if(!DeleteFileW(q)){ oserr(q); ok=0; } } } lfree(&l); fre(q); if(brk) return 0; if(ok&&!RemoveDirectoryW(p)){ oserr(p); ok=0; } return ok; }
static int guarded(const W*p){ return isroot(p)||!wcmpi(p,L"\\Windows")||!wcmpi(p,L"\\My Flash Disk")||!wcmpi(p,L"\\Storage Card"); }
static void c_rd(const W*s){ ARGS*a=args(s); W p[PMAX]; int i; if(!a) return; if(!a->n) need(L"rd"); for(i=0;i<a->n&&!brk;i++){ full(a->v[i],p); if(!isdir(p)) er(L"The system cannot find the path specified: %s",p); else if(guarded(p)) er(L"Access is denied. %s is a system folder.",p); else if(opt(a,L"s")){ if(opt(a,L"q")||yes(L"Delete %s and everything in it",p,0)) deltree(p); } else if(!RemoveDirectoryW(p)) oserr(p); } if(!isdir(cwd)) wcp(cwd,L"\\"); fre(a); }
static int ndone,fquiet,fall;
static void delin(const W*d,const W*pat,int sub){ LIST l; int i; W*p=mem(PMAX*2); if(!p) return; list(d,pat,&l,0); for(i=0;i<l.n&&!brk;i++) if(!(l.e[i]->at&16)){ join(p,d,l.e[i]->name); if(fquiet==2&&(l.e[i]->at&1)) SetFileAttributesW(p,FILE_ATTRIBUTE_NORMAL); if(DeleteFileW(p)) ndone++; else oserr(p); } lfree(&l);
  if(sub){ list(d,L"*",&l,0); for(i=0;i<l.n&&!brk;i++) if(l.e[i]->at&16){ join(p,d,l.e[i]->name); delin(p,pat,1); } lfree(&l); } fre(p); }
static void c_del(const W*s){ ARGS*a=args(s); W p[PMAX],d[PMAX],n[PMAX]; int i; if(!a) return; if(!a->n) need(L"del"); ndone=0; for(i=0;i<a->n&&!brk;i++){ full(a->v[i],p); if(isdir(p)){ wcp(d,p); wcp(n,L"*"); } else split(p,d,n); if(!wild(n)&&!opt(a,L"s")&&!exists(p)){ er(L"File Not Found: %s",p); continue; } if((!wcmps(n,L"*")||!wcmps(n,L"*.*"))&&!opt(a,L"q")&&!yes(L"Delete all files in %s",d,0)) continue; fquiet=opt(a,L"f")?2:1; delin(d,n,opt(a,L"s")); } if(ndone!=1&&a->n) pf(L"%d file(s) deleted\n",ndone); fre(a); }
static void newname(const W*src,const W*pat,W*o){ /* ren *.txt *.bak */ const W*se=rch(src,'.'),*pe=rch(pat,'.'); int k=0,i,j; int sn=se?(int)(se-src):wl(src),pn=pe?(int)(pe-pat):wl(pat); for(i=j=0;i<pn;i++){ if(pat[i]=='*'){ while(j<sn) o[k++]=src[j++]; } else if(pat[i]=='?'){ if(j<sn) o[k++]=src[j++]; } else { o[k++]=pat[i]; j++; } } if(pe){ const W*x=se?se+1:L""; pe++; o[k++]='.'; for(i=j=0;pe[i];i++){ if(pe[i]=='*'){ while(x[j]) o[k++]=x[j++]; } else if(pe[i]=='?'){ if(x[j]) o[k++]=x[j++]; } else { o[k++]=pe[i]; if(x[j]) j++; } } if(o[k-1]=='.') k--; } o[k]=0; }
static int copy1(const W*f,const W*t){ if(!wcmpi(f,t)){ er(L"The file cannot be copied onto itself: %s",f); return 0; } if(exists(t)&&!fall){ if(!yes(L"Overwrite %s",t,&fall)) return 0; } if(!CopyFileW(f,t,0)){ oserr(t); return 0; } { DWORD at=GetFileAttributesW(f); if(at!=0xffffffffu) SetFileAttributesW(t,(at&7)|32); } ndone++; return 1; }
static void copytree(const W*f,const W*t,const W*pat,int sub){ LIST l; int i; W*p,*q; if(brk||wl(t)>PMAX-40) return; p=mem(PMAX*2);q=mem(PMAX*2); if(!p||!q) return; list(f,L"*",&l,0); for(i=0;i<l.n&&!brk;i++){ join(p,f,l.e[i]->name); join(q,t,l.e[i]->name); if(l.e[i]->at&16){ if(sub) copytree(p,q,pat,1); } else if(match(l.e[i]->name,pat)){ if(!isdir(t)&&!mkpath((W*)t)){ oserr(t); break; } pf(L"%s\n",p); copy1(p,q); } } lfree(&l); fre(p); fre(q); }
static void c_copy(const W*s){ ARGS*a=args(s); W p[PMAX],t[PMAX],d[PMAX],n[PMAX],q[PMAX],m[PMAX]; int todir; if(!a) return; ndone=0; fall=opt(a,L"y"); if(a->n<1){ need(L"copy"); fre(a); return; } full(a->v[0],p); full(a->n>1?a->v[1]:L".",t);
  { const W*z=a->n>1?a->v[1]:L"."; todir=isdir(t)||z[wl(z)-1]=='\\'; }
  if(isdir(p)&&opt(a,L"s")){ int k=wl(p); if(pre(t,p)&&(t[k]=='\\'||!t[k])) er(L"Cannot perform a cyclic copy."); else copytree(p,t,L"*",1); }
  else { LIST l; int i; if(isdir(p)){ wcp(d,p); wcp(n,L"*"); } else split(p,d,n); if(opt(a,L"s")) copytree(d,t,n,1); else { list(d,n,&l,0); if(todir&&!isdir(t)&&!mkpath(t)) oserr(t); else { W td[PMAX],tn[PMAX]; split(t,td,tn); for(i=0;i<l.n&&!brk;i++) if(!(l.e[i]->at&16)){ join(q,d,l.e[i]->name); if(todir) join(m,t,l.e[i]->name); else { W z[PMAX]; newname(l.e[i]->name,tn,z); join(m,td,z); } if(l.n>1) pf(L"%s\n",l.e[i]->name); copy1(q,m); } } if(!l.n) er(L"File Not Found: %s",p); lfree(&l); } }
  pf(L"%d file(s) copied\n",ndone); fre(a); }
static void c_xcopy(const W*s){ W t[LMAX]; wcpn(t,s,LMAX-4); wct(t,L" /s",LMAX); c_copy(t); }
static void c_move(const W*s){ ARGS*a=args(s); W p[PMAX],t[PMAX],d[PMAX],n[PMAX],q[PMAX],m[PMAX]; int i,todir; LIST l; if(!a) return; if(a->n<2){ need(L"move"); fre(a); return; } ndone=0; fall=opt(a,L"y"); full(a->v[0],p); full(a->v[1],t); todir=isdir(t); if(guarded(p)){ er(L"Access is denied. %s is a system folder.",p); fre(a); return; } split(p,d,n); list(d,n,&l,0); if(!l.n) er(L"File Not Found: %s",p);
  for(i=0;i<l.n&&!brk;i++){ join(q,d,l.e[i]->name); if(todir) join(m,t,l.e[i]->name); else wcp(m,t); if(!wcmps(q,m)) continue; if(exists(m)&&wcmpi(q,m)){ if(isdir(m)){ er(L"A file or folder already exists: %s",m); continue; } if(!yes(L"Overwrite %s",m,&fall)) continue; DeleteFileW(m); }
    if(MoveFileW(q,m)) ndone++; else if(l.e[i]->at&16){ int b=ndone; fall=1; copytree(q,m,L"*",1); if(!errlev&&!brk&&(ndone>b||mkpath(m))&&deltree(q)) ndone=b+1; } else { int f=fall; fall=1; if(copy1(q,m)&&!DeleteFileW(q)) oserr(q); fall=f; } }
  lfree(&l); pf(L"%d file(s) moved\n",ndone); fre(a); }
static void c_ren(const W*s){ ARGS*a=args(s); W p[PMAX],d[PMAX],n[PMAX],q[PMAX],m[PMAX],z[PMAX]; int i; LIST l; if(!a) return; if(a->n<2){ need(L"ren"); fre(a); return; } if(rch(a->v[1],'\\')){ er(L"The new name cannot contain a path. Use the move command."); fre(a); return; } full(a->v[0],p); split(p,d,n); list(d,n,&l,0); if(!l.n) er(L"File Not Found: %s",p); for(i=0;i<l.n&&!brk;i++){ join(q,d,l.e[i]->name); newname(l.e[i]->name,a->v[1],z); join(m,d,z); if(!MoveFileW(q,m)) oserr(m); } lfree(&l); fre(a); }
static void c_attrib(const W*s){ ARGS*a=args(s); W p[PMAX],d[PMAX],n[PMAX],q[PMAX]; int i,k; DWORD on=0,off=0; LIST l; const W*file=L"*"; if(!a) return; for(i=0;i<a->n;i++){ const W*v=a->v[i]; if((v[0]=='+'||v[0]=='-')&&v[1]&&!v[2]){ W c=low(v[1]); DWORD b=c=='r'?1:c=='h'?2:c=='s'?4:c=='a'?32:0; if(v[0]=='+') on|=b; else off|=b; } else file=v; }
  full(file,p); split(p,d,n); list(d,n,&l,0); if(!l.n) er(L"File Not Found: %s",p); for(k=0;k<l.n&&!brk;k++){ DWORD t=l.e[k]->at; join(q,d,l.e[k]->name); if(on||off){ if(!SetFileAttributesW(q,((t&39)|on)&~off?((t&39)|on)&~off:128)) oserr(q); } else pf(L"%c%c%c%c%c%c  %s\n",t&16?'D':' ',t&32?'A':' ',t&4?'S':' ',t&2?'H':' ',t&1?'R':' ',t&0x40?'M':' ',l.e[k]->name); } lfree(&l); fre(a); }
static void treein(const W*d,int depth,int files){ LIST l; int i,k; W*p=mem(PMAX*2); if(!p) return; list(d,L"*",&l,0); for(i=0;i<l.n&&!brk;i++) if((l.e[i]->at&16)||files){ for(k=0;k<depth;k++) ps(L"|  "); pf(L"%s%s\n",l.e[i]->at&16?L"+--":L"|  ",l.e[i]->name); if(l.e[i]->at&16){ join(p,d,l.e[i]->name); if(depth<20) treein(p,depth+1,files); } } lfree(&l); fre(p); }
static void c_tree(const W*s){ ARGS*a=args(s); W p[PMAX]; if(!a) return; full(a->n?a->v[0]:L".",p); if(!isdir(p)) er(L"The system cannot find the path specified: %s",p); else { pf(L"%s\n",p); treein(p,0,opt(a,L"f")); } fre(a); }
/* text from the files named, or from the pipe */
static W*input(const W*name,int*n){ W p[PMAX]; W*t; if(name){ full(name,p); t=loadtext(p,n,0); if(!t){ if(isdir(p)) er(L"Access is denied. %s is a folder.",p); else oserr(p); } return t; } if(!in){ er(L"No file name was specified."); return 0; } *n=inlen-inpos; t=mem((U)(*n+1)*2); if(t){ memcpy(t,in+inpos,(U)*n*2); } inpos=inlen; return t; }
static int eachfile(ARGS*a,int from,void(*fn)(const W*,W*,int,ARGS*),const W*cmd){ int i,k,n,c=0; W*t; if(a->n<=from){ if(!in){ need(cmd); return 0; } t=input(0,&n); if(t){ fn(0,t,n,a); fre(t); } return 1; } for(i=from;i<a->n&&!brk;i++){ W p[PMAX],d[PMAX],m[PMAX],q[PMAX]; LIST l; full(a->v[i],p); if(!wild(a->v[i])){ t=input(a->v[i],&n); if(t){ fn(a->n>from+1?p:0,t,n,a); fre(t); c++; } continue; } split(p,d,m); list(d,m,&l,0); if(!l.n) er(L"File Not Found: %s",p); for(k=0;k<l.n&&!brk;k++) if(!(l.e[k]->at&16)){ join(q,d,l.e[k]->name); t=loadtext(q,&n,0); if(t){ fn(q,t,n,a); fre(t); c++; } } lfree(&l); } return c; }
static int nextl(W*t,int n,int*pos,W**l){ int a=*pos,i; if(a>=n) return 0; for(i=a;i<n&&t[i]!='\n';i++){} *pos=i+1; *l=t+a; if(i<n) t[i]=0; if(i>a&&t[i-1]=='\r') t[i-1]=0; return 1; }
static void typ(const W*f,W*t,int n,ARGS*a){ int i=0; (void)a; if(f) pf(L"\n-- %s --\n",f); while(i<n&&!brk){ int k=n-i>256?256:n-i,j; for(j=0;j<k;j++) if(t[i+j]=='\r'&&!out->type) t[i+j]=0; { int b=i; for(j=0;j<=k;j++) if(j==k||(!t[i+j]&&!out->type)){ if(i+j>b) emit(t+b,i+j-b); b=i+j+1; } } i+=k; } if(n&&t[n-1]!='\n'&&!out->type) ps(L"\n"); }
static void c_type(const W*s){ ARGS*a=args(s); if(a){ eachfile(a,0,typ,L"type"); fre(a); } }
static void mor(const W*f,W*t,int n,ARGS*a){ int p=0; W*l; (void)a; if(f) pf(L"-- %s --\n",f); while(!brk&&nextl(t,n,&p,&l)){ int k=wl(l)/vc; pf(L"%s\n",l); while(k-->0) pgl++; page(1); } }
static void c_more(const W*s){ ARGS*a=args(s); pgl=0; if(a){ eachfile(a,0,mor,L"more"); fre(a); } }
static int fhits;
static void fnd(const W*f,W*t,int n,ARGS*a){ int p=0,ln=0,c=0,i=opt(a,L"i"),v=opt(a,L"v"),nn=opt(a,L"n"),cc=opt(a,L"c"); W*l; while(!brk&&nextl(t,n,&p,&l)){ ln++; if((wfind(l,a->v[0],i)!=0)==!v){ c++; if(cc) continue; if(f&&c==1) pf(L"-- %s --\n",f); if(nn) pf(L"[%d]",ln); pf(L"%s\n",l); } } if(cc) pf(L"%s%s%d\n",f?f:L"",f?L": ":L"",c); fhits+=c; }
static void c_find(const W*s){ ARGS*a=args(s); if(!a) return; if(!a->n) need(L"find"); else { fhits=0; eachfile(a,1,fnd,L"find"); if(!errlev) errlev=fhits?0:1; } fre(a); }
static void srt(const W*f,W*t,int n,ARGS*a){ W**v,*l; int p=0,c=0,i,g,r=opt(a,L"r"); (void)f; for(i=0;i<n;i++) if(t[i]=='\n') c++; v=mem((U)(c+2)*sizeof*v); if(!v) return; c=0; while(nextl(t,n,&p,&l)) v[c++]=l; for(g=c/2;g>0;g/=2) for(i=g;i<c;i++){ W*x=v[i]; int j=i; while(j>=g&&(r?wcmpi(x,v[j-g]):wcmpi(v[j-g],x))>0){ v[j]=v[j-g]; j-=g; } v[j]=x; } for(i=0;i<c&&!brk;i++) pf(L"%s\n",v[i]); fre(v); }
static void c_sort(const W*s){ ARGS*a=args(s); if(a){ eachfile(a,0,srt,L"sort"); fre(a); } }
static void wco(const W*f,W*t,int n,ARGS*a){ int i,l=0,w=0,b=0; (void)a; for(i=0;i<n;i++){ if(t[i]=='\n') l++; if(t[i]>32){ if(!b) w++; b=1; } else b=0; } if(n&&t[n-1]!='\n') l++; pf(L"%d lines, %d words, %d characters  %s\n",l,w,n,f?f:L""); }
static void c_wc(const W*s){ ARGS*a=args(s); if(a){ eachfile(a,0,wco,L"wc"); fre(a); } }
static void clp(const W*f,W*t,int n,ARGS*a){ (void)f;(void)a; setclip(t,n); }
static void c_clip(const W*s){ ARGS*a=args(s); if(a){ eachfile(a,0,clp,L"clip"); fre(a); } }
static void c_hex(const W*s){ ARGS*a=args(s); W p[PMAX],t[100]; U n,i; int j,w=vc>=70?16:8; B*b; if(!a) return; if(!a->n){ need(L"hex"); fre(a); return; } full(a->v[0],p); b=loadraw(p,&n); if(!b) oserr(p); else { for(i=0;i<n&&!brk;i+=(U)w){ int k=fm(t,100,L"%06x ",i); for(j=0;j<w;j++) k+=i+(U)j<n?fm(t+k,100-k,L"%02x ",b[i+(U)j]):fm(t+k,100-k,L"   "); for(j=0;j<w&&i+(U)j<n;j++){ B c=b[i+(U)j]; t[k++]=(W)(c>=32&&c<127?c:'.'); } t[k]=0; pf(L"%s\n",t); } fre(b); } fre(a); }
static void c_fc(const W*s){ ARGS*a=args(s); W p[PMAX],q[PMAX]; U n=0,m=0,i,d=0; B*x,*y; if(!a) return; if(a->n<2){ need(L"fc"); fre(a); return; } x=loadraw(full(a->v[0],p),&n); y=loadraw(full(a->v[1],q),&m); if(!x||!y) er(L"Cannot open %s",!x?p:q); else { for(i=0;i<n&&i<m;i++) if(x[i]!=y[i]&&d++<10) pf(L"%08x: %02x %02x\n",i,x[i],y[i]); if(n!=m) pf(L"Files are different sizes: %u and %u bytes\n",n,m); if(!d&&n==m) ps(L"FC: no differences encountered\n"); else { pf(L"%u bytes are different\n",d); errlev=1; } } fre(x); fre(y); fre(a); }
static void c_touch(const W*s){ ARGS*a=args(s); int i; W p[PMAX]; if(!a) return; if(!a->n) need(L"touch"); for(i=0;i<a->n;i++){ HANDLE h=CreateFileW(full(a->v[i],p),GENERIC_WRITE,1,0,OPEN_ALWAYS,0x80,0); if(h==INVALID_HANDLE_VALUE) oserr(p); else { SYSTEMTIME t; FILETIME f; GetSystemTime(&t); SystemTimeToFileTime(&t,&f); SetFileTime(h,0,0,&f); CloseHandle(h); } } fre(a); }

/* ------------------------------------------------------------------ commands: system */
static void two(const W*a,const W*b){ pf(L"%-13s %s\n",a,b); }
static void c_ver(const W*s){ OSVERSIONINFOW v; (void)s; memset(&v,0,sizeof v); v.dwOSVersionInfoSize=sizeof v; GetVersionExW(&v); pf(L"\nWindows CE %u.%u build %u\nCommand Prompt " VERS L"\n",(U)v.dwMajorVersion,(U)v.dwMinorVersion,(U)v.dwBuildNumber); }
static void battery(W*o){ SYSTEM_POWER_STATUS b; W t[20]; memset(&b,0,sizeof b); o[0]=0; if(!GetSystemPowerStatusEx(&b,1)){ wcp(o,L"unknown"); return; } if(b.BatteryLifePercent<=100) fm(t,20,L"%d%%",b.BatteryLifePercent); else wcp(t,L"level unknown"); fm(o,80,L"%s, %s%s",t,b.ACLineStatus==1?L"charger connected":L"on battery",b.BatteryFlag!=255&&(b.BatteryFlag&8)?L", charging":L""); }
static void c_battery(const W*s){ W t[80]; (void)s; battery(t); pf(L"%s\n",t); }
static void c_mem(const W*s){ MEMORYSTATUS m; (void)s; memset(&m,0,sizeof m); m.dwLength=sizeof m; GlobalMemoryStatus(&m); pf(L"Program memory: %u KB free of %u KB (%u%% used)\n",(U)(m.dwAvailPhys>>10),(U)(m.dwTotalPhys>>10),(U)m.dwMemoryLoad);
#ifndef DESKTOP
  { DWORD d[2]; if(GetStoreInformation(d)) pf(L"Storage memory: %u KB free of %u KB\n",(U)d[1]>>10,(U)d[0]>>10); }
#endif
  }
static void c_df(const W*s){ LIST l; int i; U f,t; W p[PMAX]; (void)s; if(freekb(L"\\",&f,&t)) pf(L"%-20s %8u KB free of %u KB\n",L"\\ (memory)",f,t); list(L"\\",L"*",&l,0); for(i=0;i<l.n;i++) if((l.e[i]->at&0x110)==0x110){ join(p,L"\\",l.e[i]->name); if(freekb(p,&f,&t)) pf(L"%-20s %8u KB free of %u KB\n",p,f,t); } lfree(&l); }
static void c_sysinfo(const W*s){ OSVERSIONINFOW v; W t[128]; U u=GetTickCount()/1000; MEMORYSTATUS m; memset(&v,0,sizeof v); v.dwOSVersionInfoSize=sizeof v; GetVersionExW(&v); (void)s; t[0]=0; SystemParametersInfoW(258,NEL(t)*2,t,0); two(L"Device",t[0]?t:L"unknown"); fm(t,128,L"Windows CE %u.%u build %u",(U)v.dwMajorVersion,(U)v.dwMinorVersion,(U)v.dwBuildNumber); two(L"System",t); fm(t,128,L"%d x %d",GetSystemMetrics(0),GetSystemMetrics(1)); two(L"Screen",t); m.dwLength=sizeof m; GlobalMemoryStatus(&m); fm(t,128,L"%u KB free of %u KB",(U)(m.dwAvailPhys>>10),(U)(m.dwTotalPhys>>10)); two(L"Memory",t); battery(t); two(L"Battery",t); fm(t,128,L"%u h %u min since start",u/3600,u/60%60); two(L"Running",t); fm(t,128,L"%s %s",getv(L"DATE"),L""); { W z[40]; wcpn(z,getv(L"DATE"),40); fm(t,128,L"%s %s",z,getv(L"TIME")); } two(L"Date",t); ps(L"\n"); c_df(L""); }
typedef struct{ DWORD size,usage,pid; 
#ifdef DESKTOP
 ULONG_PTR heap;
#else
 DWORD heap;
#endif
 DWORD mod,threads,ppid; LONG pri; DWORD flags; W exe[260]; DWORD base,key; }PE32;
typedef HANDLE(WINAPI*SNAP)(DWORD,DWORD); typedef BOOL(WINAPI*PNEXT)(HANDLE,PE32*); typedef BOOL(WINAPI*SCLOSE)(HANDLE);
static int procs(int(*fn)(PE32*,void*),void*u){ 
#ifdef DESKTOP
  HMODULE h=LoadLibraryW(L"kernel32.dll"); SNAP s=(SNAP)(void*)GetProcAddress(h,"CreateToolhelp32Snapshot"); PNEXT f=(PNEXT)(void*)GetProcAddress(h,"Process32FirstW"),n=(PNEXT)(void*)GetProcAddress(h,"Process32NextW"); SCLOSE c=(SCLOSE)(void*)GetProcAddress(h,"CloseHandle");
#else
  HMODULE h=LoadLibraryW(L"toolhelp.dll"); SNAP s=h?(SNAP)GetProcAddressW(h,L"CreateToolhelp32Snapshot"):0; PNEXT f=h?(PNEXT)GetProcAddressW(h,L"Process32First"):0,n=h?(PNEXT)GetProcAddressW(h,L"Process32Next"):0; SCLOSE c=h?(SCLOSE)GetProcAddressW(h,L"CloseToolhelp32Snapshot"):0;
#endif
  PE32*p=mem(sizeof*p); HANDLE k; int r=0; if(!s||!f||!n||!c||!p){ er(L"The process list is not available."); fre(p); return 0; } k=s(2,0); if(k==INVALID_HANDLE_VALUE){ er(L"The process list is not available."); fre(p); return 0; } memset(p,0,sizeof*p); p->size=sizeof*p;
#ifdef DESKTOP
  p->size=568;
#endif
  if(f(k,p)) do{ r+=fn(p,u); }while(n(k,p)); c(k); fre(p); return r; }
static int pshow(PE32*p,void*u){ (void)u; pf(L"%08x %4u  %s\n",(U)p->pid,(U)p->threads,p->exe); return 1; }
static void c_ps(const W*s){ (void)s; ps(L"PID   threads  program\n"); pf(L"%d programs running\n",procs(pshow,0)); }
static const W*const sysp[]={L"nk.exe",L"filesys.exe",L"gwes.exe",L"device.exe"};
typedef struct{ const W*n; U pid; int force; }KILL;
static int pkill(PE32*p,void*u){ KILL*k=u; HANDLE h; int i; W t[PMAX]; wcpn(t,k->n,PMAX-6); if(!rch(t,'.')) wct(t,L".exe",PMAX); if(p->pid!=k->pid&&wcmpi(p->exe,t)&&wcmpi(p->exe,k->n)) return 0; for(i=0;i<NEL(sysp);i++) if(!wcmpi(p->exe,sysp[i])){ er(L"Access is denied. %s is a system process.",p->exe); return 1; } h=OpenProcess(1,0,p->pid); if(!h||!TerminateProcess(h,1)) oserr(p->exe); else pf(L"SUCCESS: %s has been terminated.\n",p->exe); if(h) CloseHandle(h); return 1; }
static void c_kill(const W*s){ ARGS*a=args(s); int i,v; KILL k; if(!a) return; if(!a->n) need(L"kill"); for(i=0;i<a->n;i++){ W h[40]; k.n=a->v[i]; k.pid=0; fm(h,40,L"0x%s",k.n); if(wl(k.n)<=8&&num(h,&v)) k.pid=(U)v; if(!procs(pkill,&k)) er(L"The process %s was not found.",k.n); } fre(a); }
static void c_date(const W*s){ SYSTEMTIME t; int v[3],i; W b[100]; GetLocalTime(&t); s=skip(s); if(!*s||*s=='/'){ GetDateFormatW(0x400,2,&t,0,b,100); pf(L"%s\n",b); return; } for(i=0;i<3;i++){ v[i]=0; while(dig(*s)) v[i]=v[i]*10+(*s++-'0'); if(i<2&&*s) s++; } if(v[0]>31){ i=v[0];v[0]=v[2];v[2]=i; } if(v[2]<100) v[2]+=2000; t.wDay=(WORD)v[0]; t.wMonth=(WORD)v[1]; t.wYear=(WORD)v[2]; if(v[0]<1||v[0]>31||v[1]<1||v[1]>12||v[2]<1980||v[2]>2099||!SetLocalTime(&t)) er(L"The system cannot accept the date entered. Example: date 31.12.2026"); }
static void c_time(const W*s){ SYSTEMTIME t; int v[3]={0,0,0},i; GetLocalTime(&t); s=skip(s); if(!*s||*s=='/'){ pf(L"%02d:%02d:%02d\n",t.wHour,t.wMinute,t.wSecond); return; } for(i=0;i<3&&*s;i++){ while(dig(*s)) v[i]=v[i]*10+(*s++-'0'); if(*s) s++; } if(i<2||v[0]>23||v[1]>59||v[2]>59){ er(L"The system cannot accept the time entered. Example: time 21:30"); return; } t.wHour=(WORD)v[0];t.wMinute=(WORD)v[1];t.wSecond=(WORD)v[2]; if(!SetLocalTime(&t)) oserr(L"time"); }
static void c_shutdown(const W*s){ ARGS*a=args(s); if(!a) return; if(opt(a,L"r")){ if(opt(a,L"y")||yes(L"Restart the device%s",L"",0)){ Sleep(200);
#ifndef DESKTOP
  KernelIoControl(0x0101003Cu,0,0,0,0,0);
#endif
  er(L"The device could not be restarted."); } } else if(opt(a,L"s")){
#ifndef DESKTOP
  GwesPowerOffSystem();
#endif
  } else need(L"shutdown"); fre(a); }
static void c_reboot(const W*s){ (void)s; c_shutdown(L"/r"); }
static void c_volume(const W*s){ int v; DWORD d=0; s=skip(s); if(!*s){ waveOutGetVolume(0,&d); pf(L"%u%%\n",((U)(d&0xffff)*100+32767)/65535); return; } if(!num(s,&v)||v<0||v>100){ er(L"Enter a number from 0 to 100."); return; } d=(DWORD)v*65535u/100u; waveOutSetVolume(0,d<<16|d); }
static void c_play(const W*s){ W p[PMAX]; s=skip(s); if(!*s){ need(L"play"); return; } full(s,p); if(!exists(p)) er(L"File Not Found: %s",p); else if(!PlaySoundW(p,0,0x20000)) er(L"Cannot play %s. Only .wav files are supported.",p); }
static void c_keyb(const W*s){ s=skip(s); PostMessageW(win,WM_APP+5,(WPARAM)(!wcmpi(s,L"on")?1:!wcmpi(s,L"off")?0:-1),0); }
static void c_shot(const W*s){ ARGS*a=args(s); W p[PMAX]; int v=0,w=GetSystemMetrics(0),h=GetSystemMetrics(1),i,line=(w*3+3)&~3; HDC dc,m; HBITMAP b; BITMAPINFO bi; void*bits=0; HGDIOBJ o; HANDLE f; DWORD d; B hd[54]; if(!a) return; if(!a->n){ need(L"shot"); fre(a); return; } full(a->v[0],p); if(!rch(p,'.')) wct(p,L".bmp",PMAX); if(a->n>1&&num(a->v[1],&v)&&v>0) for(i=0;i<v*10&&!brk;i++) Sleep(100);
  dc=GetDC(0); m=CreateCompatibleDC(dc); memset(&bi,0,sizeof bi); bi.bmiHeader.biSize=40; bi.bmiHeader.biWidth=w; bi.bmiHeader.biHeight=h; bi.bmiHeader.biPlanes=1; bi.bmiHeader.biBitCount=24; b=CreateDIBSection(dc,&bi,0,&bits,0,0); if(!b||!bits) er(L"Not enough storage is available to process this command."); else { o=SelectObject(m,b); BitBlt(m,0,0,w,h,dc,0,0,SRCCOPY); SelectObject(m,o); memset(hd,0,54); hd[0]='B';hd[1]='M'; { U z=(U)(54+line*h),*q; B*t=(B*)&bi.bmiHeader; q=&z; memcpy(hd+2,q,4); hd[10]=54; memcpy(hd+14,t,40); }
    f=CreateFileW(p,GENERIC_WRITE,0,0,CREATE_ALWAYS,0x80,0); if(f==INVALID_HANDLE_VALUE) oserr(p); else { if(!WriteFile(f,hd,54,&d,0)||!WriteFile(f,bits,(DWORD)(line*h),&d,0)||d!=(DWORD)(line*h)) oserr(p); else pf(L"Saved %s\n",p); CloseHandle(f); } } if(b) DeleteObject(b); DeleteDC(m); ReleaseDC(0,dc); fre(a); }

/* registry: reg query|add|delete */
static HKEY hive(const W**s){ static const struct{ const W*n,*l; int i; }h[]={{L"HKCR",L"HKEY_CLASSES_ROOT",0},{L"HKCU",L"HKEY_CURRENT_USER",1},{L"HKLM",L"HKEY_LOCAL_MACHINE",2},{L"HKU",L"HKEY_USERS",3}}; static HKEY k[4]; int i; k[0]=HKEY_CLASSES_ROOT;k[1]=HKEY_CURRENT_USER;k[2]=HKEY_LOCAL_MACHINE;k[3]=HKEY_USERS; for(i=0;i<4;i++){ int n=wl(h[i].n),m=wl(h[i].l); if(pre(*s,h[i].l)&&((*s)[m]=='\\'||!(*s)[m])) n=m; else if(!(pre(*s,h[i].n)&&((*s)[n]=='\\'||!(*s)[n]))) continue; *s+=n; if(**s=='\\') (*s)++; return k[h[i].i]; } return 0; }
static const W*rty(DWORD t){ return t==1?L"REG_SZ":t==2?L"REG_EXPAND_SZ":t==3?L"REG_BINARY":t==4?L"REG_DWORD":t==7?L"REG_MULTI_SZ":t==21?L"REG_MUI_SZ":L"REG_OTHER"; }
static void regshow(HKEY k,const W*path,int sub){ HKEY h; DWORD i,n,t,d; W nm[260]; B*b=mem(4100); if(!b) return; if(RegOpenKeyExW(k,path,0,0x20019,&h)){ er(L"The system was unable to find the specified registry key."); fre(b); return; } pf(L"\n[%s]\n",*path?path:L"(root)");
  for(i=0;!brk;i++){ LONG r; n=260; d=4096; memset(b,0,4100); r=RegEnumValueW(h,i,nm,&n,0,&t,b,&d); if(r==259) break; if(r&&r!=234) break; pf(L"  %s  %s  ",n?nm:L"(Default)",rty(t)); if(r==234) ps(L"(very long)"); else if(t==4&&d>=4){ U v; memcpy(&v,b,4); pf(L"0x%x (%u)",v,v); } else if(t==1||t==2||t==21) ps((W*)(void*)b); else if(t==7){ W*q=(W*)(void*)b; while(*q){ ps(q); ps(L" | "); q+=wl(q)+1; } } else for(n=0;n<d&&n<64;n++) pf(L"%02x ",b[n]); ps(L"\n"); }
  for(i=0;!brk;i++){ n=260; if(RegEnumKeyExW(h,i,nm,&n,0,0,0,0)) break; if(sub){ W*q=mem(PMAX*2); if(q){ wcpn(q,path,PMAX); if(*q) wct(q,L"\\",PMAX); wct(q,nm,PMAX); regshow(k,q,1); fre(q); } } else pf(L"  \\%s\n",nm); } RegCloseKey(h); fre(b); }
static LONG regdel(HKEY k,const W*p,int depth){ HKEY h; W nm[260]; DWORD n; if(depth>30) return 1; if(!RegOpenKeyExW(k,p,0,0xF003F,&h)){ for(;;){ LONG r; n=260; if(RegEnumKeyExW(h,0,nm,&n,0,0,0,0)) break; r=regdel(h,nm,depth+1); if(r){ RegCloseKey(h); return r; } } RegCloseKey(h); } return RegDeleteKeyW(k,p); }
static void c_reg(const W*s){ int n=0,i,q,k; const W*p,*v=0,*t=L"REG_SZ",*d=0; int force=0,sub=0; HKEY h,o; LONG r; W(*x)[PMAX]=mem(12*PMAX*2); if(!x) return; while(*(s=skip(s))&&n<12){ q=0; for(k=0;*s&&(q||!sp(*s));s++){ if(*s=='\\'&&s[1]=='"'&&q){ if(!s[2]||sp(s[2])){ if(k<PMAX-1) x[n][k++]='\\'; continue; } s++; if(k<PMAX-1) x[n][k++]='"'; continue; } if(*s=='"') q=!q; else if(k<PMAX-1) x[n][k++]=*s; } x[n++][k]=0; }
  if(n<2){ need(L"reg"); fre(x); return; } p=x[1]; h=hive(&p); if(!h){ er(L"Invalid key name. It must begin with HKLM, HKCU, HKCR or HKU."); fre(x); return; }
  for(i=2;i<n;i++){ if(!wcmpi(x[i],L"/v")&&i+1<n) v=x[++i]; else if(!wcmpi(x[i],L"/ve")) v=L""; else if(!wcmpi(x[i],L"/t")&&i+1<n) t=x[++i]; else if(!wcmpi(x[i],L"/d")&&i+1<n) d=x[++i]; else if(!wcmpi(x[i],L"/f")||!wcmpi(x[i],L"/y")) force=1; else if(!wcmpi(x[i],L"/s")) sub=1; }
  if(!wcmpi(x[0],L"query")){ if(v){ B b[1026]; DWORD z=1024,ty=0; memset(b,0,sizeof b); if(RegOpenKeyExW(h,p,0,0x20019,&o)){ er(L"The system was unable to find the specified registry key."); } else { if(RegQueryValueExW(o,v,0,&ty,b,&z)) er(L"The system was unable to find the specified registry value."); else if(ty==4){ U u; memcpy(&u,b,4); pf(L"%u\n",u); } else if(ty==1||ty==2) pf(L"%s\n",(W*)(void*)b); else { for(i=0;i<(int)z;i++) pf(L"%02x ",b[i]); ps(L"\n"); } RegCloseKey(o); } } else regshow(h,p,sub); }
  else if(!wcmpi(x[0],L"add")){ r=RegCreateKeyExW(h,p,0,0,0,0xF003F,0,&o,0); if(r) er(L"The registry key could not be created. Error %d",(int)r); else { if(v||d){ if(!wcmpi(t,L"REG_DWORD")||!wcmpi(t,L"dword")){ int u=0; if(!d||!num(d,&u)) er(L"Invalid data. REG_DWORD requires a number."); else r=RegSetValueExW(o,v?v:L"",0,4,(B*)&u,4); } else if(!wcmpi(t,L"REG_BINARY")||!wcmpi(t,L"binary")){ B b[260]; int hi=-1; k=0; for(;d&&*d&&k<260;d++){ W c=low(*d); int g=dig(c)?c-'0':c>='a'&&c<='f'?c-'a'+10:-1; if(g<0) continue; if(hi<0) hi=g; else { b[k++]=(B)(hi<<4|g); hi=-1; } } r=RegSetValueExW(o,v?v:L"",0,3,b,(DWORD)k); } else r=RegSetValueExW(o,v?v:L"",0,!wcmpi(t,L"REG_EXPAND_SZ")?2:1,(B*)(void*)(d?d:L""),(DWORD)(wl(d?d:L"")+1)*2); if(r) er(L"The registry value could not be written. Error %d",(int)r); } RegCloseKey(o); if(!errlev) ps(L"The operation completed successfully.\n"); } }
  else if(!wcmpi(x[0],L"delete")){ if(v){ if(RegOpenKeyExW(h,p,0,0xF003F,&o)) er(L"The system was unable to find the specified registry key."); else { if(RegDeleteValueW(o,v)) er(L"The system was unable to find the specified registry value."); else ps(L"The operation completed successfully.\n"); RegCloseKey(o); } } else if(!*p) er(L"Access is denied. A registry root cannot be deleted."); else if(force||yes(L"Delete the key %s and everything in it",x[1],0)){ r=regdel(h,p,0); if(r) er(L"The registry key could not be deleted. Error %d",(int)r); else ps(L"The operation completed successfully.\n"); } }
  else need(L"reg"); fre(x); }

/* small text editor, because the device has no Notepad. Runs in the window thread */
static HWND ew,ec; static W ename[PMAX]; static int ekind; static HFONT efont;
static void esave(void){ int n=GetWindowTextLengthW(ec); W*t=mem((U)(n+2)*2); HANDLE h; DWORD d; int ok=1; if(!t){ MessageBoxW(ew,L"Not enough memory.",L"Edit",0); return; } GetWindowTextW(ec,t,n+1); h=CreateFileW(ename,GENERIC_WRITE,0,0,CREATE_ALWAYS,0x80,0); if(h==INVALID_HANDLE_VALUE) ok=0; else { if(ekind==2){ B b[2]={0xFF,0xFE}; ok=WriteFile(h,b,2,&d,0)&&WriteFile(h,t,(DWORD)n*2,&d,0)&&d==(DWORD)n*2; } else { int b=brk; brk=0; fput(h,t,n); ok=!brk; brk=b; } CloseHandle(h); } fre(t); if(ok) SendMessageW(ec,0xB9,0,0); else MessageBoxW(ew,L"The file could not be saved.",L"Edit",0); }
static LRESULT CALLBACK eproc(HWND w,UINT m,WPARAM wp,LPARAM lp){ RECT r; switch(m){
  case WM_CREATE: ec=CreateWindowExW(0,L"EDIT",L"",0x503010C4|0x00100000,0,0,10,10,w,(HMENU)1,inst,0); CreateWindowExW(0,L"BUTTON",L"Save",0x50000000,0,0,10,10,w,(HMENU)2,inst,0); CreateWindowExW(0,L"BUTTON",L"Keyb",0x50000000,0,0,10,10,w,(HMENU)3,inst,0); CreateWindowExW(0,L"BUTTON",L"Close",0x50000000,0,0,10,10,w,(HMENU)4,inst,0); return 0;
  case WM_SIZE: GetClientRect(w,&r); MoveWindow(ec,0,0,r.right,r.bottom-22,1); { HWND c; int i; for(i=0;i<3;i++){ extern HWND CEITEM(HWND,int); c=CEITEM(w,2+i); if(c) MoveWindow(c,r.right*i/3,r.bottom-22,r.right/3,22,1); } } return 0;
  case WM_SETFOCUS: SetFocus(ec); return 0; case WM_SETTINGCHANGE: case WM_TIMER: fit(w); return 0;
  case WM_COMMAND: if(HIWORD(wp)==0) switch(LOWORD(wp)){ case 2: esave(); SetFocus(ec); break; case 3: keyb(-1); SetFocus(ec); break; case 4: SendMessageW(w,WM_CLOSE,0,0); } return 0;
  case WM_CLOSE: if(SendMessageW(ec,0xB8,0,0)){ int a=MessageBoxW(w,L"The text in the file has changed.\n\nDo you want to save the changes?",L"Edit",MB_YESNOCANCEL); if(a==2) return 0; if(a==6){ esave(); if(SendMessageW(ec,0xB8,0,0)) return 0; } } DestroyWindow(w); return 0;
  case WM_DESTROY: ew=ec=0; SetForegroundWindow(win); return 0; } return DefWindowProcW(w,m,wp,lp); }
#ifndef DESKTOP
HWND GetDlgItem(HWND,int);
#endif
HWND CEITEM(HWND w,int i){ return GetDlgItem(w,i); }
static void eopen(const W*p){ W t[PMAX+20]; W*x,*y; int n=0,i,k; RECT r; if(ew){ SetForegroundWindow(ew); MessageBoxW(ew,L"Close the current file first.",L"Edit",0); return; } wcpn(ename,p,PMAX); ekind=0; x=exists(p)?loadtext(p,&n,&ekind):0; if(exists(p)&&!x){ MessageBoxW(win,L"The file could not be opened, or it is too large.",L"Edit",0); return; } wcp(t,L"Edit - "); wct(t,rch(p,'\\')+1,PMAX); SystemParametersInfoW(SPI_GETWORKAREA,0,&r,0);
#ifdef DESKTOP
  r.left=0;r.top=0;r.right=320;r.bottom=214;
#endif
  ew=CreateWindowExW(0,L"CmdEdit",t,0x10C80000,r.left,r.top,r.right-r.left,r.bottom-r.top,0,0,inst,0); if(!ew){ fre(x); return; } if(!efont){ LOGFONTW f; memset(&f,0,sizeof f); f.lfHeight=-12; f.lfWeight=400; f.lfPitchAndFamily=0x31; f.lfCharSet=1; wcp(f.lfFaceName,L"Courier New"); efont=CreateFontIndirectW(&f); } SendMessageW(ec,WM_SETFONT,(WPARAM)efont,0); SendMessageW(ec,0xC5,0x100000,0);
  if(x){ y=mem((U)n*4+4); if(y){ for(i=k=0;i<n;i++){ if(x[i]=='\n'&&(!i||x[i-1]!='\r')) y[k++]='\r'; if(x[i]) y[k++]=x[i]; } SetWindowTextW(ec,y); fre(y); } fre(x); } SendMessageW(ec,0xB9,0,0); SetTimer(ew,2,700,0); SetForegroundWindow(ew); SetFocus(ec); }
static void c_edit(const W*s){ W p[PMAX]; s=skip(s); if(!*s){ need(L"edit"); return; } full(s,p); rtrim(p); if(isdir(p)) er(L"Access is denied. %s is a folder.",p); else SendMessageW(win,WM_APP+2,0,(LPARAM)p); }

/* ------------------------------------------------------------------ command language */
typedef struct bat{ const W*t; int len,pos; W*a[64]; int n; W file[PMAX]; struct bat*up; }BAT;
static BAT*cur; static int stop,echo_=1,depth; /* stop: 1 goto, 2 end of batch file, 3 exit */
static W prompt_[128]=L"$P$G";
static void seq(W*s);
static int runbat(const W*file,const W*cmdl,const W*label);
static void c_echo(const W*s){ const W*t=skip(s); if(*s=='.'||*s==':'){ pf(L"%s\n",s+1); return; } if(!wcmpi(t,L"on")){ echo_=1; return; } if(!wcmpi(t,L"off")){ echo_=0; return; } if(!*t){ pf(L"ECHO is %s\n",echo_?L"on":L"off"); return; } ps(*s?s+1:s); ps(L"\n"); }
static void c_cls(const W*s){ (void)s; EnterCriticalSection(&cs); { int i; for(i=0;i<ROWS;i++) clrline(i); } cl=cx=vt=0; selA=selB=-1; follow=1; LeaveCriticalSection(&cs); kick(); }
static const W*ex; static int exerr; static int expr(int); /* set /a */
static int prim(void){ int v=0; ex=skip(ex); if(*ex=='('){ ex++; v=expr(0); ex=skip(ex); if(*ex==')') ex++; else exerr=1; return v; } if(*ex=='-'){ ex++; return (int)(0u-(U)prim()); } if(*ex=='~'){ ex++; return ~prim(); } if(*ex=='!'){ ex++; return !prim(); } if(*ex=='+'){ ex++; return prim(); } if(dig(*ex)){ W t[24]; int n=0; while(n<23&&(dig(*ex)||(low(*ex)>='a'&&low(*ex)<='f')||low(*ex)=='x')) t[n++]=*ex++; t[n]=0; if(!num(t,&v)) exerr=1; return v; } if(low(*ex)>='a'&&low(*ex)<='z'){ W t[64]; int n=0; const W*q; while(n<63&&(dig(*ex)||*ex=='_'||(low(*ex)>='a'&&low(*ex)<='z'))) t[n++]=*ex++; t[n]=0; q=getv(t); if(q) num(q,&v); return v; } exerr=1; return 0; }
static int expr(int lv){ int a,b; if(lv==7) return prim(); a=expr(lv+1); for(;;){ W c,d; ex=skip(ex); c=ex[0]; d=c?ex[1]:0; switch(lv){ case 0: if(c=='|'){ ex++; a|=expr(1); continue; } return a; case 1: if(c=='^'){ ex++; a^=expr(2); continue; } return a; case 2: if(c=='&'){ ex++; a&=expr(3); continue; } return a; case 3: if((c=='<'||c=='>')&&d==c){ ex+=2; b=expr(4)&31; a=c=='<'?(int)((U)a<<b):a>>b; continue; } return a; case 4: if(c=='+'||c=='-'){ ex++; b=expr(5); a=c=='+'?(int)((U)a+(U)b):(int)((U)a-(U)b); continue; } return a; case 5: if(c=='*'||c=='/'||c=='%'){ ex++; b=expr(6); if(c=='*') a=(int)((U)a*(U)b); else if(!b){ exerr=2; return 0; } else if(b==-1) a=c=='/'?(int)(0u-(U)a):0; else a=c=='/'?a/b:a%b; continue; } return a; default: return a; } } }
static void seta(const W*s){ W nm[64]; int n=0,v=0; W op=0; const W*q; W t[20]; exerr=0; ex=skip(s); q=ex; while(n<63&&(dig(*q)||*q=='_'||(low(*q)>='a'&&low(*q)<='z'))) nm[n++]=*q++; nm[n]=0; q=skip(q); if(n&&!dig(nm[0])&&((*q=='='&&q[1]!='=')||(*q&&q[1]=='='&&wfind(L"+-*/%&|^",(W[]){*q,0},0)))){ op=*q=='='?0:*q; ex=q+(op?2:1); } else n=0; v=expr(0); ex=skip(ex); if(*ex==','){ const W*r=ex+1; if(n&&!exerr){ fm(t,20,L"%d",v); setv(nm,t); } seta(r); return; } if(*ex) exerr=exerr?exerr:1; if(!exerr&&n&&op){ W e[160]; const W*o=getv(nm); fm(e,160,L"(%s)%c(%d)",o?o:L"0",op,v); ex=e; v=expr(0); }
  if(exerr){ er(exerr==2?L"Divide by zero error.":L"Invalid number or missing operator."); return; } fm(t,20,L"%d",v); if(n) setv(nm,t); if(!n||!cur) pf(L"%s\n",t); }
static void c_set(const W*s){ int i; const W*e; W n[128]; s=skip(s); if(!*s){ for(i=0;i<NEL(vars);i++) if(vars[i]) pf(L"%s\n",vars[i]); return; } if(s[0]=='/'&&low(s[1])=='a'){ W t[512]; int k=0; for(s+=2;*s&&k<511;s++) if(*s!='"') t[k++]=*s; t[k]=0; seta(t); return; } if(s[0]=='/'&&low(s[1])=='p'){ W o[512],pr[256]; int j=0; s=skip(s+2); if(*s=='"') s++; for(i=0;s[i]&&s[i]!='='&&i<127;i++) n[i]=s[i]; n[i]=0; if(s[i]) i++; for(;s[i]&&s[i]!='"'&&j<255;i++) pr[j++]=s[i]; pr[j]=0; if(in){ W*l=0; int m=0; while(inpos<inlen&&in[inpos]!='\n'&&m<511){ if(in[inpos]!='\r') o[m++]=in[inpos]; inpos++; } inpos++; o[m]=0; (void)l; } else if(!readline(pr,o,512)) return; if(*o) setv(n,o); return; }
  if(*s=='"'){ W t[LMAX]; int k; s++; wcpn(t,s,LMAX); k=wl(t); while(k&&t[k-1]!='"') k--; if(k) t[k-1]=0; for(e=t;*e&&*e!='=';e++){} if(*e&&e-t<127){ memcpy(n,t,(U)(e-t)*2); n[e-t]=0; setv(n,e+1); } return; }
  for(e=s;*e&&*e!='=';e++){} if(!*e){ int k=0; for(i=0;i<NEL(vars);i++) if(vars[i]&&pre(vars[i],s)){ pf(L"%s\n",vars[i]); k=1; } if(!k) er(L"Environment variable %s not defined",s); return; } if(e-s>126||e==s){ er(L"The variable name is not valid."); return; } memcpy(n,s,(U)(e-s)*2); n[e-s]=0; setv(n,e+1); }
static void c_path(const W*s){ s=skip(s); if(!*s) pf(L"%s\n",getv(L"PATH")?getv(L"PATH"):L""); else setv(L"PATH",*s=='='?s+1:s); }
static void c_prompt(const W*s){ s=skip(s); wcpn(prompt_,*s?s:L"$P$G",128); }
static void c_title(const W*s){ s=skip(s); wcpn(title,*s?s:L"Command Prompt",128); PostMessageW(win,WM_APP+3,0,0); }
static int hx(W c){ c=low(c); return dig(c)?c-'0':c>='a'&&c<='f'?c-'a'+10:-1; }
static void c_color(const W*s){ int a,b; s=skip(s); if(!*s){ PostMessageW(win,WM_APP+4,0x107,0); return; } a=hx(s[0]); b=s[1]?hx(s[1]):-1; if(b<0){ b=a; a=0; } if(a<0||b<0||a==b){ er(L"Invalid colors. Enter two different digits: background, then text. Example: color 1F"); return; } PostMessageW(win,WM_APP+4,(WPARAM)(0x100|a<<4|b),0); }
static void c_font(const W*s){ int v; s=skip(s); if(!num(s,&v)||v<8||v>24){ er(L"Invalid font size. Enter 8 to 24. The current size is %d.",fsize); return; } fsize=v; SendMessageW(win,WM_APP+4,0,0); }
static void c_pause(const W*s){ (void)s; ps(L"Press any key to continue . . . "); if(getkey()==3) brk=1; ps(L"\n"); }
static void c_timeout(const W*s){ int v,i; s=skip(s); if(pre(s,L"/t")) s=skip(s+2); if(!num(s,&v)){ need(L"timeout"); return; } for(i=0;i<v*10&&!brk;i++) Sleep(100); }
static void c_rem(const W*s){ (void)s; }
static void c_beep(const W*s){ (void)s; MessageBeep(0); }
static void c_chcp(const W*s){ int v; W t[4]; s=skip(s); if(!*s){ pf(L"%d\n",cp); return; } if(!num(s,&v)||MultiByteToWideChar((UINT)v,0,"a",1,t,4)!=1) er(L"Invalid code page."); else cp=v; }
static void c_exit(const W*s){ int v; const W*t=skip(s); if(t[0]=='/'&&low(t[1])=='b'){ t=skip(t+2); if(num(t,&v)) errlev=v; stop=2; } else { if(num(t,&v)) errlev=v; stop=3; } }
static void c_goto(const W*s){ W l[128],n[128]; int p=0,i; s=skip(s); if(*s==':') s++; wcpn(n,s,128); rtrim(n); if(!cur){ er(L"Goto can only be used in a batch file."); return; } if(!wcmpi(n,L"eof")){ stop=2; return; } while(p<cur->len){ i=0; while(p<cur->len&&sp(cur->t[p])) p++; if(cur->t[p]==':'){ p++; while(p<cur->len&&cur->t[p]!='\n'&&cur->t[p]!='\r'&&!sp(cur->t[p])&&i<127) l[i++]=cur->t[p++]; l[i]=0; } while(p<cur->len&&cur->t[p]!='\n') p++; p++; if(i&&!wcmpi(l,n)){ cur->pos=p; stop=1; return; } } er(L"The system cannot find the batch label specified - %s",n); stop=2; }
static void c_shift(const W*s){ int i; (void)s; if(cur&&cur->n>1){ fre(cur->a[1]); for(i=1;i<cur->n-1;i++) cur->a[i]=cur->a[i+1]; cur->n--; } }

/* program lookup: current folder, then PATH */
static const W*const exts[]={L"",L".exe",L".bat",L".cmd",L".lnk"};
static int isfile(const W*p){ DWORD a=attr(p); return a!=0xffffffffu&&!(a&16); }
static int lookup(const W*n,W*o){ W d[PMAX],t[PMAX]; const W*p=getv(L"PATH"); int i,first=1; if(!p) p=L"\\Windows"; for(;;){ if(first||rch(n,'\\')) full(n,t); else { int k=0; while(*p==';') p++; if(!*p) return 0; while(*p&&*p!=';'&&k<PMAX-1) d[k++]=*p++; d[k]=0; join(t,d,n); } for(i=rch(n,'.')?0:1;i<NEL(exts);i++){ wcpn(o,t,PMAX-5); wct(o,exts[i],PMAX); if(isfile(o)) return 1; } if(!first||rch(n,'\\')){ if(rch(n,'\\')) return 0; } first=0; } }
static int ext(const W*p,const W*e){ const W*x=rch(p,'.'); return x&&!wcmpi(x,e); }
static int launch(const W*file,const W*par,int wait){ HANDLE h=0; int ok; par=skip(par); if(ext(file,L".exe")){ PROCESS_INFORMATION pi; memset(&pi,0,sizeof pi);
#ifdef DESKTOP
    { STARTUPINFOW si; W c[LMAX]; memset(&si,0,sizeof si); si.cb=sizeof si; fm(c,LMAX,L"\"%s\" %s",file,par); ok=CreateProcessW(file,c,0,0,0,0,0,0,&si,&pi); }
#else
    ok=CreateProcessW(file,par,0,0,0,0,0,0,0,&pi);
#endif
    if(ok){ CloseHandle(pi.hThread); h=pi.hProcess; } }
  else { SHELLEXECUTEINFOW e; memset(&e,0,sizeof e); e.cbSize=sizeof e; e.fMask=0x440; e.lpFile=file; e.lpParameters=*par?par:0; e.nShow=SW_SHOW; ok=ShellExecuteEx(&e); h=e.hProcess; }
  if(!ok){ oserr(file); return 0; } if(h){ if(wait){ DWORD c=0; while(WaitForSingleObject(h,100)==258&&!brk&&!quit){} if(GetExitCodeProcess(h,&c)&&c!=259) errlev=(int)c; } CloseHandle(h); } return 1; }
static void c_start(const W*s){ int w=0,k=0,q=0; W n[PMAX],p[PMAX]; s=skip(s); while(*s=='/'){ if(low(s[1])=='w') w=1; while(*s&&!sp(*s)) s++; s=skip(s); } if(*s=='"'&&s[1]=='"') s=skip(s+2); if(!*s){ need(L"start"); return; } while(*s&&(q||!sp(*s))&&k<PMAX-1){ if(*s=='"') q=!q; else n[k++]=*s; s++; } n[k]=0; if(lookup(n,p)) launch(p,s,w); else { full(n,p); if(isdir(p)) { W a[PMAX+2]; fm(a,PMAX+2,L"\"%s\"",p); launch(L"\\Windows\\explorer.exe",a,w); } else er(L"The system cannot find the file specified: %s",n); } }
static void c_which(const W*s){ W p[PMAX]; s=skip(s); if(lookup(s,p)) pf(L"%s\n",p); else er(L"The system cannot find the file specified: %s",s); }
static void c_call(const W*s){ W n[PMAX],p[PMAX]; int k=0,q=0; s=skip(s); if(*s==':'){ const W*l=s+1; while(*s&&!sp(*s)&&k<PMAX-1) n[k++]=*s++; n[k]=0; (void)l; if(!cur) er(L"Labels can only be used in a batch file."); else runbat(0,s,n+1); return; } { const W*r=s; while(*s&&(q||!sp(*s))&&k<PMAX-1){ if(*s=='"') q=!q; else n[k++]=*s; s++; } n[k]=0; if(lookup(n,p)&&(ext(p,L".bat")||ext(p,L".cmd"))) runbat(p,s,0); else { W*t=mem(LMAX*2); if(t){ wcpn(t,r,LMAX); seq(t); fre(t); } } } }
static void c_help(const W*);
typedef struct{ const W*n; FN f; const W*use,*what; }CMD;
static const CMD cmds[]={
 {L"attrib",c_attrib,L"attrib [+r|-r] [+h|-h] [file]",L"Displays or changes file attributes"},
 {L"battery",c_battery,L"battery",L"Displays battery status"},
 {L"beep",c_beep,L"beep",L"Plays the default beep"},
 {L"call",c_call,L"call file.bat | call :label",L"Calls one batch file from another"},
 {L"cd",c_cd,L"cd [folder]",L"Displays or changes the current directory. cd .. goes up"},
 {L"chcp",c_chcp,L"chcp [number]",L"Displays or sets the active code page. 1250 = Central European"},
 {L"chdir",c_cd,0,0},
 {L"clip",c_clip,L"command | clip",L"Redirects output to the clipboard"},
 {L"cls",c_cls,L"cls",L"Clears the screen"},
 {L"color",c_color,L"color [1F]",L"Sets the console colors: background, then text (0-F)"},
 {L"copy",c_copy,L"copy from to [/y] [/s]",L"Copies files. /s = include subfolders, /y = no prompt"},
 {L"date",c_date,L"date [31.12.2026]",L"Displays or sets the date"},
 {L"del",c_del,L"del file [/s] [/q] [/f]",L"Deletes files. /s = include subfolders, /q = no prompt, /f = include read-only"},
 {L"df",c_df,L"df",L"Displays free disk space"},
 {L"dir",c_dir,L"dir [folder] [/b] [/s] [/w] [/p] [/a] [/ad] [/os] [/od]",L"Lists files and folders. /p = pause each page, /os = sort by size, /od = sort by date"},
 {L"echo",c_echo,L"echo text | echo on | echo off",L"Displays messages, or turns command echoing on or off"},
 {L"edit",c_edit,L"edit file",L"Edits a text file"},
 {L"erase",c_del,0,0},
 {L"exit",c_exit,L"exit [/b]",L"Quits Command Prompt. /b = quit only the batch file"},
 {L"fc",c_fc,L"fc file1 file2",L"Compares two files"},
 {L"find",c_find,L"find \"text\" file [/i] [/v] [/n] [/c]",L"Searches for text. /i = ignore case, /v = lines without the text, /n = line numbers, /c = count"},
 {L"findstr",c_find,0,0},
 {L"font",c_font,L"font 12",L"Sets the font size (8-24)"},
 {L"for",0,L"for %f in (*.txt) do command",L"Runs a command for each file. Also: /l %i in (1,1,5) and /f %l in (file). Use %% in batch files"},
 {L"goto",c_goto,L"goto label",L"Goes to a labeled line in a batch file"},
 {L"help",c_help,L"help [command]",L"Displays help for commands"},
 {L"hex",c_hex,L"hex file",L"Displays a file in hexadecimal"},
 {L"if",0,L"if [not] exist file command [else command]",L"Performs conditional processing. Also: if a==b, if errorlevel 1, if defined x, if 1 lss 2"},
 {L"keyb",c_keyb,L"keyb [on|off]",L"Shows or hides the on-screen keyboard"},
 {L"kill",c_kill,L"kill program",L"Ends a program by name or process ID"},
 {L"ls",c_dir,0,0},
 {L"md",c_md,L"md folder",L"Creates a folder"},
 {L"mem",c_mem,L"mem",L"Displays used and free memory"},
 {L"mkdir",c_md,0,0},
 {L"more",c_more,L"more file",L"Displays a file one page at a time"},
 {L"move",c_move,L"move from to [/y]",L"Moves files and folders"},
 {L"path",c_path,L"path [folders]",L"Displays or sets the search path for programs"},
 {L"pause",c_pause,L"pause",L"Suspends a batch file until a key is pressed"},
 {L"play",c_play,L"play file.wav",L"Plays a sound file"},
 {L"prompt",c_prompt,L"prompt [text]",L"Changes the command prompt. $P = folder, $G = >, $T = time, $D = date"},
 {L"ps",c_ps,L"ps",L"Lists running programs"},
 {L"rd",c_rd,L"rd folder [/s] [/q]",L"Removes a folder. /s = include its contents, /q = no prompt"},
 {L"reboot",c_reboot,L"reboot",L"Restarts the device"},
 {L"reg",c_reg,L"reg query|add|delete key [/v name] [/t type] [/d data] [/s] [/f]",L"Displays or edits the registry. Example: reg query HKLM\\init"},
 {L"rem",c_rem,L"rem text",L"Records a comment in a batch file"},
 {L"ren",c_ren,L"ren old new",L"Renames files. Example: ren *.txt *.bak"},
 {L"rename",c_ren,0,0},
 {L"rmdir",c_rd,0,0},
 {L"set",c_set,L"set [name=value] | set /a sum | set /p name=question",L"Displays or sets environment variables. /a = calculate, /p = prompt for input"},
 {L"shift",c_shift,L"shift",L"Shifts the batch file parameters by one"},
 {L"shot",c_shot,L"shot file.bmp [seconds]",L"Saves a screen capture as a bitmap"},
 {L"shutdown",c_shutdown,L"shutdown /r | shutdown /s",L"Turns off or restarts the device. /s = suspend, /r = restart"},
 {L"sort",c_sort,L"sort file [/r]",L"Sorts lines. /r = reverse order"},
 {L"start",c_start,L"start [/w] program or file",L"Opens a program, file or folder. /w = wait until it closes"},
 {L"systeminfo",c_sysinfo,L"systeminfo",L"Displays device information"},
 {L"taskkill",c_kill,0,0},
 {L"tasklist",c_ps,0,0},
 {L"time",c_time,L"time [21:30]",L"Displays or sets the time"},
 {L"timeout",c_timeout,L"timeout seconds",L"Waits for a number of seconds"},
 {L"title",c_title,L"title text",L"Sets the window title"},
 {L"touch",c_touch,L"touch file",L"Creates an empty file or updates its date"},
 {L"tree",c_tree,L"tree [folder] [/f]",L"Displays the folder structure. /f = include files"},
 {L"type",c_type,L"type file",L"Displays the contents of a text file"},
 {L"ver",c_ver,L"ver",L"Displays the Windows CE version"},
 {L"volume",c_volume,L"volume [0-100]",L"Displays or sets the sound volume"},
 {L"wc",c_wc,L"wc file",L"Counts lines, words and characters"},
 {L"where",c_which,L"where program",L"Displays the location of a program"},
 {L"xcopy",c_xcopy,L"xcopy from to",L"Copies files and all subfolders"},
};
static const CMD*getcmd(const W*n){ int i; for(i=0;i<NEL(cmds);i++) if(!wcmpi(cmds[i].n,n)) return &cmds[i]; return 0; }
static void c_help(const W*s){ int i,k=0; W n[40]; s=skip(s); wcpn(n,s,40); rtrim(n); if(*n){ const CMD*c=getcmd(n); if(!c){ er(L"This command is not supported by the help utility: %s",n); return; } if(!c->use) for(i=0;i<NEL(cmds);i++) if(cmds[i].use&&cmds[i].f==c->f) c=&cmds[i]; pf(L"%s\n  %s\n",c->use,c->what); return; }
  for(i=0;i<NEL(cmds);i++) if(cmds[i].use){ pf(L"%-11s",cmds[i].n); if(++k*11+11>vc){ ps(L"\n"); k=0; } } if(k) ps(L"\n"); ps(L"\nhelp dir   displays help for the dir command\na | b  a > file  a >> file  a & b  a && b\nTab completes file names. Prev and Next recall commands.\nStop cancels a command.\n\\My Flash Disk\\cmdinit.bat runs at startup.\n"); }

/* finds the matching ")" */
static int closep(const W*s){ int d=0,q=0,i; for(i=0;s[i];i++){ if(s[i]=='^'&&s[i+1]&&!q){ i++; continue; } if(s[i]=='"') q=!q; if(q) continue; if(s[i]=='(') d++; else if(s[i]==')'&&!--d) return i; } return -1; }
static int word(const W*s,const W*w){ int n=wl(w); return pre(s,w)&&(!s[n]||sp(s[n])||s[n]=='('||s[n]=='"'||s[n]=='/'||s[n]=='&'||s[n]=='|'); }
static const W*tok(const W*s,W*o,int max){ int k=0,q=0; s=skip(s); while(*s&&(q||(!sp(*s)&&!(s[0]=='='&&s[1]=='=')))){ if(*s=='"') q=!q; if(k<max-1) o[k++]=*s; s++; } o[k]=0; return s; }
static void unq(W*s){ int i,k=0; for(i=0;s[i];i++) if(s[i]!='"') s[k++]=s[i]; s[k]=0; }
static void rest(const W*s){ s=skip(s); while(*s=='&'||sp(*s)) s++; if(*s&&*s!=')'){ W*t=dup(s); if(t){ seq(t); fre(t); } } }
static void body(const W*s){ W*t=dup(s); if(t){ seq(t); fre(t); } }
static void do_if(const W*s){ int neg=0,r=0,ci=0; W*a=mem(LMAX*2),*b=mem(LMAX*2); if(!a||!b){ fre(a); fre(b); return; } s=skip(s); for(;;){ if(pre(s,L"/i")&&sp(s[2])){ ci=1; s=skip(s+2); } else if(word(s,L"not")){ neg=!neg; s=skip(s+3); } else break; }
  if(word(s,L"exist")){ s=tok(s+5,a,LMAX); unq(a); { W*p=mem(PMAX*2); if(p){ full(a,p); if(wild(a)){ LIST l; W d[PMAX],n[PMAX]; split(p,d,n); r=list(d,n,&l,0)>0; lfree(&l); } else r=exists(p); fre(p); } } }
  else if(word(s,L"defined")){ s=tok(s+7,a,LMAX); r=getv(a)!=0; } else if(word(s,L"errorlevel")){ int v; s=tok(s+10,a,LMAX); r=num(a,&v)&&errlev>=v; }
  else { W op[8]; int x,y,n,c; s=skip(tok(s,a,LMAX)); if(s[0]=='='&&s[1]=='='){ s+=2; wcp(op,L"=="); } else s=tok(s,op,8); s=tok(s,b,LMAX); n=num(a,&x)&&num(b,&y); c=ci?wcmpi(a,b):wcmps(a,b); if(!wcmps(op,L"==")) r=!c; else { if(num(a,&x)&&num(b,&y)) c=x<y?-1:x>y; (void)n; if(!wcmpi(op,L"equ")) r=!c; else if(!wcmpi(op,L"neq")) r=c!=0; else if(!wcmpi(op,L"lss")) r=c<0; else if(!wcmpi(op,L"leq")) r=c<=0; else if(!wcmpi(op,L"gtr")) r=c>0; else if(!wcmpi(op,L"geq")) r=c>=0; else { er(L"The syntax of the command is incorrect. Type: help if"); fre(a); fre(b); return; } } }
  fre(b); if(neg) r=!r; s=skip(s); if(*s=='('){ int e=closep(s); const W*z; if(e<0){ er(L"A closing parenthesis ) is missing."); fre(a); return; } memcpy(a,s+1,(U)(e-1)*2); a[e-1]=0; z=skip(s+e+1); while(*z=='&'&&z[1]!='&') z=skip(z+1); if(word(z,L"else")){ z=skip(z+4); if(r){ body(a); if(!stop&&*z=='('){ e=closep(z); if(e>0) rest(z+e+1); } } else if(*z=='('){ e=closep(z); if(e<0) er(L"A closing parenthesis ) is missing."); else { memcpy(a,z+1,(U)(e-1)*2); a[e-1]=0; body(a); if(!stop) rest(z+e+1); } } else body(z); } else { if(r) body(a); if(!stop) rest(s+e+1); } }
  else if(r) body(s); fre(a); }
/* for variables: %f and %~nxf */
static void subst(const W*s,W v,const W*val,W*o,int max){ int k=0; while(*s&&k<max-1){ if(s[0]=='%'&&(s[1]==v||(s[1]=='~'))){ const W*q=s+1; W md[8]; int m=0; W t[PMAX+4]; if(*q=='~'){ q++; while(*q&&m<7&&!(q[0]==v&&!((q[0]=='f'||q[0]=='n'||q[0]=='x'||q[0]=='p'||q[0]=='d'||q[0]=='z')&&(q[1]==v)))) md[m++]=low(*q++); if(*q!=v){ o[k++]=*s++; continue; } md[m]=0; wcpn(t,val,PMAX); unq(t); if(m){ W p[PMAX],d[PMAX],n[PMAX]; const W*x; int i,hz=0; full(t,p); split(p,d,n); x=rch(n,'.'); t[0]=0; for(i=0;i<m;i++) if(md[i]=='f') wcp(t,p); for(i=0;i<m;i++) if(md[i]=='p'){ wcp(t,d); if(!isroot(d)) wct(t,L"\\",PMAX); } for(i=0;i<m;i++) if(md[i]=='n'){ int e=x?(int)(x-n):wl(n),z=wl(t); memcpy(t+z,n,(U)e*2); t[z+e]=0; } for(i=0;i<m;i++) if(md[i]=='x'&&x) wct(t,x,PMAX); for(i=0;i<m;i++) if(md[i]=='z') hz=1; if(hz){ HANDLE h=CreateFileW(p,GENERIC_READ,3,0,OPEN_EXISTING,0,0); if(h!=INVALID_HANDLE_VALUE){ utow(t,GetFileSize(h,0),10); CloseHandle(h); } } } } else wcpn(t,val,PMAX); { int i; for(i=0;t[i]&&k<max-1;i++) o[k++]=t[i]; } s=q+1; continue; } o[k++]=*s++; } o[k]=0; }
static void capture(const W*c,SINK*k){ SINK*o=out; W*t=dup(c); k->type=2;k->h=0;k->b=0;k->n=k->cap=0; if(!t) return; out=k; seq(t); out=o; fre(t); }
static void do_for(const W*s){ int mode=0,e,i,q; W v,opts[120],*set,*bd,*w; opts[0]=0; s=skip(s); if(s[0]=='/'){ mode=low(s[1]); s=skip(s+2); if(mode=='f'&&*s=='"'){ for(i=0,s++;*s&&*s!='"';s++) if(i<119) opts[i++]=*s; opts[i]=0; if(*s) s++; s=skip(s); } } if(s[0]!='%'||!s[1]||!sp(s[2])){ er(L"The syntax of the command is incorrect. Example: for %%f in (*.txt) do command"); return; } v=s[1]; s=skip(s+2); if(!word(s,L"in")){ er(L"\"in\" was expected at this time."); return; } s=skip(s+2); if(*s!='('||(e=closep(s))<0){ er(L"( was expected at this time."); return; } set=dup(s+1); if(!set) return; set[e-1]=0; s=skip(s+e+1); if(!word(s,L"do")){ er(L"\"do\" was expected at this time."); fre(set); return; } s=skip(s+2); bd=dup(s); w=mem(LMAX*2); if(!bd||!w) goto end;
  if(mode=='l'){ int a[3]={0,1,0},k=0; const W*p=set; W t[24]; while(k<3){ int n=0; p=skip(p); while(*p&&*p!=','&&!sp(*p)&&n<23) t[n++]=*p++; t[n]=0; if(!num(t,&a[k++])) break; p=skip(p); if(*p==',') p++; } if(k==3&&a[1]) for(i=a[0];(a[1]>0?i<=a[2]:i>=a[2])&&!brk&&!stop&&!quit;i+=a[1]){ fm(t,24,L"%d",i); subst(bd,v,t,w,LMAX); body(w); } else er(L"The syntax of the command is incorrect. Use (start,step,end)."); }
  else if(mode=='f'){ W*t=0,*l; int n=0,pos=0,skipn=0,from=1,star=0,cnt=1; W del[16]=L" \t",eol=';'; const W*o; const W*x=skip(set); SINK k; k.b=0; if((o=wfind(opts,L"skip=",1))!=0){ o+=5; while(dig(*o)) skipn=skipn*10+(*o++-'0'); } if((o=wfind(opts,L"delims=",1))!=0){ for(o+=7,i=0;*o&&i<15&&!(sp(*o)&&low(o[1])=='t'&&low(o[2])=='o');) del[i++]=*o++; del[i]=0; } if((o=wfind(opts,L"tokens=",1))!=0){ o+=7; if(*o=='*'){ from=1; cnt=0; star=1; } else { from=0; while(dig(*o)) from=from*10+(*o++-'0'); while(*o==','||*o=='-'){ int a=0; W c=*o++; if(*o=='*') break; while(dig(*o)) a=a*10+(*o++-'0'); cnt=c=='-'?a-from+1:cnt+1; } if(*o=='*') star=1; } }
    rtrim(set); i=wl(x); if(*x=='\''||*x=='`'){ W*c=dup(x+1); if(c){ i=wl(c); if(i) c[i-1]=0; capture(c,&k); fre(c); t=k.b; n=k.n; } } else if(*x=='"'&&!wfind(opts,L"usebackq",1)){ t=dup(x+1); if(t){ i=wl(t); if(i&&t[i-1]=='"') t[i-1]=0; n=wl(t); } } else t=input(x,&n);
    while(t&&!brk&&!stop&&nextl(t,n,&pos,&l)){ int tk=1; W*p=l; W cv=v; W*b2; if(skipn){ skipn--; continue; } while(*p&&wfind(del,(W[]){*p,0},0)&&*del) p++; if(!*p||*p==eol) continue; b2=mem(LMAX*2); if(!b2) break; wcpn(w,bd,LMAX); if(!cnt){ subst(w,cv,p,b2,LMAX); wcp(w,b2); } else while(cv<v+cnt||(star&&cv==v+cnt)){ W*st=p; int lastst=star&&cv==v+cnt; if(!lastst){ while(*p&&!(*del&&wfind(del,(W[]){*p,0},0))) p++; if(*p){ *p++=0; while(*p&&wfind(del,(W[]){*p,0},0)) p++; } } if(tk>=from||lastst){ subst(w,cv,st,b2,LMAX); wcp(w,b2); cv++; } tk++; if(lastst) break; if(!*p&&tk<from) break; } fre(b2); body(w); } fre(t); }
  else { const W*p=set; W*t=mem(LMAX*2); if(t){ while(!brk&&!stop&&*(p=skip(p))){ int n=0; if(*p==','||*p==';'){ p++; continue; } q=0; while(*p&&(q||(!sp(*p)&&*p!=','&&*p!=';'))){ if(*p=='"') q=!q; if(n<PMAX-1) t[n++]=*p; p++; } t[n]=0; if(wild(t)){ W f[PMAX],d[PMAX],m[PMAX],u[PMAX]; LIST l; const W*r; unq(t); full(t,f); split(f,d,m); r=rch(t,'\\'); if(!r) r=rch(t,'/'); list(d,m,&l,0); for(i=0;i<l.n&&!brk&&!stop;i++) if(mode=='d'?(l.e[i]->at&16)!=0:!(l.e[i]->at&16)){ if(r){ n=(int)(r-t)+1; memcpy(u,t,(U)n*2); u[n]=0; wct(u,l.e[i]->name,PMAX); } else wcp(u,l.e[i]->name); subst(bd,v,u,w,LMAX); body(w); } lfree(&l); } else { subst(bd,v,t,w,LMAX); body(w); } } fre(t); } }
end: fre(set); fre(bd); fre(w); }

/* !name! is read when the command runs, also inside a for or if block */
static void late(W*c){ W*t,*o=c; const W*s; if(!wfind(c,L"!",0)) return; t=dup(c); if(!t) return; for(s=t;*s&&o-c<LMAX-1;){ if(*s=='!'){ W n[64]; const W*e=s+1; int i=0; while(*e&&*e!='!'&&!sp(*e)&&i<63) n[i++]=*e++; n[i]=0; if(*e=='!'&&i){ const W*v=getv(n); while(v&&*v&&o-c<LMAX-1) *o++=*v++; s=e+1; continue; } } *o++=*s++; } *o=0; fre(t); }
static void simple(W*s){ /* one command with its redirections */ W*c=mem(LMAX*2),nm[PMAX],p[PMAX]; SINK f; SINK*so=out; const W*sin=in; int sil=inlen,sip=inpos,sne=nulerr,k=0,q=0,i,bad=0; W*inb=0; const W*a; const CMD*b; if(!c) return; f.type=0; s=(W*)skip(s); if(*s=='@') s=(W*)skip(s+1);
  while(*s){ if(*s=='^'&&!q&&s[1]){ s++; if(k<LMAX-1) c[k++]=*s++; continue; } if(*s=='"') q=!q; if(!q&&(*s=='>'||*s=='<'||((*s=='1'||*s=='2')&&s[1]=='>'&&(!k||sp(c[k-1]))))){ int two=*s=='2',ap=0,rd=*s=='<',n=0,q2=0; if(dig(*s)) s++; s++; if(!rd&&*s=='>'){ ap=1; s++; } s=(W*)skip(s); if(*s=='&'){ s+=2; continue; } while(*s&&(q2||(!sp(*s)&&*s!='>'&&*s!='<'))){ if(*s=='"') q2=!q2; else if(n<PMAX-1) nm[n++]=*s; s++; } nm[n]=0;
      if(!n){ er(L"A file name was expected."); bad=1; break; } if(two){ nulerr=1; continue; } if(rd){ int l=0; fre(inb); inb=loadtext(full(nm,p),&l,0); if(!inb){ oserr(p); bad=1; break; } in=inb; inlen=l; inpos=0; continue; }
      if(f.type==1) CloseHandle(f.h); if(!wcmpi(nm,L"nul")){ f.type=3; out=&f; continue; } full(nm,p); f.h=CreateFileW(p,GENERIC_WRITE,1,0,ap?OPEN_ALWAYS:CREATE_ALWAYS,0x80,0); if(f.h==INVALID_HANDLE_VALUE){ f.type=0; oserr(p); bad=1; break; } if(ap) SetFilePointer(f.h,0,0,FILE_END); f.type=1; out=&f; continue; }
    if(k<LMAX-1) c[k++]=*s; s++; }
  c[k]=0; if(!f.type||!wfind(c,L"echo",1)) rtrim(c); else { while(k&&(c[k-1]=='\r')) c[--k]=0; if(k&&c[k-1]==' ') c[k-1]=0; }
  if(!bad&&*c){ late(c); a=c; k=q=0; while(*a&&(q||(!sp(*a)&&*a!='/'&&*a!=';'&&*a!=','&&*a!='='))&&k<PMAX-1){ if(*a=='"') q=!q; else nm[k++]=*a; a++; } nm[k]=0; b=getcmd(nm); if(!b){ /* cd.. cd\ echo. */ for(i=0;(low(nm[i])>='a'&&low(nm[i])<='z');i++){} if(nm[i]=='.'||nm[i]=='\\'||nm[i]==':'){ W t[24]; if(i&&i<23){ memcpy(t,nm,(U)i*2); t[i]=0; b=getcmd(t); if(b&&lookup(nm,p)) b=0; if(b) a=c+i; } } }
    if(b&&b->f){ if(b->f!=c_exit&&b->f!=c_echo&&b->f!=c_set) errlev=0; b->f(a); }
    else if(lookup(nm,p)){ errlev=0; if(ext(p,L".bat")||ext(p,L".cmd")){ int nest=cur!=0; runbat(p,a,0); if(nest&&!stop) stop=2; } else launch(p,a,cur!=0&&!(ext(p,L".exe")&&0)); }
    else { full(nm,p); if(isdir(p)) c_cd(nm); else { er(L"'%s' is not recognized as a command, program or batch file. Type help for a list.",nm); errlev=9009; } } }
  if(f.type==1) CloseHandle(f.h); out=so; in=sin; inlen=sil; inpos=sip; nulerr=sne; fre(inb); fre(c); }
/* splits at & && || | and runs the parts */
static int isfor(const W*s){ s=skip(s); if(*s=='@') s=skip(s+1); return word(s,L"if")?1:word(s,L"for")?2:word(s,L"rem")?3:0; }
static void pipe_(W*s){ int i,d=0,q=0; W*p=s; SINK k; if(*skip(s)=='('||isfor(s)==0||1){ for(i=0;s[i];i++){ if(s[i]=='^'&&s[i+1]&&!q){ i++; continue; } if(s[i]=='"') q=!q; if(q) continue; if(s[i]=='(') d++; if(s[i]==')'&&d) d--; if(s[i]=='|'&&!d){ const W*si=in; int sl=inlen,sp_=inpos; s[i]=0; { SINK*o=out; k.type=2;k.h=0;k.b=0;k.n=k.cap=0; out=&k; simple(p); out=o; } if(!brk&&!stop){ in=k.b?k.b:L""; inlen=k.n; inpos=0; pipe_(s+i+1); in=si; inlen=sl; inpos=sp_; } fre(k.b); return; } } } p=(W*)skip(p); if(*p=='('){ int e=closep(p); if(e<0){ er(L"A closing parenthesis ) is missing."); return; } p[e]=0; seq(p+1); return; } simple(p); }
static void seq(W*s){ int d,q,i,op; if(depth>40){ er(L"Too many nested commands."); brk=1; return; } depth++;
  while(*s&&!brk&&!stop&&!quit){ s=(W*)skip(s); while(*s=='&'||*s==')') s=(W*)skip(s+1); if(!*s) break; i=isfor(s); if(i==3) break; if(i){ const W*t=skip(s); if(*t=='@') t=skip(t+1); if(i==1) do_if(t+2); else do_for(t+3); break; }
    d=q=op=0; for(i=0;s[i];i++){ if(s[i]=='^'&&s[i+1]&&!q){ i++; continue; } if(s[i]=='"') q=!q; if(q) continue; if(s[i]=='(') d++; else if(s[i]==')'&&d) d--; if(d) continue; if(s[i]=='>'&&s[i+1]=='&'){ i+=2; if(!s[i]) break; continue; } if(s[i]=='&'){ op=s[i+1]=='&'?2:1; break; } if(s[i]=='|'&&s[i+1]=='|'){ op=3; break; } }
    if(!op){ pipe_(s); break; } s[i]=0; pipe_(s); s+=i+(op>1?2:1); if((op==2&&errlev)||(op==3&&!errlev)){ /* skip to the next different operator */ for(q=0;*s;s++){ if(*s=='"') q=!q; if(q) continue; if(op==2&&s[0]=='|'&&s[1]=='|'){ s+=2; break; } if(s[0]=='&'&&(op==3||s[1]!='&')){ s+=s[1]=='&'?2:1; break; } if(op==2&&s[0]=='&') s++; } } }
  depth--; }
/* %name% %1 %* %~n1 */
static void expand(const W*s,W*o,int max){ int k=0,i; while(*s&&k<max-1){ if(*s!='%'){ o[k++]=*s++; continue; } if(cur){ if(s[1]=='%'){ o[k++]='%'; s+=2; continue; } if(s[1]=='*'){ for(i=1;i<cur->n;i++){ const W*v=cur->a[i]; if(i>1&&k<max-1) o[k++]=' '; while(*v&&k<max-1) o[k++]=*v++; } s+=2; continue; }
      if(dig(s[1])||s[1]=='~'){ const W*q=s+1; W t[PMAX],u[PMAX+4]; while(*q&&!dig(*q)&&q-s<8) q++; if(dig(*q)){ i=*q-'0'; wcpn(t,i<cur->n?cur->a[i]:L"",PMAX); if(s[1]=='~'){ W f[12]; int m=0; f[m++]='%';f[m++]='~'; { const W*z=s+2; while(z<q&&m<9) f[m++]=*z++; } f[m++]='\1'; f[m]=0; if(*t) subst(f,'\1',t,u,PMAX); else u[0]=0; } else wcp(u,t); for(i=0;u[i]&&k<max-1;i++) o[k++]=u[i]; s=q+1; continue; } } }
    { const W*e; W n[128]; for(e=s+1,i=0;*e&&*e!='%'&&*e!=':'&&i<127;) n[i++]=*e++; n[i]=0; if(*e&&i){ const W*v=getv(n); const W*end=e; if(*e==':'){ while(*end&&*end!='%') end++; } if(*end=='%'&&(v||cur)){ W*t=0; if(v&&*e==':'){ int l=wl(v); if(e[1]=='~'){ int a=0,b=l,neg; const W*z=e+2; W y[16]; int m=0; while((dig(*z)||*z=='-')&&m<15) y[m++]=*z++; y[m]=0; num(y,&a); if(*z==','){ z++; m=0; while((dig(*z)||*z=='-')&&m<15) y[m++]=*z++; y[m]=0; num(y,&b); neg=1; } else neg=0; if(a<0) a+=l; if(a<0) a=0; if(a>l) a=l; if(b<0) b=l+b-a; if(b<0) b=0; if(a+b>l) b=l-a; (void)neg; for(i=0;i<b&&k<max-1;i++) o[k++]=v[a+i]; } else { W fnd_[128],rep[128]; const W*z=e+1; int m=0; while(z<end&&*z!='='&&m<127) fnd_[m++]=*z++; fnd_[m]=0; if(z<end) z++; m=0; while(z<end&&m<127) rep[m++]=*z++; rep[m]=0; while(*v&&k<max-1){ if(*fnd_&&pre(v,fnd_)){ for(i=0;rep[i]&&k<max-1;i++) o[k++]=rep[i]; v+=wl(fnd_); } else o[k++]=*v++; } } (void)t; s=end+1; continue; } while(v&&*v&&k<max-1) o[k++]=*v++; s=end+1; continue; } } }
    o[k++]=*s++; } o[k]=0; }
static void showprompt(W*o){ const W*p=prompt_; int k=0; const W*v; while(*p&&k<PMAX-1){ if(*p!='$'){ o[k++]=*p++; continue; } p++; v=L""; switch(low(*p)){ case 'p': v=cwd; break; case 'g': v=L">"; break; case 'l': v=L"<"; break; case 't': v=getv(L"TIME"); break; case 'd': v=getv(L"DATE"); break; case '_': v=L"\n"; break; case '$': v=L"$"; break; case 's': v=L" "; break; } if(*p) p++; while(*v&&k<PMAX-1) o[k++]=*v++; } o[k]=0; }
static int parens(const W*s){ int d=0,q=0; for(;*s;s++){ if(*s=='^'&&s[1]&&!q){ s++; continue; } if(*s=='"') q=!q; if(q) continue; if(*s=='(') d++; else if(*s==')') d--; } return d; }
static int batline(W*o,int max){ int k=0,a,dep=0,any=0; BAT*b=cur; for(;;){ if(b->pos>=b->len) return any; a=b->pos; while(b->pos<b->len&&b->t[b->pos]!='\n') b->pos++; { int e=b->pos; b->pos++; if(e>a&&b->t[e-1]=='\r') e--; while(a<e&&sp(b->t[a])) a++; if(any&&dep>0&&(a==e||b->t[a]==':'||pre(b->t+a,L"rem "))) continue; if(any&&dep>0){ W c=o[k-1]; if(c!='('&&k<max-3){ o[k++]=' '; o[k++]='&'; } if(k<max-2) o[k++]=' '; } while(a<e&&k<max-2) o[k++]=b->t[a++]; o[k]=0; any=1; if(k&&o[k-1]=='^'&&!(k>1&&o[k-2]=='^')){ o[--k]=0; dep=-1; { int a2=b->pos; while(b->pos<b->len&&b->t[b->pos]!='\n') b->pos++; e=b->pos++; if(e>a2&&b->t[e-1]=='\r') e--; while(a2<e&&k<max-2) o[k++]=b->t[a2++]; o[k]=0; } }
      while(k&&sp(o[k-1])&&isfor(o)) o[--k]=0; { const W*z=skip(o); if(*z=='@') z=skip(z+1); if(isfor(o)==1||isfor(o)==2||*z=='(') dep=parens(o); else dep=0; } if(dep<=0) return 1; } } }
static int runbat(const W*file,const W*cmdl,const W*label){ BAT*b=mem(sizeof*b); W*l,*x; int i,n=0,se=echo_,nest=0; BAT*u; W*t=0; if(!b) return 0; for(u=cur;u;u=u->up) nest++; if(nest>12){ er(L"Too many nested batch files."); brk=1; fre(b); return 0; } if(file){ t=loadtext(file,&n,0); if(!t){ oserr(file); fre(b); return 0; } b->t=t; b->len=n; wcpn(b->file,file,PMAX); } else { b->t=cur->t; b->len=cur->len; wcp(b->file,cur->file); }
  b->a[0]=dup(b->file); b->n=1; { const W*s=skip(cmdl); while(*s&&b->n<63){ W y[PMAX]; int k=0,q=0; while(*s&&(q||(!sp(*s)&&*s!=','&&*s!=';'))){ if(*s=='"') q=!q; if(k<PMAX-1) y[k++]=*s; s++; } y[k]=0; b->a[b->n++]=dup(y); s=skip(s); if(*s==','||*s==';') s=skip(s+1); } }
  b->up=cur; cur=b; l=mem(LMAX*2); x=mem(LMAX*4); if(label){ c_goto(label); if(stop==1) stop=0; }
  while(l&&x&&!stop&&!brk&&!quit&&batline(l,LMAX)){ const W*z=skip(l); if(!*z||*z==':') continue; expand(l,x,LMAX*2-2); z=skip(x); if(echo_&&*z!='@'&&!out->type){ W p[PMAX]; showprompt(p); conw(p,wl(p)); conw(z,wl(z)); conw(L"\n",1); } seq(x); if(stop==1) stop=0; }
  if(stop==2) stop=0; fre(l); fre(x); for(i=0;i<b->n;i++) fre(b->a[i]); cur=b->up; if(!cur) echo_=se; fre(t); fre(b); return 1; }
static void run(const W*s){ W*x=mem(LMAX*4); if(!x) return; brk=stop=depth=0; nulerr=0; expand(s,x,LMAX*2-2); seq(x); col(-1); if(brk&&!quit) er(L"^C"); brk=0; fre(x); }
/* Tab completion: goes through the names that fit */
static void complete(int d){ int i,q=0,st=0; LIST l; W p[PMAX],dir[PMAX],n[PMAX],r[PMAX*2]; const W*s; if(!editing) return; if(!tabn){ for(i=0;i<ep;i++){ if(ed[i]=='"'){ if(!q) st=i; q=!q; } else if(!q&&(sp(ed[i])||ed[i]=='>'||ed[i]=='<'||ed[i]=='|'||ed[i]=='&')) st=i+1; } tabat=st; for(i=0;i<ep-st&&i<PMAX-1;i++) tabbase[i]=ed[st+i]; tabbase[i]=0; unq(tabbase); }
  s=rch(tabbase,'\\'); full(tabbase,p); if(!*tabbase||tabbase[wl(tabbase)-1]=='\\'||!wcmps(tabbase,L"..")||!wcmps(tabbase,L".")){ wcp(dir,p); wcp(n,L"*"); if(*tabbase=='.') s=0; } else { split(p,dir,n); wct(n,L"*",PMAX); } list(dir,n,&l,'x'); if(l.n){ int first=!tabn; tabn+=d; if(first&&d<0) tabn=l.n; if(tabn>l.n) tabn=1; if(tabn<1) tabn=l.n; i=0; if(s){ i=(int)(s-tabbase)+1; memcpy(r,tabbase,(U)i*2); } r[i]=0; wct(r,l.e[tabn-1]->name,PMAX); if(wfind(r,L" ",0)){ W z[PMAX+4]; fm(z,PMAX+4,L"\"%s\"",r); wcp(r,z); } for(i=tabat;i+(ep-tabat)<=el;i++) ed[i]=ed[i+(ep-tabat)]; el-=ep-tabat; ep=tabat; ins(r); } else MessageBeep(0); lfree(&l); }

/* ------------------------------------------------------------------ start */
static W cmdline[LMAX];
/* cmd /setup: started without a window after a hard reset. Adds the Start menu entries and file types. */
static int put(HKEY r,const W*k,const W*n,const W*v){ HKEY h; if(RegCreateKeyExW(r,k,0,0,0,0xF003F,0,&h,0)) return 0; RegSetValueExW(h,n,0,1,(const B*)(const void*)v,(DWORD)(wl(v)+1)*2); RegCloseKey(h); return 1; }
static int haskey(HKEY r,const W*k){ HKEY h; if(RegOpenKeyExW(r,k,0,0x20019,&h)) return 0; RegCloseKey(h); return 1; }
static int hasdef(const W*k){ HKEY h; W t[64]; DWORD ty,n=sizeof t; int v; if(RegOpenKeyExW(HKEY_CLASSES_ROOT,k,0,0x20019,&h)) return 0; v=!RegQueryValueExW(h,0,0,&ty,(B*)(void*)t,&n); RegCloseKey(h); return v; }
/* a shortcut in the Start menu, if the program is there. The file holds "length#path" and what the program should open */
static void link(const W*file,const W*prog,const W*arg){ HANDLE h; DWORD d; char t[100]; W z[90]; int n,i=0,k; if(exists(file)||!exists(prog)) return; wcp(z,prog); wct(z,arg,90); prog=z; n=wl(z); if(n>85) return; if(n>9) t[i++]=(char)('0'+n/10); t[i++]=(char)('0'+n%10); t[i++]='#'; for(k=0;k<n;k++) t[i++]=(char)prog[k];
  h=CreateFileW(file,GENERIC_WRITE,0,0,CREATE_ALWAYS,0x80,0); if(h==INVALID_HANDLE_VALUE) return; WriteFile(h,t,(DWORD)i,&d,0); CloseHandle(h); }
#define PROGS L"\\Windows\\Programs"
#define DONE L"SOFTWARE\\CommandPrompt\\Setup9"
static void sub(const W*c,const W*k,const W*v){ W t[80]; wcp(t,c); wct(t,k,80); put(HKEY_CLASSES_ROOT,t,0,v); }
/* the Thatches desktop pattern of Windows 3.1 to 2000 as a 320x240 wallpaper with two colours. Drawn here because it is only 8 bytes */
static void wallpaper(const W*file){ static const B pat[8]={248,116,34,71,143,23,34,113}; static const DWORD hd[]={40,320,240,0x10001,0,9600,0,0,2,0,0x3A6EA5,0x305C8C}; B*b; DWORD d; HANDLE h; int y,x; if(exists(file)||!(b=mem(9662))) return;
  b[0]='B'; b[1]='M'; b[2]=(B)9662; b[3]=(B)(9662>>8); b[10]=62; memcpy(b+14,hd,48); for(y=0;y<240;y++) for(x=0;x<40;x++) b[62+y*40+x]=pat[7-(y&7)];
  h=CreateFileW(file,GENERIC_WRITE,0,0,CREATE_ALWAYS,0x80,0); if(h!=INVALID_HANDLE_VALUE){ WriteFile(h,b,9662,&d,0); CloseHandle(h); } fre(b); }
/* a blue wallpaper of riveted plates, in the manner of the one that came with Windows 95. Drawn by hand, not Microsoft's file: 8 x 6 plates of 40 x 40 */
static int plate(int x,int y){ int a=x<20?x-6:x-33,b=y<20?y-6:y-33,q=a*a+b*b; if(!x||!y) return 2; if(x==39||y==39) return 0; if(q<=8) return q<2?1:a+b<0?3:0; if(q<=13&&a+b>0) return 0; return x==1||y==1?2:1; }
static void rivets(const W*file){ static const DWORD hd[]={40,320,240,0x40001,0,38400,0,0,4,0,0x243C6C,0x3C5C9C,0x5C7CB8,0xA0B8E0}; B*b; DWORD d; HANDLE h; int y,x; if(exists(file)||!(b=mem(38470))) return;
  b[0]='B'; b[1]='M'; b[2]=(B)38470; b[3]=(B)(38470>>8); b[10]=70; memcpy(b+14,hd,56); for(y=0;y<240;y++) for(x=0;x<320;x++) b[70+y*160+x/2]|=(B)(plate(x%40,39-y%40)<<(x&1?0:4));
  h=CreateFileW(file,GENERIC_WRITE,0,0,CREATE_ALWAYS,0x80,0); if(h!=INVALID_HANDLE_VALUE){ WriteFile(h,b,38470,&d,0); CloseHandle(h); } fre(b); }
#include "guide.h"
#define GUIDE L"\\Windows\\Quick Guide.txt"
static void help(void){ DWORD d; HANDLE h=CreateFileW(GUIDE,GENERIC_WRITE,0,0,CREATE_ALWAYS,0x80,0); if(h==INVALID_HANDLE_VALUE) return; WriteFile(h,guide,sizeof guide-1,&d,0); CloseHandle(h);
  link(PROGS L"\\Quick Guide.lnk",L"\\Windows\\notepad.exe",L" \"" GUIDE L"\""); }
static void setup(void){
  static const struct{ const W*dir,*name,*prog; }menu[]={
    {PROGS L"\\System Tools",L"\\Command Prompt.lnk",L"\\Windows\\cmd.exe"},{PROGS L"\\System Tools",L"\\Registry Editor.lnk",L"\\Windows\\regedit.exe"},
    {PROGS L"\\Accessories",L"\\Notepad.lnk",L"\\Windows\\notepad.exe"},
    {PROGS L"\\Games",L"\\Solitaire.lnk",L"\\Windows\\sol.exe"},{PROGS L"\\Games",L"\\FreeCell.lnk",L"\\Windows\\freecell.exe"},{PROGS L"\\Games",L"\\Minesweeper.lnk",L"\\Windows\\winmine.exe"}};
  /* class, name, icon, open command (0 = leave as it is) */
  static const struct{ const W*c,*name,*icon,*open; }cls[]={
    {L"batfile",L"MS-DOS Batch File",L"\\Windows\\cmd.exe,-2",L"\\Windows\\cmd.exe /k \"%1\""},
    {L"txtfile",L"Text Document",L"\\Windows\\notepad.exe,-101",L"\\Windows\\notepad.exe \"%1\""},
    {L"inifile",L"Configuration Settings",L"\\Windows\\notepad.exe,-102",L"\\Windows\\notepad.exe \"%1\""},
    {L"regfile",L"Registration Entries",L"\\Windows\\notepad.exe,-102",L"\\Windows\\notepad.exe \"%1\""},
    {L"mp3file",L"MP3 Audio",L"\\Windows\\ceshell.dll,-4610",0},{L"wmafile",L"Windows Media Audio",L"\\Windows\\ceshell.dll,-4610",0},{L"midfile",L"MIDI Sequence",L"\\Windows\\ceshell.dll,-4610",0},
    {L"bmpfile",0,L"\\Windows\\cmd.exe,-3",0},{L"jpegfile",0,L"\\Windows\\cmd.exe,-3",0},{L"pjpegfile",0,L"\\Windows\\cmd.exe,-3",0},{L"giffile",0,L"\\Windows\\cmd.exe,-3",0},{L"pngfile",L"PNG Image",L"\\Windows\\cmd.exe,-3",0},
    {L"htmlfile",0,L"\\Windows\\explorer.exe,-108",0},{L"mhtmlfile",0,L"\\Windows\\explorer.exe,-108",0},{L"urlfile",0,L"\\Windows\\explorer.exe,-108",0}};
  static const struct{ const W*e,*c; }ext[]={{L".bat",L"batfile"},{L".cmd",L"batfile"},{L".txt",L"txtfile"},{L".log",L"txtfile"},{L".nfo",L"txtfile"},{L".ini",L"inifile"},{L".inf",L"inifile"},{L".cfg",L"inifile"},{L".reg",L"regfile"},{L".mp3",L"mp3file"},{L".wma",L"wmafile"},{L".mid",L"midfile"},{L".png",L"pngfile"}};
  int i; W p[100];
  if(haskey(HKEY_LOCAL_MACHINE,DONE)) return;
  for(i=0;i<60&&!isdir(PROGS);i++) Sleep(1000);
  CreateDirectoryW(PROGS,0); if(!isdir(PROGS)) return;
  for(i=0;i<NEL(menu);i++) if(exists(menu[i].prog)){ CreateDirectoryW(menu[i].dir,0); wcp(p,menu[i].dir); wct(p,menu[i].name,100); link(p,menu[i].prog,L""); }
  for(i=0;i<NEL(ext);i++) if(!hasdef(ext[i].e)) put(HKEY_CLASSES_ROOT,ext[i].e,0,ext[i].c);
  for(i=0;i<NEL(cls);i++){ if(cls[i].name) sub(cls[i].c,L"",cls[i].name); sub(cls[i].c,L"\\DefaultIcon",cls[i].icon); if(cls[i].open) sub(cls[i].c,L"\\Shell\\Open\\Command",cls[i].open); }
  wallpaper(L"\\Windows\\Thatches.bmp"); rivets(L"\\Windows\\Blue Rivets.bmp"); help(); put(HKEY_LOCAL_MACHINE,DONE,L"Version",VERS); }
#ifdef DESKTOP
static DWORD WINAPI worker(void*u){
#else
static DWORD worker(void*u){
#endif
  const W*s=skip(cmdline); W*l=mem(1024*2); int keep=1; (void)u; setv(L"PATH",L"\\Windows;\\My Flash Disk;\\Storage Card"); setv(L"FLASH",L"\\My Flash Disk"); setv(L"CARD",L"\\Storage Card"); setv(L"TEMP",L"\\Temp");
  if(pre(s,L"/edit")){ W p[PMAX],q[PMAX]; ShowWindow(win,SW_HIDE); wcpn(q,skip(s+5),PMAX); unq(q); rtrim(q); if(!*q) wcp(q,L"\\My Documents\\new.txt"); SendMessageW(win,WM_APP+2,0,(LPARAM)full(q,p)); while(ew&&!quit) Sleep(200); PostMessageW(win,WM_CLOSE,0,0); fre(l); return 0; }
  while(*s=='/'){ if(low(s[1])=='c'){ keep=0; s=skip(s+2); break; } if(low(s[1])=='k'){ s=skip(s+2); break; } s+=2; s=skip(s); }
  if(*s=='"'){ /* like the original: remove the outer quotes unless it is just one quoted name */ int i,c=0; W*z=cmdline+(s-cmdline); for(i=0;z[i];i++) if(z[i]=='"') c++; if(c!=2||wfind(z,L"&",0)||wfind(z,L"|",0)||wfind(z,L">",0)||(wfind(z,L" ",0)&&!lookup(z,l))){ for(i=wl(z)-1;i>0&&z[i]!='"';i--){} if(i>0) for(;z[i];i++) z[i]=z[i+1]; s=z+1; } }
  if(keep) ps(L"Command Prompt " VERS L"\nType help for a list of commands.\n"); if(keep&&!*s&&isfile(L"\\My Flash Disk\\cmdinit.bat")) run(L"@call \"\\My Flash Disk\\cmdinit.bat\"");
  if(*s){ run(s); if(!keep) stop=3; }
  while(l&&stop!=3&&!quit){ W p[PMAX]; conw(L"\n",cx?1:0); showprompt(p); if(!readline(p,l,1024)) break; tabn=0; if(*skip(l)) run(l); }
  if(!quit) PostMessageW(win,WM_CLOSE,0,0); return (DWORD)errlev; }
static LRESULT CALLBACK mproc(HWND w,UINT m,WPARAM wp,LPARAM lp){ if(m==WM_APP+2){ eopen((const W*)lp); return 0; } return proc(w,m,wp,lp); }
static int go(HINSTANCE h,const W*cmd){ WNDCLASSW c; MSG m; RECT r; LOGFONTW f; HANDLE t; int i; inst=h; if(cmd) wcpn(cmdline,cmd,LMAX); if(pre(skip(cmdline),L"/setup")){ setup(); return 0; } InitializeCriticalSection(&cs); evLine=CreateEventW(0,0,0,0); evKey=CreateEventW(0,0,0,0); for(i=0;i<ROWS;i++) clrline(i); bgrey=CreateSolidBrush(0xD0D4D4);
  memset(&f,0,sizeof f); f.lfHeight=-11; f.lfWeight=400; f.lfCharSet=1; wcp(f.lfFaceName,L"Tahoma"); uifont=CreateFontIndirectW(&f);
  memset(&c,0,sizeof c); c.lpfnWndProc=mproc; c.hInstance=h; c.lpszClassName=L"CmdWindow"; RegisterClassW(&c); c.lpfnWndProc=eproc; c.lpszClassName=L"CmdEdit"; c.hbrBackground=bgrey; RegisterClassW(&c);
  SystemParametersInfoW(SPI_GETWORKAREA,0,&r,0);
#ifdef DESKTOP
  r.left=r.top=0; r.right=320; r.bottom=214;
#endif
  win=CreateWindowExW(0,L"CmdWindow",title,0x00C80000|0x00200000,r.left,r.top,r.right-r.left,r.bottom-r.top,0,0,h,0); if(!win) return 1; setfont(); ShowWindow(win,SW_SHOW); SetForegroundWindow(win); SetFocus(win); SetTimer(win,1,700,0);
  t=CreateThread(0,0x80000,worker,0,0x10000,0); if(!t) t=CreateThread(0,0,worker,0,0,0); while(GetMessageW(&m,0,0,0)>0){ TranslateMessage(&m); DispatchMessageW(&m); } if(t){ SetEvent(evLine); SetEvent(evKey); WaitForSingleObject(t,1500); } return errlev; }
#ifdef DESKTOP
int WINAPI wWinMain(HINSTANCE h,HINSTANCE p,PWSTR c,int n){ (void)p;(void)n; return go(h,c); }
#else
void start(HINSTANCE h,HINSTANCE p,const W*c){ (void)p; ExitThread((DWORD)go(h,c)); for(;;){} }
#endif
