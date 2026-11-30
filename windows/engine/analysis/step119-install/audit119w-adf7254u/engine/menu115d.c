#define RECOMP_GENERATED_CODE
#include "recomp_types.h"
#include "recomp_funcs.h"
#include "display108_config.h"
extern void sub_00401400(void);
extern void sub_00401710(void);
extern void sub_004222C0(void);
extern void sub_00422130(void);
extern void sub_00428070(void);
extern void sub_00421EE0(void);
extern void sub_00405400(void);
extern void sub_00484520(void);
extern void sub_00422DC0(void);
#include <stdio.h>
#include <stdlib.h>
static const unsigned modes107[][2]={{640,480},{800,600},{1024,768},{1280,720},{1920,1080},{1920,1200},{2560,1440},{3840,2160}};
static int mode107_original(unsigned i){
 if(i>=8)return -1;
 unsigned w=modes107[i][0], h=modes107[i][1];
 if(i==2){
   unsigned a=0,b=0; char tail;
   const char *r=getenv("DONALD_RESOLUTION");
   w=1920; h=1200;
   if(r && sscanf(r,"%ux%u%c",&a,&b,&tail)==2 && a>=640 && a<=3840 && b>=480 && b<=2160){w=a;h=b;}
 }
 unsigned n=MEM32(0x4A95F0); if(n>23)return -1;
 for(unsigned j=0;j<n;j++)if(MEM32(0x5B2264+16*j)==w && MEM32(0x5B2268+16*j)==h && MEM32(0x5B226C+16*j)==16)return (int)j;
 return -1;
}


#include <string.h>
#include <stdatomic.h>
#include <time.h>
#include <SDL2/SDL_scancode.h>
extern uint32_t res108_alloc(unsigned bytes);
extern int (*hle_screen_key_hook)(int,int);
#define R108_MAX 23
#define R108_STRIDE 24
static unsigned r108_w[R108_MAX], r108_h[R108_MAX], r108_count, r108_pick;
static uint32_t r108_storage, r108_title, r108_save;
static int r108_ready;
static int (*r108_prev)(int,int);
static atomic_int r108_request;
static atomic_int r108_focus = -1;
static atomic_int r108_fullscreen_request;
/* Exchange on the SDL owner thread. 0=no request, 1=window, 2=fullscreen. */
int res108_take_fullscreen(void) { return atomic_exchange(&r108_fullscreen_request,0); }
static atomic_ullong r108_heartbeat;
static int r108_owned[2]; /* SDL owner thread only */
static unsigned long long r108_now(void) {
#ifdef _WIN32
    /* QueryPerformanceCounter via the existing Windows platform layer. */
    uint64_t f=dpc_frequency(),c=dpc_counter();
    if(!f) return 0;
    return (unsigned long long)((c/f)*1000ull+(c%f)*1000ull/f);
#else
    struct timespec t;
    if(clock_gettime(CLOCK_MONOTONIC,&t)) return 0;
    return (unsigned long long)t.tv_sec*1000ull+(unsigned long long)t.tv_nsec/1000000ull;
#endif
}
static int r108_find(unsigned w,unsigned h) {
    unsigned n=MEM32(0x4A95F0);
    if(n>R108_MAX) return -1;
    for(unsigned j=0;j<n;j++)
        if(MEM32(0x5B2260+16*j) && MEM32(0x5B2264+16*j)==w &&
           MEM32(0x5B2268+16*j)==h && MEM32(0x5B226C+16*j)==16) return (int)j;
    return -1;
}
static void r108_add(unsigned w,unsigned h) {
    if(r108_find(w,h)<0 || r108_count>=R108_MAX) return;
    for(unsigned i=0;i<r108_count;i++) if(r108_w[i]==w && r108_h[i]==h) return;
    r108_w[r108_count]=w; r108_h[r108_count++]=h;
}
#define R108_LANGS 14
/* /c: is the original game's centered-text directive. */
static const char *const r108_mode_labels[R108_LANGS][3] = {
    {"PE\xe8" "NY EKRAN", "OKNO", " "},
    {"PLEIN ECRAN", "FENETRE", " "},
    {"PANT. TOTAL", "VENTANA", " "},
    {"SCHERMO INT.", "FINESTRA", " "},
    {"VOLLBILD", "FENSTER", " "},
    {"HELSK\xe4RM", "F\xf6NSTER", " "},
    {"FULD SK\xe6RM", "VINDUE", " "},
    {"FULLSKJERM", "VINDU", " "},
    {"KOKO N\xe4YTT\xf6", "IKKUNA", " "},
    {"VOL SCHERM", "VENSTER", " "},
    {"FULLSCREEN", "WINDOWED", "APPLY"},
{"TELA CHEIA","JANELA","APLICAR"},
{"\350O\347H\362\346 \364KPAH","OKHO","\350P\345MEH\345T\363"},
{"CEL\341 OBRAZOVKA","OKNO","POU\337\355T"}
};
static atomic_int r108_actual_fullscreen = -1;
static atomic_int r108_display_delta;
static unsigned r108_mode_seen;
/* Called only by the SDL owner; no guest memory access here. */
void res108_publish_fullscreen(int on) { atomic_store(&r108_actual_fullscreen,!!on); }
extern int region114g_choice(void);
static unsigned r108_language(void) {
    /* Active bank choice is authoritative; engine ID 0 aliases EN and PL. */
    static const unsigned map[11]={10,0,1,2,3,4,9,5,6,7,8};
    int choice=region114g_choice();
    if(choice>=11&&choice<=13)return (unsigned)choice;
    if(choice>=0 && choice<11) return map[choice];
    /* Before the bank is loaded, use the same boot language as the bank. */
    const char *boot=getenv("DONALD_114F_LANGUAGE");
    if(boot&&!strcmp(boot,"pt"))return 11;
    if(boot&&!strcmp(boot,"ru"))return 12;
    if(boot&&!strcmp(boot,"cs"))return 13;
    static const char *const codes[11]={"en","pl","fr","es","it","de","nl","sv","da","no","fi"};
    if(boot)for(unsigned i=0;i<11;i++)if(!strcmp(boot,codes[i]))return map[i];
    unsigned lang=MEM8(0x5AEEC8);
    return lang<10?lang:10;
}

