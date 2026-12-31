/* Minesweeper as it came with Windows, with two extra ways to put a flag for the stylus: hold a square, or the flag button */
#include "g.h"
extern const Img a_t16[],a_t10[],a_face[],a_led[],a_icon32[]; extern const Snd snds[];
const char g_name[]="Minesweeper"; const u16 g_wname[]=L"Minesweeper";
enum{ M_NEW=1,M_BEG,M_INT,M_EXP,M_CUS,M_MARK,M_COL,M_SND,M_BIG,M_BEST,M_EXIT,M_HELP,M_ABOUT }; enum{ D_CUS=1,D_NAME,D_BEST,D_INFO }; enum{ S_OPEN,S_FLAG,S_Q,S_BOOM,S_WIN };
static const Item mg[]={{"New",M_NEW},{"-",0},{"Beginner",M_BEG},{"Intermediate",M_INT},{"Expert",M_EXP},{"Custom...",M_CUS},{"-",0},{"Marks (?)",M_MARK},{"Color",M_COL},{"Sound",M_SND},{"Large squares",M_BIG},{"-",0},{"Best Times...",M_BEST},{"-",0},{"Exit",M_EXIT},{0,0}},mh[]={{"How to play",M_HELP},{"About Minesweeper",M_ABOUT},{0,0}}; const Menu g_menu[]={{"Game",mg},{"Help",mh},{0,0}};
static struct{ I lev,w,h,m,mark,col,snd,big,best[3]; char name[3][16]; }o; static I cw,chh,cm,which;
/* square: 1 mine, 2 open, 4 flag, 8 question, 16 blew up */
static u8 b[24][30]; static I W,H,M,state,flags,opened,time,flagmode,press=-1,chord,face,used,kb,kx,ky; static U t0,pt;   /* state: 0 new, 1 playing, 2 won, 3 lost */
static I cs,vx,vy,vw,vh,ox,oy,bx,by,sbh,sbv,hy,hh,dragsb,dg0,fx,gx; /* cs square size, v* window on the board, o* scroll, bx,by where it is */
static void layout(void){ I aw,ah,pad; cs=o.lev==1||o.big?16:10; if(o.lev==4&&W<=19&&H<=9) cs=16; hh=cs*H+3+37+6+6+3+8<=SH-TOP&&W*cs+20<=SW?37:29; pad=hh==37?6:2; hy=TOP+(hh==37?9:3); by=hy+hh+pad+(hh==37?3:2); aw=SW-8; ah=SH-by-3; sbh=sbv=0; if(W*cs>aw) sbh=1; if(H*cs>ah-(sbh?12:0)) sbv=1; if(sbv&&W*cs>aw-12) sbh=1;
  vw=aw-(sbv?12:0); vh=ah-(sbh?12:0); if(vw>=W*cs) vw=W*cs; if(vh>=H*cs) vh=H*cs; bx=(SW-vw-(sbv?12:0))/2; (void)vx;(void)vy; if(ox>W*cs-vw) ox=W*cs-vw; if(oy>H*cs-vh) oy=H*cs-vh; if(ox<0) ox=0; if(oy<0) oy=0; fx=SW/2-(26+4+26)/2; gx=fx+30; }
