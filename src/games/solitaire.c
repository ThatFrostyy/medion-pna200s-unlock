/* Solitaire (Klondike) as it came with Windows: same rules, scoring, options and bouncing cards */
#include "g.h"
extern const Img a_card[],a_back[],a_slot[],a_icon32[]; extern const int n_a_back;
const char g_name[]="Solitaire"; const u16 g_wname[]=L"Solitaire";
enum{ M_DEAL=1,M_UNDO,M_DECK,M_OPT,M_EXIT,M_HELP,M_ABOUT }; enum{ D_DECK=1,D_OPT,D_AGAIN,D_INFO };
static const Item mg[]={{"Deal",M_DEAL},{"-",0},{"Undo",M_UNDO},{"Deck...",M_DECK},{"Options...",M_OPT},{"-",0},{"Exit",M_EXIT},{0,0}},mh[]={{"How to play",M_HELP},{"About Solitaire",M_ABOUT},{0,0}}; const Menu g_menu[]={{"Game",mg},{"Help",mh},{0,0}};
#define CW 41
#define CH 56
#define R(c) ((c)>>2)
#define S(c) ((c)&3)
#define RED(c) (S(c)==1||S(c)==2)
/* piles: 0 stock, 1 waste, 2-5 aces, 6-12 columns */
typedef struct{ u8 n,up; u8 c[24]; }Pile; typedef struct{ Pile p[13]; I score,pass,time,ticks; u8 fan,won; }Game;
static Game g,undo[128]; static I un,uh; static struct{ I back,draw,score,timed,status,cumul,money; }o={0,3,0,1,1,0,0},t;
static I sp=-1,si,ox,oy,px,py,drag,kb,cp,ck,started; static U tm,lastT; static I lastP=-1,anim,ac,ap; static I ax,ay,avx,avy;   /* sp,si: what is held */
static I colx(I p){ return p<2?4+45*p:p<6?139+45*(p-2):4+45*(p-6); }
static I bottom(void){ return o.status?SH-14:SH; }
static void steps(I p,I*d,I*u){ I dn=g.p[p].n-g.p[p].up,un_=g.p[p].up,room=bottom()-(TOP+CH+8)-CH-2; *d=3; *u=11; if(un_>1){ while(dn**d+(un_-1)**u>room&&*d>1&&*u<9) --*d; while(dn**d+(un_-1)**u>room&&*u>4) --*u; while(dn**d+(un_-1)**u>room&&*d>1) --*d; } }
static I cy(I p,I i){ I d,u,dn=g.p[p].n-g.p[p].up; if(p<6) return TOP+4; steps(p,&d,&u); return TOP+CH+8+(i<dn?i*d:dn*d+(i-dn)*u); }
static I cxx(I p,I i){ I n=g.p[p].n,f; if(p!=1) return colx(p); f=g.fan<n?g.fan:n; i-=n-f; return colx(1)+(i>0?i*10:0); }
static I money(void){ return o.score==1; }
static void add(I s){ if(o.score==2) return; g.score+=s; if(!money()&&g.score<0) g.score=0; }
static void push(void){ undo[uh]=g; uh=(uh+1)&127; if(un<128) un++; if(!started){ started=1; tm=now(); } }
static void deal(void){ I i,j,k; u8 d[52]; if(o.cumul&&money()){ o.money=g.score; } memset(&g,0,sizeof g); for(i=0;i<52;i++) d[i]=(u8)i; for(i=51;i>0;i--){ j=(I)(rnd()%(U)(i+1)); k=d[i]; d[i]=d[j]; d[j]=(u8)k; }
  k=0; for(i=0;i<7;i++) for(j=i;j<7;j++){ Pile*q=&g.p[6+j]; q->c[q->n++]=d[k++]; } for(i=0;i<7;i++) g.p[6+i].up=1; while(k<52) g.p[0].c[g.p[0].n++]=d[k++];
  g.score=money()?(o.cumul?o.money:0)-52:0; un=0; started=0; sp=-1; drag=0; anim=0; lastP=-1; cp=0; ck=0; redraw(); }
static I legal(I p,I i,I q){ I c,n=g.p[p].n-i; Pile*b=&g.p[q]; if(p==q||q<2||i>=g.p[p].n) return 0; c=g.p[p].c[i];
  if(q<6) return n==1&&(b->n?S(b->c[b->n-1])==S(c)&&R(b->c[b->n-1])+1==R(c):R(c)==0); if(!b->n) return R(c)==12; return b->up&&RED(b->c[b->n-1])!=RED(c)&&R(b->c[b->n-1])==R(c)+1; }