static unsigned r108_index(unsigned slot) {
    if(slot==0) return r108_pick;
    return R108_MAX+3*r108_language()+(slot==1?(r108_mode_seen?0:1):2);
}
static void r108_toggle_fullscreen(void) {
    int actual=atomic_load(&r108_actual_fullscreen);
    if(actual<0) return;
    /* If the SDL owner has not consumed the previous request, reverse it. */
    int pending=atomic_load(&r108_fullscreen_request);
    int target=pending ? pending!=2 : !actual;
    atomic_store(&r108_fullscreen_request,target?2:1);
    fprintf(stderr,"[108C4E] FULLSCREEN REQUEST=%d\n",target);
}
static uint32_t r108_ptr(unsigned slot) { return r108_storage+R108_STRIDE*r108_index(slot); }
static int r108_key(int sc,int down) {
    int key=sc==SDL_SCANCODE_LEFT?0:sc==SDL_SCANCODE_RIGHT?1:-1;
    if(key>=0 && !down && r108_owned[key]) {r108_owned[key]=0;return 1;}
    if(key>=0 && r108_owned[key]) return 1;
    if(r108_prev && r108_prev(sc,down)) return 1;
    if(key<0 || !down) return 0;
    unsigned long long t=atomic_load(&r108_heartbeat), now=r108_now();
    int focus=atomic_load(&r108_focus);
    if(!t || !now || now<t || now-t>250 || focus<0 || focus>1) return 0;
    r108_owned[key]=1;
    if(focus==0) atomic_fetch_add(&r108_request,key?1:-1);
    else atomic_fetch_add(&r108_display_delta,1);
    return 1;
}
static int r108_init(void) {
    if(r108_ready) return 1;
    const char *off=getenv("DONALD_RES_MENU");
    if(off && !strcmp(off,"0")) return 0;
    unsigned n=MEM32(0x4A95F0);
    if(n<3 || n>R108_MAX) return 0;
    r108_count=0;
    for(unsigned j=0;j<n;j++) if(MEM32(0x5B2260+16*j) && MEM32(0x5B226C+16*j)==16)
        r108_add(MEM32(0x5B2264+16*j),MEM32(0x5B2268+16*j));
    if(r108_count<3) return 0;
    r108_storage=res108_alloc((R108_MAX+3*R108_LANGS)*R108_STRIDE);
    if(!r108_storage) return 0;
    for(unsigned i=0;i<r108_count;i++)
        snprintf((char*)ADDR(r108_storage+i*R108_STRIDE),R108_STRIDE,"/c:%ux%u",r108_w[i],r108_h[i]);
    for(unsigned l=0;l<R108_LANGS;l++) for(unsigned k=0;k<3;k++)
        snprintf((char*)ADDR(r108_storage+(R108_MAX+3*l+k)*R108_STRIDE),R108_STRIDE,"/c:%s",k==2?" ":r108_mode_labels[l][k]);
    r108_mode_seen=atomic_load(&r108_actual_fullscreen)==1;
    for(unsigned i=0;i<r108_count;i++) if(r108_find(r108_w[i],r108_h[i])==(int)MEM32(0x5B2258)) {r108_pick=i;break;}
    r108_prev=hle_screen_key_hook;
    hle_screen_key_hook=r108_key;
    r108_ready=1;
    fprintf(stderr,"[108C4E] READY modes=%u keys=LEFT/RIGHT on resolution\n",r108_count);
    return 1;
}
/* Called by the original localization lookup; strings live in guest heap. */



/* 113C: identify the actual Controls screen, not just a localization lookup. */
static uint32_t c113_title,c113_rowptr,c113_rowlabel[14];
static atomic_int e113_language;
int controls113e_language(void){return atomic_load(&e113_language);}
static atomic_ullong c113_heartbeat;
static int c113_menu_enabled(void){const char *c=getenv("DONALD_113C"),*b=getenv("DONALD_113B");return (!c||strcmp(c,"0"))&&(!b||strcmp(b,"0"));}
int controls113c_menu_ready(void){unsigned long long t=atomic_load(&c113_heartbeat),now=r108_now();return t&&now>=t&&now-t<=350;}
static uint32_t c113_label(uint32_t id,uint32_t ptr){
 if(!c113_menu_enabled())return ptr;
 if(id==117)c113_title=ptr;
 if(id==118){
  static const char *const names[14]={"KLAWIATURA I PAD","CLAVIER ET MANETTE","TECLADO Y MANDO","TASTIERA E PAD","TASTATUR UND PAD","TANGENTBORD OCH PAD","TASTATUR OG PAD","TASTATUR OG PAD","NAEPPAEIMISTOE JA OHJAIN","TOETSENBORD EN PAD","KEYBOARD AND GAMEPAD","TECLADO E CONTROLE","K\347AB\345AT\351PA \345 \341E\346M\350A\342","KL\341VESNICE A GAMEPAD"};
  unsigned lang=r108_language();
  atomic_store(&e113_language,lang);
  if(!c113_rowlabel[lang]){c113_rowlabel[lang]=res108_alloc(64);if(c113_rowlabel[lang])snprintf((char*)ADDR(c113_rowlabel[lang]),64,"/c:%s",names[lang]);}
  if(c113_rowlabel[lang])ptr=c113_rowlabel[lang];
  c113_rowptr=ptr;
 }
 return ptr;
}
static int c113_menu_tick(void){
 int title=0,row=0;
 if(c113_title&&c113_rowptr&&c113_menu_enabled())for(unsigned i=0;i<50;i++){uint32_t p=MEM32(0x58E760u+28u*i);if(MEM8(0x58E760u+28u*i+0x10)){if(p==c113_title)title++;if(p==c113_rowptr)row++;}}
 int active=title==1&&row==1;
 atomic_store(&c113_heartbeat,active?r108_now():0);
 static int last=-1;if(active!=last){last=active;fprintf(stderr,"[113C] ENTRY_READY=%d title=%d row=%d\n",active,title,row);}
 return active;
}