static void reset(void){ memset(b,0,sizeof b); W=o.w; H=o.h; M=o.m; state=flags=opened=time=0; press=-1; ox=oy=0; kx=ky=0; dragsb=0; used=1; layout(); redraw(); }
static I nb(I x,I y,I bit){ I i,j,n=0; for(j=y-1;j<=y+1;j++) for(i=x-1;i<=x+1;i++) if(i>=0&&j>=0&&i<W&&j<H&&(i!=x||j!=y)&&(b[j][i]&bit)) n++; return n; }
static void snd(I s){ if(o.snd) play(s); }
static void plant(I x,I y){ I n=0; while(n<M){ I i=(I)(rnd()%(U)W),j=(I)(rnd()%(U)H); if((b[j][i]&1)||(i==x&&j==y)) continue; b[j][i]|=1; n++; } state=1; time=1; t0=now(); }
static void show(I x,I y){ static u16 q[720]; I a=0,n=0,i,j; if(b[y][x]&6) return; b[y][x]=(u8)((b[y][x]&~8)|2); opened++; q[n++]=(u16)(y*32+x); while(a<n){ x=q[a]&31; y=q[a++]>>5; if(nb(x,y,1)) continue; for(j=y-1;j<=y+1;j++) for(i=x-1;i<=x+1;i++) if(i>=0&&j>=0&&i<W&&j<H&&!(b[j][i]&6)){ b[j][i]=(u8)((b[j][i]&~8)|2); opened++; q[n++]=(u16)(j*32+i); } } }
static const Wd named_w[]={{CENTER,0,22,236,0,"You have the fastest time for this level.",0,0},{CENTER,0,35,236,0,"Please enter your name.",0,0},{EDIT,48,52,140,0,0,0,12},{KEYS,8,73,22,20,"ABCDEFGHIJKLMNOPQRSTUVWXYZ0123< ",&which,10},{BTN,90,158,56,20,"OK",0,1}}; DLG(named,"Minesweeper",236,184,D_NAME);
static void end(I won){ I i,j; state=won?2:3; if(won){ for(j=0;j<H;j++) for(i=0;i<W;i++) if((b[j][i]&5)==1) b[j][i]|=4; flags=M; snd(S_WIN); if(o.lev<4&&time<o.best[o.lev-1]){ o.best[o.lev-1]=time; editbuf[0]=0; cat(editbuf,"ANONYMOUS"); which=0; dlg(&named); } } else snd(S_BOOM); redraw(); }
static void open(I x,I y){ if(state>1||(b[y][x]&6)) return; if(!state) plant(x,y); if(b[y][x]&1){ b[y][x]|=18; end(0); return; } show(x,y); if(opened==W*H-M) end(1); else snd(S_OPEN); redraw(); }
static void around(I x,I y){ I i,j,boom=0,any=0; if(state!=1||!(b[y][x]&2)||nb(x,y,4)!=nb(x,y,1)) return; for(j=y-1;j<=y+1;j++) for(i=x-1;i<=x+1;i++) if(i>=0&&j>=0&&i<W&&j<H&&!(b[j][i]&6)){ any=1; if(b[j][i]&1){ b[j][i]|=18; boom=1; } else show(i,j); } if(boom) end(0); else if(opened==W*H-M) end(1); else if(any) snd(S_OPEN); redraw(); }
static void flag(I x,I y){ u8*c=&b[y][x]; if(state>1||(*c&2)) return; if(*c&4){ *c&=~4; flags--; if(o.mark){ *c|=8; snd(S_Q); } else snd(S_FLAG); } else if(*c&8){ *c&=~8; snd(S_Q); } else{ *c|=4; flags++; snd(S_FLAG); } redraw(); }
static void hitopen(I x,I y){ if(b[y][x]&2) around(x,y); else if(flagmode) flag(x,y); else open(x,y); }
/* ---- drawing */
static void led(I x,I y,I v){ I s=v<0,k; if(v<-99) v=-99; if(s) v=-v; if(v>999) v=999; bevel(x-1,y-1,41,25,C_DARK,C_WHITE,1); for(k=0;k<3;k++) img(a_led+(k==0?(s?10:v/100):k==1?v/10%10:v%10),x+k*13,y); }
static void knob(I x,I y,I d){ fill(x,y,26,25,C_DARK); fill(x+1,y+1,24,23,C_FACE); if(d) bevel(x+1,y+1,24,23,C_DARK,C_FACE,1); else bevel(x+1,y+1,24,23,C_WHITE,C_DARK,2); }
static I tile(I x,I y){ I c=b[y][x],p=0; if(state==3){ if(c&16) return 13; if((c&5)==1) return 12; if((c&5)==4) return 14; } if(c&2) return nb(x,y,1); if(c&4) return 10; if(press>=0&&state<2&&!flagmode){ I px=press&31,q=press>>5; if(chord){ p=x>=px-1&&x<=px+1&&y>=q-1&&y<=q+1; } else p=x==px&&y==q; } if(c&8) return p?15:11; return p?0:9; }
static void arrow(I x,I y,I d){ I i; fill(x,y,12,12,C_FACE); bevel(x,y,12,12,C_WHITE,C_DARK,1); for(i=0;i<4;i++){ if(d==0) fill(x+4+i,y+5-i,1,1+2*i,0); if(d==1) fill(x+7-i,y+5-i,1,1+2*i,0); if(d==2) fill(x+5-i,y+4+i,1+2*i,1,0); if(d==3) fill(x+5-i,y+7-i,1+2*i,1,0); } }
static void thumb(I len,I full,I off,I*p,I*n){ I t=len-24; *n=t*len/full; if(*n<14) *n=14; *p=12+(t-*n)*off/(full-len>0?full-len:1); }
void g_bar(void){}
void g_draw(void){ I x,y,i,ledy=hy+(hh-23)/2,l=bx-(hh==37?3:2),r=bx+vw+(sbv?12:0)+(hh==37?3:2); fill(0,TOP,SW,SH-TOP,C_FACE);
  { I a=l,w=r-l; if(w<180&&o.lev!=1&&hh==37){ a=SW/2-90; w=180; } if(hh==37){ bevel(a-9,TOP,w+18,SH-TOP,C_WHITE,C_DARK,3); } bevel(a,hy,w,hh,C_DARK,C_WHITE,hh==37?2:1); led(a+7,ledy,M-flags); led(a+w-46,ledy,time); }
  knob(fx,ledy-1,face); img(a_face+(state==3?2:state==2?3:press>=0&&!flagmode?1:0),fx+4+face,ledy+3+face); knob(gx,ledy-1,flagmode); if(flagmode) fill(gx+3,ledy+2,21,19,0xFFF0); img(a_face+4,gx+4+flagmode,ledy+3+flagmode); if(kb&&ky<0) frame(gx-1,ledy-2,28,27,0xF800);
  bevel(l,by-(hh==37?3:2),r-l,vh+(sbh?12:0)+(hh==37?6:4),C_DARK,C_WHITE,hh==37?3:2); clip(bx,by,vw,vh); for(y=oy/cs;y<H&&y*cs-oy<vh;y++) for(x=ox/cs;x<W&&x*cs-ox<vw;x++){ I t=tile(x,y),a=bx+x*cs-ox,c=by+y*cs-oy; const Img*m=(cs==16?a_t16:a_t10)+t; img(m,a,c); if(!o.col){ I j; for(j=0;j<cs;j++) if(c+j>=cy0&&c+j<cy1) for(i=0;i<cs;i++) if(a+i>=cx0&&a+i<cx1){ u16*p=fb+(c+j)*SW+a+i; U v=*p; if(v!=C_FACE&&v!=C_DARK&&v!=0xFFFF&&v!=0) *p=t==13&&v==pal[m->px[0]]?C_DARK:0; } } }
  if(kb&&ky>=0){ x=bx+kx*cs-ox; y=by+ky*cs-oy; frame(x,y,cs,cs,0xF800); if(cs==16) frame(x+1,y+1,14,14,0xF800); } noclip();
  if(sbh){ thumb(vw,W*cs,ox,&x,&i); y=by+vh; fill(bx,y,vw,12,0xDEFB); arrow(bx,y,0); arrow(bx+vw-12,y,1); fill(bx+x,y,i,12,C_FACE); bevel(bx+x,y,i,12,C_WHITE,C_DARK,1); if(sbv) fill(bx+vw,y,12,12,C_FACE); }
  if(sbv){ thumb(vh,H*cs,oy,&y,&i); x=bx+vw; fill(x,by,12,vh,0xDEFB); arrow(x,by,2); arrow(x,by+vh-12,3); fill(x,by+y,12,i,C_FACE); bevel(x,by+y,12,i,C_WHITE,C_DARK,1); } }