static void win(void); 
static void move(I p,I i,I q){ I n=g.p[p].n-i,k; push(); for(k=0;k<n;k++) g.p[q].c[g.p[q].n+k]=g.p[p].c[i+k]; g.p[q].n+=n; g.p[p].n-=n; if(q>=6) g.p[q].up+=n; if(p>=6) g.p[p].up-=n; if(p==1&&g.fan>1) g.fan--;
  if(q<6&&p>=6) add(money()?5:10); if(q<6&&p==1) add(money()?5:10); if(q>=6&&p==1&&!money()) add(5); if(q>=6&&p>=2&&p<6) add(money()?-5:-15); redraw(); if(g.p[2].n+g.p[3].n+g.p[4].n+g.p[5].n==52) win(); }
static I home(I p){ I q,n=g.p[p].n; if(!n||p==0||(p>1&&p<6)||(p>=6&&!g.p[p].up)) return 0; for(q=2;q<6;q++) if(legal(p,n-1,q)){ move(p,n-1,q); return 1; } return 0; }
static I passes(void){ return money()?o.draw:0; }    /* Vegas: one turn through the pack per card drawn; 0 is no limit */
static I canturn(void){ return !passes()||g.pass+1<passes(); }
static void stock(void){ Pile*a=&g.p[0],*b=&g.p[1]; I k; if(a->n){ push(); for(k=0;k<o.draw&&a->n;k++) b->c[b->n++]=a->c[--a->n]; g.fan=(u8)k; }
  else if(b->n&&canturn()){ push(); while(b->n) a->c[a->n++]=b->c[--b->n]; g.pass++; g.fan=0; if(!money()){ if(o.draw==1) add(-100); else if(g.pass>=4) add(-20); } } redraw(); }
static void flip(I p){ push(); g.p[p].up=1; if(!money()) add(5); redraw(); }
/* ---- the end: every card jumps down and bounces away */
static void win(void){ I s=g.time; g.won=1; if(o.timed&&o.score==0&&s>=30) g.score+=700000/s; un=0; if(o.cumul&&money()) o.money=g.score; anim=1; ac=51; ap=-1; }
static void launch(void){ I s=ac&3; ap=2+s; ax=colx(ap)<<8; ay=(TOP+4)<<8; avx=(I)(rnd()%900)-650; if(avx>-200&&avx<200) avx=avx<0?-300:300; avy=-(I)(rnd()%500); if(R(ac)) img(a_card+g.p[ap].c[R(ac)-1],colx(ap),TOP+4); else img(a_slot,colx(ap),TOP+4); }
static void bounce(void){ I k; if(ap<0) launch(); for(k=0;k<2;k++){ I c=g.p[ap].c[R(ac)]; img(a_card+c,ax>>8,ay>>8); ax+=avx; ay+=avy; avy+=70; if(ay>(SH-CH)<<8){ ay=(SH-CH)<<8; avy=-avy*4/5; } if(ax<-CW<<8||ax>SW<<8){ if(--ac<0){ anim=0; redraw(); msg(D_AGAIN,"Solitaire","Deal Again?",1); return; } launch(); } } }
/* ---- drawing */
static void pile(I p){ Pile*q=&g.p[p]; I i,n=q->n,x=colx(p),first=0; if(sp==p&&drag) n=si; if(g.won&&anim&&p>=2&&p<6){ n=0; while(n<13&&n*4+p-2<=ac) n++; }
  if(p==0){ if(n){ I k=n>16?2:n>8?1:0; for(i=0;i<=k;i++) img(a_back+o.back,x-2+i*2,TOP+3+i); } else img(a_slot+(canturn()?2:1),x,TOP+4); return; }
  if(!n){ if(p!=1) img(a_slot,x,cy(p,0)); return; } if(p<6) first=n-1; if(p==1){ first=q->n-(g.fan?g.fan:1); if(first>=n) first=n-1; if(first<0) first=0; }
  for(i=first;i<n;i++) img(p>=6&&i<q->n-q->up?a_back+o.back:a_card+q->c[i],cxx(p,i),cy(p,i)); }