/* Native font draw hook. The original 50 slots are restored before returning. */
#include <pthread.h>
#define N113_LINES 9
#define N113_LEN 96
static pthread_mutex_t n113_lock=PTHREAD_MUTEX_INITIALIZER;
static char n113_lines[N113_LINES][N113_LEN];
static int n113_open,n113_selected;
void controls113d_publish(int open,const char (*lines)[N113_LEN],int selected){
 pthread_mutex_lock(&n113_lock);n113_open=open;n113_selected=selected;
 if(open)memcpy(n113_lines,lines,sizeof n113_lines);pthread_mutex_unlock(&n113_lock);
}
extern void native113d_original_text(void);
static uint32_t n113_storage;
static void n113_float(uint32_t addr,float v){uint32_t u;memcpy(&u,&v,4);MEM32(addr)=u;}
extern int region115d_draw_single(void);
extern int region119i_notice(void);
extern int region114g_choice(void);
extern const char *region119i_iso(unsigned);
extern const char *region119i_code(unsigned);
static const char *const notice119i_text[14][2]={
{"LANGUAGE NOT INSTALLED","INSTALL THE REQUIRED ISO"},
{"BRAK WERSJI JEZYKOWEJ","DOINSTALUJ WYMAGANE ISO"},
{"LANGUE NON INSTALLEE","INSTALLEZ LE DISQUE ISO"},
{"IDIOMA NO INSTALADO","INSTALA LA ISO NECESARIA"},
{"LINGUA NON INSTALLATA","INSTALLA LA ISO RICHIESTA"},
{"SPRACHE NICHT INSTALLIERT","INSTALLIERE DIE NOETIGE ISO"},
{"TAAL NIET GEINSTALLEERD","INSTALLEER DE VEREISTE ISO"},
{"SPRAK EJ INSTALLERAT","INSTALLERA ISO-FILEN"},
{"SPROG IKKE INSTALLERET","INSTALLER ISO-FILEN"},
{"SPRAAK IKKE INSTALLERT","INSTALLER ISO-FILEN"},
{"KIELTA EI OLE ASENNETTU","ASENNA VAADITTU ISO"},
{"IDIOMA NAO INSTALADO","INSTALE A ISO NECESSARIA"},
{"\3663\362K HE \351CTAHOB\347EH","\351CTAHOB\345TE H\351\344H\362\346 ISO"},
{"JAZYK NEN\355 NAINSTALOV\341N","DOINSTALUJ POT\370EBN\351 ISO"}
};
static int draw119i_notice(void){
 int missing=region119i_notice();if(missing<0||missing>=14)return 0;
 int lang=region114g_choice();if(lang<0||lang>=14)lang=0;
 static uint32_t storage;static int logged=-1;
 if(!storage)storage=res108_alloc(4*100);if(!storage)return 0;
 char lines[4][96];snprintf(lines[0],96,"%s",notice119i_text[lang][0]);
 snprintf(lines[1],96,"%s",notice119i_text[lang][1]);
 snprintf(lines[2],96,"ISO: %s",region119i_iso((unsigned)missing));
 snprintf(lines[3],96,"%s",region119i_code((unsigned)missing));
 unsigned char saved[50*28];memcpy(saved,(const void*)ADDR(0x58E760u),sizeof saved);
 memset((void*)ADDR(0x58E760u),0,sizeof saved);
 for(unsigned i=0;i<4;i++){
  uint32_t slot=0x58E760u+28u*i,p=storage+100*i;
  snprintf((char*)ADDR(p),100,"/c:%s",lines[i]);MEM32(slot)=p;
  n113_float(slot+4,500.0f);n113_float(slot+8,300.0f+125.0f*i);
  n113_float(slot+12,i==0?20.0f:16.0f);MEM8(slot+0x10)=255;
  if(i==0){MEM8(slot+0x13)=0x10;MEM8(slot+0x18)=3;}
 }
 native113d_original_text();memcpy((void*)ADDR(0x58E760u),saved,sizeof saved);
 if(logged!=missing){fprintf(stderr,"[119I] NATIVE_NOTICE_DRAW code=%s iso=%s lang=%d\n",region119i_code((unsigned)missing),region119i_iso((unsigned)missing),lang);logged=missing;}
 return 1;
}
/* 119J: visual-only correction on the actual native text draw path.
 * The original menu script may write positions again after res108_tick().
 * Recognize guest-heap strings by allocation and stride, not translated words.
 * Never alter the original slot array permanently or change input/focus. */
static int r108_kind119j(uint32_t p){
 if(!r108_ready||!r108_storage||p<r108_storage)return -1;
 uint32_t d=p-r108_storage;if(d%R108_STRIDE)return -1;
 unsigned n=d/R108_STRIDE;
 if(n<r108_count)return 0;
 if(n<R108_MAX||n>=R108_MAX+3*R108_LANGS)return -1;
 return (n-R108_MAX)%3==2?2:1;
}
static int r108_draw_video119j(void){
 if(!r108_ready)return 0;
 uint32_t slots[3]={0},save_slot=0;unsigned hits[3]={0};int title=0,save=0;
 for(unsigned i=0;i<50;i++){
  uint32_t slot=0x58E760u+28u*i,p=MEM32(slot);
  if(!p||!MEM8(slot+0x10))continue;
  if(p==r108_title)title=1;
  if(p==r108_save){save=1;save_slot=slot;}
  int kind=r108_kind119j(p);
  if(kind>=0){slots[kind]=slot;hits[kind]++;}
 }
 /* Only a VIDEO screen with both selectors is eligible. */
 static int last=-1;
 int eligible=save&&hits[0]==1&&hits[1]==1&&hits[2]<=1;
 int state=eligible?2:(title||save)?1:0;
 if(state!=last){last=state;if(state)fprintf(stderr,"[119J] VIDEO_DRAW eligible=%d title=%d save=%d hits=%u,%u,%u\n",eligible,title,save,hits[0],hits[1],hits[2]);}
 if(!eligible)return 0;
 unsigned char saved[50*28];memcpy(saved,(const void*)ADDR(0x58E760u),sizeof saved);
 for(unsigned j=0;j<2;j++){
  uint32_t slot=slots[j],raw=MEM32(slot+12);float size;memcpy(&size,&raw,4);
  n113_float(slot+4,760.0f);
  /* The right column is only 480 virtual units wide. Keep long labels inside it. */
  if(j==1&&size>15.0f)n113_float(slot+12,15.0f);
 }
 /* /c: centers horizontally; changing X alone cannot separate overlapping rows.
  * Use the vacant row between the current mode and SAVE RESOLUTION. */
 float mode_y,save_y;uint32_t my=MEM32(slots[1]+8),sy=MEM32(save_slot+8);
 memcpy(&mode_y,&my,4);memcpy(&save_y,&sy,4);
 float target=(mode_y+save_y)*0.5f;
 /* Require a meaningful gap in the guest's 1000-unit coordinate space. */
 if(mode_y>=0.0f&&save_y<=1000.0f&&save_y-mode_y>=80.0f){
  n113_float(slots[1]+4,500.0f);n113_float(slots[1]+8,target);
 }
 static uint32_t last_my=~0u,last_sy=~0u;
 if(my!=last_my||sy!=last_sy){
  last_my=my;last_sy=sy;
  fprintf(stderr,"[119J] VIDEO_ROWS mode_y=%.2f save_y=%.2f proposed_y=%.2f moved=%d\n",mode_y,save_y,target,mode_y>=0.0f&&save_y<=1000.0f&&save_y-mode_y>=80.0f);
  for(unsigned i=0;i<50;i++){
   uint32_t a=0x58E760u+28u*i,p=MEM32(a);if(!p||!MEM8(a+0x10))continue;
   float x,y,z;uint32_t u=MEM32(a+4),v=MEM32(a+8),w=MEM32(a+12);
   memcpy(&x,&u,4);memcpy(&y,&v,4);memcpy(&z,&w,4);
   fprintf(stderr,"[119J] VIDEO_SLOT i=%u ptr=%08x kind=%d x=%.2f y=%.2f size=%.2f focus=%u\n",i,p,r108_kind119j(p),x,y,z,(unsigned)(MEM8(a+0x13)&0x10));
  }
 }
 if(hits[2]==1)MEM8(slots[2]+0x10)=0;
 native113d_original_text();
 memcpy((void*)ADDR(0x58E760u),saved,sizeof saved);
 return 1;
}
/* STEP 121H/121I, Windows 122A: native autosave status and F8 option. */
#include "autosave121_policy.h"
/* STEP 121H/121I, Windows 122A: native autosave status and F8 option.
 * All guest-memory access and configuration writes stay on the scene thread. */
