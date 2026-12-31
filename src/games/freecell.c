/* FreeCell as it came with Windows: the same numbered games, messages and statistics */
#include "g.h"
extern const Img a_card[],a_king[],a_icon32[];
const char g_name[]="FreeCell"; const u16 g_wname[]=L"FreeCell";
enum{ M_NEW=1,M_SEL,M_RE,M_STAT,M_OPT,M_UNDO,M_EXIT,M_HELP,M_ABOUT }; enum{ D_SEL=1,D_STAT,D_OPT,D_COL,D_RESIGN,D_LOSE,D_WIN,D_INFO,D_BAD };
static const Item mg[]={{"New Game",M_NEW},{"Select Game...",M_SEL},{"Restart Game",M_RE},{"-",0},{"Statistics...",M_STAT},{"Options...",M_OPT},{"-",0},{"Undo",M_UNDO},{"-",0},{"Exit",M_EXIT},{0,0}},mh[]={{"How to play",M_HELP},{"About FreeCell",M_ABOUT},{0,0}}; const Menu g_menu[]={{"Game",mg},{"Help",mh},{0,0}};
#define CW 36
#define CH 50
#define NONE 255
#define R(c) ((c)>>2)
#define S(c) ((c)&3)
#define RED(c) (S(c)==1||S(c)==2)
/* places: 0-7 columns, 8-11 free cells, 12-15 home cells */
typedef struct{ u8 n[8],c[8][20],f[4],h[4]; }Game; static Game g,undo[256]; static I un,uh;      /* h: top card of each home cell */
static struct{ I msgs,quick,dbl,won,lost,streak,type,bestw,bestl; }o; static I tm_,tq,td,same; static I sw,sl;
static I game,playing,sel=-1,face,king,peekc=-1,peeki,pend,pw,want,wantq,kb,cp,ck; static I dp=-1,lp=-1,di; static U dt,lt,at; static I autom,downx;
static I cellx(I p){ return p<12?(p-8)*CW:SW-(16-p)*CW; }
static I step(I c){ I n=g.n[c],r=SH-(TOP+CH+7)-CH-1,s=15; while(n>1&&(n-1)*s>r) s--; return s; }
static I cy(I c,I i){ return TOP+CH+7+i*step(c); } static I colx(I c){ return 2+c*40; }
static I left(void){ I i,n=0; for(i=0;i<8;i++) n+=g.n[i]; for(i=0;i<4;i++) n+=g.f[i]!=NONE; return n; }
static I homer(I s){ I i; for(i=0;i<4;i++) if(g.h[i]!=NONE&&S(g.h[i])==s) return R(g.h[i])+1; return 0; }        /* how many of the suit are home */
static void push(void){ undo[uh]=g; uh=(uh+1)&255; if(un<256) un++; }
static void deal(I n){ u8 d[52]; U s=(U)n; I i,k=52; memset(&g,0,sizeof g); memset(g.f,NONE,8); for(i=0;i<52;i++) d[i]=(u8)i; for(i=0;i<52;i++){ I j; s=s*214013u+2531011u; j=(I)(((s>>16)&0x7fff)%(U)k); g.c[i%8][g.n[i%8]++]=d[j]; d[j]=d[--k]; } game=n; playing=1; sel=-1; un=0; king=0; autom=0; peekc=-1; lp=-1; dp=-1; redraw(); }
static void store(void){ save(g_wname,&o,sizeof o); }
static void score(I w){ if(w){ sw++; o.won++; if(o.type!=1){ o.type=1; o.streak=0; } if(++o.streak>o.bestw) o.bestw=o.streak; } else{ sl++; o.lost++; if(o.type!=2){ o.type=2; o.streak=0; } if(++o.streak>o.bestl) o.bestl=o.streak; } store(); }
static I top(I p){ return p<8?(g.n[p]?g.c[p][g.n[p]-1]:NONE):p<12?g.f[p-8]:g.h[p-12]; }
static void take(I p){ if(p<8) g.n[p]--; else g.f[p-8]=NONE; } static void put(I p,I c){ if(p<8) g.c[p][g.n[p]++]=(u8)c; else if(p<12) g.f[p-8]=(u8)c; else g.h[p-12]=(u8)c; }
static I fits(I c,I on){ return RED(c)!=RED(on)&&R(c)+1==R(on); }
static I homefor(I c){ I i; if(R(c)==0){ for(i=0;i<4;i++) if(g.h[i]==NONE) return 12+i; return -1; } for(i=0;i<4;i++) if(g.h[i]!=NONE&&S(g.h[i])==S(c)&&R(g.h[i])+1==R(c)) return 12+i; return -1; }
static I run(I c){ I n=g.n[c],k=1; if(!n) return 0; while(k<n&&fits(g.c[c][n-k],g.c[c][n-k-1])) k++; return k; }
static I room(I to){ I i,f=1,e=0; for(i=0;i<4;i++) f+=g.f[i]==NONE; for(i=0;i<8;i++) if(!g.n[i]&&i!=to) e++; return f<<e; }
static I any(void){ I i,j,c; for(i=0;i<4;i++) if(g.f[i]==NONE) return 1; for(i=0;i<8;i++) if(!g.n[i]) return 1; for(i=0;i<12;i++){ c=top(i); if(homefor(c)>=0) return 1; for(j=0;j<8;j++) if(j!=i&&fits(c,top(j))) return 1; } return 0; }
static void over(void){ if(!left()){ playing=0; king=1; score(1); msg(D_WIN,"Game Over","Congratulations, you win!\n\nDo you want to play again?",1); } else if(playing&&!any()){ playing=0; score(0); msg(D_LOSE,"Game Over","Sorry, you lose. There are no more legal moves.\n\nDo you want to try the same game again?",1); } redraw(); }
/* a card goes home by itself once nothing in play could need it */
static I autoone(void){ I p,c,h; for(p=0;p<12;p++){ c=top(p); if(c==NONE) continue; h=homefor(c); if(h<0) continue; if(R(c)>1){ I a=RED(c)?0:1,b=RED(c)?3:2; if(homer(a)<R(c)||homer(b)<R(c)) continue; } take(p); put(h,c); return 1; } return 0; }
static void moved(void){ sel=-1; autom=1; at=now(); redraw(); if(o.quick){ while(autoone()){} autom=0; over(); } }
static void finish(void){ if(autom){ while(autoone()){} autom=0; over(); } }
static void bad(const char*s){ sel=-1; redraw(); if(o.msgs) msg(D_BAD,"FreeCell",s?s:"That move is not allowed.",0); }
static void cards(I a,I b,I n){ I i,m=g.n[a]-n; push(); for(i=0;i<n;i++) g.c[b][g.n[b]++]=g.c[a][m+i]; g.n[a]=(u8)m; moved(); }
static const Wd col_w[]={{BTN,12,26,140,20,"Move column",0,1},{BTN,12,50,140,20,"Move single card",0,2},{BTN,12,74,140,20,"Cancel",0,0}}; DLG(col,"Move to Empty Column",164,102,D_COL);
static void try_(I a,I b){ I c=top(a),n,m; static char s[120]; if(a==b){ sel=-1; redraw(); return; }
  if(b>=12){ I h=homefor(c); if(h<0){ bad(0); return; } if(top(b)==NONE&&R(c)==0) h=b; push(); take(a); put(h,c); moved(); return; }
  if(b>=8){ if(g.f[b-8]!=NONE){ bad(0); return; } push(); take(a); put(b,c); moved(); return; }
  if(a>=8){ if(g.n[b]&&!fits(c,top(b))){ bad(0); return; } push(); take(a); put(b,c); moved(); return; }
  m=room(b); n=run(a); if(!g.n[b]){ if(n>m) n=m; if(n>1){ pend=a; pw=b; want=n; dlg(&col); return; } cards(a,b,1); return; }
  for(;n>0&&!fits(g.c[a][g.n[a]-n],top(b));n--){} if(!n){ bad(0); return; } if(n>m){ s[0]=0; cat(s,"That move requires moving "); num(s,n); cat(s," cards.\nYou only have enough free space to\nmove "); num(s,m); cat(s,m==1?" card.":" cards."); bad(s); return; } cards(a,b,n); }
