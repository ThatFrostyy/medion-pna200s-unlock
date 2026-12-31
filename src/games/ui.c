/* Drawing, the classic title bar and menus, and dialog boxes */
#include "g.h"
extern const u8*const fontw[2]; extern const u16*const fontr[2];
u16*fb; I cx0,cy0,cx1=SW,cy1=SH; char editbuf[16];
void clip(I x,I y,I w,I h){ cx0=x<0?0:x; cy0=y<0?0:y; cx1=x+w>SW?SW:x+w; cy1=y+h>SH?SH:y+h; }
void noclip(void){ clip(0,0,SW,SH); }
void fill(I x,I y,I w,I h,U c){ I i,j; if(x<cx0){ w-=cx0-x; x=cx0; } if(y<cy0){ h-=cy0-y; y=cy0; } if(x+w>cx1) w=cx1-x; if(y+h>cy1) h=cy1-y; if(w<=0) return; for(j=0;j<h;j++){ u16*d=fb+(y+j)*SW+x; for(i=0;i<w;i++) d[i]=(u16)c; } }
void frame(I x,I y,I w,I h,U c){ fill(x,y,w,1,c); fill(x,y+h-1,w,1,c); fill(x,y,1,h,c); fill(x+w-1,y,1,h,c); }
void dots(I x,I y,I w,I h,U c){ I i; for(i=0;i<w;i+=2){ fill(x+i,y,1,1,c); fill(x+i,y+h-1,1,1,c); } for(i=0;i<h;i+=2){ fill(x,y+i,1,1,c); fill(x+w-1,y+i,1,1,c); } }
void bevel(I x,I y,I w,I h,U tl,U br,I t){ I k; for(k=0;k<t;k++){ fill(x+k,y+h-1-k,w-k,1,br); fill(x+w-1-k,y+k,1,h-k,br); fill(x+k,y+k,w-1-2*k,1,tl); fill(x+k,y+k,1,h-1-2*k,tl); } }
static void blit(const Img*m,I x,I y,U neg){ I x0=x<cx0?cx0-x:0,x1=x+m->w>cx1?cx1-x:m->w,y0=y<cy0?cy0-y:0,y1=y+m->h>cy1?cy1-y:m->h,i,j; for(j=y0;j<y1;j++){ const u8*s=m->px+j*m->w; u16*d=fb+(y+j)*SW+x; for(i=x0;i<x1;i++) if(s[i]) d[i]=(u16)(pal[s[i]]^neg); } }
void img(const Img*m,I x,I y){ blit(m,x,y,0); }
void imgneg(const Img*m,I x,I y){ blit(m,x,y,0xFFFF); }
void img2(const Img*m,I x,I y,I k){ I i,j; for(j=0;j<m->h;j++) for(i=0;i<m->w;i++){ I p=m->px[j*m->w+i]; if(p) fill(x+i*k,y+j*k,k,k,pal[p]); } }
I textw(const char*s,I b){ I w=0; for(;*s;s++) w+=fontw[b][(u8)*s-32]; return w; }
I text(I x,I y,const char*s,U c,I b){ I i,j; for(;*s;s++){ I k=(u8)*s-32; const u16*r=fontr[b]+k*13; for(j=0;j<13;j++) if(y+j>=cy0&&y+j<cy1){ U v=r[j]; for(i=0;v;i++,v>>=1) if((v&1)&&x+i>=cx0&&x+i<cx1) fb[(y+j)*SW+x+i]=(u16)c; } x+=fontw[b][k]; } return x; }
char*cat(char*d,const char*s){ while(*d) d++; while((*d=*s++)) d++; return d; }
char*num(char*d,I n){ char t[12]; I i=0; while(*d) d++; if(n<0){ *d++='-'; n=-n; } do t[i++]=(char)('0'+n%10); while((n/=10)); while(i) *d++=t[--i]; *d=0; return d; }
/* ---- state */
static I open=-1,hot=-1,press;                  /* menu that is open, item under the pen, title button held down */
static const Dlg*D; static I dx,dy,held,on,focus; static struct{ const Dlg*d; }q[2]; static I nq,fresh,grab,gx,gy;   /* grab: the dialog is being dragged by its title bar */
static Wd mw[12]; static Dlg md; static char mt[300];
I busy(void){ return D||open>=0; }
/* ---- menus */
static I mx(I m){ I x=2,i; for(i=0;i<m;i++) x+=textw(g_menu[i].s,0)+12; return x; }
static I ih(const Item*t){ return t->s[0]=='-'?7:16; }
static void box(I m,I*x,I*y,I*w,I*h){ const Item*t; *w=60; *h=4; for(t=g_menu[m].it;t->s;t++){ I k=textw(t->s,0)+34; if(k>*w) *w=k; *h+=ih(t); } *x=mx(m)-2; *y=TOP-1; if(*x+*w>SW) *x=SW-*w; }
static I at(I m,I px,I py){ I x,y,w,h,i; const Item*t=g_menu[m].it; box(m,&x,&y,&w,&h); if(px<x||px>=x+w) return -1; y+=2; for(i=0;t[i].s;i++){ I k=ih(t+i); if(py>=y&&py<y+k) return t[i].s[0]=='-'?-1:i; y+=k; } return -1; }
static I bar(I x,I y){ I i; if(y<17||y>=TOP) return -1; for(i=0;g_menu[i].s;i++) if(x>=mx(i)-2&&x<mx(i+1)-2) return i; return -1; }
static void menu_draw(void){ I x,y,w,h,i; const Item*t=g_menu[open].it; box(open,&x,&y,&w,&h); fill(x,y,w,h,C_FACE); bevel(x,y,w,h,C_FACE,C_BLACK,1); bevel(x+1,y+1,w-2,h-2,C_WHITE,C_DARK,1); y+=2;
  for(i=0;t[i].s;i++){ I k=ih(t+i),e=g_enabled(t[i].id); if(t[i].s[0]=='-'){ fill(x+3,y+3,w-6,1,C_DARK); fill(x+3,y+4,w-6,1,C_WHITE); }
    else{ U c=e?C_BLACK:C_DARK; if(i==hot){ fill(x+3,y,w-6,k,C_NAVY); if(e) c=C_WHITE; } else if(!e) text(x+21,y+2,t[i].s,C_WHITE,0); text(x+20,y+1,t[i].s,c,0);
      if(g_checked(t[i].id)){ I a; for(a=0;a<7;a++) fill(x+7+a,y+(a<3?6+a:10-a),1,3,c); } } y+=k; } }