static pthread_once_t a121_once=PTHREAD_ONCE_INIT;
static atomic_int a121_enabled=1, a121_toggle_request, a121_notice;
static atomic_ullong a121_notice_at, a121_options_at;
static uint32_t a121_options_ptr[4],a121_ui_storage;
static void a121_config_init(void){
 unsigned v=1,reserved=0;
 if(d108_read("autosave121.cfg",&v,&reserved)&&v<=1&&reserved==0) atomic_store(&a121_enabled,(int)v);
 fprintf(stderr,"[121H] CONFIG enabled=%d\n",atomic_load(&a121_enabled));
}
int autosave121h_enabled(void){pthread_once(&a121_once,a121_config_init);return atomic_load(&a121_enabled);}
void autosave121h_notice(int state){atomic_store(&a121_notice_at,r108_now());atomic_store(&a121_notice,state);}
/* SDL owner does not access guest memory, nor write settings. */
int autosave121h_key(int sc,int down){
 static int owned;
 if(sc!=SDL_SCANCODE_F8)return 0;
 if(owned){if(!down)owned=0;return 1;}
 if(!down)return 0;
 unsigned long long t=atomic_load(&a121_options_at),now=r108_now();
 if(!t||now<t||now-t>250)return 0;
 owned=1;atomic_fetch_add(&a121_toggle_request,1);return 1;
}
static int a121_options_visible(void){
 unsigned seen=0;
 for(unsigned i=0;i<50;i++){
  uint32_t s=0x58E760u+28u*i;
  if(!MEM8(s+0x10))continue;
  uint32_t p=MEM32(s);
  for(unsigned j=0;j<4;j++)if(a121_options_ptr[j]&&p==a121_options_ptr[j])seen|=1u<<j;
 }
 return seen==15;
}
static uint32_t a121_add_line(const char *str,float x,float y,float size,unsigned alpha,unsigned char saved[28]){
 if(!a121_ui_storage)a121_ui_storage=res108_alloc(128);
 if(!a121_ui_storage)return 0;
 /* Never overwrite a live or reserved native text slot. */
 for(int i=49;i>=0;i--){
  uint32_t slot=0x58E760u+28u*(unsigned)i;
  if(MEM32(slot)||MEM8(slot+0x10))continue;
  memcpy(saved,(const void*)ADDR(slot),28);
  memset((void*)ADDR(slot),0,28);
  snprintf((char*)ADDR(a121_ui_storage),128,"/c:%s",str);
  MEM32(slot)=a121_ui_storage;n113_float(slot+4,x);n113_float(slot+8,y);n113_float(slot+12,size);MEM8(slot+0x10)=alpha;
  return slot;
 }
 return 0;
}
static void a121_original_draw(void);
void sub_004691A0(void){
 unsigned lang=r108_language();if(lang>=14)lang=10;
 int enabled=autosave121h_enabled();
 int active=a121_options_visible();unsigned char saved[28];uint32_t slot=0;
 unsigned long long now=r108_now();
 if(active){
  if(atomic_exchange(&a121_toggle_request,0)&1){
   if(d108_write("autosave121.cfg",(unsigned)!enabled,0)){
    enabled=!enabled;atomic_store(&a121_enabled,enabled);
    fprintf(stderr,"[121H] TOGGLE enabled=%d saved=1\n",enabled);
   }else fprintf(stderr,"[121H] TOGGLE_FAILED\n");
  }
  char line[96];snprintf(line,sizeof line,"%s: %s [F8]",autosave121_labels[lang][0],autosave121_labels[lang][enabled?1:2]);
  slot=a121_add_line(line,500.0f,920.0f,12.0f,255,saved);
 }else atomic_store(&a121_toggle_request,0);
 atomic_store(&a121_options_at,active&&slot?now:0);
 static int last=-1;int visible=active&&slot;
 if(visible!=last){last=visible;fprintf(stderr,"[121H] OPTIONS visible=%d\n",visible);}
 if(!slot){
  int state=atomic_load(&a121_notice);unsigned long long event=atomic_load(&a121_notice_at);
  static unsigned long long seen_event, first_draw;
  static int seen_state;
  if(event!=seen_event||state!=seen_state){seen_event=event;seen_state=state;first_draw=0;}
  /* The commit is synchronous. Queue the final result until MapMonde is
     rendered; loading time must not consume the visible notice duration. */
  int map=1;const char *name="MapMonde";
  for(unsigned i=0;i<9;i++){
   unsigned char c=MEM8(0x005AE2A1u+i);
   if(c>='A'&&c<='Z')c+=32;
   unsigned char expected=(unsigned char)name[i];if(expected>='A'&&expected<='Z')expected+=32;
   if(c!=expected){map=0;break;}
  }
  if(autosave121_notice_eligible(state,event,now,first_draw,map)){
   unsigned long long age=first_draw?now-first_draw:0;
   unsigned alpha=autosave121_notice_alpha(age);
   slot=a121_add_line(autosave121_labels[lang][state+2],790.0f,930.0f,12.0f,alpha,saved);
   if(slot&&!first_draw){first_draw=now;fprintf(stderr,"[121H] NOTICE state=%d language=%u\n",state,lang);fprintf(stderr,"[121I] NOTICE_FIRST_DRAW delay_ms=%llu\n",now-event);}
  }
 }
 a121_original_draw();
 if(slot)memcpy((void*)ADDR(slot),saved,28);
}