static I freecell(void){ I i; for(i=0;i<4;i++) if(g.f[i]==NONE) return 8+i; return -1; }
static void click(I p){ if(!playing) return; if(sel<0){ if(p>=12||top(p)==NONE) return; sel=p; redraw(); } else try_(sel,p); }
/* ---- drawing */
static void cell(I x,I y){ fill(x,y,CW,CH,C_GREEN); fill(x,y,CW,1,0); fill(x,y,1,CH,0); fill(x,y+CH-1,CW,1,0x07E0); fill(x+CW-1,y,1,CH,0x07E0); }
void g_draw(void){ I i,j; clip(0,TOP,SW,SH-TOP); fill(0,TOP,SW,SH-TOP,C_GREEN);
  for(i=8;i<16;i++){ I c=top(i),x=cellx(i); cell(x,TOP); if(c!=NONE){ if(sel==i) imgneg(a_card+c,x,TOP); else img(a_card+c,x,TOP); } } fill(SW/2-13,TOP+10,26,28,C_GREEN); bevel(SW/2-13,TOP+10,26,28,0x07E0,0,1); img(a_king+(king?2:face),SW/2-9,TOP+15);
  for(i=0;i<8;i++) for(j=0;j<g.n[i];j++){ if(sel==i&&j==g.n[i]-1) imgneg(a_card+g.c[i][j],colx(i),cy(i,j)); else img(a_card+g.c[i][j],colx(i),cy(i,j)); }
  if(peekc>=0) img(a_card+g.c[peekc][peeki],colx(peekc),cy(peekc,peeki)); if(king&&!left()) img2(a_king+2,SW/2-54,TOP+66,6);
  if(kb&&playing){ I x=cp<8?colx(cp):cellx(cp),y=cp<8?cy(cp,g.n[cp]?g.n[cp]-1:0):TOP; frame(x,y,CW,CH,0xFFE0); frame(x+1,y+1,CW-2,CH-2,0xFFE0); } noclip(); }
