/* What Buttons.exe (does the work) and buttons.cpl (Control Panel page) share. */
#include "ce.h"
#ifndef DESKTOP
unsigned long long __aeabi_uidivmod(DWORD n,DWORD d){ DWORD q=0,b=1; if(!d) return 0; while(d<n&&!(d>>31)){ d<<=1;b<<=1; } while(b){ if(n>=d){ n-=d;q|=b; } d>>=1;b>>=1; } return (unsigned long long)n<<32|q; }
DWORD __aeabi_uidiv(DWORD n,DWORD d){ return (DWORD)__aeabi_uidivmod(n,d); }
void*memset(void*d,int c,UINT n){ volatile BYTE*p=d; while(n--) *p++=(BYTE)c; return d; }
void __aeabi_memclr(void*d,UINT n){ memset(d,0,n); } void __aeabi_memclr4(void*d,UINT n){ memset(d,0,n); } void __aeabi_memclr8(void*d,UINT n){ memset(d,0,n); }
void*memcpy(void*d,const void*s,UINT n){ volatile BYTE*p=d; const BYTE*q=s; while(n--) *p++=*q++; return d; }
void __aeabi_memcpy(void*d,const void*s,UINT n){ memcpy(d,s,n); } void __aeabi_memcpy4(void*d,const void*s,UINT n){ memcpy(d,s,n); }
#define LAYOUT L"\\My Flash Disk\\buttons.dat"
#else
#define LAYOUT L"buttons.dat"
#endif
#define N 8                       /* the side buttons and the wheel: these can get another job */
#define PATHLEN 80
#define SERVICE L"MedionButtons3" /* hidden window of Buttons.exe */
#define MSG_RELOAD 0x8002         /* the layout file has changed */
#define MSG_PAUSE 0x8003          /* do no jobs for the next 2 seconds (the page is open and looks at the buttons itself) */

#define MSG_VERSION 0x8004        /* answers BUTTONS_VERSION. The one in ROM version 8 and older answers 0 */
#define BUTTONS_VERSION 10
#define MSG_SLIDER 0x8005         /* from its own thread: show the volume slider */
#define MSG_SIGN 0x8006           /* from its own thread: Alt, Ctrl or Shift went on or off */

/* jobs. Numbers below 0xF0 are virtual key codes */
#define J_NOTHING 0xF0
#define J_VOLUP 0xF1
#define J_VOLDN 0xF2
#define J_SIP 0xF3
#define J_SWITCH 0xF4
#define J_CLOSE 0xF5
#define J_COPY 0xF6
#define J_PASTE 0xF7
#define J_CPL 0xF8
#define J_RUN 0xF9
#define REP 1                     /* repeats while held */
typedef struct{ const WCHAR*n; BYTE v,f; const WCHAR*d; }JOB;
static const JOB jobs[]={{L"(default)",0,0,L"Uses the factory function of the button."},{L"Enter",13,0,L"Selects or opens the highlighted item."},{L"Esc",27,0,L"Cancels a dialog box or closes a menu."},{L"Tab",9,0,L"Moves to the next item in a window."},{L"Start menu",0x5b,0,L"Opens or closes the Start menu."},{L"Page Up",0x21,REP,L"Scrolls up one page."},{L"Page Down",0x22,REP,L"Scrolls down one page."},
 {L"Up arrow",0x26,REP,L"Moves up."},{L"Down arrow",0x28,REP,L"Moves down."},{L"Left arrow",0x25,REP,L"Moves left."},{L"Right arrow",0x27,REP,L"Moves right."},{L"Home",0x24,0,L"Moves to the beginning of a line or list."},{L"End",0x23,0,L"Moves to the end of a line or list."},{L"Spacebar",32,0,L"Types a space, or selects a check box."},{L"Backspace",8,REP,L"Deletes the previous character, or goes up one folder."},{L"Delete",0x2e,REP,L"Deletes the selected item."},
 {L"Ctrl",0x11,0,L"Hold and tap to select several items."},{L"Alt (right-click)",0x12,0,L"Hold and tap an item to open its shortcut menu."},{L"Shift",0x10,0,L"Hold and tap to select a range of items."},
 {L"Volume up",J_VOLUP,REP,L"Increases the volume."},{L"Volume down",J_VOLDN,REP,L"Decreases the volume."},{L"Keyboard",J_SIP,0,L"Shows or hides the on-screen keyboard."},{L"Switch programs",J_SWITCH,0,L"Switches to another open program (Alt+Tab)."},{L"Close window",J_CLOSE,0,L"Closes the active window."},{L"Copy",J_COPY,0,L"Copies the selected item (Ctrl+C)."},{L"Paste",J_PASTE,0,L"Pastes the copied item (Ctrl+V)."},{L"Control Panel",J_CPL,0,L"Opens Control Panel."},{L"Open program",J_RUN,0,L"Opens the program that you specify."},
 {L"F1",0x70,0,L"Opens Help in most programs."},{L"F2",0x71,0,L"Renames the selected file, or starts a new game."},{L"F3",0x72,0,L"Finds the next match in Notepad."},{L"F4",0x73,0,L"Function key. Its use depends on the program."},{L"F5",0x74,0,L"Refreshes the window, or inserts the time in Notepad."},{L"F6",0x75,0,L"Function key. Its use depends on the program."},{L"F7",0x76,0,L"Function key. Its use depends on the program."},{L"F8",0x77,0,L"Function key. Its use depends on the program."},{L"F9",0x78,0,L"Function key. Its use depends on the program."},{L"F10",0x79,0,L"Activates the menu bar."},{L"(none)",J_NOTHING,0,L"Disables the button."}};