static void a121_original_draw(void){
 if(draw119i_notice())return;
 unsigned lang=r108_language();atomic_store(&e113_language,lang);
 static int ui115e_last=-1;if(ui115e_last!=(int)lang){ui115e_last=(int)lang;fprintf(stderr,"[115E] UI_LANGUAGE=%u\n",lang);}
 int active=c113_menu_tick(),open,selected;char lines[N113_LINES][N113_LEN];
 pthread_mutex_lock(&n113_lock);open=n113_open;selected=n113_selected;memcpy(lines,n113_lines,sizeof lines);pthread_mutex_unlock(&n113_lock);
 if(!active||!open){if(!region115d_draw_single()&&!r108_draw_video119j())native113d_original_text();return;}
 if(!n113_storage)n113_storage=res108_alloc(N113_LINES*(N113_LEN+4));
 if(!n113_storage){native113d_original_text();return;}
 unsigned char saved[50*28];memcpy(saved,(const void *)ADDR(0x58E760u),sizeof saved);
 memset((void *)ADDR(0x58E760u),0,sizeof saved);
 for(int i=0;i<N113_LINES;i++){
  if(!lines[i][0])continue;
  uint32_t slot=0x58E760u+28u*i,p=n113_storage+(N113_LEN+4)*i;
  snprintf((char*)ADDR(p),N113_LEN+4,"/c:%s",lines[i]);
  MEM32(slot)=p;n113_float(slot+4,500.0f);
  float y=i==0?105.0f:i==1?200.0f:i<7?295.0f+(i-2)*95.0f:i==7?810.0f:895.0f;
  n113_float(slot+8,y);n113_float(slot+12,i==0?20.0f:i==8?12.0f:15.0f);
  MEM8(slot+0x10)=255;
  if(i==selected){MEM8(slot+0x13)=0x10;MEM8(slot+0x18)=3;}
 }
 static int logged;if(!logged++){fprintf(stderr,"[113D] NATIVE_TEXT_DRAW slots=%d\n",N113_LINES);}
 native113d_original_text();
 memcpy((void *)ADDR(0x58E760u),saved,sizeof saved);
}

uint32_t res108_label(uint32_t id,uint32_t ptr) {
    ptr=c113_label(id,ptr);
    if(id>=114&&id<=117)a121_options_ptr[id-114]=ptr;
    if(id==126) {r108_title=ptr; return ptr;}
    if(id==127) {r108_save=ptr; return ptr;}
    if(id<128 || id>130 || !r108_title || !r108_init()) return ptr;
    uint32_t p=r108_ptr(id-128);
    static int last_language=-1;
    unsigned lang=r108_language();
    if((int)lang!=last_language) {
        last_language=(int)lang;
        fprintf(stderr,"[108C4E] LANGUAGE=%u fullscreen=%s window=%s\n",lang,r108_mode_labels[lang][0],r108_mode_labels[lang][1]);
    }
    static uint32_t last[3];
    if(last[id-128]!=p) {last[id-128]=p; fprintf(stderr,"[108C4E] LABEL id=%u %s\n",id,(const char*)ADDR(p));}
    return p;
}
/* Only scene-thread accesses guest memory. Page events are queued by SDL. */
void res108_tick(void) {
    if(!r108_ready) return;
    uint32_t slots[3]={0,0,0}; unsigned hits[3]={0,0,0}; int title=0,save=0;
    for(unsigned i=0;i<50;i++) {
        uint32_t slot=0x58E760u+28u*i,p=MEM32(slot);
        if(p && p==r108_title) title=1;
        if(p && p==r108_save) save=1;
        for(unsigned j=0;j<3;j++) if(p==r108_ptr(j)) {slots[j]=slot;hits[j]++;}
    }
    int active=title && save && hits[0]==1 && hits[1]==1;
    if(!active) {atomic_store(&r108_focus,-1);atomic_store(&r108_heartbeat,0);atomic_store(&r108_request,0);atomic_store(&r108_display_delta,0);return;}
    int focus=-1;
    for(unsigned j=0;j<3;j++) if(slots[j] && (MEM8(slots[j]+0x13)&0x10)) focus=(int)j;
    static int reported_hidden;
    if(focus==2 && !reported_hidden) {
        reported_hidden=1;
        fprintf(stderr,"[108C4E] WARNING retired row received focus\n");
    } else if(focus!=2) reported_hidden=0;
    int before=atomic_exchange(&r108_focus,focus);
    if(before!=focus) fprintf(stderr,"[108C4E] FOCUS=%d\n",focus);
    atomic_store(&r108_heartbeat,r108_now());
    /* Keep both visible selectors centered as in C4D. */
    float center=760.0f; uint32_t center_bits;
    memcpy(&center_bits,&center,sizeof center_bits);
    for(unsigned j=0;j<2;j++) MEM32(slots[j]+4)=center_bits;
    int actual=atomic_load(&r108_actual_fullscreen);
    if(actual>=0 && (unsigned)actual!=r108_mode_seen) {
        r108_mode_seen=(unsigned)actual;
        MEM32(slots[1])=r108_ptr(1);
        fprintf(stderr,"[108C4E] DISPLAY=%s\n",r108_mode_seen?"FULLSCREEN":"WINDOW");
    }
    int toggles=atomic_exchange(&r108_display_delta,0);
    if(focus==1 && (toggles&1)) r108_toggle_fullscreen();
    int delta=atomic_exchange(&r108_request,0);
    if(!delta || focus!=0 || MEM32(0x4A26BC)!=0xFFFFFFFFu) return;
    int next=((int)r108_pick+delta)%(int)r108_count;
    if(next<0) next+=(int)r108_count;
    r108_pick=(unsigned)next;
    MEM32(slots[0])=r108_ptr(0);
    fprintf(stderr,"[108C4E] PICK %u/%u %ux%u (Enter to apply)\n",r108_pick+1,r108_count,r108_w[r108_pick],r108_h[r108_pick]);
}
static int mode107(unsigned i) {
    if(r108_ready && i==0) return r108_find(r108_w[r108_pick],r108_h[r108_pick]);
    if(r108_ready && i==1) return (int)MEM32(0x5B2258);
    return mode107_original(i);
}

void sub_00422D20(void) {
    int _fpu_cmp = 0;
    uint32_t _cf = 0;  /* carry flag */
    int _df = 1;  /* direction flag (1=forward, -1=backward) */
    uint32_t _flag_a = 0, _flag_b = 0;  /* flag-operand snapshots */
    uint32_t _flag_k = FK_NONE;  /* which instruction wrote them */
    /* _st[8]/_fp_top/_fpu_cw are GLOBAL (shared x87 stack) */
    RECOMP_ENTER(0x00422D20u);

    unsigned preset=MEM32(esp+4);
    const char *menu=getenv("DONALD_RES_MENU");
    if(preset==2 && (!menu || strcmp(menu,"0"))) {
        static int once;
        if(!once++) fprintf(stderr,"[108C4E] RETIRED preset 2 unavailable\n");
        eax=0;
    } else eax = mode107(preset) >= 0;
    RECOMP_FLAGS_OUT(); esp += 4; return;
}


void sub_00422D50(void) {
    int _fpu_cmp = 0;
    uint32_t _cf = 0;  /* carry flag */
    int _df = 1;  /* direction flag (1=forward, -1=backward) */
    uint32_t _flag_a = 0, _flag_b = 0;  /* flag-operand snapshots */
    uint32_t _flag_k = FK_NONE;  /* which instruction wrote them */
    /* _st[8]/_fp_top/_fpu_cw are GLOBAL (shared x87 stack) */
    RECOMP_ENTER(0x00422D50u);

    eax=8; for(unsigned i=0;i<(r108_ready?1u:8u);i++){int m=mode107(i); if(m>=0 && (unsigned)m==MEM32(0x5B2258)){eax=i;break;}}
    RECOMP_FLAGS_OUT(); esp += 4; return;
}