void g_bar(void){ char b[40]; b[0]=0; cat(b,"Game #"); num(b,game); cat(b,"   Cards Left: "); num(b,left()); text(SW-6-textw(b,0),17,b,0,0); }
static I find(I x,I y,I*idx){ I i,k; *idx=-1; if(y<TOP) return -1; if(y<TOP+CH){ for(i=8;i<16;i++) if(x>=cellx(i)&&x<cellx(i)+CW) return i; return -1; } if(y<TOP+CH+4) return -1; i=x/40; if(i>7) i=7; for(k=g.n[i]-1;k>=0;k--) if(y>=cy(i,k)&&y<cy(i,k)+CH){ *idx=k; break; } return i; }
void g_down(I x,I y){ I i; finish(); if(kb){ kb=0; redraw(); } dp=find(x,y,&i); di=i; dt=now(); peekc=-1; downx=x; if(!playing) dp=-1; }
static void look(I x){ if(x>=0&&sel>=0){ I f=x<SW/2?0:1; if(f!=face){ face=f; redraw(); } } }
void g_move(I x,I y){ I i,p; look(x); if(peekc>=0) return; p=find(x,y,&i); if(p!=dp&&dp>=0&&sel<0&&dp<12&&top(dp)!=NONE){ sel=dp; dt=now(); redraw(); } }
void g_up(I x,I y){ I i,p,q=dp; dp=-1; if(peekc>=0){ peekc=-1; redraw(); return; } if(x<0){ sel=-1; redraw(); return; } p=find(x,y,&i); if(q<0) return; if(p!=q){ if(p>=0&&sel==q) try_(q,p); else{ sel=-1; redraw(); } lp=-1; return; }
  if(sel==q&&lp==q&&now()-lt<500&&o.dbl&&q<8){ I f=freecell(); lp=-1; if(f>=0){ try_(q,f); return; } bad(0); return; } lp=q; lt=now(); click(q); look(x); }
void g_key(I k){ finish(); if(k==K_NEW){ g_cmd(M_NEW); return; } if(k==K_DEL||k==K_UNDO){ g_cmd(M_UNDO); return; } if(!playing) return; if(!kb){ kb=1; redraw(); if(k!=K_OK&&k!=K_CHAR+' ') return; }
  if(k==K_OK) click(cp); else if(k==K_CHAR+' '){ I f=freecell(); if(cp<8&&g.n[cp]){ sel=-1; if(f>=0) try_(cp,f); else bad(0); } } else if(k==K_L) cp=(cp&8)|((cp+7)&7); else if(k==K_R) cp=(cp&8)|((cp+1)&7); else if(k==K_U||k==K_D) cp^=8; face=(cp&7)>3; redraw(); (void)ck; }