void g_bar(void){}
void g_draw(void){ I i; char b[48]; if(anim){ static I first=1; if(ac==51&&ap<0) first=1; if(first){ first=0; fill(0,TOP,SW,SH-TOP,C_GREEN); for(i=0;i<13;i++) if(i) pile(i); } clip(0,TOP,SW,SH-TOP); bounce(); noclip(); return; }
  clip(0,TOP,SW,SH-TOP); fill(0,TOP,SW,SH-TOP,C_GREEN); for(i=0;i<13;i++) pile(i);
  if(o.status){ fill(0,SH-14,SW,14,C_WHITE); fill(0,SH-14,SW,1,0); b[0]=0; if(o.score!=2){ cat(b,"Score: "); if(money()){ if(g.score<0) cat(b,"-"); cat(b,"$"); num(b,g.score<0?-g.score:g.score); } else num(b,g.score); } if(o.timed){ cat(b,"  Time: "); num(b,g.time); } text(SW-4-textw(b,0),SH-13,b,money()&&g.score<0?0xE000:0,0); text(4,SH-13,kb?(sp>=0?"Choose where to put it":"OK: pick up   Space: to the aces"):"",C_DARK,0); }
  if(sp>=0&&(drag||kb)){ I n=g.p[sp].n; for(i=si;i<n;i++) if(drag) img(a_card+g.p[sp].c[i],px-ox,py-oy+(i-si)*11); else imgneg(a_card+g.p[sp].c[i],cxx(sp,i),cy(sp,i)); }
  if(kb&&!drag){ I k=ck,n=g.p[cp].n,y; if(cp<6||k>=n) k=n?n-1:0; y=cy(cp,k); frame(cxx(cp,k)-1,y-1,CW+2,CH+2+(cp>=6&&n?cy(cp,n-1)-y:0),0xFFE0); frame(cxx(cp,k)-2,y-2,CW+4,CH+4+(cp>=6&&n?cy(cp,n-1)-y:0),0xFFE0); } noclip(); }
/* ---- pen */
static I find(I x,I y,I*idx){ I p,i; for(p=0;p<13;p++){ Pile*q=&g.p[p]; if(!q->n){ if(x>=colx(p)&&x<colx(p)+CW&&y>=cy(p,0)&&y<cy(p,0)+CH){ *idx=-1; return p; } continue; } for(i=q->n-1;i>=0;i--){ I a=cxx(p,i),b=cy(p,i); if(x>=a&&x<a+CW&&y>=b&&y<b+CH){ *idx=p<6?q->n-1:i; if(p==1&&i!=q->n-1) return -1; return p; } if(p<6&&p!=1) break; } } return -1; }
static void stopanim(void){ anim=0; redraw(); msg(D_AGAIN,"Solitaire","Deal Again?",1); }
void g_down(I x,I y){ I i,p; if(anim){ stopanim(); return; } if(g.won) return; if(kb){ kb=0; sp=-1; redraw(); } p=find(x,y,&i); if(p<0){ lastP=-1; return; }
  if(p==0){ stock(); lastP=-1; return; } if(i<0) return; if(p>=6&&!g.p[p].up){ if(i==g.p[p].n-1) flip(p); lastP=-1; return; } if(p>=6&&i<g.p[p].n-g.p[p].up) return;
  if(lastP==p&&now()-lastT<500&&i==g.p[p].n-1){ lastP=-1; if(home(p)) return; } lastP=p; lastT=now(); sp=p; si=i; ox=x-cxx(p,i); oy=y-cy(p,i); px=x; py=y; drag=0; }
void g_move(I x,I y){ if(sp<0||kb) return; if(!drag&&x-px<4&&px-x<4&&y-py<4&&py-y<4) return; drag=1; lastP=-1; px=x; py=y; redraw(); }
void g_up(I x,I y){ I q,best=-1,ba=0; (void)x; (void)y; if(sp<0||kb) return; if(drag){ I l=px-ox,u=py-oy; for(q=2;q<13;q++) if(legal(sp,si,q)){ I n=g.p[q].n,a=colx(q)-l,b=(n?cy(q,n-1):cy(q,0))-u; a=CW-(a<0?-a:a); b=CH-(b<0?-b:b); if(a>0&&b>0&&a*b>ba){ ba=a*b; best=q; } } drag=0; q=sp; sp=-1; if(best>=0) move(q,si,best); redraw(); } else sp=-1; }
/* ---- D-pad */
void g_key(I k){ I n; if(anim){ if(k==K_OK) stopanim(); return; } if(k==K_NEW){ deal(); return; } if(k==K_UNDO||k==K_DEL){ g_cmd(M_UNDO); return; } if(g.won||drag) return; if(!kb){ kb=1; sp=-1; redraw(); if(k!=K_CHAR+' '&&k!=K_OK) return; } n=g.p[cp].n;
  if(k==K_CHAR+' '){ sp=-1; home(cp); }
  else if(k==K_OK){ if(sp>=0){ I p=sp; sp=-1; if(legal(p,si,cp)) move(p,si,cp); } else if(cp==0) stock(); else if(cp>=6&&n&&!g.p[cp].up) flip(cp); else if(n){ sp=cp; si=cp<6?n-1:ck; } }
  else if(k==K_L||k==K_R){ if(cp<6) cp=(cp+(k==K_R?1:5))%6; else cp=6+(cp-6+(k==K_R?1:6))%7; ck=99; }
  else if(k==K_U){ if(cp>=6){ if(sp<0&&n&&ck>n-g.p[cp].up&&g.p[cp].up) ck--; else{ I c=cp-6; cp=c<2?c:c==2?1:c-1; ck=99; } } }
  else if(k==K_D){ if(cp<6){ cp=cp<2?cp+6:cp+7; ck=99; } else if(ck<n-1) ck++; } n=g.p[cp].n; if(ck>=n) ck=n?n-1:0; redraw(); }
