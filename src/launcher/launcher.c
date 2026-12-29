typedef unsigned short W; typedef unsigned int U; typedef unsigned char B; typedef void*H;
void Sleep(U); H FindWindowW(const W*,const W*); int ShowWindow(H,int);
int CreateProcessW(const W*,const W*,void*,void*,int,U,void*,void*,void*,void*);
int RegOpenKeyExW(U,const W*,U,U,U*); int RegQueryValueExW(U,const W*,U*,U*,B*,U*); int RegCloseKey(U);
U CreateFileW(const W*,U,U,void*,U,U,H); int ReadFile(U,void*,U,U*,void*); int WriteFile(U,const void*,U,U*,void*); int CloseHandle(U);
static const W kFile[]=L"\\My Flash Disk\\config.sys";
static const char kDefault[]="456,632 768,1036 168,1036 156,256 768,264";
#define MAXC 50
/* calibration text from the registry -> plain ascii; returns length, 0 if unusable */
static int regcal(char*o){
  W b[128]; U k=0,t=0,n=sizeof b-4; int i;
  if(RegOpenKeyExW(0x80000002u,L"HARDWARE\\DEVICEMAP\\TOUCH",0,0,&k)) return 0;
  i=RegQueryValueExW(k,L"CalibrationData",0,&t,(B*)b,&n); RegCloseKey(k);
  if(i||t!=1||n<2||n>sizeof b-4) return 0;
  b[n/2]=0;
  for(i=0;b[i];i++){ W c=b[i]; if(i>=MAXC||!((c>='0'&&c<='9')||c==','||c==' '||c=='-')) return 0; o[i]=(char)c; }
  o[i]=0; return i>=19?i:0;
}
static int same(const char*a,const char*b){ while(*a&&*a==*b){a++;b++;} while(*a==' ')a++; while(*b==' ')b++; return *a==*b; }
static void readsaved(char*o){
  B b[64]; U n=0,i,h; o[0]=0;
  h=CreateFileW(kFile,0x80000000u,3,0,3,0x80,0); if(h==0xffffffffu) return;
  if(!ReadFile(h,b,60,&n,0)) n=0;
  CloseHandle(h);
  if(n<5||n>60||b[0]!=0x55||b[1]!=0xAA||b[2]!=0x55||b[3]!=0xAA) return;
  for(i=4;i<n&&b[i]&&i<4+MAXC;i++) o[i-4]=(char)b[i];
  o[i-4]=0;
}
static void save(const char*s){
  B b[64]; U n=0,i,h;
  for(i=0;i<64;i++) ((volatile B*)b)[i]=0;
  b[0]=0x55;b[1]=0xAA;b[2]=0x55;b[3]=0xAA;
  for(i=0;s[i];i++) b[4+i]=(B)s[i];
  h=CreateFileW(kFile,0xC0000000u,3,0,4,0x80,0); if(h==0xffffffffu) return;
  WriteFile(h,b,64,&n,0); CloseHandle(h);
}
void start(void){
  char cur[64],saved[64],prev[64]; int show=10,missing=0,starts=0,tick=0; H w;
  U pi[4]; saved[0]=prev[0]=0;
  for(;;){
    Sleep(1000); tick++;
    w=FindWindowW(L"HHTaskBar",0);
    if(w){ missing=0; if(show){ show--; ShowWindow(w,8); } }
    else if(++missing>=20&&starts<5){ /* desktop really is gone: bring it back */
      starts++; missing=0; show=10; CreateProcessW(L"\\Windows\\explorer.exe",0,0,0,0,0,0,0,0,pi); }
    if(tick==8&&!saved[0]) readsaved(saved);
    if(tick>=10){ tick=5; /* check every 5 s */
      if(regcal(cur)){
        /* must be stable on two checks, not the factory default, and new */
        if(same(cur,prev)&&!same(cur,kDefault)&&!same(cur,saved)){ save(cur); readsaved(saved); if(!same(cur,saved)) { int i=0; do saved[i]=cur[i]; while(cur[i++]); } }
        { int i=0; do prev[i]=cur[i]; while(cur[i++]); }
      }
    }
  }
}