/* ---- pen */
static I at(I x,I y){ if(x<bx||y<by||x>=bx+vw||y>=by+vh) return -1; return (y-by+oy)/cs*32+(x-bx+ox)/cs; }
static void scroll(I x,I y){ ox+=x; oy+=y; if(ox>W*cs-vw) ox=W*cs-vw; if(oy>H*cs-vh) oy=H*cs-vh; if(ox<0) ox=0; if(oy<0) oy=0; redraw(); }
void g_down(I x,I y){ I c; if(kb){ kb=0; redraw(); } used=0; if(y>=hy&&y<hy+hh){ if(x>=fx&&x<fx+26){ face=1; press=-1; redraw(); used=1; } else if(x>=gx&&x<gx+28){ flagmode=!flagmode; redraw(); used=1; } return; }
  if(sbh&&y>=by+vh&&x>=bx&&x<bx+vw){ I p,n; thumb(vw,W*cs,ox,&p,&n); used=1; if(x<bx+12) scroll(-cs,0); else if(x>=bx+vw-12) scroll(cs,0); else if(x<bx+p) scroll(-vw/2,0); else if(x>=bx+p+n) scroll(vw/2,0); else{ dragsb=1; dg0=x-p; } return; }
  if(sbv&&x>=bx+vw&&y>=by&&y<by+vh){ I p,n; thumb(vh,H*cs,oy,&p,&n); used=1; if(y<by+12) scroll(0,-cs); else if(y>=by+vh-12) scroll(0,cs); else if(y<by+p) scroll(0,-vh/2); else if(y>=by+p+n) scroll(0,vh/2); else{ dragsb=2; dg0=y-p; } return; }
  if(state>1) return; c=at(x,y); if(c<0) return; press=c; pt=now(); chord=(b[c>>5][c&31]&2)!=0; redraw(); }