void sub_00422E10(void) {
    int _fpu_cmp = 0;
    uint32_t _cf = 0;  /* carry flag */
    int _df = 1;  /* direction flag (1=forward, -1=backward) */
    uint32_t _flag_a = 0, _flag_b = 0;  /* flag-operand snapshots */
    uint32_t _flag_k = FK_NONE;  /* which instruction wrote them */
    /* _st[8]/_fp_top/_fpu_cw are GLOBAL (shared x87 stack) */
    RECOMP_ENTER(0x00422E10u);

    goto L_00422E10;

L_004014B0:
    PUSH32(esp, 0x004A1078u); /* 0x004014B0: push 0x4a1078 */
    RECOMP_CALL(sub_00401400); /* 0x004014B5: call 0x401400 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 4; /* 0x004014BA: add esp, 4 */
    _flag_k = FK_ADD;
    PUSH32(esp, 0x25u); /* 0x004014BD: push 0x25 */
    RECOMP_CALL(sub_00401710); /* 0x004014BF: call 0x401710 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 4; /* 0x004014C4: add esp, 4 */
    _flag_k = FK_ADD;
    PUSH32(esp, 0x004A106Cu); /* 0x004014C7: push 0x4a106c */
    RECOMP_CALL(sub_00401400); /* 0x004014CC: call 0x401400 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 4; /* 0x004014D1: add esp, 4 */
    _flag_k = FK_ADD;
    RECOMP_FLAGS_OUT(); esp += 4; return; /* 0x004014D4: ret  */

L_00422E10:
    /* cmp MEM32(0x4A26BC), 0xFFFFFFFFu */ /* 0x00422E10: cmp dword ptr [0x4a26bc], -1 */
    _flag_a = (uint32_t)(MEM32(0x4A26BC)); _flag_b = (uint32_t)(0xFFFFFFFFu);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_CMP;
    if (CMP_EQ(_flag_a, _flag_b)) goto L_00422E1C; /* 0x00422E17: je 0x422e1c */

L_00422E19:
    _flag_a = (uint32_t)(0); _flag_b = (uint32_t)(0);
    eax = 0; /* 0x00422E19: xor eax, eax */
    _cf = 0;
    _flag_k = FK_TEST;
    RECOMP_FLAGS_OUT(); esp += 4; return; /* 0x00422E1B: ret  */

L_00422E1C:
    eax = MEM32(esp + 0x4); /* 0x00422E1C: mov eax, dword ptr [esp + 4] */
    if(r108_ready && eax==2 && atomic_load(&r108_heartbeat)) goto L_00422E19;
    if(r108_ready && eax==1 && atomic_load(&r108_heartbeat)) {
        r108_toggle_fullscreen();
        eax=1; RECOMP_FLAGS_OUT(); esp+=4; return;
    }
    if(mode107(eax)<0) goto L_00422E19;
    SET_LO8(ecx, 1); /* 0x00422E20: mov cl, byte ptr [eax*8 + 0x5b2240] */
    /* test LO8(ecx), LO8(ecx) */ /* 0x00422E27: test cl, cl */
    _flag_a = (uint32_t)(LO8(ecx)) << 24; _flag_b = (uint32_t)(LO8(ecx)) << 24;
    _cf = 0;
    _flag_k = FK_NARROW(FK_TEST, 24);
    if (TEST_Z(_flag_a, _flag_b)) goto L_00422E40; /* 0x00422E29: je 0x422e40 */

L_00422E2B:
    ecx = (uint32_t)mode107(eax); /* 0x00422E2B: mov ecx, dword ptr [eax*8 + 0x5b2244] */
    /* cmp ecx, MEM32(0x5B2258) */ /* 0x00422E32: cmp ecx, dword ptr [0x5b2258] */
    _flag_a = (uint32_t)(ecx); _flag_b = (uint32_t)(MEM32(0x5B2258));
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_CMP;
    if (CMP_NE(_flag_a, _flag_b)) goto L_00422E40; /* 0x00422E38: jne 0x422e40 */

L_00422E3A:
    eax = 1; /* 0x00422E3A: mov eax, 1 */
    RECOMP_FLAGS_OUT(); esp += 4; return; /* 0x00422E3F: ret  */

L_00422E40:
    fprintf(stderr,"[107B] requested preset=%u mode=%d\n",eax,mode107(eax));
    MEM32(0x4A26BC) = eax; /* 0x00422E40: mov dword ptr [0x4a26bc], eax */
    goto L_004014B0; /* 0x00422E45: jmp 0x4014b0 */

}

void sub_00422E50(void) {
    int _fpu_cmp = 0;
    uint32_t _cf = 0;  /* carry flag */
    int _df = 1;  /* direction flag (1=forward, -1=backward) */
    uint32_t _flag_a = 0, _flag_b = 0;  /* flag-operand snapshots */
    uint32_t _flag_k = FK_NONE;  /* which instruction wrote them */
    /* _st[8]/_fp_top/_fpu_cw are GLOBAL (shared x87 stack) */
    RECOMP_ENTER(0x00422E50u);

L_00422E50:
    eax = MEM32(0x4A26BC); /* 0x00422E50: mov eax, dword ptr [0x4a26bc] */
    /* cmp eax, 0xFFFFFFFFu */ /* 0x00422E55: cmp eax, -1 */
    _flag_a = (uint32_t)(eax); _flag_b = (uint32_t)(0xFFFFFFFFu);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_CMP;
    if (CMP_EQ(_flag_a, _flag_b)) goto L_00422EA4; /* 0x00422E58: je 0x422ea4 */

L_00422E5A:
    /* cmp eax, 2 */ /* 0x00422E5A: cmp eax, 2 */
    _flag_a = (uint32_t)(eax); _flag_b = (uint32_t)(7);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_CMP;
    if (CMP_G(_flag_a, _flag_b)) goto L_00422EA4; /* 0x00422E5D: jg 0x422ea4 */

L_00422E5F:
    if(mode107(eax)<0) { MEM32(0x4A26BC)=0xFFFFFFFFu; goto L_00422EA4; }
    SET_LO8(ecx, 1); /* 0x00422E5F: mov cl, byte ptr [eax*8 + 0x5b2240] */
    /* test LO8(ecx), LO8(ecx) */ /* 0x00422E66: test cl, cl */
    _flag_a = (uint32_t)(LO8(ecx)) << 24; _flag_b = (uint32_t)(LO8(ecx)) << 24;
    _cf = 0;
    _flag_k = FK_NARROW(FK_TEST, 24);
    if (TEST_Z(_flag_a, _flag_b)) goto L_00422EA4; /* 0x00422E68: je 0x422ea4 */

L_00422E6A:
    eax = (uint32_t)mode107(eax); /* 0x00422E6A: mov eax, dword ptr [eax*8 + 0x5b2244] */
    MEM32(0x5B2258) = eax; /* 0x00422E71: mov dword ptr [0x5b2258], eax */
    RECOMP_CALL(sub_004222C0); /* 0x00422E76: call 0x4222c0 */
    RECOMP_FLAGS_IN();
    RECOMP_CALL(sub_00422130); /* 0x00422E7B: call 0x422130 */
    RECOMP_FLAGS_IN();
    RECOMP_CALL(sub_00428070); /* 0x00422E80: call 0x428070 */
    RECOMP_FLAGS_IN();
    PUSH32(esp, 0); /* 0x00422E85: push 0 */
    RECOMP_CALL(sub_00421EE0); /* 0x00422E87: call 0x421ee0 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(4);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 4; /* 0x00422E8C: add esp, 4 */
    _flag_k = FK_ADD;
    RECOMP_CALL(sub_00405400); /* 0x00422E8F: call 0x405400 */
    RECOMP_FLAGS_IN();
    MEM32(0x4A26BC) = 0xFFFFFFFFu; /* 0x00422E94: mov dword ptr [0x4a26bc], 0xffffffff */
    eax = 1; /* 0x00422E9E: mov eax, 1 */
    RECOMP_FLAGS_OUT(); esp += 4; return; /* 0x00422EA3: ret  */

L_00422EA4:
    _flag_a = (uint32_t)(0); _flag_b = (uint32_t)(0);
    eax = 0; /* 0x00422EA4: xor eax, eax */
    _cf = 0;
    _flag_k = FK_TEST;
    RECOMP_FLAGS_OUT(); esp += 4; return; /* 0x00422EA6: ret  */

}