I g_tick(void){ if(dp>=0&&dp<8&&peekc<0&&sel<0&&di>=0&&di<g.n[dp]-1&&now()-dt>350){ peekc=dp; peeki=di; redraw(); } if(autom&&now()-at>=90){ at=now(); if(autoone()) redraw(); else{ autom=0; over(); } } return autom; }
I g_playing(void){ return playing; }
/* ---- menus */
static I pickn(void){ return (I)(((rnd()<<15|rnd())%1000000u)+1); }
static const Wd seld_w[]={{CENTER,0,22,170,0,"Select a game number",0,0},{CENTER,0,35,170,0,"from 1 to 1000000",0,0},{EDIT,45,53,80,0,0,0,7},{KEYS,17,74,34,22,"1234567890<",&ck,4},{BTN,20,146,56,20,"OK",0,1},{BTN,94,146,56,20,"Cancel",0,0}}; DLG(seld,"Game Number",170,174,D_SEL);
static const Wd opt_w[]={{CHECK,12,26,0,0,"Display messages on illegal moves",&tm_,0},{CHECK,12,46,0,0,"Quick play (no animation)",&tq,0},{CHECK,12,66,0,0,"Double tap moves card to free cell",&td,0},{BTN,50,90,56,20,"OK",0,1},{BTN,120,90,56,20,"Cancel",0,0}}; DLG(opt,"FreeCell Options",226,118,D_OPT);
static char st[7][40]; static const Wd statd_w[]={{GROUP,10,22,180,34,"This session",0,0},{LABEL,20,37,0,0,st[0],0,0},{GROUP,10,60,180,34,"Total",0,0},{LABEL,20,75,0,0,st[1],0,0},{GROUP,10,98,180,34,"Streaks",0,0},{LABEL,20,113,0,0,st[2],0,0},{BTN,30,140,56,20,"OK",0,1},{BTN,114,140,56,20,"Clear",0,2}}; DLG(statd,"FreeCell Statistics",200,168,D_STAT);
static void line(char*s,I w,I l){ s[0]=0; num(s,(w+l)?(w*100+(w+l)/2)/(w+l):0); cat(s,"%   won: "); num(s,w); cat(s,"   lost: "); num(s,l); }
static void ask(I w){ wantq=w; finish(); if(playing&&un) msg(D_RESIGN,"FreeCell","Do you want to resign this game?",1); else g_dlg(D_RESIGN,3); }
void g_dlg(I id,I r){ if(id==D_RESIGN){ if(r!=1&&r!=3) return; if(r==1){ playing=0; score(0); } if(wantq==M_EXIT) quit(); else if(wantq==M_RE) deal(game); else if(wantq==M_SEL){ editbuf[0]=0; num(editbuf,pickn()); ck=0; dlg(&seld); } else deal(pickn()); }
  if(id==D_SEL&&r==1){ I v=0,i; for(i=0;editbuf[i];i++) v=v*10+editbuf[i]-'0'; if(v<1||v>1000000){ dlg(&seld); return; } deal(v); }
  if(id==D_COL){ sel=-1; if(r==1) cards(pend,pw,want); if(r==2) cards(pend,pw,1); redraw(); } if(id==D_OPT&&r==1){ o.msgs=tm_; o.quick=tq; o.dbl=td; store(); }
  if(id==D_STAT&&r==2){ sw=sl=o.won=o.lost=o.streak=o.type=o.bestw=o.bestl=0; store(); } if(id==D_WIN&&r==1) deal(pickn()); if(id==D_LOSE&&r==1) deal(game); (void)same; }
I g_type(I c){ (void)c; return 0; }
void g_pick(I i,I x,I y,I on){ (void)i;(void)x;(void)y;(void)on; } I g_checked(I id){ (void)id; return 0; } I g_enabled(I id){ return id!=M_UNDO||(un>0&&playing); }
void g_cmd(I id){ switch(id){ case M_NEW:case M_SEL:case M_RE: ask(id); break; case M_EXIT: g_close(); break; case M_UNDO: autom=0; if(un&&playing){ uh=(uh-1)&255; un--; g=undo[uh]; sel=-1; redraw(); } break;
  case M_OPT: tm_=o.msgs; tq=o.quick; td=o.dbl; dlg(&opt); break; case M_STAT: line(st[0],sw,sl); line(st[1],o.won,o.lost); st[2][0]=0; cat(st[2],"wins: "); num(st[2],o.bestw); cat(st[2],"  losses: "); num(st[2],o.bestl); cat(st[2],"  now: "); num(st[2],o.streak); cat(st[2],o.type==1?" won":o.type==2?" lost":""); dlg(&statd); break;
  case M_HELP: msg(D_INFO,"How to play","Tap a card, then tap where it should go.\nBuild down in the columns, red on black.\nMove all cards to the home cells, top right.\nTap twice: to a free cell, top left.\nHold a covered card to see all of it.\nD-pad: choose, OK: tap, Space: free cell.",0); break; case M_ABOUT: msg(D_INFO,"About FreeCell","FreeCell for Windows CE\nMade for the Medion MDPNA 200S.\nThe same numbered games as Microsoft FreeCell.",0); break; } }
void g_close(void){ ask(M_EXIT); }
void g_init(void){ if(!load(g_wname,&o,sizeof o)){ memset(&o,0,sizeof o); o.msgs=o.dbl=1; } deal(pickn()); }