static void choose(I i){ I id,m=open; open=-1; hot=-1; redraw(); if(i<0) return; id=g_menu[m].it[i].id; if(g_enabled(id)) g_cmd(id); }
/* ---- dialogs */
static I can(const Wd*w){ return w->t==RADIO||w->t==CHECK||w->t==BTN||w->t==KEYS||w->t==PICK; }
static void show(const Dlg*d){ I i; D=d; dx=(SW-d->w)/2; dy=(SH-d->h)/2; if(dy<0) dy=0; held=-1; on=0; focus=-1; open=-1; press=0; fresh=1; grab=0; for(i=0;i<d->n;i++) if(d->wd[i].t==BTN&&(focus<0||d->wd[i].a==1)) focus=i; redraw(); }
void dlg(const Dlg*d){ if(D){ if(nq<2) q[nq++].d=d; } else show(d); }
static void done(I r){ I id=D->id; D=0; redraw(); g_dlg(id,r); if(!D&&nq){ const Dlg*d=q[0].d; q[0]=q[1]; nq--; show(d); } }
void msg(I id,const char*title,const char*s,I yn){ I n=0,y=26,w=textw(title,1)+40,k,m=0; char*o=mt; if(D==&md) return;
  while(*s&&n<8){ const char*b=o; while(*s&&*s!='\n'&&m<290){ *o++=*s++; m++; } *o++=0; m++; if(*s) s++; k=textw(b,0)+24; if(k>w) w=k; mw[n]=(Wd){LABEL,12,(short)y,0,0,b,0,0}; n++; y+=14; }
  if(w<150) w=150; if(w>SW) w=SW; y+=8; if(yn){ mw[n++]=(Wd){BTN,(short)(w/2-62),(short)y,56,20,"Yes",0,1}; mw[n++]=(Wd){BTN,(short)(w/2+6),(short)y,56,20,"No",0,2}; } else mw[n++]=(Wd){BTN,(short)(w/2-28),(short)y,56,20,"OK",0,1};
  md=(Dlg){title,(short)w,(short)(y+28),mw,n,id}; dlg(&md); }