void g_move(I x,I y){ I c,p,n; if(dragsb==1){ thumb(vw,W*cs,ox,&p,&n); if(vw-24-n>0) ox=(x-dg0-12)*(W*cs-vw)/(vw-24-n); scroll(0,0); return; } if(dragsb==2){ thumb(vh,H*cs,oy,&p,&n); if(vh-24-n>0) oy=(y-dg0-12)*(H*cs-vh)/(vh-24-n); scroll(0,0); return; }
  if(face){ return; } if(used||press<0) return; c=at(x,y); if(c!=press){ press=c; pt=now(); if(c>=0) chord=(b[c>>5][c&31]&2)!=0; else{ press=-1; used=1; } redraw(); } }
void g_up(I x,I y){ I c=press; dragsb=0; press=-1; redraw(); if(face){ face=0; if(x>=fx&&x<fx+26&&y>=hy&&y<hy+hh) reset(); used=1; return; } if(used||c<0||x<0) return; hitopen(c&31,c>>5); }
void g_key(I k){ if(k==K_NEW){ reset(); return; } if(state>1){ if(k==K_OK) reset(); return; } if(!kb){ kb=1; redraw(); return; } if(ky<0){ if(k==K_OK) flagmode=!flagmode; if(k==K_D) ky=0; redraw(); return; }
  if(k==K_L&&kx>0) kx--; if(k==K_R&&kx<W-1) kx++; if(k==K_U) ky--; if(k==K_D&&ky<H-1) ky++; if(k==K_OK) hitopen(kx,ky); if(k==K_CHAR+' ') flag(kx,ky); if(ky>=0){ I a=kx*cs-ox,c=ky*cs-oy; if(a<0) ox=kx*cs; if(a>vw-cs) ox=kx*cs-vw+cs; if(c<0) oy=ky*cs; if(c>vh-cs) oy=ky*cs-vh+cs; } redraw(); }