void sub_0047E430(void) {
    int _fpu_cmp = 0;
    uint32_t _cf = 0;  /* carry flag */
    int _df = 1;  /* direction flag (1=forward, -1=backward) */
    uint32_t _flag_a = 0, _flag_b = 0;  /* flag-operand snapshots */
    uint32_t _flag_k = FK_NONE;  /* which instruction wrote them */
    /* _st[8]/_fp_top/_fpu_cw are GLOBAL (shared x87 stack) */
    RECOMP_ENTER(0x0047E430u);

L_0047E430:
    eax=8; fprintf(stderr,"[107B] menu count=8\n"); /* 0x0047E430: call 0x422d40 */

    ecx = MEM32(esp + 0xC); /* 0x0047E435: mov ecx, dword ptr [esp + 0xc] */
    MEM32(ecx) = eax; /* 0x0047E439: mov dword ptr [ecx], eax */
    eax = MEM32(esp + 0x8); /* 0x0047E43B: mov eax, dword ptr [esp + 8] */
    MEM32(ecx + 0xC) = 6; /* 0x0047E43F: mov dword ptr [ecx + 0xc], 6 */
    RECOMP_FLAGS_OUT(); esp += 4; return; /* 0x0047E446: ret  */

}

void sub_0047E4D0(void) {
    int _fpu_cmp = 0;
    uint32_t _cf = 0;  /* carry flag */
    int _df = 1;  /* direction flag (1=forward, -1=backward) */
    uint32_t _flag_a = 0, _flag_b = 0;  /* flag-operand snapshots */
    uint32_t _flag_k = FK_NONE;  /* which instruction wrote them */
    /* _st[8]/_fp_top/_fpu_cw are GLOBAL (shared x87 stack) */
    RECOMP_ENTER(0x0047E4D0u);

L_0047E4D0:
    eax = MEM32(esp + 0x8); /* 0x0047E4D0: mov eax, dword ptr [esp + 8] */
    ecx = MEM32(esp + 0x4); /* 0x0047E4D4: mov ecx, dword ptr [esp + 4] */
    PUSH32(esp, esi); /* 0x0047E4D8: push esi */
    esi = MEM32(esp + 0x10); /* 0x0047E4D9: mov esi, dword ptr [esp + 0x10] */
    PUSH32(esp, edi); /* 0x0047E4DD: push edi */
    PUSH32(esp, esi); /* 0x0047E4DE: push esi */
    PUSH32(esp, eax); /* 0x0047E4DF: push eax */
    PUSH32(esp, ecx); /* 0x0047E4E0: push ecx */
    RECOMP_CALL(sub_00484520); /* 0x0047E4E1: call 0x484520 */
    RECOMP_FLAGS_IN();
    edx = MEM32(esi); /* 0x0047E4E6: mov edx, dword ptr [esi] */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0xCu);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0xCu; /* 0x0047E4E8: add esp, 0xc */
    _flag_k = FK_ADD;
    edi = eax; /* 0x0047E4EB: mov edi, eax */
    PUSH32(esp, 0x005672A0u); /* 0x0047E4ED: push 0x5672a0 */
    int m=mode107(edx); fprintf(stderr,"[107B] name preset=%u mode=%d\n",edx,m);
    PUSH32(esp, (uint32_t)m); /* mapped index */
    RECOMP_CALL(sub_00422DC0); /* 0x0047E4F3: call 0x422dc0 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(8);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 8; /* 0x0047E4F8: add esp, 8 */
    _flag_k = FK_ADD;
    eax = edi; /* 0x0047E4FB: mov eax, edi */
    MEM32(esi) = 0x005672A0u; /* 0x0047E4FD: mov dword ptr [esi], 0x5672a0 */
    MEM32(esi + 0xC) = 9; /* 0x0047E503: mov dword ptr [esi + 0xc], 9 */
    edi = POP32_VAL(esp); /* 0x0047E50A: pop edi */
    esi = POP32_VAL(esp); /* 0x0047E50B: pop esi */
    RECOMP_FLAGS_OUT(); esp += 4; return; /* 0x0047E50C: ret  */

}


static void d108_save_resolution(void) {
    unsigned i=MEM32(0x5B2258), n=MEM32(0x4A95F0);
    if(n>R108_MAX || i>=n || !MEM32(0x5B2260+16*i) || MEM32(0x5B226C+16*i)!=16) return;
    unsigned w=MEM32(0x5B2264+16*i), h=MEM32(0x5B2268+16*i);
    fprintf(stderr,"[108C3] SAVE resolution=%ux%u %s\n",w,h,
            d108_write("resolution108.cfg",w,h)?"OK":"FAILED");
}
static void d108_restore_resolution(void) {
    unsigned w,h;
    if(!d108_read("resolution108.cfg",&w,&h)) {fprintf(stderr,"[108C3] RESTORE no saved resolution; original startup\n");return;}
    if(r108_find(w,h)<0) {fprintf(stderr,"[108C3] RESTORE unavailable %ux%u; original startup\n",w,h);return;}
    MEM32(0x5B273C)=w; MEM32(0x5B2740)=h; MEM32(0x5B2748)=16;
    fprintf(stderr,"[108C3] RESTORE resolution=%ux%u\n",w,h);
}