static void caption(I x,I y,I w,const char*s){ fill(x,y,w,16,C_NAVY); text(x+4,y+1,s,C_WHITE,1); }
static void button(I x,I y,I w,I h,I down){ fill(x,y,w,h,C_FACE); if(down) bevel(x,y,w,h,C_BLACK,C_WHITE,1); else{ bevel(x,y,w,h,C_WHITE,C_BLACK,1); fill(x+1,y+h-2,w-2,1,C_DARK); fill(x+w-2,y+1,1,h-2,C_DARK); } }
static void xmark(I x,I y,U c){ I i; for(i=0;i<7;i++){ fill(x+i,y+i,2,1,c); fill(x+6-i,y+i,2,1,c); } }
static I cols(const Wd*w){ return w->a&255; }
static I cnt(const Wd*w){ I n=0; if(w->t==PICK) return w->a>>8; while(w->s[n]) n++; return n; }
static void wd_draw(I i){ const Wd*w=D->wd+i; I x=dx+w->x,y=dy+w->y,f=focus==i,k,n; char t[2]={0,0};
  switch(w->t){
  case LABEL: text(x,y,w->s,C_BLACK,0); break;
  case CENTER: text(x+(w->w-textw(w->s,w->a))/2,y,w->s,C_BLACK,w->a); break;
  case GROUP: frame(x,y+6,w->w,w->h-6,C_DARK); frame(x+1,y+7,w->w,w->h-6,C_WHITE); frame(x,y+6,w->w,w->h-6,C_DARK); fill(x+6,y,textw(w->s,0)+4,13,C_FACE); text(x+8,y,w->s,C_BLACK,0); break;
  case RADIO: { static const u8 hw[12]={2,4,5,5,6,6,6,6,5,5,4,2}; for(k=0;k<12;k++) fill(x+6-hw[k],y+1+k,hw[k]*2,1,k<6?C_DARK:C_WHITE); for(k=1;k<11;k++) fill(x+7-hw[k],y+1+k,hw[k]*2-2,1,C_BLACK); for(k=2;k<11;k++) fill(x+8-hw[k],y+1+k,hw[k]*2-4,1,C_WHITE); if(*w->v==w->a){ fill(x+4,y+5,4,4,0); fill(x+5,y+4,2,6,0); fill(x+3,y+6,6,2,0); } text(x+17,y,w->s,C_BLACK,0); if(f) dots(x+15,y-1,textw(w->s,0)+4,15,C_BLACK); break; }
  case CHECK: fill(x,y+1,12,12,C_WHITE); bevel(x,y+1,12,12,C_DARK,C_WHITE,1); bevel(x+1,y+2,10,10,C_BLACK,C_FACE,1); if(*w->v) for(k=0;k<7;k++) fill(x+3+k,y+(k<2?6+k:9-k)-1,1,3,0); text(x+17,y,w->s,C_BLACK,0); if(f) dots(x+15,y-1,textw(w->s,0)+4,15,C_BLACK); break;
  case BTN: k=held==i&&on; button(x,y,w->w,w->h,k); if(f){ dots(x+3,y+3,w->w-6,w->h-6,C_BLACK); } text(x+(w->w-textw(w->s,0))/2+k,y+(w->h-13)/2+k,w->s,C_BLACK,0); break;
  case EDIT: fill(x,y,w->w,16,C_WHITE); bevel(x,y,w->w,16,C_DARK,C_WHITE,1); k=text(x+4,y+1,editbuf,C_BLACK,0); fill(k+1,y+2,1,12,0); break;
  case KEYS: n=cnt(w); for(k=0;k<n;k++){ I a=x+k%cols(w)*w->w,b=y+k/cols(w)*w->h,p=held==i&&on==k+1; button(a,b,w->w,w->h,p); t[0]=w->s[k]; if(t[0]=='<'){ text(a+(w->w-textw("Del",0))/2+p,b+(w->h-13)/2+p,"Del",0,0); } else text(a+(w->w-textw(t,0))/2+p,b+(w->h-13)/2+p,t,0,0); if(f&&*w->v==k) dots(a+2,b+2,w->w-4,w->h-4,0); } break;
  case PICK: n=cnt(w); for(k=0;k<n;k++) g_pick(k,x+k%cols(w)*w->w,y+k/cols(w)*w->h,*w->v==k); break; } }
