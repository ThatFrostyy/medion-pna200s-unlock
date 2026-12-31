/* Shared by Solitaire, FreeCell and Minesweeper. ce.c talks to Windows CE, ui.c draws, one more file is the game. */
typedef unsigned char u8; typedef unsigned short u16; typedef unsigned int U; typedef int I;
#define SW 320
#define SH 240
#define TOP 31                      /* title bar and menu bar */
typedef struct{ u16 w,h; const u8*px; }Img;
typedef struct{ I n; const short*d; }Snd;
extern u16*fb; extern const u16 pal[256]; extern const Img a_icon[];
#define C_WHITE 0xFFFF
#define C_BLACK 0
#define C_FACE 0xC618
#define C_DARK 0x8410
#define C_NAVY 0x0010
#define C_GREEN 0x0400
/* --- ui.c: drawing */
extern I cx0,cy0,cx1,cy1; void clip(I x,I y,I w,I h); void noclip(void);
void fill(I x,I y,I w,I h,U c); void frame(I x,I y,I w,I h,U c); void dots(I x,I y,I w,I h,U c); void bevel(I x,I y,I w,I h,U tl,U br,I t);
void img(const Img*m,I x,I y); void imgneg(const Img*m,I x,I y); void img2(const Img*m,I x,I y,I k); I text(I x,I y,const char*s,U c,I bold); I textw(const char*s,I bold);
char*cat(char*d,const char*s); char*num(char*d,I n);
/* --- ui.c: menus and dialogs */
typedef struct{ const char*s; I id; }Item;            /* s=0 ends the list, s="-" is a line */
typedef struct{ const char*s; const Item*it; }Menu;   /* s=0 ends the list */
enum{ LABEL,CENTER,GROUP,RADIO,CHECK,BTN,EDIT,KEYS,PICK };
typedef struct{ u8 t; short x,y,w,h; const char*s; I*v; I a; }Wd;
typedef struct{ const char*title; short w,h; const Wd*wd; I n,id; }Dlg;
#define DLG(name,title,w,h,id) static const Dlg name={title,w,h,name##_w,sizeof name##_w/sizeof(Wd),id}
void dlg(const Dlg*d); void msg(I id,const char*title,const char*text,I yesno); I busy(void);   /* yesno: 0 OK, 1 Yes and No */
void ui_draw(void); I ui_title(I x,I y); I ui_down(I x,I y); I ui_move(I x,I y); I ui_up(I x,I y); I ui_key(I k); extern char editbuf[];
enum{ K_L=1,K_R,K_U,K_D,K_OK,K_ESC,K_ALT,K_NEW,K_UNDO,K_DEL,K_CHAR=256 };
/* --- ce.c */
U now(void); U rnd(void); void quit(void); void minimize(void); void redraw(void); I load(const u16*name,void*p,U n); void save(const u16*name,void*p,U n); void play(I s);
extern I sound_on; extern const Snd*sound_bank;
/* --- the game */
extern const char g_name[]; extern const u16 g_wname[]; extern const Menu g_menu[];
void g_init(void); void g_draw(void); void g_bar(void); void g_down(I x,I y); void g_move(I x,I y); void g_up(I x,I y); void g_key(I k); I g_tick(void); /* returns 1 while something moves */
void g_cmd(I id); I g_checked(I id); I g_enabled(I id); void g_dlg(I id,I result); I g_type(I c); void g_pick(I i,I x,I y,I on); void g_close(void); I g_playing(void);
void*memcpy(void*,const void*,U); void*memset(void*,int,U);