I g_tick(void){ if(anim) return !busy(); if(started&&!g.won&&!busy()&&now()-tm>=1000){ I s=(I)((now()-tm)/1000); if(s>5) s=1,tm=now(); else tm+=(U)s*1000; if(o.timed){ g.time+=s; g.ticks+=s; while(g.ticks>=10){ g.ticks-=10; if(!money()) add(-2); } redraw(); } } else if(busy()) tm=now(); return 0; }
I g_playing(void){ return started&&!g.won; }
/* ---- menus */
static const Wd deck_w[]={{PICK,10,24,45,60,0,&t.back,6|12<<8},{BTN,80,150,56,20,"OK",0,1},{BTN,150,150,56,20,"Cancel",0,0}}; DLG(deck,"Select Card Back",288,178,D_DECK);
static const Wd opt_w[]={{GROUP,8,22,88,54,"Draw",0,0},{RADIO,16,38,0,0,"Draw One",&t.draw,1},{RADIO,16,55,0,0,"Draw Three",&t.draw,3},{GROUP,104,22,98,70,"Scoring",0,0},{RADIO,112,37,0,0,"Standard",&t.score,0},{RADIO,112,54,0,0,"Vegas",&t.score,1},{RADIO,112,71,0,0,"None",&t.score,2},
  {CHECK,12,82,0,0,"Timed game",&t.timed,0},{CHECK,12,99,0,0,"Status bar",&t.status,0},{CHECK,112,99,0,0,"Keep score",&t.cumul,0},{BTN,38,122,56,20,"OK",0,1},{BTN,114,122,56,20,"Cancel",0,0}}; DLG(opt,"Options",210,150,D_OPT);
I g_type(I c){ (void)c; return 0; }
void g_pick(I i,I x,I y,I on){ if(i>=n_a_back) return; img(a_back+i,x+2,y+2); if(on){ frame(x,y,45,60,C_NAVY); frame(x+1,y+1,43,58,C_NAVY); } }
static void store(void){ save(g_wname,&o,sizeof o); }
void g_dlg(I id,I r){ if(id==D_DECK&&r==1&&t.back<n_a_back){ o.back=t.back; store(); } if(id==D_OPT&&r==1){ I re=t.draw!=o.draw||t.score!=o.score||t.timed!=o.timed; if(!t.cumul||t.score!=o.score) t.money=0; o=t; if(re){ g.score=0; deal(); } store(); } if(id==D_AGAIN){ if(r==1) deal(); } }
I g_checked(I id){ (void)id; return 0; } I g_enabled(I id){ return id!=M_UNDO||(un>0&&!g.won); }
void g_cmd(I id){ switch(id){ case M_DEAL: deal(); break; case M_UNDO: if(un&&!g.won){ I s=g.time,k=g.ticks; uh=(uh-1)&127; un--; g=undo[uh]; g.time=s; g.ticks=k; sp=-1; redraw(); } break; case M_DECK: t=o; dlg(&deck); break; case M_OPT: t=o; dlg(&opt); break; case M_EXIT: g_close(); break;
  case M_HELP: msg(D_INFO,"How to play","Drag cards with the stylus.\nBuild down in the columns, red on black.\nBuild up from the ace on the four top places.\nTap twice to send a card up there.\nD-pad: move, OK: pick up and put down.\nSpace or Tab: send up, Esc: menu.",0); break; case M_ABOUT: msg(D_INFO,"About Solitaire","Solitaire for Windows CE\nMade for the Medion MDPNA 200S.\nPlays like Microsoft Solitaire.",0); break; } }
void g_close(void){ if(o.cumul&&money()&&started){ o.money=g.score; store(); } quit(); }
void g_init(void){ if(!load(g_wname,&o,sizeof o)||o.back<0||o.back>=n_a_back||(o.draw!=1&&o.draw!=3)||(U)o.score>2){ o.back=0;o.draw=3;o.score=0;o.timed=o.status=1;o.cumul=o.money=0; } deal(); }