void sub_00422EB0(void) {
    int _fpu_cmp = 0;
    uint32_t _cf = 0;  /* carry flag */
    int _df = 1;  /* direction flag (1=forward, -1=backward) */
    uint32_t _flag_a = 0, _flag_b = 0;  /* flag-operand snapshots */
    uint32_t _flag_k = FK_NONE;  /* which instruction wrote them */
    /* _st[8]/_fp_top/_fpu_cw are GLOBAL (shared x87 stack) */
    RECOMP_ENTER(0x00422EB0u);

L_00422EB0:
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0x20u);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    esp = esp - 0x20u; /* 0x00422EB0: sub esp, 0x20 */
    _flag_k = FK_CMP;
    RECOMP_CALL(sub_00422B50); /* 0x00422EB3: call 0x422b50 */
    RECOMP_FLAGS_IN();
    PUSH32(esp, eax); /* 0x00422EB8: push eax */
    RECOMP_CALL(sub_00422B40); /* 0x00422EB9: call 0x422b40 */
    RECOMP_FLAGS_IN();
    PUSH32(esp, eax); /* 0x00422EBE: push eax */
    RECOMP_CALL(sub_00422B30); /* 0x00422EBF: call 0x422b30 */
    RECOMP_FLAGS_IN();
    PUSH32(esp, eax); /* 0x00422EC4: push eax */
    RECOMP_CALL(sub_00422B20); /* 0x00422EC5: call 0x422b20 */
    RECOMP_FLAGS_IN();
    PUSH32(esp, eax); /* 0x00422ECA: push eax */
    eax = esp + 0x10; /* 0x00422ECB: lea eax, [esp + 0x10] */
    PUSH32(esp, 0x004A26CCu); /* 0x00422ECF: push 0x4a26cc */
    PUSH32(esp, eax); /* 0x00422ED4: push eax */
    RECOMP_CALL(sub_004610AE); /* 0x00422ED5: call 0x4610ae */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0x18u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0x18u; /* 0x00422EDA: add esp, 0x18 */
    _flag_k = FK_ADD;
    ecx = esp; /* 0x00422EDD: lea ecx, [esp] */
    PUSH32(esp, ecx); /* 0x00422EE1: push ecx */
    PUSH32(esp, 0x004A1500u); /* 0x00422EE2: push 0x4a1500 */
    PUSH32(esp, 0x004A1158u); /* 0x00422EE7: push 0x4a1158 */
    RECOMP_CALL(sub_00405CE0); /* 0x00422EEC: call 0x405ce0 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0xCu);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0xCu; /* 0x00422EF1: add esp, 0xc */
    _flag_k = FK_ADD;
    d108_save_resolution();
    eax = 1; /* 0x00422EF4: mov eax, 1 */
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0x20u);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0x20u; /* 0x00422EF9: add esp, 0x20 */
    _flag_k = FK_ADD;
    RECOMP_FLAGS_OUT(); esp += 4; return; /* 0x00422EFC: ret  */

}

void sub_00422F50(void) {
    int _fpu_cmp = 0;
    uint32_t _cf = 0;  /* carry flag */
    int _df = 1;  /* direction flag (1=forward, -1=backward) */
    uint32_t _flag_a = 0, _flag_b = 0;  /* flag-operand snapshots */
    uint32_t _flag_k = FK_NONE;  /* which instruction wrote them */
    /* _st[8]/_fp_top/_fpu_cw are GLOBAL (shared x87 stack) */
    RECOMP_ENTER(0x00422F50u);

L_00422F50:
    d108_restore_resolution();
    eax = MEM32(0x5B2748); /* 0x00422F50: mov eax, dword ptr [0x5b2748] */
    ecx = MEM32(0x5B2740); /* 0x00422F55: mov ecx, dword ptr [0x5b2740] */
    edx = MEM32(0x5B273C); /* 0x00422F5B: mov edx, dword ptr [0x5b273c] */
    PUSH32(esp, eax); /* 0x00422F61: push eax */
    PUSH32(esp, ecx); /* 0x00422F62: push ecx */
    PUSH32(esp, edx); /* 0x00422F63: push edx */
    MEM32(0x5B2258) = 0xFFFFFFFFu; /* 0x00422F64: mov dword ptr [0x5b2258], 0xffffffff */
    RECOMP_CALL(sub_00422F00); /* 0x00422F6E: call 0x422f00 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0xCu);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0xCu; /* 0x00422F73: add esp, 0xc */
    _flag_k = FK_ADD;
    /* cmp eax, 0xFFFFFFFFu */ /* 0x00422F76: cmp eax, -1 */
    _flag_a = (uint32_t)(eax); _flag_b = (uint32_t)(0xFFFFFFFFu);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_CMP;
    MEM32(0x5B2258) = eax; /* 0x00422F79: mov dword ptr [0x5b2258], eax */
    if (CMP_NE(_flag_a, _flag_b)) goto L_00422FA8; /* 0x00422F7E: jne 0x422fa8 */

L_00422F80:
    PUSH32(esp, 0x10u); /* 0x00422F80: push 0x10 */
    PUSH32(esp, 0x1E0u); /* 0x00422F82: push 0x1e0 */
    PUSH32(esp, 0x280u); /* 0x00422F87: push 0x280 */
    RECOMP_CALL(sub_00422F00); /* 0x00422F8C: call 0x422f00 */
    RECOMP_FLAGS_IN();
    _flag_a = (uint32_t)(esp); _flag_b = (uint32_t)(0xCu);
    _cf = (uint32_t)((uint32_t)(_flag_a + _flag_b) < (uint32_t)_flag_a);
    esp = esp + 0xCu; /* 0x00422F91: add esp, 0xc */
    _flag_k = FK_ADD;
    /* cmp eax, 0xFFFFFFFFu */ /* 0x00422F94: cmp eax, -1 */
    _flag_a = (uint32_t)(eax); _flag_b = (uint32_t)(0xFFFFFFFFu);
    _cf = (uint32_t)CMP_B(_flag_a, _flag_b);
    _flag_k = FK_CMP;
    MEM32(0x5B2258) = eax; /* 0x00422F97: mov dword ptr [0x5b2258], eax */
    if (CMP_NE(_flag_a, _flag_b)) goto L_00422FA8; /* 0x00422F9C: jne 0x422fa8 */

L_00422F9E:
    MEM32(0x5B2258) = 0; /* 0x00422F9E: mov dword ptr [0x5b2258], 0 */

L_00422FA8:
    eax = 1; /* 0x00422FA8: mov eax, 1 */
    RECOMP_FLAGS_OUT(); esp += 4; return; /* 0x00422FAD: ret  */

}