#define JOBS ((int)(sizeof jobs/sizeof jobs[0]))
static int jobOf(BYTE v){ int k; for(k=0;k<JOBS;k++) if(jobs[k].v==v) return k; return -1; }

#define O_REPEAT 1
#define O_CLICK 2
#define O_HOLD 4                  /* Alt, Ctrl and Shift: press once = on, press again = off */
#define O_NOSLIDER 8              /* set = no volume slider, so that layouts made before version 9 get it */
#define NAMES 9
typedef struct{ BYTE magic[3],on,map[N],ver,opt,delay,rate,name[N]; WCHAR path[N][PATHLEN]; }LAY;   /* on: '2' in use, '0' kept but switched off. The first 12 bytes are the format of version 7 */
static const BYTE delays[5]={50,38,25,16,9},rates[5]={15,9,5,3,2};       /* in steps of 20 ms */
static void defaults(LAY*l){ memset(l,0,sizeof *l); l->magic[0]='B'; l->magic[1]='T'; l->magic[2]='N'; l->on='0'; l->ver=3; l->opt=O_REPEAT; l->delay=l->rate=2; }
/* 1 = a good file was read */
static BOOL load(LAY*l){ static LAY t; DWORD n=0; int i,k; HANDLE h; defaults(l);
  h=CreateFileW(LAYOUT,GENERIC_READ,3,0,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,0); if(h==INVALID_HANDLE_VALUE) return 0;
  if(!ReadFile(h,&t,sizeof t,&n,0)) n=0;
  CloseHandle(h);
  if(n<12||t.magic[0]!='B'||t.magic[1]!='T'||t.magic[2]!='N'||(t.on!='2'&&t.on!='0')) return 0;
  for(i=0;i<N;i++) if(jobOf(t.map[i])<0) return 0;
  l->on=t.on; for(i=0;i<N;i++) l->map[i]=t.map[i];
  if(n!=sizeof t||t.ver!=3||t.delay>4||t.rate>4) return 1;
  l->opt=t.opt; l->delay=t.delay; l->rate=t.rate;
  for(i=0;i<N;i++){ l->name[i]=t.name[i]<=NAMES?t.name[i]:0; for(k=0;k<PATHLEN-1;k++) l->path[i][k]=t.path[i][k]; }
  return 1; }
static BOOL store(const LAY*l){ DWORD n=0; BOOL ok; HANDLE h=CreateFileW(LAYOUT,GENERIC_WRITE,0,0,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,0); if(h==INVALID_HANDLE_VALUE) return 0;
  ok=WriteFile(h,l,sizeof *l,&n,0)&&n==sizeof *l; CloseHandle(h); return ok; }

/* ---- the buttons themselves: pins of the S3C2410, 0 = pressed */
#ifdef DESKTOP
static DWORD simB=~0u,simF=~0u,simG=~0u; static BOOL pins(void){ return 1; }
#define PINB simB
#define PINF simF
#define PING simG
#else
static volatile DWORD*gpio;
static BYTE*phys(DWORD a){ BYTE*p=VirtualAlloc(0,0x1000,0x2000,1); return p&&VirtualCopy(p,(void*)(a>>8),0x1000,4|0x200|0x400)?p:0; }
static BOOL pins(void){ if(!gpio) gpio=(volatile DWORD*)phys(0x56000000u); return gpio!=0; }
#define PINB gpio[0x14>>2]
#define PINF gpio[0x54>>2]
#define PING gpio[0x64>>2]
#endif
/* bits 0-7 side buttons (B10,B8,B7,F2..F6, the order of Medion's driver), 8 up, 9 down, 10 left, 11 right, 12 middle */
static DWORD pressed(void){ DWORD b=~PINB,f=~PINF,g=~PING,p=(b>>10&1)|(b>>8&1)<<1|(b>>7&1)<<2|(f>>2&31)<<3,d;
  d=(g&7)|(f>>7&1)<<3;            /* the pad has four corner contacts */
  if((d&10)==10) p|=1<<8;
  if((d&5)==5) p|=1<<9;
  if((d&6)==6) p|=1<<10;
  if((d&9)==9) p|=1<<11;
  if(!d&&(g>>3&1)) p|=1<<12;
  return p; }