I g_tick(void){ if(press>=0&&!used&&!chord&&state<2&&now()-pt>450){ I c=press; press=-1; used=1; flag(c&31,c>>5); } if(state==1&&time<999&&!busy()&&now()-t0>=1000){ t0+=1000; if(now()-t0>5000) t0=now(); time++; redraw(); } else if(busy()&&state==1) t0=now(); return 0; }
I g_playing(void){ return state==1; }
/* ---- menus */
static I cf; static const Wd cus_w[]={{LABEL,14,26,0,0,"Height:",0,0},{LABEL,14,48,0,0,"Width:",0,0},{LABEL,14,70,0,0,"Mines:",0,0},{PICK,58,24,42,22,0,&cf,1|3<<8},{KEYS,112,22,28,20,"123456789<0",&which,3},{BTN,26,108,56,20,"OK",0,1},{BTN,122,108,56,20,"Cancel",0,0}}; DLG(cus,"Custom Field",204,136,D_CUS);
static I*val(I i){ return i==0?&chh:i==1?&cw:&cm; } static I lastk=-1;
void g_pick(I i,I x,I y,I on){ char t[8]; t[0]=0; num(t,*val(i)); fill(x,y,38,17,on?0xFFF0:C_WHITE); bevel(x,y,38,17,C_DARK,C_WHITE,1); text(x+4,y+2,t,0,0); if(on) frame(x-1,y-1,40,19,C_NAVY); if(on&&lastk!=cf) lastk=-1; }
static char bt[3][40]; static const Wd best_w[]={{LABEL,14,26,0,0,"Beginner:",0,0},{LABEL,14,42,0,0,"Intermediate:",0,0},{LABEL,14,58,0,0,"Expert:",0,0},{LABEL,88,26,0,0,bt[0],0,0},{LABEL,88,42,0,0,bt[1],0,0},{LABEL,88,58,0,0,bt[2],0,0},{BTN,30,82,90,20,"Reset Scores",0,2},{BTN,150,82,56,20,"OK",0,1}}; DLG(best,"Fastest Mine Sweepers",240,110,D_BEST);
static void store(void){ save(g_wname,&o,sizeof o); }
static void nobest(void){ I i; for(i=0;i<3;i++){ o.best[i]=999; o.name[i][0]=0; cat(o.name[i],"Anonymous"); } }
static void showbest(void){ I i; for(i=0;i<3;i++){ bt[i][0]=0; num(bt[i],o.best[i]); cat(bt[i]," seconds  "); cat(bt[i],o.name[i]); } dlg(&best); }
static void level(I l){ static const u8 d[3][3]={{9,9,10},{16,16,40},{30,16,99}}; o.lev=l; if(l<4){ o.w=d[l-1][0]; o.h=d[l-1][1]; o.m=d[l-1][2]; } store(); reset(); }
I g_type(I c){ I*v; if(cf<0||cf>2) return 0; v=val(cf); if(c=='<') *v/=10; else if(lastk!=cf) *v=c-'0'; else if(*v<100) *v=*v*10+c-'0'; lastk=cf; redraw(); return 1; }
void g_dlg(I id,I r){ if(id==D_CUS&&r==1){ if(chh<9) chh=9; if(chh>24) chh=24; if(cw<9) cw=9; if(cw>30) cw=30; if(cm<10) cm=10; if(cm>(cw-1)*(chh-1)) cm=(cw-1)*(chh-1); o.w=cw; o.h=chh; o.m=cm; level(4); } if(id==D_NAME){ I i; if(r==1&&editbuf[0]) for(i=0;i<16;i++) o.name[o.lev-1][i]=editbuf[i]; store(); showbest(); } if(id==D_BEST&&r==2){ nobest(); store(); showbest(); } }
I g_checked(I id){ return id==M_BEG?o.lev==1:id==M_INT?o.lev==2:id==M_EXP?o.lev==3:id==M_CUS?o.lev==4:id==M_MARK?o.mark:id==M_COL?o.col:id==M_SND?o.snd:id==M_BIG?o.big:0; } I g_enabled(I id){ return id!=M_BIG||o.lev!=1; }
void g_cmd(I id){ switch(id){ case M_NEW: reset(); break; case M_BEG:case M_INT:case M_EXP: level(id-M_BEG+1); break; case M_CUS: chh=o.h; cw=o.w; cm=o.m; cf=0; lastk=-1; which=0; dlg(&cus); break; case M_MARK: o.mark=!o.mark; store(); break; case M_COL: o.col=!o.col; store(); redraw(); break; case M_SND: o.snd=!o.snd; store(); break; case M_BIG: o.big=!o.big; store(); ox=oy=0; layout(); redraw(); break; case M_BEST: showbest(); break; case M_EXIT: quit(); break;
  case M_HELP: msg(D_INFO,"How to play","Tap a square to open it.\nHold it for half a second to put a flag.\nOr press the flag button at the top: now\nevery tap puts a flag. Press it again to stop.\nTap a number with all its flags set to open\nthe squares around it.\nD-pad: move, OK: open, Space or Tab: flag.",0); break; case M_ABOUT: msg(D_INFO,"About Minesweeper","Minesweeper for Windows CE\nMade for the Medion MDPNA 200S.\nPlays like Microsoft Minesweeper.",0); break; } }
void g_close(void){ quit(); }
void g_init(void){ sound_bank=snds; if(!load(g_wname,&o,sizeof o)||o.lev<1||o.lev>4||o.w<9||o.w>30||o.h<9||o.h>24||o.m<1||o.m>(o.w-1)*(o.h-1)){ memset(&o,0,sizeof o); o.lev=1; o.w=o.h=9; o.m=10; o.mark=o.col=o.snd=1; nobest(); } reset(); }