static void dlg_draw(void){ I i; fill(dx,dy,D->w,D->h,C_FACE); bevel(dx,dy,D->w,D->h,C_FACE,C_BLACK,1); bevel(dx+1,dy+1,D->w-2,D->h-2,C_WHITE,C_DARK,1); caption(dx+3,dy+3,D->w-6,D->title); button(dx+D->w-17,dy+5,12,12,held==-2&&on); xmark(dx+D->w-15,dy+7,0); for(i=0;i<D->n;i++) wd_draw(i); }
static void typed(I c){ I n=0,i,mx=0; for(i=0;i<D->n;i++) if(D->wd[i].t==EDIT) mx=D->wd[i].a; if(!mx){ g_type(c); return; } if(fresh&&c!='<') editbuf[0]=0; fresh=0; while(editbuf[n]) n++; if(c=='<'){ if(n) editbuf[n-1]=0; } else if(n<mx){ editbuf[n]=(char)c; editbuf[n+1]=0; } redraw(); }
/* which widget is there; for keys and pictures *s is 1+number */
static I hit(I x,I y,I*s){ I i; *s=1; if(x>=dx+D->w-20&&x<dx+D->w&&y>=dy&&y<dy+20) return -2; for(i=0;i<D->n;i++){ const Wd*w=D->wd+i; I a=x-dx-w->x,b=y-dy-w->y,W=w->w,H=w->h; if(!can(w)||a<0||b<0) continue;
    if(w->t==RADIO||w->t==CHECK){ W=textw(w->s,0)+22; H=16; } if(w->t==KEYS||w->t==PICK){ I k; if(a>=cols(w)*W) continue; k=b/H*cols(w)+a/W; if(k>=cnt(w)) continue; *s=k+1; return i; } if(a<W&&b<H) return i; } return -1; }
static void act(I i,I s){ const Wd*w=D->wd+i; if(i==-2){ done(0); return; } switch(w->t){ case RADIO: *w->v=w->a; break; case CHECK: *w->v=!*w->v; break; case BTN: done(w->a); return; case KEYS: *w->v=s-1; typed(w->s[s-1]); break; case PICK: *w->v=s-1; break; } redraw(); }
/* ---- everything on top of the game */
void ui_draw(void){ I i; noclip(); fill(0,0,SW,17,C_NAVY); img(a_icon,1,1); text(20,2,g_name,C_WHITE,1); button(289,2,14,13,press==1); fill(292,11,6,2,0); button(304,2,14,13,press==2); xmark(307,5,0);
  fill(0,17,SW,TOP-17,C_FACE); for(i=0;g_menu[i].s;i++){ I x=mx(i); if(open==i){ fill(x-2,17,textw(g_menu[i].s,0)+12,TOP-17,C_NAVY); } text(x+4,17,g_menu[i].s,open==i?C_WHITE:0,0); }
  g_bar(); if(D) dlg_draw(); else if(open>=0) menu_draw(); }
static I tb(I x,I y){ return y<18&&x>=286?(x<304?1:2):0; }
I ui_title(I x,I y){ return y<17&&x>=0&&x<286; }
I ui_down(I x,I y){ I m; if(D){ I s; held=hit(x,y,&s); if(held==-1&&x>=dx&&x<dx+D->w&&y>=dy&&y<dy+20){ grab=1; gx=x-dx; gy=y-dy; } on=held!=-1?s:0; if(held>=0) focus=held; if(held>=0&&D->wd[held].t==KEYS) *D->wd[held].v=s-1; redraw(); return 1; }
  m=bar(x,y); if(m>=0){ if(open==m){ choose(-1); } else{ open=m; hot=-1; redraw(); } return 1; } if(open>=0){ hot=at(open,x,y); if(hot<0){ I a,b,w,h; box(open,&a,&b,&w,&h); if(x<a||x>=a+w||y<b||y>=b+h) choose(-1); } redraw(); return 1; }
  press=tb(x,y); if(press) redraw(); return y<TOP; }
I ui_move(I x,I y){ if(D&&grab){ I a=x-gx,b=y-gy; if(a<40-D->w) a=40-D->w; if(a>SW-40) a=SW-40; if(b<0) b=0; if(b>SH-20) b=SH-20; if(a!=dx||b!=dy){ dx=a; dy=b; redraw(); } return 1; }
  if(D){ I s,h=hit(x,y,&s),n=h==held&&h!=-1?s:0; if(held>=0&&(D->wd[held].t==KEYS)&&on&&n!=on) n=0; if(n!=on){ on=n; redraw(); } return 1; }
  if(open>=0){ I h=at(open,x,y),m=bar(x,y); if(m>=0&&m!=open){ open=m; h=-1; redraw(); } if(h!=hot){ hot=h; redraw(); } return 1; } return press; }
I ui_up(I x,I y){ if(D&&grab){ grab=0; return 1; } if(D){ I s,h=hit(x,y,&s),k=held; held=-1; redraw(); if(k!=-1&&h==k&&on) act(k,s); on=0; return 1; } if(open>=0){ if(hot>=0) choose(hot); return 1; }
  if(press){ I p=press; press=0; redraw(); if(tb(x,y)==p){ if(p==1) minimize(); else g_close(); } return 1; } return 0; }
static void go(I d){ I i=focus,n=D->n,k; for(k=0;k<n;k++){ i=(i+d+n)%n; if(can(D->wd+i)){ focus=i; break; } } redraw(); }
I ui_key(I k){ if(D){ const Wd*w=focus>=0?D->wd+focus:0; if(k>=K_CHAR){ I i,c=k-K_CHAR; if(c>='a'&&c<='z') c-=32; for(i=0;i<D->n;i++) if(D->wd[i].t==KEYS){ const char*s=D->wd[i].s; for(;*s;s++) if(*s==c&&c!='<') typed(c); } return 1; }
    if(k==K_DEL){ typed('<'); return 1; } if(k==K_ESC){ done(0); return 1; } if(k==K_OK){ if(w) act(focus,w->t==KEYS||w->t==PICK?*w->v+1:1); return 1; }
    if(w&&(w->t==KEYS||w->t==PICK)){ I c=cols(w),n=cnt(w),v=*w->v,o=v; if(k==K_L) v--; if(k==K_R) v++; if(k==K_U) v-=c; if(k==K_D) v+=c; if(v>=0&&v<n&&v!=o){ *w->v=v; redraw(); return 1; } } if(k==K_L||k==K_U) go(-1); if(k==K_R||k==K_D) go(1); return 1; }
  if(open>=0){ const Item*t=g_menu[open].it; I n=0,m=0; while(t[n].s) n++; while(g_menu[m].s) m++; if(k==K_ESC||k==K_ALT) choose(-1); else if(k==K_OK){ if(hot>=0) choose(hot); } else if(k==K_L||k==K_R){ open=(open+(k==K_R?1:m-1))%m; hot=0; } else if(k==K_D||k==K_U){ if(hot<0) hot=k==K_D?n-1:0; do hot=(hot+(k==K_D?1:n-1))%n; while(t[hot].s[0]=='-'); } redraw(); return 1; }
  if(k==K_ESC||k==K_ALT){ open=0; hot=0; redraw(); return 1; } return 0; }
