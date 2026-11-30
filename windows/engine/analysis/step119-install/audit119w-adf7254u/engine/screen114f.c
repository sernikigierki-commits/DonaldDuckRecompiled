/*
 * screen.c - the display and input for a DirectDraw game on win32hle: an SDL2
 * window showing the primary surface (ddraw.c), scaled to the window with its
 * aspect kept, and SDL's mouse and keyboard turned into the window messages
 * a game's windows get (user32.c's hle_input_*).
 *
 * It runs as user32's pump hook, on the thread that runs the game (SDL wants
 * its video calls on one thread, and the game's thread is the one that pumps
 * messages). A frame is shown when the primary has changed, at most 60 times
 * a second: from the pump, and as the game draws into the primary (ddraw.c's
 * hle_dd_primary_hook), since on Windows the primary is the screen. A game
 * that draws without pumping (a loading screen, a menu's transition) is seen
 * as it draws, as on Windows.
 *
 * Headless (hle_screen_open(..., headless)), there is no window: the pump
 * only paces, and input comes from a host's script.
 */
#define _GNU_SOURCE
#include <math.h>
#include <time.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/stat.h>
#include <errno.h>
#include <SDL2/SDL.h>
#ifdef _WIN32
#include "dpc_gl.h"
typedef void *EGLDisplay;typedef void *EGLContext;
#else
#include <EGL/egl.h>
#define GL_GLEXT_PROTOTYPES 1
#include <GL/gl.h>
#include <GL/glext.h>
#endif
#include <SDL2/SDL_ttf.h>
#include <SDL2/SDL_vulkan.h>
#include "win32hle.h"
#include "display108_config.h"
#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#endif

#define WM_MOUSEMOVE   0x0200u
#define WM_LBUTTONDOWN 0x0201u
#define WM_LBUTTONUP   0x0202u
#define WM_RBUTTONDOWN 0x0204u
#define WM_RBUTTONUP   0x0205u
#define WM_MBUTTONDOWN 0x0207u
#define WM_MBUTTONUP   0x0208u
#define WM_CLOSE       0x0010u

static int f3_check(const char *op,int rc) { if(rc<0) fprintf(stderr,"[F3SDL] %s: %s\n",op,SDL_GetError()); return rc; }
#define SDL_UpdateTexture(...) f3_check("SDL_UpdateTexture", (SDL_UpdateTexture)(__VA_ARGS__))
#define SDL_RenderCopy(...) f3_check("SDL_RenderCopy", (SDL_RenderCopy)(__VA_ARGS__))
#define SDL_SetRenderTarget(...) f3_check("SDL_SetRenderTarget", (SDL_SetRenderTarget)(__VA_ARGS__))
#define SDL_GetRendererOutputSize(...) f3_check("SDL_GetRendererOutputSize", (SDL_GetRendererOutputSize)(__VA_ARGS__))
#define SDL_RenderClear(...) f3_check("SDL_RenderClear", (SDL_RenderClear)(__VA_ARGS__))
/* 111A: the SDL owner publishes its EGL context and a private texture.
 * The normal SDL presentation path is deliberately unchanged. */
extern void a111_publish(EGLDisplay,EGLContext,GLuint,const unsigned char *);
static SDL_Texture *a111_probe_tex;
static void a111_screen_probe(SDL_Renderer *ren){
 const char *e=getenv("DONALD_111A");if(!e||strcmp(e,"1"))return;
 SDL_RendererInfo info;
 if(SDL_GetRendererInfo(ren,&info)<0||strcmp(info.name,"opengl")){
  fprintf(stderr,"[111A] SDL bridge unavailable: not desktop OpenGL\n");return;
 }
 /* Activate SDL's own GL context, on its owner thread only. */
 const unsigned char pattern[16]={11,23,47,255,89,131,173,255,211,37,59,255,7,19,239,255};
 a111_probe_tex=SDL_CreateTexture(ren,SDL_PIXELFORMAT_RGBA32,SDL_TEXTUREACCESS_STATIC,2,2);
 if(!a111_probe_tex||SDL_UpdateTexture(a111_probe_tex,NULL,pattern,8)<0||SDL_GL_BindTexture(a111_probe_tex,NULL,NULL)<0){
  fprintf(stderr,"[111A] SDL bridge unavailable: %s\n",SDL_GetError());
  if(a111_probe_tex)SDL_DestroyTexture(a111_probe_tex);a111_probe_tex=NULL;return;
 }
#ifdef _WIN32
 EGLDisplay d=dpc_gl_current_drawable();EGLContext c=dpc_gl_current_context();
 if(!dpc_gl_load()){SDL_GL_UnbindTexture(a111_probe_tex);SDL_DestroyTexture(a111_probe_tex);a111_probe_tex=NULL;return;}
#else
 EGLDisplay d=eglGetCurrentDisplay();EGLContext c=eglGetCurrentContext();
#endif
 GLint name=0;glGetIntegerv(GL_TEXTURE_BINDING_2D,&name);
 const char *vendor=(const char*)glGetString(GL_VENDOR);
#ifdef _WIN32
 int valid=d&&c&&name>0;
#else
 int valid=d!=EGL_NO_DISPLAY&&c!=EGL_NO_CONTEXT&&eglQueryAPI()==EGL_OPENGL_API&&name>0&&vendor&&strstr(vendor,"NVIDIA");
 #endif
 unsigned char rgba[16]={0};
 if(valid){
  for(int i=0;i<16&&glGetError()!=GL_NO_ERROR;i++){}
  GLint w=0,h=0,align=0,row=0,skipr=0,skipp=0,pbo=0;
  glGetTexLevelParameteriv(GL_TEXTURE_2D,0,GL_TEXTURE_WIDTH,&w);
  glGetTexLevelParameteriv(GL_TEXTURE_2D,0,GL_TEXTURE_HEIGHT,&h);
  glGetIntegerv(GL_PACK_ALIGNMENT,&align);glGetIntegerv(GL_PACK_ROW_LENGTH,&row);
  glGetIntegerv(GL_PACK_SKIP_ROWS,&skipr);glGetIntegerv(GL_PACK_SKIP_PIXELS,&skipp);
  glGetIntegerv(GL_PIXEL_PACK_BUFFER_BINDING,&pbo);
  valid=glGetError()==GL_NO_ERROR&&w==2&&h==2&&!pbo;
  if(valid){
   glPixelStorei(GL_PACK_ALIGNMENT,1);glPixelStorei(GL_PACK_ROW_LENGTH,0);
   glPixelStorei(GL_PACK_SKIP_ROWS,0);glPixelStorei(GL_PACK_SKIP_PIXELS,0);
   glGetTexImage(GL_TEXTURE_2D,0,GL_RGBA,GL_UNSIGNED_BYTE,rgba);
   valid=glGetError()==GL_NO_ERROR;
   glPixelStorei(GL_PACK_ALIGNMENT,align);glPixelStorei(GL_PACK_ROW_LENGTH,row);
   glPixelStorei(GL_PACK_SKIP_ROWS,skipr);glPixelStorei(GL_PACK_SKIP_PIXELS,skipp);
   glFinish();
  }
 }
 SDL_GL_UnbindTexture(a111_probe_tex);
 if(!valid){fprintf(stderr,"[111A] SDL bridge unavailable: EGL/texture/vendor mismatch (vendor=%s)\n",vendor?vendor:"unknown");SDL_DestroyTexture(a111_probe_tex);a111_probe_tex=NULL;return;}
 a111_publish(d,c,(GLuint)name,rgba);
 fprintf(stderr,"[111A] SDL EGL context published vendor=%s texture=%d\n",vendor,name);
 /* Keep probe alive for the lifetime of the renderer. It is never displayed. */
}
extern int b111_copy_to_sdl(const uint8_t *,int,int,int);
extern int c111_ready(void);
static SDL_Texture *c111_tex;
static int c111_w,c111_h;
static unsigned long c111_calls,c111_ready_calls,c111_flushfail,c111_createfail,c111_bindfail,c111_targetfail,c111_unbindfail,c111_hits;
static SDL_Texture *c111_upload(SDL_Renderer *ren,const uint8_t *px,int w,int h,int pitch){
 const char *e=getenv("DONALD_111B");if(!e||strcmp(e,"1")||!ren||!px||w<1280||h<720)return NULL;
 SDL_Texture *result=NULL;
 ++c111_calls;
 if(!c111_ready())goto out;
 ++c111_ready_calls;
 if(SDL_RenderFlush(ren)<0){if(++c111_flushfail==1)fprintf(stderr,"[111C] flush failed: %s\n",SDL_GetError());goto out;}
 /* A separate native RGBA texture, like the successful 111A probe.
  * Never overwrite the CPU fallback or an SDL wrapper's backing texture. */
 if(!c111_tex||c111_w!=w||c111_h!=h){
  if(c111_tex)SDL_DestroyTexture(c111_tex);
  c111_tex=SDL_CreateTexture(ren,SDL_PIXELFORMAT_RGBA32,SDL_TEXTUREACCESS_STATIC,w,h);
  c111_w=w;c111_h=h;
  if(!c111_tex){if(++c111_createfail==1)fprintf(stderr,"[111C] RGBA create failed: %s\n",SDL_GetError());goto out;}
  SDL_SetTextureBlendMode(c111_tex,SDL_BLENDMODE_NONE);
  fprintf(stderr,"[111C] RGBA presentation texture created %dx%d\n",w,h);
 }
 float u=-1,v=-1;
 if(SDL_GL_BindTexture(c111_tex,&u,&v)<0){if(++c111_bindfail==1)fprintf(stderr,"[111C] bind failed: %s\n",SDL_GetError());goto out;}
 GLint name=0;glGetIntegerv(GL_TEXTURE_BINDING_2D,&name);
 GLboolean enabled=glIsEnabled(GL_TEXTURE_2D);
 if(c111_ready_calls==1)fprintf(stderr,"[111C] bind probe u=%g v=%g name=%d 2D_enabled=%d\n",u,v,name,(int)enabled);
 /* Exact destination dimensions are independently checked inside the copy.
  * Only accept SDL's normalized 2D texture, never a rectangle target. */
 int ok=0;
 if(enabled&&name>0&&u==1.0f&&v==1.0f)ok=b111_copy_to_sdl(px,w,h,pitch);
 else {if(++c111_targetfail==1)fprintf(stderr,"[111C] unsupported texture target u=%g v=%g name=%d 2D_enabled=%d\n",u,v,name,(int)enabled);}
 if(SDL_GL_UnbindTexture(c111_tex)<0){if(++c111_unbindfail==1)fprintf(stderr,"[111C] unbind failed: %s\n",SDL_GetError());ok=0;}
 if(ok){result=c111_tex;++c111_hits;}
 out:
 if(c111_calls==1||c111_calls%120==0)fprintf(stderr,"[111C] calls=%lu ready=%lu hits=%lu flushfail=%lu createfail=%lu bindfail=%lu targetfail=%lu unbindfail=%lu\n",c111_calls,c111_ready_calls,c111_hits,c111_flushfail,c111_createfail,c111_bindfail,c111_targetfail,c111_unbindfail);
 return result;
}
static SDL_Window *g_win;
static SDL_Renderer *g_ren;
static SDL_Texture *g_tex;
static int g_tex_w, g_tex_h, g_tex_fmt;
static unsigned g_shown_seq = ~0u;
static uint32_t g_last_present;
static int g_headless, g_fullscreen;
static int d108_last_w, d108_last_h;
static SDL_Rect g_dst;                                   /* where the picture is in the window */
/* GL mode (hle_screen_gl set before hle_screen_open): the window is made for
 * OpenGL (1) or Vulkan (2) and has no SDL renderer; a host's 3D layer (a Direct3D 8 on GL) draws
 * into it and says where its picture is (hle_screen_gl_picture), so the
 * mouse maps as it does onto a scaled DirectDraw frame. */
int hle_screen_gl;
SDL_Window *hle_screen_sdl_window(void) { return g_win; }
static int g_src_w, g_src_h;                            /* the picture last shown: what the window maps to */
void hle_screen_gl_picture(int src_w, int src_h, int x, int y, int w, int h) {
    g_src_w = src_w, g_src_h = src_h;
    g_dst.x = x, g_dst.y = y, g_dst.w = w, g_dst.h = h;
}
static pthread_t g_video_thread;                         /* SDL's video calls stay on the thread that opened it */
static SDL_Texture *g_pre, *g_small;                     /* sharp's integer prescale; the bars' blur */
static int g_pre_w, g_pre_h;

/* How the picture is scaled, as the Windows presenter offers (F12 cycles):
 * sharp-bilinear (an integer prescale, nearest, then the rest bilinear),
 * smooth (bilinear), crt (sharp with scanlines), nearest, integer (whole
 * multiples only). The bars beside a letterboxed picture are a dark blur of
 * it, or black. */
static const char *const k_modes[] = { "sharp", "smooth", "crt", "nearest", "integer" };
static int g_mode, g_bars = 1;
void (*hle_screen_settings_hook)(const char *scale, int bars, int fullscreen);   /* to remember them */
int hle_screen_scale(const char *name) {
    for (int i = 0; i < 5; i++) if (name && !strcmp(name, k_modes[i])) return g_mode = i, 1;
    return 0;
}
void hle_screen_bars(int blur) { g_bars = blur != 0; }
static void settings_changed(void) {
    g_shown_seq = ~0u;
    if (hle_screen_settings_hook) hle_screen_settings_hook(k_modes[g_mode], g_bars, g_fullscreen);
}
static void menu_draw(void);
static int g_menu_depth;                                 /* hle_screen_menu's levels open; 0: closed */
static void set_fullscreen(int on) {
    g_menu_depth = 0;
#ifdef __EMSCRIPTEN__
    (void)on;
#else
    if (g_win && SDL_SetWindowFullscreen(g_win, on ? SDL_WINDOW_FULLSCREEN_DESKTOP : 0)<0) {
        fprintf(stderr,"[108C3] FULLSCREEN failed: %s\n",SDL_GetError()); return;
    }
#endif
    g_fullscreen=on;
    d108_last_w=d108_last_h=0;
    if(g_win) fprintf(stderr,"[108C3] FULLSCREEN=%d %s\n",on,
        d108_write("fullscreen108.cfg",on?1u:0u,0)?"SAVED":"NOT SAVED");
    settings_changed();
}
void hle_screen_fullscreen(int on) { set_fullscreen(on != 0); }
const char *hle_screen_settings(int *bars, int *fullscreen) {
    if (bars) *bars = g_bars;
    if (fullscreen) *fullscreen = g_fullscreen;
    return k_modes[g_mode];
}
static uint32_t *g_conv;                                 /* 8-bit frames converted */
static size_t g_conv_n;
void (*hle_screen_frame_hook)(const uint8_t *px, int w, int h, int pitch, int bpp);   /* a recorder, a checksum */
/* A host's own picture at twice the size (an HD layer): fills out with 2w x
 * 2h XRGB from the 16-bit frame and returns 1, or returns 0 for the 1x. */
int (*hle_screen_compose_hook)(const uint8_t *px16, int pitch, int w, int h, uint32_t *out);
static uint32_t *g_hd;
static size_t g_hd_n;
/* The HD overlay (hle_screen_overlay_hook): a 2x ARGB layer blended over the
 * scaled 1x picture, so the CPU does not upscale the whole frame. */
int (*hle_screen_overlay_hook)(const uint8_t *px16, int pitch, int w, int h,
                               uint32_t *ov, int *dx, int *dy, int *dw, int *dh);
static uint32_t *g_ov;
static size_t g_ov_n;
static SDL_Texture *g_ov_tex;
static int g_ov_tw, g_ov_th;

static int vk_of(SDL_Scancode s) {
    if (s >= SDL_SCANCODE_A && s <= SDL_SCANCODE_Z) return 'A' + (s - SDL_SCANCODE_A);
    if (s >= SDL_SCANCODE_1 && s <= SDL_SCANCODE_9) return '1' + (s - SDL_SCANCODE_1);
    if (s >= SDL_SCANCODE_F1 && s <= SDL_SCANCODE_F12) return 0x70 + (s - SDL_SCANCODE_F1);
    if (s >= SDL_SCANCODE_KP_1 && s <= SDL_SCANCODE_KP_9) return 0x61 + (s - SDL_SCANCODE_KP_1);
    switch (s) {
    case SDL_SCANCODE_0: return '0';
    case SDL_SCANCODE_KP_0: return 0x60;
    case SDL_SCANCODE_RETURN: case SDL_SCANCODE_KP_ENTER: return 0x0D;
    case SDL_SCANCODE_ESCAPE: return 0x1B;
    case SDL_SCANCODE_BACKSPACE: return 0x08;
    case SDL_SCANCODE_TAB: return 0x09;
    case SDL_SCANCODE_SPACE: return 0x20;
    case SDL_SCANCODE_LSHIFT: case SDL_SCANCODE_RSHIFT: return 0x10;
    case SDL_SCANCODE_LCTRL: case SDL_SCANCODE_RCTRL: return 0x11;
    case SDL_SCANCODE_LALT: case SDL_SCANCODE_RALT: return 0x12;
    case SDL_SCANCODE_PAUSE: return 0x13;
    case SDL_SCANCODE_CAPSLOCK: return 0x14;
    case SDL_SCANCODE_PAGEUP: return 0x21;
    case SDL_SCANCODE_PAGEDOWN: return 0x22;
    case SDL_SCANCODE_END: return 0x23;
    case SDL_SCANCODE_HOME: return 0x24;
    case SDL_SCANCODE_LEFT: return 0x25;
    case SDL_SCANCODE_UP: return 0x26;
    case SDL_SCANCODE_RIGHT: return 0x27;
    case SDL_SCANCODE_DOWN: return 0x28;
    case SDL_SCANCODE_INSERT: return 0x2D;
    case SDL_SCANCODE_DELETE: return 0x2E;
    case SDL_SCANCODE_KP_MULTIPLY: return 0x6A;
    case SDL_SCANCODE_KP_PLUS: return 0x6B;
    case SDL_SCANCODE_KP_MINUS: return 0x6D;
    case SDL_SCANCODE_KP_PERIOD: return 0x6E;
    case SDL_SCANCODE_KP_DIVIDE: return 0x6F;
    case SDL_SCANCODE_SEMICOLON: return 0xBA;
    case SDL_SCANCODE_EQUALS: return 0xBB;
    case SDL_SCANCODE_COMMA: return 0xBC;
    case SDL_SCANCODE_MINUS: return 0xBD;
    case SDL_SCANCODE_PERIOD: return 0xBE;
    case SDL_SCANCODE_SLASH: return 0xBF;
    case SDL_SCANCODE_GRAVE: return 0xC0;
    case SDL_SCANCODE_LEFTBRACKET: return 0xDB;
    case SDL_SCANCODE_BACKSLASH: return 0xDC;
    case SDL_SCANCODE_RIGHTBRACKET: return 0xDD;
    case SDL_SCANCODE_APOSTROPHE: return 0xDE;
    default: return 0;
    }
}
/* the PC/AT set-1 scan code, which lParam carries */
static uint32_t scan_of(SDL_Scancode s) {
    static const uint8_t t[SDL_NUM_SCANCODES] = {
        [SDL_SCANCODE_ESCAPE] = 0x01, [SDL_SCANCODE_1] = 2, [SDL_SCANCODE_2] = 3, [SDL_SCANCODE_3] = 4, [SDL_SCANCODE_4] = 5,
        [SDL_SCANCODE_5] = 6, [SDL_SCANCODE_6] = 7, [SDL_SCANCODE_7] = 8, [SDL_SCANCODE_8] = 9, [SDL_SCANCODE_9] = 10,
        [SDL_SCANCODE_0] = 11, [SDL_SCANCODE_MINUS] = 12, [SDL_SCANCODE_EQUALS] = 13, [SDL_SCANCODE_BACKSPACE] = 14,
        [SDL_SCANCODE_TAB] = 15, [SDL_SCANCODE_Q] = 16, [SDL_SCANCODE_W] = 17, [SDL_SCANCODE_E] = 18, [SDL_SCANCODE_R] = 19,
        [SDL_SCANCODE_T] = 20, [SDL_SCANCODE_Y] = 21, [SDL_SCANCODE_U] = 22, [SDL_SCANCODE_I] = 23, [SDL_SCANCODE_O] = 24,
        [SDL_SCANCODE_P] = 25, [SDL_SCANCODE_LEFTBRACKET] = 26, [SDL_SCANCODE_RIGHTBRACKET] = 27, [SDL_SCANCODE_RETURN] = 28,
        [SDL_SCANCODE_LCTRL] = 29, [SDL_SCANCODE_A] = 30, [SDL_SCANCODE_S] = 31, [SDL_SCANCODE_D] = 32, [SDL_SCANCODE_F] = 33,
        [SDL_SCANCODE_G] = 34, [SDL_SCANCODE_H] = 35, [SDL_SCANCODE_J] = 36, [SDL_SCANCODE_K] = 37, [SDL_SCANCODE_L] = 38,
        [SDL_SCANCODE_SEMICOLON] = 39, [SDL_SCANCODE_APOSTROPHE] = 40, [SDL_SCANCODE_GRAVE] = 41, [SDL_SCANCODE_LSHIFT] = 42,
        [SDL_SCANCODE_BACKSLASH] = 43, [SDL_SCANCODE_Z] = 44, [SDL_SCANCODE_X] = 45, [SDL_SCANCODE_C] = 46, [SDL_SCANCODE_V] = 47,
        [SDL_SCANCODE_B] = 48, [SDL_SCANCODE_N] = 49, [SDL_SCANCODE_M] = 50, [SDL_SCANCODE_COMMA] = 51, [SDL_SCANCODE_PERIOD] = 52,
        [SDL_SCANCODE_SLASH] = 53, [SDL_SCANCODE_RSHIFT] = 54, [SDL_SCANCODE_LALT] = 56, [SDL_SCANCODE_SPACE] = 57,
        [SDL_SCANCODE_CAPSLOCK] = 58, [SDL_SCANCODE_F1] = 59, [SDL_SCANCODE_F2] = 60, [SDL_SCANCODE_F3] = 61, [SDL_SCANCODE_F4] = 62,
        [SDL_SCANCODE_F5] = 63, [SDL_SCANCODE_F6] = 64, [SDL_SCANCODE_F7] = 65, [SDL_SCANCODE_F8] = 66, [SDL_SCANCODE_F9] = 67,
        [SDL_SCANCODE_F10] = 68, [SDL_SCANCODE_F11] = 87, [SDL_SCANCODE_F12] = 88, [SDL_SCANCODE_HOME] = 71, [SDL_SCANCODE_UP] = 72,
        [SDL_SCANCODE_PAGEUP] = 73, [SDL_SCANCODE_LEFT] = 75, [SDL_SCANCODE_RIGHT] = 77, [SDL_SCANCODE_END] = 79,
        [SDL_SCANCODE_DOWN] = 80, [SDL_SCANCODE_PAGEDOWN] = 81, [SDL_SCANCODE_INSERT] = 82, [SDL_SCANCODE_DELETE] = 83 };
    return (unsigned)s < SDL_NUM_SCANCODES ? t[s] : 0;
}

/* window points -> game pixels, clamped to the picture */
static void to_game(int x, int y, int *gx, int *gy) {
    int w = g_src_w, h = g_src_h, bpp, pw, ph, ww, wh;
    if (w <= 0 || h <= 0) hle_dd_mode(&w, &h, &bpp);
    if (g_ren && g_win) {                                /* HiDPI: the renderer counts pixels, events points */
        SDL_GetRendererOutputSize(g_ren, &pw, &ph);
        SDL_GetWindowSize(g_win, &ww, &wh);
        if (ww > 0 && wh > 0) x = x * pw / ww, y = y * ph / wh;
    }
    else if (hle_screen_gl && g_win) {                  /* GL mode: the drawable counts pixels */
        if (hle_screen_gl == 2) SDL_Vulkan_GetDrawableSize(g_win, &pw, &ph);
        else SDL_GL_GetDrawableSize(g_win, &pw, &ph);
        SDL_GetWindowSize(g_win, &ww, &wh);
        if (ww > 0 && wh > 0) x = x * pw / ww, y = y * ph / wh;
    }
    if (g_dst.w <= 0 || g_dst.h <= 0) { *gx = x, *gy = y; return; }
    *gx = (int)((long long)(x - g_dst.x) * w / g_dst.w);
    *gy = (int)((long long)(y - g_dst.y) * h / g_dst.h);
    if (*gx < 0) *gx = 0;
    if (*gy < 0) *gy = 0;
    if (*gx >= w) *gx = w - 1;
    if (*gy >= h) *gy = h - 1;
}

#ifdef __EMSCRIPTEN__
static void web_present(const uint16_t *fb, int w, int h, int dx, int dy, int dw, int dh, int mode, int cw, int ch) {
    MAIN_THREAD_ASYNC_EM_ASM({ if (Module['ra2Present']) Module['ra2Present']($0, $1, $2, $3, $4, $5, $6, $7, $8, $9); },
                             fb, w, h, dx, dy, dw, dh, mode, cw, ch);
}
static void web_menu(int open) {
    static int was = -1;
    if (open == was) return;
    was = open;
    MAIN_THREAD_ASYNC_EM_ASM({ if (Module['ra2Menu']) Module['ra2Menu']($0); }, open);
}
#endif
/* Frame pacing, for flips: each frame stays on screen for the same number of
 * the display's refreshes. A game making 70 frames a second on a 175 Hz
 * display would otherwise show them for 2 or 3 refreshes in turn, which
 * judders; held to 3 it moves evenly at 58.3. The number is the fewest the
 * game's own time a frame fits in (10% over is let go, as an occasional
 * late frame; gaps of a tenth of a second and more are loads, not frames),
 * taken up at once and down only after a second of fitting, and never more
 * than a twentieth of a second. It is never fewer than keeps the game near 60
 * frames a second (HLE_MAX_FPS): a game of 1999 flips as fast as it can, as
 * its monitor's refresh let it on Windows, and on a 120 Hz display it would
 * otherwise draw twice the frames for the same picture. So 2 refreshes on a
 * 120 Hz display, 3 on a 175, 1 on a 60, 75 or 90.
 * The wait gives the machine up, so the game's other threads run; it sleeps
 * to within 0.2 ms of the refresh and spins only the rest (it slept whole
 * milliseconds and spun up to one, a sixteenth of the CPU at 60 a second). */
static uint64_t g_paced_back;                              /* when the last paced frame went out */
static int g_pace_k = 1, g_pace_hz;                         /* each frame held for k of the display's hz */
static void pace(void) {
    static uint64_t last_call;
    static double ema;
    static int lower;
    int k = g_pace_k;
    SDL_DisplayMode dm;
    int hz = SDL_GetCurrentDisplayMode(SDL_GetWindowDisplayIndex(g_win), &dm) == 0 && dm.refresh_rate > 0 ? dm.refresh_rate : 60;
    double freq = (double)SDL_GetPerformanceFrequency(), period = 1.0 / hz;
    uint64_t now = SDL_GetPerformanceCounter();
    if (g_paced_back) {
        double work = (double)(now - g_paced_back) / freq;  /* the game's time since the last frame went out */
        if (work < 0.1) ema = ema > 0 ? 0.9 * ema + 0.1 * work : work;   /* longer: a load, not a frame */
        int want = (int)ceil(ema / period - 0.1), most = hz / 20 > 1 ? hz / 20 : 1;   /* never under 20 a second */
        static int max_fps = -1;
        if (max_fps < 0) { const char *e = getenv("HLE_MAX_FPS"); max_fps = e ? atoi(e) : 60; }
        int least = max_fps > 0 ? (int)(hz / (double)max_fps + 0.25) : 1;
        if (least < 1) least = 1;
        if (want < least) want = least;
        if (want > most) want = most;
        if (want > k) k = want, lower = 0;
        else if (want < k && ++lower * k >= hz) k = want, lower = 0;  /* a second of frames that fit */
        else if (want >= k) lower = 0;
        uint64_t due = last_call + (uint64_t)(k * period * freq);
        if (now < due && due - now < (uint64_t)freq) {
            hle_block_begin();
            uint64_t spin = (uint64_t)(0.0002 * freq);   /* sleep to 0.2 ms short, then spin: sleeps overshoot */
            if (due - now > spin) {
                double s = (double)(due - now - spin) / freq;
                struct timespec ts = { (time_t)s, (long)((s - (double)(time_t)s) * 1e9) };
                nanosleep(&ts, NULL);
            }
            while (SDL_GetPerformanceCounter() < due) {}
            hle_block_end();
            now = due;
        }
    }
    last_call = now;
    g_pace_k = k, g_pace_hz = hz;
}

extern int res108_take_fullscreen(void);
extern void res108_publish_fullscreen(int on);
static void d108_window_sync(void) {
    if(!g_win) return;
    int request=res108_take_fullscreen();
    if(request && g_fullscreen!=(request==2)) set_fullscreen(request==2);
    res108_publish_fullscreen(g_fullscreen);
    if(g_fullscreen) return;
    int w=0,h=0,bpp=0;
    hle_dd_mode(&w,&h,&bpp);
    if(w<320 || h<200 || w>7680 || h>4320 || bpp!=16) return;
    if(w==d108_last_w && h==d108_last_h) return;
    d108_last_w=w; d108_last_h=h;
    int tw=w, th=h, display=SDL_GetWindowDisplayIndex(g_win);
    SDL_Rect bounds;
    if(display>=0 && (SDL_GetDisplayUsableBounds(display,&bounds)==0 || SDL_GetDisplayBounds(display,&bounds)==0)) {
        int bw=bounds.w-32, bh=bounds.h-64;
        if(bw>0 && bh>0) {
            if(tw>bw) {th=(int)((long long)th*bw/tw);tw=bw;}
            if(th>bh) {tw=(int)((long long)tw*bh/th);th=bh;}
        }
    }
    if(SDL_GetWindowFlags(g_win)&SDL_WINDOW_MAXIMIZED) SDL_RestoreWindow(g_win);
    SDL_SetWindowSize(g_win,tw,th);
    g_shown_seq=~0u;
    fprintf(stderr,"[108C3] RESIZE render=%dx%d requested_window=%dx%d\n",w,h,tw,th);
}

/* flip: the game flipped, and this frame is shown, paced (pace). */
static void present(int flip) {
    if (g_win && !pthread_equal(pthread_self(), g_video_thread)) {
        static unsigned skipped;
        unsigned n = __atomic_add_fetch(&skipped, 1, __ATOMIC_RELAXED);
        if (n <= 8 || n % 1024 == 0) fprintf(stderr,"[F4OWNER] present skipped caller=%lu owner=%lu n=%u\n", (unsigned long)pthread_self(), (unsigned long)g_video_thread,n);
        return;
    }
    d108_window_sync();
    const uint8_t *px;
    const uint32_t *pal;
    int w, h, pitch, bpp;
    unsigned seq;
    pal = NULL;
    if (!hle_dd_frame(&px, &w, &h, &pitch, &bpp, &pal, &seq) && !hle_gdi_window_frame(&px, &w, &h, &pitch, &bpp, &seq)) return;
    uint32_t now = hle_ticks_ms();
    g_src_w = w, g_src_h = h;
    if (!flip && seq == g_shown_seq && now - g_last_present < 250) return;
    if (!flip && now - g_last_present < 15) return;
    g_shown_seq = seq, g_last_present = now;

    /* Diagnostic only: sample actual RGB565 primary before SDL upload. */
    static int audit_w=-1,audit_h=-1;
    static unsigned audit_n;
    if (w!=audit_w || h!=audit_h) { audit_w=w; audit_h=h; audit_n=0; }
    if (bpp==16 && px && w>0 && h>0 && pitch>=w*2 && (++audit_n<=8 || audit_n%60==0)) {
        size_t nonzero=0; unsigned maxv=0;
        for(int y=0;y<h;y++) for(int x=0;x<w;x++) {
            uint16_t v; memcpy(&v,px+(size_t)y*pitch+(size_t)x*2,2);
            nonzero+=(v!=0); if(v>maxv) maxv=v;
        }
        fprintf(stderr,"[F3RAW] %dx%d pitch=%d seq=%u n=%u nonzero=%zu/%zu max=%04x\n",w,h,pitch,seq,audit_n,nonzero,(size_t)w*h,maxv);
    }
    if (hle_screen_frame_hook) hle_screen_frame_hook(px, w, h, pitch, bpp);
    if (!g_ren) return;
#ifdef __EMSCRIPTEN__
    /* The page draws the frame with WebGL on its own thread (index.html's
     * ra2Present): SDL's software renderer scaled it on this thread and
     * handed the whole window's pixels over, which took longer than the
     * game's frame, so the game never went idle. The frame goes as RGB565
     * in one of two buffers (the page reads it later); the place in the
     * window is this thread's, so the mouse maps the same way. SDL still
     * draws the host's menu (F10), over which the page's canvas hides. */
    if (bpp == 16) {
        int ww, wh;
        SDL_GetRendererOutputSize(g_ren, &ww, &wh);
        if ((long long)ww * h > (long long)wh * w) g_dst.h = wh, g_dst.w = (int)((long long)wh * w / h);
        else g_dst.w = ww, g_dst.h = (int)((long long)ww * h / w);
        if (g_mode == 4) {
            int k = ww / w < wh / h ? ww / w : wh / h;
            if (k < 1) k = 1;
            g_dst.w = w * k, g_dst.h = h * k;
        }
        g_dst.x = (ww - g_dst.w) / 2, g_dst.y = (wh - g_dst.h) / 2;
        if (g_menu_depth) {                              /* SDL's picture and menu: the page's canvas steps aside */
            web_menu(1);
        } else {
            static uint16_t *fb[2];
            static size_t fbn;
            static int which;
            if (fbn < (size_t)w * h) {
                free(fb[0]); free(fb[1]);
                fbn = (size_t)w * h;
                fb[0] = (uint16_t *)malloc(fbn * 2), fb[1] = (uint16_t *)malloc(fbn * 2);
            }
            which ^= 1;
            uint16_t *dst = fb[which];
            if (dst) {
                for (int y = 0; y < h; y++) memcpy(dst + (size_t)y * w, px + (size_t)y * pitch, (size_t)w * 2);
                web_menu(0);
                web_present(dst, w, h, g_dst.x, g_dst.y, g_dst.w, g_dst.h, g_mode, ww, wh);
            }
            return;
        }
    }
#endif
    int hd = 0, ov = 0, ovx = 0, ovy = 0, ovw = 0, ovh = 0;
    if (bpp == 16 && hle_screen_overlay_hook) {        /* 1x base scaled on the GPU + an Nx overlay */
        if (g_ov_n < (size_t)w * h * 9) {              /* sized for the largest scale (3x) */
            free(g_ov); g_ov_n = (size_t)w * h * 9; g_ov = (uint32_t *)calloc(g_ov_n, 4);
            if (g_ov_tex) { SDL_DestroyTexture(g_ov_tex); g_ov_tex = NULL; }
        }
        ov = g_ov ? hle_screen_overlay_hook(px, pitch, w, h, g_ov, &ovx, &ovy, &ovw, &ovh) : 0;
    }
    if (!ov && bpp == 16 && hle_screen_compose_hook) { /* the old full 2x compose (other titles) */
        if (g_hd_n < (size_t)w * h * 4) { free(g_hd); g_hd_n = (size_t)w * h * 4; g_hd = (uint32_t *)malloc(g_hd_n * 4); }
        hd = g_hd && hle_screen_compose_hook(px, pitch, w, h, g_hd);
    }
    int fmt = bpp == 16 && !hd ? SDL_PIXELFORMAT_RGB565 : SDL_PIXELFORMAT_RGB888;
    int tw = hd ? 2 * w : w, th = hd ? 2 * h : h;
    if (!g_tex || g_tex_w != tw || g_tex_h != th || g_tex_fmt != fmt) {
        if (g_tex) SDL_DestroyTexture(g_tex);
        g_tex = SDL_CreateTexture(g_ren, (Uint32)fmt, SDL_TEXTUREACCESS_STREAMING, tw, th);
        g_tex_w = tw, g_tex_h = th, g_tex_fmt = fmt;
    }
    SDL_Texture *frame_tex=g_tex;
    if (hd) {
        SDL_UpdateTexture(g_tex, NULL, g_hd, tw * 4);
    } else if (bpp == 8) {
        if (g_conv_n < (size_t)w * h) { free(g_conv); g_conv_n = (size_t)w * h; g_conv = (uint32_t *)malloc(g_conv_n * 4); }
        for (int y = 0; y < h; y++)
            for (int x = 0; x < w; x++) {
                uint32_t e = pal ? pal[px[(size_t)y * pitch + x]] : 0;   /* PALETTEENTRY r, g, b */
                g_conv[(size_t)y * w + x] = 0xFF000000u | (e & 0xFF) << 16 | (e & 0xFF00) | (e >> 16 & 0xFF);
            }
        SDL_UpdateTexture(g_tex, NULL, g_conv, w * 4);
    } else {
        SDL_Texture *direct=bpp==16?c111_upload(g_ren,px,w,h,pitch):NULL;
        if(direct)frame_tex=direct;else SDL_UpdateTexture(g_tex, NULL, px, pitch);
    }
    int ww, wh;
    SDL_GetRendererOutputSize(g_ren, &ww, &wh);
    if ((long long)ww * h > (long long)wh * w) g_dst.h = wh, g_dst.w = (int)((long long)wh * w / h);
    else g_dst.w = ww, g_dst.h = (int)((long long)ww * h / w);
    if (g_mode == 4) {                                   /* integer: whole multiples of the game's size */
        int k = ww / w < wh / h ? ww / w : wh / h;
        if (k < 1) k = 1;
        g_dst.w = w * k, g_dst.h = h * k;
    }
    g_dst.x = (ww - g_dst.w) / 2, g_dst.y = (wh - g_dst.h) / 2;
    SDL_SetRenderDrawColor(g_ren, 0, 0, 0, 255);
    SDL_RenderClear(g_ren);
    if (g_bars && (g_dst.w < ww || g_dst.h < wh)) {     /* the bars: the picture, tiny then stretched, dark */
        if (!g_small) g_small = SDL_CreateTexture(g_ren, SDL_PIXELFORMAT_RGB888, SDL_TEXTUREACCESS_TARGET, 24, 15);
        if (g_small) {
            SDL_SetTextureScaleMode(frame_tex, SDL_ScaleModeLinear);
            SDL_SetRenderTarget(g_ren, g_small);
            SDL_RenderCopy(g_ren, frame_tex, NULL, NULL);
            SDL_SetRenderTarget(g_ren, NULL);
            SDL_SetTextureScaleMode(g_small, SDL_ScaleModeLinear);
            SDL_SetTextureColorMod(g_small, 90, 90, 90);
            SDL_RenderCopy(g_ren, g_small, NULL, NULL);
        }
    }
    int sharp = g_mode == 0 || g_mode == 2;
    int k = g_dst.w / tw < g_dst.h / th ? g_dst.w / tw : g_dst.h / th;
    if (sharp && k >= 1 && (tw * k != g_dst.w || th * k != g_dst.h)) {
        if (!g_pre || g_pre_w != tw * k || g_pre_h != th * k) {
            if (g_pre) SDL_DestroyTexture(g_pre);
            g_pre = SDL_CreateTexture(g_ren, SDL_PIXELFORMAT_RGB888, SDL_TEXTUREACCESS_TARGET, tw * k, th * k);
            g_pre_w = tw * k, g_pre_h = th * k;
        }
    }
    if (sharp && k >= 1 && g_pre && (tw * k != g_dst.w || th * k != g_dst.h)) {
        SDL_SetTextureScaleMode(frame_tex, SDL_ScaleModeNearest);
        SDL_SetRenderTarget(g_ren, g_pre);
        SDL_RenderCopy(g_ren, frame_tex, NULL, NULL);
        SDL_SetRenderTarget(g_ren, NULL);
        SDL_SetTextureScaleMode(g_pre, SDL_ScaleModeLinear);
        SDL_RenderCopy(g_ren, g_pre, NULL, &g_dst);
    } else {
        SDL_SetTextureScaleMode(frame_tex, g_mode == 1 ? SDL_ScaleModeLinear : SDL_ScaleModeNearest);
        SDL_RenderCopy(g_ren, frame_tex, NULL, &g_dst);
    }
    if (ov) {                                            /* the Nx HD overlay (ov = N), over the scaled 1x picture */
        int ow = ov * w, oh = ov * h;
        if (!g_ov_tex || g_ov_tw != ow || g_ov_th != oh) {
            if (g_ov_tex) SDL_DestroyTexture(g_ov_tex);
            g_ov_tex = SDL_CreateTexture(g_ren, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, ow, oh);
            g_ov_tw = ow, g_ov_th = oh;
            if (g_ov_tex) SDL_SetTextureBlendMode(g_ov_tex, SDL_BLENDMODE_BLEND);
            ovx = 0, ovy = 0, ovw = ow, ovh = oh;        /* a new texture: upload all of it */
        }
        if (g_ov_tex && ovw > 0 && ovh > 0) {
            SDL_Rect ur = { ovx, ovy, ovw, ovh };
            SDL_UpdateTexture(g_ov_tex, &ur, g_ov + (size_t)ovy * ow + ovx, ow * 4);
        }
        if (g_ov_tex) {
            SDL_SetTextureScaleMode(g_ov_tex, SDL_ScaleModeNearest);
            SDL_RenderCopy(g_ren, g_ov_tex, NULL, &g_dst);
        }
    }
    if (g_mode == 2 && g_dst.h >= 2 * h) {                /* crt: the lower third of every game row darker */
        SDL_SetRenderDrawBlendMode(g_ren, SDL_BLENDMODE_BLEND);
        SDL_SetRenderDrawColor(g_ren, 0, 0, 0, 96);
        for (int y = 0; y < h; y++) {
            int y0 = g_dst.y + (int)((long long)(3 * y + 2) * g_dst.h / (3 * h)), y1 = g_dst.y + (int)((long long)(y + 1) * g_dst.h / h);
            SDL_Rect r = { g_dst.x, y0, g_dst.w, y1 > y0 ? y1 - y0 : 1 };
            SDL_RenderFillRect(g_ren, &r);
        }
        SDL_SetRenderDrawBlendMode(g_ren, SDL_BLENDMODE_NONE);
    }
    if (g_menu_depth) menu_draw();
    if (flip) pace();
    /* Capture only real SDL composition, before its backbuffer is discarded.
     * At most 16 files per process: initial frames plus powers of two. */
    static unsigned long frames78;
    ++frames78;
    if (frames78<=16 || !(frames78 & (frames78-1)))
        fprintf(stderr,"[FRAME] Present #%lu flip=%d guest=%08X source=%dx%dx%d\n",frames78,flip,g_cur_func,w,h,bpp);
    const char *capture78=getenv("DONALD_CAPTURE_DIR");
    static unsigned captures78;static uint32_t capture_tick88;
    const char *every88=getenv("DONALD_CAPTURE_EVERY_MS");unsigned interval88=every88?(unsigned)strtoul(every88,NULL,10):0;
    uint32_t now88=SDL_GetTicks();uint64_t capture_cost88=0;
    uint64_t frequency88=SDL_GetPerformanceFrequency();
    if(capture78 && captures78<(interval88?160:16) && (interval88?(now88-capture_tick88>=interval88):(frames78<=4 || !(frames78 & (frames78-1))))) {
        uint64_t begin88=SDL_GetPerformanceCounter();capture_tick88=now88;
        SDL_Surface *shot=SDL_CreateRGBSurfaceWithFormat(0,ww,wh,32,SDL_PIXELFORMAT_ARGB8888);
        char name[1024];snprintf(name,sizeof name,"%s/present-%06lu.bmp",capture78,frames78);
        if(shot && SDL_RenderReadPixels(g_ren,NULL,shot->format->format,shot->pixels,shot->pitch)==0) {
            int result=SDL_SaveBMP(shot,name);
            fprintf(stderr,"[FRAME] capture %s result=%d\n",name,result);
        } else fprintf(stderr,"[FRAME] capture failed: %s\n",SDL_GetError());
        SDL_FreeSurface(shot);++captures78;capture_cost88=SDL_GetPerformanceCounter()-begin88;
    }
    SDL_RenderPresent(g_ren);
    /* Presentation timing after warm-up; subtract measured readback/save cost.
     * This measures displayed frames, not a claim of simulation speed. */
    static uint64_t metric_start88,metric_previous88,metric_capture88,metric_worst88;
    static unsigned metric_count88;
    const char *warm88=getenv("DONALD_METRICS_START_MS");
    if(warm88 && now88>=(uint32_t)strtoul(warm88,NULL,10)){
        uint64_t tick=SDL_GetPerformanceCounter();
        if(!metric_start88){metric_start88=metric_previous88=tick;}
        else {uint64_t gap=tick-metric_previous88;if(gap>capture_cost88)gap-=capture_cost88;else gap=0;
          if(gap>metric_worst88)metric_worst88=gap;metric_previous88=tick;++metric_count88;metric_capture88+=capture_cost88;
          if(tick-metric_start88>=5*frequency88){double seconds=(double)(tick-metric_start88-metric_capture88)/frequency88;
            fprintf(stderr,"[PERF88] present_frames=%u wall_s=%.3f capture_s=%.3f active_s=%.3f fps=%.2f mean_ms=%.2f max_gap_ms=%.2f\n",metric_count88,(double)(tick-metric_start88)/frequency88,(double)metric_capture88/frequency88,seconds,metric_count88/seconds,1000*seconds/metric_count88,1000.*metric_worst88/frequency88);
            metric_start88=tick;metric_count88=0;metric_capture88=metric_worst88=0;
          }
        }
    }
    if (flip) g_paced_back = SDL_GetPerformanceCounter();
    static int trace = -1;
    static uint32_t t0, prev, shown, flips, worst, late;
    if (trace < 0) trace = getenv("HLE_PRESENTTRACE") != NULL;
    if (trace) {                                         /* HLE_PRESENTTRACE: frames shown a second, and the longest wait */
        uint32_t t = hle_ticks_ms();
        if (prev && t - prev > worst) worst = t - prev;
        if (prev && flip && g_pace_hz && (t - prev) * (uint32_t)g_pace_hz > 1500u * (uint32_t)g_pace_k) late++;   /* held a refresh or more too long */
        prev = t, shown++, flips += flip != 0;
        if (!t0) t0 = t;
        else if (t - t0 >= 5000) {
            fprintf(stderr, "[screen] %.1f frames shown/s (%u of them flips), longest gap %u ms; flips held %d of %d Hz, %u late\n",
                    shown * 1000.0 / (t - t0), flips, worst, g_pace_k, g_pace_hz, late);
            t0 = t, shown = flips = worst = late = 0;
        }
    }
}

/* Who shows the cursor. A DirectDraw game draws its own into the picture, so
 * by default the window has none. A game whose menus are Win32 dialogs (Red
 * Alert 2) uses the Windows cursor there: its host's hook says when, and the
 * window shows the cursor the game set, built from its resources. */
int (*hle_screen_cursor_hook)(void);
int (*hle_screen_key_hook)(int sdl_scancode, int down);
void (*hle_screen_poll_hook)(void);

/* The window's title, for a host that shows what is playing (a mod). */
void hle_screen_title(const char *title) { if (g_win) SDL_SetWindowTitle(g_win, title); }

static SDL_Cursor *sdl_cursor_from(const hle_cursor_image_t *img) {
    /* Windows' AND/XOR masks to SDL's mask/data: AND 0 is opaque (XOR 0 black,
     * 1 white); AND 1 is transparent (XOR 1 inverts). */
    uint8_t data[128], mask[128];
    for (int i = 0; i < 128; i++) {
        mask[i] = (uint8_t)~img->and_mask[i];
        data[i] = (uint8_t)((~img->xor_mask[i] & mask[i]) | (img->xor_mask[i] & img->and_mask[i]));
    }
    return SDL_CreateCursor(data, mask, 32, 32, img->hot_x, img->hot_y);
}

static void update_cursor(void) {
    static int was_shown = 0;
    static uint32_t was_handle;
    static SDL_Cursor *made;
    int show = g_menu_depth || (hle_screen_cursor_hook && hle_screen_cursor_hook());
    uint32_t handle = g_menu_depth ? 0 : hle_current_cursor();   /* over a menu, the system arrow */
    if (show == was_shown && (!show || handle == was_handle)) return;
    if (show && handle != was_handle) {
        const hle_cursor_image_t *img = hle_cursor_image(handle);
        SDL_Cursor *c = img ? sdl_cursor_from(img) : NULL;
        SDL_SetCursor(c ? c : SDL_GetDefaultCursor());
        if (made) SDL_FreeCursor(made);
        made = c;
        was_handle = handle;
    }
    if (show != was_shown) SDL_ShowCursor(show ? SDL_ENABLE : SDL_DISABLE);
    fprintf(stderr, "[screen] cursor: %s\n", !show ? "drawn by the game" : made ? "the game's, from its resources" : "the system arrow");
    was_shown = show;
}

/* ---- the popup menu (hle_screen_menu) ----
 * Drawn over the picture in the renderer's pixels, in a desktop menu's look:
 * light rows, a blue highlight, a check mark, a submenu's arrow. */
#define MENU_LEVELS 4
static struct { const hle_menu_item_t *items; int n, x, y, w, h, sel; } g_menu[MENU_LEVELS];
static void (*g_menu_chosen)(int id);
static TTF_Font *g_menu_font;
static int g_menu_scale, g_menu_eat_up;                  /* renderer pixels per window point; the closing click's release */

static int menu_ok(const hle_menu_item_t *it) { return it->label && (it->sub || it->id); }
static int menu_item_h(const hle_menu_item_t *it) {
    return it->label ? TTF_FontHeight(g_menu_font) + 8 * g_menu_scale : 7 * g_menu_scale;
}
static int menu_text_w(const char *s) {
    int w = 0, h;
    if (s && *s) TTF_SizeUTF8(g_menu_font, s, &w, &h);
    return w;
}
static void menu_dirty(void) { g_shown_seq = ~0u; }
static void menu_close(void) { g_menu_depth = 0; menu_dirty(); }

/* Level l at (x, y), kept inside the window: a submenu that would leave it
 * on the right opens to its parent's left instead. */
static void menu_place(int l, int x, int y) {
    int pw, ph, s = g_menu_scale, w = 0, h = 2 * s;
    SDL_GetRendererOutputSize(g_ren, &pw, &ph);
    for (int i = 0; i < g_menu[l].n; i++) {
        const hle_menu_item_t *it = &g_menu[l].items[i];
        int iw = menu_text_w(it->label) + (it->hint ? menu_text_w(it->hint) + 32 * s : 0);
        if (iw > w) w = iw;
        h += menu_item_h(it);
    }
    w += 2 * 26 * s;                                     /* the check's column and the arrow's */
    if (x + w > pw) x = l ? g_menu[l - 1].x - w : pw - w;
    if (y + h > ph) y = ph - h;
    g_menu[l].x = x < 0 ? 0 : x, g_menu[l].y = y < 0 ? 0 : y, g_menu[l].w = w, g_menu[l].h = h, g_menu[l].sel = -1;
}
static int menu_row_y(int l, int row) {
    int y = g_menu[l].y + g_menu_scale;
    for (int i = 0; i < row; i++) y += menu_item_h(&g_menu[l].items[i]);
    return y;
}
static int menu_first(int l, int from, int step) {      /* the next item that can be chosen, or -1 */
    for (int k = 0, i = from; k < g_menu[l].n; k++) {
        i = (i + step + g_menu[l].n) % g_menu[l].n;
        if (menu_ok(&g_menu[l].items[i])) return i;
    }
    return -1;
}
/* Row `row` of level l is highlighted: its submenu opens, any deeper closes. */
static void menu_select(int l, int row) {
    const hle_menu_item_t *it = &g_menu[l].items[row];
    g_menu[l].sel = row, g_menu_depth = l + 1;
    if (it->sub && it->nsub > 0 && l + 1 < MENU_LEVELS) {
        g_menu[l + 1].items = it->sub, g_menu[l + 1].n = it->nsub;
        menu_place(l + 1, g_menu[l].x + g_menu[l].w - 2 * g_menu_scale, menu_row_y(l, row) - g_menu_scale);
        g_menu_depth = l + 2;
    }
    menu_dirty();
}
static void menu_choose(int l, int row) {
    const hle_menu_item_t *it = &g_menu[l].items[row];
    if (!menu_ok(it)) return;
    if (it->sub) {                                       /* into the submenu, its first item */
        menu_select(l, row);
        if (g_menu_depth == l + 2) g_menu[l + 1].sel = menu_first(l + 1, -1, 1);
        return;
    }
    void (*chosen)(int) = g_menu_chosen;
    menu_close();
    fprintf(stderr, "[screen] menu: %s\n", it->label);
    if (chosen) chosen(it->id);
}
static int menu_hit(int x, int y, int *row) {           /* the deepest level under (x, y), or -1 */
    for (int l = g_menu_depth - 1; l >= 0; l--) {
        if (x < g_menu[l].x || x >= g_menu[l].x + g_menu[l].w || y < g_menu[l].y || y >= g_menu[l].y + g_menu[l].h) continue;
        int ry = g_menu[l].y + g_menu_scale;
        *row = -1;
        for (int i = 0; i < g_menu[l].n && *row < 0; i++) {
            ry += menu_item_h(&g_menu[l].items[i]);
            if (y < ry) *row = i;
        }
        return l;
    }
    return -1;
}
static void menu_key(SDL_Scancode sc) {
    int l = g_menu_depth - 1, sel = g_menu[l].sel;
    if (sc == SDL_SCANCODE_ESCAPE) { if (l) g_menu_depth = l, menu_dirty(); else menu_close(); }
    else if (sc == SDL_SCANCODE_F10) menu_close();
    else if (sc == SDL_SCANCODE_UP || sc == SDL_SCANCODE_DOWN) {
        int to = menu_first(l, sel < 0 && sc == SDL_SCANCODE_UP ? 0 : sel, sc == SDL_SCANCODE_UP ? -1 : 1);
        if (to >= 0) g_menu[l].sel = to, g_menu_depth = l + 1, menu_dirty();
    }
    else if (sc == SDL_SCANCODE_LEFT && l) g_menu_depth = l, menu_dirty();
    else if (sel >= 0 && ((sc == SDL_SCANCODE_RIGHT && g_menu[l].items[sel].sub) ||
                          sc == SDL_SCANCODE_RETURN || sc == SDL_SCANCODE_KP_ENTER || sc == SDL_SCANCODE_SPACE))
        menu_choose(l, sel);
}
/* An event while the menu is open: the menu's, never the game's. */
static int menu_event(const SDL_Event *e) {
    int x, y, row = -1, l, pw, ph, ww, wh;
    switch (e->type) {
    case SDL_MOUSEMOTION: case SDL_MOUSEBUTTONDOWN: case SDL_MOUSEBUTTONUP:
        x = e->type == SDL_MOUSEMOTION ? e->motion.x : e->button.x;
        y = e->type == SDL_MOUSEMOTION ? e->motion.y : e->button.y;
        SDL_GetRendererOutputSize(g_ren, &pw, &ph);
        SDL_GetWindowSize(g_win, &ww, &wh);
        if (ww > 0 && wh > 0) x = x * pw / ww, y = y * ph / wh;
        l = menu_hit(x, y, &row);
        if (e->type == SDL_MOUSEMOTION) { if (l >= 0 && row >= 0 && g_menu[l].sel != row) menu_select(l, row); }
        else if (e->type == SDL_MOUSEBUTTONDOWN) {
            g_menu_eat_up = 1;                           /* a click that closes the menu: its release isn't the game's */
            if (l < 0) menu_close(); else if (row >= 0) menu_choose(l, row);
        } else g_menu_eat_up = 0;
        return 1;
    case SDL_KEYDOWN: menu_key(e->key.keysym.scancode); return 1;
    case SDL_KEYUP: case SDL_TEXTINPUT: case SDL_MOUSEWHEEL: return 1;
    default: return 0;
    }
}

static void menu_text(const char *s, int x, int y, SDL_Color c) {
    SDL_Surface *t = s && *s ? TTF_RenderUTF8_Blended(g_menu_font, s, c) : NULL;
    if (!t) return;
    SDL_Texture *tx = SDL_CreateTextureFromSurface(g_ren, t);   /* ponytail: made each frame; a cache if a menu ever grows long */
    SDL_Rect r = { x, y, t->w, t->h };
    if (tx) SDL_RenderCopy(g_ren, tx, NULL, &r), SDL_DestroyTexture(tx);
    SDL_FreeSurface(t);
}
static void menu_lines(const int *pts, int n, int dx, int dy) {   /* a stroke two pixels wide per scale */
    for (int t = 0; t < 2 * g_menu_scale; t++)
        for (int i = 0; i + 3 < 2 * n; i += 2)
            SDL_RenderDrawLine(g_ren, dx + pts[i] * g_menu_scale, dy + pts[i + 1] * g_menu_scale + t,
                               dx + pts[i + 2] * g_menu_scale, dy + pts[i + 3] * g_menu_scale + t);
}
static void menu_draw(void) {
    int s = g_menu_scale, fh = TTF_FontHeight(g_menu_font);
    for (int l = 0; l < g_menu_depth; l++) {
        SDL_Rect box = { g_menu[l].x, g_menu[l].y, g_menu[l].w, g_menu[l].h };
        SDL_SetRenderDrawColor(g_ren, 242, 242, 242, 255);
        SDL_RenderFillRect(g_ren, &box);
        SDL_SetRenderDrawColor(g_ren, 150, 150, 150, 255);
        SDL_RenderDrawRect(g_ren, &box);
        int y = g_menu[l].y + s;
        for (int i = 0; i < g_menu[l].n; i++) {
            const hle_menu_item_t *it = &g_menu[l].items[i];
            int h = menu_item_h(it), x = g_menu[l].x;
            if (!it->label) {
                SDL_SetRenderDrawColor(g_ren, 200, 200, 200, 255);
                SDL_Rect sep = { x + 8 * s, y + h / 2, g_menu[l].w - 16 * s, s };
                SDL_RenderFillRect(g_ren, &sep);
                y += h;
                continue;
            }
            int lit = i == g_menu[l].sel && menu_ok(it);
            SDL_Color c = lit ? (SDL_Color){ 255, 255, 255, 255 } : menu_ok(it) ? (SDL_Color){ 20, 20, 20, 255 }
                                                                               : (SDL_Color){ 150, 150, 150, 255 };
            if (lit) {
                SDL_Rect r = { x + 2 * s, y, g_menu[l].w - 4 * s, h };
                SDL_SetRenderDrawColor(g_ren, 0, 103, 192, 255);
                SDL_RenderFillRect(g_ren, &r);
            }
            SDL_SetRenderDrawColor(g_ren, c.r, c.g, c.b, 255);
            int mid = y + h / 2;
            if (it->checked) { static const int tick[] = { 9, 0, 12, 3, 18, -4 }; menu_lines(tick, 3, x, mid - s); }
            if (it->sub) { static const int arrow[] = { 0, -4, 4, 0, 0, 4 }; menu_lines(arrow, 3, x + g_menu[l].w - 16 * s, mid - s); }
            menu_text(it->label, x + 26 * s, y + (h - fh) / 2, c);
            if (it->hint) menu_text(it->hint, x + g_menu[l].w - 26 * s - menu_text_w(it->hint), y + (h - fh) / 2, c);
            y += h;
        }
    }
}

#ifndef __EMSCRIPTEN__
int hle_screen_menu_open(void) { return g_menu_depth > 0; }
#endif

/* The size of the display the window is on (the first, before it opens):
 * SDL's desktop mode, in points, so a Retina Mac's logical size. */
int hle_screen_desktop(int *w, int *h) {
    SDL_DisplayMode m;
    int i = g_win ? SDL_GetWindowDisplayIndex(g_win) : 0;
    if (!SDL_WasInit(SDL_INIT_VIDEO) || SDL_GetDesktopDisplayMode(i < 0 ? 0 : i, &m) != 0) return 0;
    *w = m.w, *h = m.h;
    return 1;
}
#ifdef __EMSCRIPTEN__
/* In a browser the page draws the menu (index.html's ra2PopupMenu), as HTML
 * at the mouse: SDL's own, drawn with its software renderer, took longer
 * than a frame to show, and the game then never went idle to read a key.
 * The items go over as JSON; the page writes the choice (0: none yet, -1:
 * closed) into g_web_choice, and the pump calls chosen() on this thread. */
static volatile int g_web_choice;
static void (*g_web_chosen)(int id);
static char g_web_menu_json[16384];
static size_t json_item(char *out, size_t n, const hle_menu_item_t *it) {
    size_t k = 0;
    if (!it->label) return (size_t)snprintf(out, n, "null");
    k += (size_t)snprintf(out + k, n - k, "{\"label\":\"");
    for (const char *p = it->label; *p && k + 8 < n; p++) {
        if (*p == '"' || *p == '\\') out[k++] = '\\';
        out[k++] = *p;
    }
    k += (size_t)snprintf(out + k, n - k, "\",\"hint\":\"%s\",\"id\":%d,\"checked\":%d", it->hint ? it->hint : "", it->id, it->checked ? 1 : 0);
    if (it->sub && it->nsub > 0) {
        k += (size_t)snprintf(out + k, n - k, ",\"sub\":[");
        for (int i = 0; i < it->nsub && k + 64 < n; i++) {
            if (i) out[k++] = ',';
            k += json_item(out + k, n - k, &it->sub[i]);
        }
        k += (size_t)snprintf(out + k, n - k, "]");
    }
    k += (size_t)snprintf(out + k, n - k, "}");
    return k;
}
void hle_screen_menu(const hle_menu_item_t *items, int n, void (*chosen)(int id)) {
    if (!items || n <= 0) return;
    size_t k = 0;
    g_web_menu_json[k++] = '[';
    for (int i = 0; i < n && k + 64 < sizeof g_web_menu_json; i++) {
        if (i) g_web_menu_json[k++] = ',';
        k += json_item(g_web_menu_json + k, sizeof g_web_menu_json - k, &items[i]);
    }
    g_web_menu_json[k++] = ']';
    g_web_menu_json[k] = 0;
    g_web_choice = 0, g_web_chosen = chosen;
    MAIN_THREAD_ASYNC_EM_ASM({ if (Module['ra2PopupMenu']) Module['ra2PopupMenu'](UTF8ToString($0), $1); else HEAP32[$1 >> 2] = -1; },
                             g_web_menu_json, &g_web_choice);
}
int hle_screen_menu_open(void) { return g_web_chosen != NULL; }
static void web_menu_poll(void) {
    if (!g_web_chosen || !g_web_choice) return;
    int id = g_web_choice;
    void (*cb)(int) = g_web_chosen;
    g_web_choice = 0, g_web_chosen = NULL;
    if (id > 0) cb(id);
}
#endif
#ifndef __EMSCRIPTEN__
void hle_screen_menu(const hle_menu_item_t *items, int n, void (*chosen)(int id)) {
    int pw, ph, ww, wh, mx, my;
    if (!g_ren || !items || n <= 0) return;
    SDL_GetRendererOutputSize(g_ren, &pw, &ph);
    SDL_GetWindowSize(g_win, &ww, &wh);
    int scale = ww > 0 && pw >= 2 * ww ? 2 : 1;          /* ponytail: 1x or 2x; a fractional HiDPI scale gets 1x */
    if (!g_menu_font || scale != g_menu_scale) {
        const char *path = TTF_WasInit() || TTF_Init() == 0 ? hle_font_file("MS Sans Serif", 0, 0) : NULL;
        if (g_menu_font) TTF_CloseFont(g_menu_font);
        g_menu_font = path ? TTF_OpenFont(path, 16 * scale) : NULL;
        g_menu_scale = scale;
        if (!g_menu_font) { fprintf(stderr, "[screen] no font for the menu: install fonts-liberation\n"); return; }
    }
    SDL_GetMouseState(&mx, &my);
    if (ww > 0 && wh > 0) mx = mx * pw / ww, my = my * ph / wh;
    g_menu[0].items = items, g_menu[0].n = n;
    menu_place(0, mx, my);
    g_menu_depth = 1, g_menu_chosen = chosen, g_menu_eat_up = 0;
    menu_dirty();
}
#endif

/* A rectangle of the renderer's pixels (g_dst) in the window's points, which
 * mouse calls take: they differ on a HiDPI display. */
static SDL_Rect to_points(SDL_Rect r) {
    int pw, ph, ww, wh;
    SDL_GetRendererOutputSize(g_ren, &pw, &ph);
    SDL_GetWindowSize(g_win, &ww, &wh);
    if (pw <= 0 || ph <= 0) return r;
    int x0 = (int)(((long long)r.x * ww + pw - 1) / pw), y0 = (int)(((long long)r.y * wh + ph - 1) / ph);
    int x1 = (int)((long long)(r.x + r.w) * ww / pw), y1 = (int)((long long)(r.y + r.h) * wh / ph);
    return (SDL_Rect){ x0, y0, x1 - x0, y1 - y0 };
}

/* The mouse is held inside the picture while the window has focus, as a
 * full-screen DirectDraw game's is held on the screen on Windows. The game
 * draws its own cursor, from its messages or DirectInput, and those stop at
 * the window's edge; the desktop's pointer would go on past it, and a click
 * there would land on another window. It is let go when the window loses
 * focus, while the popup menu is open, or on Ctrl+Cmd (Ctrl+Win, Ctrl+Super);
 * a click in the window takes it back. A host turns it off with
 * hle_screen_confine. */
#if defined(__APPLE__)
#define RELEASE_KEYS "Ctrl+Cmd"
#elif defined(_WIN32)
#define RELEASE_KEYS "Ctrl+Win"
#else
#define RELEASE_KEYS "Ctrl+Super"
#endif
static int g_confine = 1, g_released, g_regrab_up;
void hle_screen_confine(int on) { g_confine = on != 0; }
/* A game holding the mouse for its movement alone (dinput.c): while the
 * mouse is held, the window gives that (SDL's relative mode), so the game's
 * cursor goes on where the desktop's pointer would stop at the edge. */
static int g_want_rel, g_rel;
static double g_rel_fx, g_rel_fy;                          /* game pixels not yet whole */
static void want_relative(int on) { g_want_rel = on; }
int hle_screen_relative(void) { return g_rel; }
static void warp(int x, int y);
static void warp_to_cursor(void) { int x, y; hle_input_position(&x, &y); warp(x, y); }
static void confine_update(void) {
#if !defined(__EMSCRIPTEN__) && SDL_VERSION_ATLEAST(2, 0, 18)
    static int held;
    static SDL_Rect at;
    if (!g_win || !g_ren) return;
    int want = g_confine && !g_released && !g_menu_depth && g_dst.w > 0 && g_dst.h > 0
               && (SDL_GetWindowFlags(g_win) & SDL_WINDOW_INPUT_FOCUS);
    SDL_Rect r = want ? to_points(g_dst) : (SDL_Rect){ 0, 0, 0, 0 };
    int rel = want && g_want_rel;
    if (rel != g_rel) {
        SDL_SetRelativeMouseMode(rel ? SDL_TRUE : SDL_FALSE);
        g_rel = rel, g_rel_fx = g_rel_fy = 0;
        if (!rel && want) warp_to_cursor();              /* the desktop's pointer where the game's cursor is */
        fprintf(stderr, "[screen] mouse %s\n", rel ? "relative: the game has its movement" : "absolute");
    }
    if (want == held && (!want || !memcmp(&r, &at, sizeof r))) return;
    SDL_SetWindowMouseRect(g_win, want ? &r : NULL);
    SDL_SetWindowMouseGrab(g_win, want ? SDL_TRUE : SDL_FALSE);
    if (want) fprintf(stderr, "[screen] mouse held in the picture: %dx%d at %d,%d\n", r.w, r.h, r.x, r.y);
    else fprintf(stderr, "[screen] mouse let go\n");
    held = want, at = r;
#endif
}

#ifdef __EMSCRIPTEN__
#include <emscripten/threading.h>
#endif
int g_input_trace;                                         /* a host's --inputtrace */
/* Diagnostic input is queued as ordinary SDL key events and processed by
 * the unchanged SDL -> Win32/DirectInput path. No guest state is patched. */
#include "input_queue96.h"
static void replay88(void) {
 static int loaded;static unsigned count,next;static uint32_t start;
 static struct { unsigned ms,scan,down; } events[256];
 if(!loaded){loaded=1;start=SDL_GetTicks();const char *path=getenv("DONALD_INPUT_FILE");
  if(path){FILE *f=fopen(path,"r");if(!f)hle_fatal("Cannot open input script %s",path);
   unsigned ms,scan,down;int r;
   while((r=fscanf(f,"%u %u %u",&ms,&scan,&down))==3){
    if(count==256||scan>=SDL_NUM_SCANCODES||down>1||(count&&ms<events[count-1].ms))hle_fatal("Invalid SDL input script");
    events[count].ms=ms;events[count].scan=scan;events[count++].down=down;
   }
   if(r!=EOF)hle_fatal("Invalid SDL input script syntax");fclose(f);
  }
 }
 unsigned now=SDL_GetTicks()-start;
 while(next<count&&events[next].ms<=now){SDL_Event e={0};
  e.type=events[next].down?SDL_KEYDOWN:SDL_KEYUP;e.key.type=e.type;
  e.key.state=events[next].down?SDL_PRESSED:SDL_RELEASED;e.key.windowID=SDL_GetWindowID(g_win);
  e.key.keysym.scancode=(SDL_Scancode)events[next].scan;e.key.keysym.sym=SDL_GetKeyFromScancode(e.key.keysym.scancode);
  if(!input_queue96_push(&e))hle_fatal("Diagnostic input queue full");
  fprintf(stderr,"[INPUT88] elapsed=%u scheduled=%u scancode=%u down=%u\n",now,events[next].ms,events[next].scan,events[next].down);++next;
 }
}

/* Local test control transports only SDL key events, never game state. */
static void live_input93(void){
 static int ready,fd=-1;static char line[64];static size_t used;static unsigned logged;
 if(!ready){ready=1;const char *path=getenv("DONALD_INPUT_FIFO");if(path){
   #ifdef _WIN32
   fd=dpc_input_open(path);if(fd<0)hle_fatal("Invalid diagnostic input named pipe");
   #else
   fd=open(path,O_RDWR|O_NONBLOCK|O_CLOEXEC|O_NOFOLLOW);struct stat st;
   if(fd<0||fstat(fd,&st)||!S_ISFIFO(st.st_mode))hle_fatal("Invalid diagnostic input FIFO");
   #endif
 }}
 if(fd<0)return;
 char bytes[256];ssize_t n;
 #ifdef _WIN32
 while((n=dpc_input_read(fd,bytes,sizeof bytes))>0)
 #else
 while((n=read(fd,bytes,sizeof bytes))>0)
 #endif
for(ssize_t i=0;i<n;++i){
  if(bytes[i]=='\n'){
   line[used]=0;unsigned scan,down;char extra;
   if(sscanf(line,"%u %u %c",&scan,&down,&extra)!=2||scan>=SDL_NUM_SCANCODES||down>1)hle_fatal("Invalid input FIFO key event");
   SDL_Event e={0};e.type=down?SDL_KEYDOWN:SDL_KEYUP;e.key.type=e.type;e.key.state=down?SDL_PRESSED:SDL_RELEASED;
   e.key.windowID=SDL_GetWindowID(g_win);e.key.keysym.scancode=(SDL_Scancode)scan;e.key.keysym.sym=SDL_GetKeyFromScancode((SDL_Scancode)scan);
   if(!input_queue96_push(&e))hle_fatal("Diagnostic input queue full");
   if(logged++<512)fprintf(stderr,"[INPUT93] t=%u scancode=%u down=%u\n",SDL_GetTicks(),scan,down);
   used=0;
  }else {if(used+1>=sizeof line)hle_fatal("Input FIFO line too long");line[used++]=bytes[i];}
 }
 if(n<0&&errno!=EAGAIN&&errno!=EINTR)hle_fatal("Input FIFO read error");
}

/* 113B: SDL controller input -> existing Win32 keyboard HLE. */
#define PAD113_MAX 16
struct pad113_device { SDL_JoystickID id; SDL_GameController *gc; SDL_Joystick *joy; int x,y,profile; Uint32 until[SDL_NUM_SCANCODES]; };
static struct pad113_device p113_dev[PAD113_MAX];
static unsigned char p113_key[SDL_NUM_SCANCODES],p113_pad[SDL_NUM_SCANCODES],p113_menu[SDL_NUM_SCANCODES];
static int p113_initialized,p113_enabled,p113_rescan=1;
static Uint32 p113_last;
static int p113_raw[6]={0,1,2,3,8,9}; /* physical 1,2 jump; 3,4 attack; Select,Start */
static const SDL_Scancode p113_actions[6]={SDL_SCANCODE_B,SDL_SCANCODE_B,SDL_SCANCODE_V,SDL_SCANCODE_V,SDL_SCANCODE_ESCAPE,SDL_SCANCODE_RETURN};
static int p113_force_raw,p113_background;
static int p113_active(void){
 if(!g_win)return 0;
 Uint32 f=SDL_GetWindowFlags(g_win);
 return !(f&(SDL_WINDOW_HIDDEN|SDL_WINDOW_MINIMIZED)) && (p113_background||(f&SDL_WINDOW_INPUT_FOCUS)||SDL_GetKeyboardFocus()==g_win);
}
static int p113_contains(const char *s,const char *word){
 if(!s)return 0;size_t n=strlen(word);
 for(;*s;s++){size_t k=0;while(k<n&&s[k]&&SDL_tolower((unsigned char)s[k])==SDL_tolower((unsigned char)word[k]))k++;if(k==n)return 1;}return 0;
}
static int p113_raw_mode(const char *name){return p113_force_raw||p113_contains(name,"microtek")||p113_contains(name,"micro tek")||p113_contains(name,"usb joystick")||p113_contains(name,"usb gamepad")||p113_contains(name,"generic usb");}
static int p113_mapped_action(int button){
 switch(button){
 case SDL_CONTROLLER_BUTTON_A:case SDL_CONTROLLER_BUTTON_B:return SDL_SCANCODE_B;
 case SDL_CONTROLLER_BUTTON_X:case SDL_CONTROLLER_BUTTON_Y:return SDL_SCANCODE_V;
 case SDL_CONTROLLER_BUTTON_START:return SDL_SCANCODE_RETURN;
 case SDL_CONTROLLER_BUTTON_BACK:return SDL_SCANCODE_ESCAPE;
 case SDL_CONTROLLER_BUTTON_DPAD_UP:return SDL_SCANCODE_UP;
 case SDL_CONTROLLER_BUTTON_DPAD_DOWN:return SDL_SCANCODE_DOWN;
 case SDL_CONTROLLER_BUTTON_DPAD_LEFT:return SDL_SCANCODE_LEFT;
 case SDL_CONTROLLER_BUTTON_DPAD_RIGHT:return SDL_SCANCODE_RIGHT;
 default:return 0;
 }
}
static void p113_latch(struct pad113_device *d,int s,Uint32 now){if(s>0&&s<SDL_NUM_SCANCODES)d->until[s]=now+50;}
static int p113_latched(Uint32 until,Uint32 now){return until!=0&&(Sint32)(until-now)>0;}

static int p113_managed(SDL_Scancode s){
 return s==SDL_SCANCODE_UP||s==SDL_SCANCODE_DOWN||s==SDL_SCANCODE_LEFT||s==SDL_SCANCODE_RIGHT||s==SDL_SCANCODE_B||s==SDL_SCANCODE_V||s==SDL_SCANCODE_ESCAPE||s==SDL_SCANCODE_RETURN;
}
extern int region114_nav(int,int);
static void p113_emit(SDL_Scancode s,int down){if(region114_nav(s,down))return;int vk=vk_of(s);if(vk){hle_input_key(down,(uint32_t)vk,scan_of(s));}}
static void c113_config_init(void);
static void c113_attach(struct pad113_device *,const char *);
static int c113_keyboard(SDL_Scancode,int);
static int c113_pad_buttons(struct pad113_device *,unsigned char *);
static int c113_pad_latch(struct pad113_device *,int,int,Uint32);
static int c113_axis(struct pad113_device *,int,int);
static int c113_pad_route(unsigned char *);
static int e113_auto(struct pad113_device *,int);
static int c113_event(const SDL_Event *);
static void p113_keyboard(SDL_Scancode s,int down){
 if(c113_keyboard(s,down))return;
 if(!p113_enabled||!p113_managed(s)){p113_emit(s,down);return;}
 p113_key[s]=!!down;
 /* Preserve keyboard repeats except when the pad owns the same key. */
 if(!p113_pad[s])p113_emit(s,down);
}
static void p113_apply(const unsigned char *next){
 for(int s=0;s<SDL_NUM_SCANCODES;s++)if(p113_pad[s]!=next[s]){
  p113_pad[s]=next[s];if(!p113_key[s])p113_emit((SDL_Scancode)s,next[s]);
  fprintf(stderr,"[113B] PAD_KEY %s %s\n",SDL_GetScancodeName((SDL_Scancode)s),next[s]?"DOWN":"UP");
 }
}
static void p113_release(void){
 unsigned char zero[SDL_NUM_SCANCODES]={0};p113_apply(zero);memset(p113_menu,0,sizeof p113_menu);
 for(int i=0;i<PAD113_MAX;i++){p113_dev[i].x=p113_dev[i].y=0;memset(p113_dev[i].until,0,sizeof p113_dev[i].until);}
}
static void p113_focus_lost(void){
 p113_release();for(int s=0;s<SDL_NUM_SCANCODES;s++)if(p113_key[s]){p113_key[s]=0;p113_emit((SDL_Scancode)s,0);}
}
static void p113_close(int i){
 struct pad113_device *d=&p113_dev[i];if(!d->joy)return;
 fprintf(stderr,"[113B] DETACHED id=%d\n",(int)d->id);
 if(d->gc)SDL_GameControllerClose(d->gc);else SDL_JoystickClose(d->joy);
 memset(d,0,sizeof *d);
}
static void p113_shutdown(void){for(int i=0;i<PAD113_MAX;i++)p113_close(i);}
static void p113_init(void){
 if(p113_initialized)return;p113_initialized=1;
 const char *enable=getenv("DONALD_113B");if(enable&&!strcmp(enable,"0"))return;
 const char *raw=getenv("DONALD_PAD_RAW"),*bg=getenv("DONALD_PAD_BACKGROUND");
 p113_force_raw=raw&&!strcmp(raw,"1");p113_background=bg&&!strcmp(bg,"1");
 SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS,"1");
 if(SDL_InitSubSystem(SDL_INIT_GAMECONTROLLER|SDL_INIT_JOYSTICK)!=0){fprintf(stderr,"[113B] SDL init failed: %s\n",SDL_GetError());return;}
 p113_enabled=1;atexit(p113_shutdown);
 const char *db=getenv("DONALD_PAD_DB");if(db&&*db){int n=SDL_GameControllerAddMappingsFromFile(db);fprintf(stderr,"[113B] mapping database %s result=%d\n",db,n);}
 const char *names[]={"DONALD_RAW_JUMP1","DONALD_RAW_JUMP2","DONALD_RAW_ATTACK1","DONALD_RAW_ATTACK2","DONALD_RAW_SELECT","DONALD_RAW_START"};
 for(int i=0;i<6;i++){const char *v=getenv(names[i]);if(v&&*v){char *end;long n=strtol(v,&end,10);if(!*end&&n>=-1&&n<=255)p113_raw[i]=(int)n;}}
 c113_config_init();
 SDL_JoystickEventState(SDL_ENABLE);SDL_GameControllerEventState(SDL_ENABLE);
 fprintf(stderr,"[113B] READY raw jump=%d,%d attack=%d,%d select=%d start=%d force_raw=%d background=%d\n",p113_raw[0],p113_raw[1],p113_raw[2],p113_raw[3],p113_raw[4],p113_raw[5],p113_force_raw,p113_background);
}
static void p113_scan(void){
 for(int i=0;i<PAD113_MAX;i++)if(p113_dev[i].joy&&!SDL_JoystickGetAttached(p113_dev[i].joy))p113_close(i);
 int n=SDL_NumJoysticks();
 for(int j=0;j<n;j++){
  SDL_JoystickID id=SDL_JoystickGetDeviceInstanceID(j);if(id<0)continue;
  int slot=-1,found=0;for(int i=0;i<PAD113_MAX;i++){if(p113_dev[i].joy&&p113_dev[i].id==id)found=1;else if(!p113_dev[i].joy&&slot<0)slot=i;}
  if(found||slot<0)continue;
  struct pad113_device *d=&p113_dev[slot];
  if(SDL_IsGameController(j)&&!p113_raw_mode(SDL_JoystickNameForIndex(j)))d->gc=SDL_GameControllerOpen(j);
  d->joy=d->gc?SDL_GameControllerGetJoystick(d->gc):SDL_JoystickOpen(j);
  if(!d->joy){if(d->gc)SDL_GameControllerClose(d->gc);memset(d,0,sizeof *d);continue;}
  d->id=SDL_JoystickInstanceID(d->joy);if(d->id<0){p113_close(slot);continue;}
  char guid[33];SDL_JoystickGetGUIDString(SDL_JoystickGetGUID(d->joy),guid,sizeof guid);
  const char *name=SDL_JoystickName(d->joy);
  c113_attach(d,guid);
  fprintf(stderr,"[113B] ATTACHED id=%d mode=%s name=%s guid=%s axes=%d buttons=%d hats=%d\n",(int)d->id,d->gc?"mapped":"raw",name?name:"?",guid,SDL_JoystickNumAxes(d->joy),SDL_JoystickNumButtons(d->joy),SDL_JoystickNumHats(d->joy));
 }
}
/* Axis hysteresis: 43% to press, 29% to release. Digital game directions. */
static int p113_axis(int v,int old){if(v>=14000)return 1;if(v<=-14000)return -1;if(old==1&&v>9500)return 1;if(old==-1&&v< -9500)return -1;return 0;}
static int p113_rawbutton(SDL_Joystick *j,int i){return i>=0&&i<SDL_JoystickNumButtons(j)&&SDL_JoystickGetButton(j,i);}
static void p113_event(const SDL_Event *e){
 if(!p113_enabled)return;
 if(e->type==SDL_JOYDEVICEADDED||e->type==SDL_JOYDEVICEREMOVED||e->type==SDL_CONTROLLERDEVICEADDED||e->type==SDL_CONTROLLERDEVICEREMOVED||e->type==SDL_CONTROLLERDEVICEREMAPPED){p113_rescan=1;return;}
 if(e->type==SDL_WINDOWEVENT&&e->window.event==SDL_WINDOWEVENT_FOCUS_LOST){if(!p113_background)p113_focus_lost();else{for(int s=0;s<SDL_NUM_SCANCODES;s++)if(p113_key[s]){p113_key[s]=0;if(!p113_pad[s])p113_emit((SDL_Scancode)s,0);}}return;}
 int raw=e->type==SDL_JOYBUTTONDOWN||e->type==SDL_JOYBUTTONUP;
 int mapped=e->type==SDL_CONTROLLERBUTTONDOWN||e->type==SDL_CONTROLLERBUTTONUP;
 if(!raw&&!mapped)return;
 SDL_JoystickID id=raw?e->jbutton.which:e->cbutton.which;
 int button=raw?e->jbutton.button:e->cbutton.button;
 int down=e->type==SDL_JOYBUTTONDOWN||e->type==SDL_CONTROLLERBUTTONDOWN;
 if(raw)fprintf(stderr,"[113B] RAW_BUTTON id=%d button=%d down=%d\n",(int)id,button,down);
 if(!down||!p113_active())return;
 Uint32 now=SDL_GetTicks();
 for(int i=0;i<PAD113_MAX;i++){
  struct pad113_device *d=&p113_dev[i];if(!d->joy||d->id!=id)continue;
  if(c113_pad_latch(d,raw,button,now))continue;
  if(raw&&!d->gc){for(int k=0;k<6;k++)if(p113_raw[k]==button)p113_latch(d,p113_actions[k],now);}
  if(mapped&&d->gc)p113_latch(d,p113_mapped_action(button),now);
 }
}
static void p113_poll(void){
 if(!p113_enabled)return;
 Uint32 now=SDL_GetTicks();if(p113_rescan||now-p113_last>=750){p113_rescan=0;p113_last=now;p113_scan();}
 unsigned char next[SDL_NUM_SCANCODES]={0};
 SDL_JoystickUpdate();
 SDL_GameControllerUpdate();
 static int was_active=-1;int active=p113_active();
 if(active!=was_active){fprintf(stderr,"[113B] INPUT_ACTIVE=%d flags=%08x\n",active,(unsigned)SDL_GetWindowFlags(g_win));was_active=active;}
 if(!active){p113_release();return;}
 for(int i=0;i<PAD113_MAX;i++){
  struct pad113_device *d=&p113_dev[i];if(!d->joy)continue;
  if(!SDL_JoystickGetAttached(d->joy)){p113_close(i);continue;}
  int l=0,r=0,u=0,b=0,x=0,y=0;
  if(d->gc){
   SDL_GameController *c=d->gc;
   x=SDL_GameControllerGetAxis(c,SDL_CONTROLLER_AXIS_LEFTX);y=SDL_GameControllerGetAxis(c,SDL_CONTROLLER_AXIS_LEFTY);
   l=SDL_GameControllerGetButton(c,SDL_CONTROLLER_BUTTON_DPAD_LEFT);r=SDL_GameControllerGetButton(c,SDL_CONTROLLER_BUTTON_DPAD_RIGHT);
   u=SDL_GameControllerGetButton(c,SDL_CONTROLLER_BUTTON_DPAD_UP);b=SDL_GameControllerGetButton(c,SDL_CONTROLLER_BUTTON_DPAD_DOWN);
   if(!c113_pad_buttons(d,next)){
   next[SDL_SCANCODE_B]|=SDL_GameControllerGetButton(c,SDL_CONTROLLER_BUTTON_A)||SDL_GameControllerGetButton(c,SDL_CONTROLLER_BUTTON_B);
   next[SDL_SCANCODE_V]|=SDL_GameControllerGetButton(c,SDL_CONTROLLER_BUTTON_X)||SDL_GameControllerGetButton(c,SDL_CONTROLLER_BUTTON_Y);
   next[SDL_SCANCODE_RETURN]|=SDL_GameControllerGetButton(c,SDL_CONTROLLER_BUTTON_START);
   next[SDL_SCANCODE_ESCAPE]|=SDL_GameControllerGetButton(c,SDL_CONTROLLER_BUTTON_BACK);
   }
  }else{
   if(SDL_JoystickNumAxes(d->joy)>=2){x=SDL_JoystickGetAxis(d->joy,0);y=SDL_JoystickGetAxis(d->joy,1);}
   for(int h=0;h<SDL_JoystickNumHats(d->joy);h++){Uint8 v=SDL_JoystickGetHat(d->joy,h);l|=!!(v&SDL_HAT_LEFT);r|=!!(v&SDL_HAT_RIGHT);u|=!!(v&SDL_HAT_UP);b|=!!(v&SDL_HAT_DOWN);}
   if(!c113_pad_buttons(d,next))for(int k=0;k<6;k++)next[p113_actions[k]]|=p113_rawbutton(d->joy,p113_raw[k]);
  }
  if(d->gc)for(int h=0;h<SDL_JoystickNumHats(d->joy);h++){Uint8 v=SDL_JoystickGetHat(d->joy,h);l|=!!(v&SDL_HAT_LEFT);r|=!!(v&SDL_HAT_RIGHT);u|=!!(v&SDL_HAT_UP);b|=!!(v&SDL_HAT_DOWN);}
  for(int s=0;s<SDL_NUM_SCANCODES;s++)if(d->until[s]){if(p113_latched(d->until[s],now))next[s]=1;else d->until[s]=0;}
  d->x=c113_axis(d,x,d->x);d->y=c113_axis(d,y,d->y);
  next[SDL_SCANCODE_LEFT]|=e113_auto(d,2)&&(l||d->x<0);next[SDL_SCANCODE_RIGHT]|=e113_auto(d,3)&&(r||d->x>0);
  next[SDL_SCANCODE_UP]|=e113_auto(d,0)&&(u||d->y<0);next[SDL_SCANCODE_DOWN]|=e113_auto(d,1)&&(b||d->y>0);
 }
 if(c113_pad_route(next)){unsigned char zero[SDL_NUM_SCANCODES]={0};p113_apply(zero);return;}
 /* Host-native popup is separate from Donald's own game menus. */
 if(g_menu_depth){
  unsigned char zero[SDL_NUM_SCANCODES]={0};p113_apply(zero);
  for(int s=0;s<SDL_NUM_SCANCODES;s++)if(next[s]&&!p113_menu[s]&&g_menu_depth)menu_key(s==SDL_SCANCODE_B?SDL_SCANCODE_RETURN:s==SDL_SCANCODE_V?SDL_SCANCODE_ESCAPE:(SDL_Scancode)s);
  memcpy(p113_menu,next,sizeof next);
 }else{for(int s=0;s<SDL_NUM_SCANCODES;s++){if(!next[s])p113_menu[s]=0;if(p113_menu[s])next[s]=0;}p113_apply(next);}
}

#include "controls113c.inc"
extern void donald_fmv104b2_service(void);
void hle_screen_pump(void) {
    if (g_win && !pthread_equal(pthread_self(), g_video_thread)) {
        static unsigned skipped;
        unsigned n = __atomic_add_fetch(&skipped, 1, __ATOMIC_RELAXED);
        if (n <= 8 || n % 1024 == 0) fprintf(stderr,"[F4OWNER] pump skipped caller=%lu owner=%lu n=%u\n", (unsigned long)pthread_self(), (unsigned long)g_video_thread,n);
        if (hle_screen_poll_hook) hle_screen_poll_hook();
        return;
    }
    if (g_ren && pthread_equal(pthread_self(),g_video_thread)) donald_fmv104b2_service();
    if(g_win)live_input93();
    if(g_win)replay88();
#ifdef __EMSCRIPTEN__
    /* the browser's main thread queues this thread's input callbacks */
    emscripten_current_thread_process_queued_calls();
    web_menu_poll();
#endif
    SDL_Event e;
    if (g_win) { p113_init(); if(p113_enabled&&p113_rescan){p113_rescan=0;p113_scan();p113_last=SDL_GetTicks();} update_cursor(); }
    while (g_win && (SDL_PollEvent(&e) || input_queue96_pop(&e))) {
#ifdef __EMSCRIPTEN__
        if (getenv("RA2_INPUT_TRACE") || g_input_trace) {
            if (e.type == SDL_KEYDOWN || e.type == SDL_KEYUP) fprintf(stderr, "[input] key %s scancode %d repeat %d\n", e.type == SDL_KEYDOWN ? "down" : "up", e.key.keysym.scancode, e.key.repeat);
            else if (e.type == SDL_MOUSEBUTTONDOWN || e.type == SDL_MOUSEBUTTONUP) fprintf(stderr, "[input] button %d %s at %d,%d\n", e.button.button, e.type == SDL_MOUSEBUTTONDOWN ? "down" : "up", e.button.x, e.button.y);
        }
#endif
        p113_event(&e);
        if(c113_event(&e))continue;
        if (g_menu_depth && menu_event(&e)) continue;
        if (g_menu_eat_up && e.type == SDL_MOUSEBUTTONUP) { g_menu_eat_up = 0; continue; }
        switch (e.type) {
        case SDL_QUIT: {
            uint32_t h = hle_first_hwnd();
            if (h) hle_post_message(h, WM_CLOSE, 0, 0); else hle_exit(0);
            break;
        }
        case SDL_KEYDOWN: case SDL_KEYUP: {
            static unsigned keylogs90;
            if(keylogs90++<256)fprintf(stderr,"[INPUT90] SDL t=%u scancode=%d down=%d repeat=%d mod=%04X\n",SDL_GetTicks(),e.key.keysym.scancode,e.type==SDL_KEYDOWN,e.key.repeat,e.key.keysym.mod);
            SDL_Scancode sc = e.key.keysym.scancode;
            /* a key the host keeps for itself (a mod switch): the game never sees it */
            extern int autosave121h_key(int,int);
            if(autosave121h_key((int)sc,e.type==SDL_KEYDOWN)) break;
            if (hle_screen_key_hook && hle_screen_key_hook((int)sc, e.type == SDL_KEYDOWN)) break;
            /* Ctrl+Cmd (Ctrl+Win, Ctrl+Super), as a virtual machine's: let the mouse go */
            if (e.type == SDL_KEYDOWN && (e.key.keysym.mod & KMOD_CTRL) && (e.key.keysym.mod & KMOD_GUI)
                && (sc == SDL_SCANCODE_LCTRL || sc == SDL_SCANCODE_RCTRL || sc == SDL_SCANCODE_LGUI || sc == SDL_SCANCODE_RGUI)) {
                if (!g_released) fprintf(stderr, "[screen] mouse let go (" RELEASE_KEYS "); click the window to hold it again\n");
                g_released = 1;
                break;
            }
            /* the presenter's keys, the Windows build's: they do not reach the game */
            if ((sc == SDL_SCANCODE_RETURN && (e.key.keysym.mod & KMOD_ALT)) || sc == SDL_SCANCODE_F11) {
                if (e.type == SDL_KEYDOWN && !e.key.repeat) set_fullscreen(!g_fullscreen);
                break;
            }
            if (sc == SDL_SCANCODE_F12) {
                if (e.type == SDL_KEYDOWN) {
                    g_mode = (g_mode + 1) % 5;
                    fprintf(stderr, "[screen] scaling: %s\n", k_modes[g_mode]);
                    settings_changed();
                }
                break;
            }
            p113_keyboard(sc,e.type == SDL_KEYDOWN);
            break;
        }
        case SDL_MOUSEMOTION: {
            if (g_rel) {                                 /* movement alone, in game pixels as the picture shows them */
                SDL_Rect pd = to_points(g_dst);
                int w = g_src_w, h = g_src_h, bpp;
                if (w <= 0 || h <= 0) hle_dd_mode(&w, &h, &bpp);
                if (pd.w <= 0 || pd.h <= 0) break;
                g_rel_fx += (double)e.motion.xrel * w / pd.w, g_rel_fy += (double)e.motion.yrel * h / pd.h;
                int dx = (int)g_rel_fx, dy = (int)g_rel_fy;
                g_rel_fx -= dx, g_rel_fy -= dy;
                if (dx || dy) hle_input_motion(dx, dy);
                break;
            }
            int gx, gy;
            to_game(e.motion.x, e.motion.y, &gx, &gy);
            hle_input_mouse(WM_MOUSEMOVE, gx, gy);
            break;
        }
        case SDL_MOUSEBUTTONDOWN: case SDL_MOUSEBUTTONUP: {
            if (g_released && g_confine && e.type == SDL_MOUSEBUTTONDOWN) {   /* the click that takes the mouse back */
                g_released = 0, g_regrab_up = 1;
                break;
            }
            if (g_regrab_up && e.type == SDL_MOUSEBUTTONUP) { g_regrab_up = 0; break; }
            int gx, gy, down = e.type == SDL_MOUSEBUTTONDOWN;
            if (g_rel) hle_input_position(&gx, &gy);       /* where the movement has put the cursor */
            else to_game(e.button.x, e.button.y, &gx, &gy);
            uint32_t m = e.button.button == SDL_BUTTON_RIGHT ? (down ? WM_RBUTTONDOWN : WM_RBUTTONUP)
                       : e.button.button == SDL_BUTTON_MIDDLE ? (down ? WM_MBUTTONDOWN : WM_MBUTTONUP)
                       : (down ? WM_LBUTTONDOWN : WM_LBUTTONUP);
            hle_input_mouse(m, gx, gy);
            break;
        }
        case SDL_MOUSEWHEEL: {                           /* a notch is 120, as Windows counts it */
            int y = e.wheel.direction == SDL_MOUSEWHEEL_FLIPPED ? -e.wheel.y : e.wheel.y;
            if (y) hle_input_wheel(y * 120);
            break;
        }
        case SDL_WINDOWEVENT:
            if (e.window.event == SDL_WINDOWEVENT_SIZE_CHANGED) g_menu_depth = 0;   /* placed for the old size */
            if (e.window.event == SDL_WINDOWEVENT_SIZE_CHANGED || e.window.event == SDL_WINDOWEVENT_EXPOSED) g_shown_seq = ~0u;
            break;
        default: break;
        }
    }
    if(g_win)p113_poll();
    if (hle_screen_poll_hook) hle_screen_poll_hook();
    present(0);
    confine_update();
}

static void present_gdi(void) { present(0); }

/* The guest moved the cursor (SetCursorPos): move the real one with it. */
static void warp(int x, int y) {
    if (g_win && !pthread_equal(pthread_self(), g_video_thread)) return;
    int w, h, bpp;
    hle_dd_mode(&w, &h, &bpp);
    if (!g_win || !g_ren || g_rel || g_dst.w <= 0 || w <= 0 || h <= 0) return;   /* relative: there is no pointer to move */
    SDL_Rect p = to_points((SDL_Rect){ g_dst.x + x * g_dst.w / w, g_dst.y + y * g_dst.h / h, 0, 0 });
    SDL_WarpMouseInWindow(g_win, p.x, p.y);
}

/* The game drew into the primary. On the window's thread, show it (present
 * keeps to 60 a second, except a flip, which is always shown), and keep the
 * window's own events moving: a load
 * that does not pump for seconds would otherwise look hung to the desktop
 * (macOS's spinning cursor). The events wait in SDL's queue for the pump. */
static void primary_changed(void) {
    static uint32_t last_events;
    if (!g_ren || !pthread_equal(pthread_self(), g_video_thread)) return;
    donald_fmv104b2_service();
    uint32_t now = hle_ticks_ms();
    int flip = hle_dd_flipping();
    if (!flip && now - g_last_present < 15) return;
    if (now - last_events >= 100) SDL_PumpEvents(), last_events = now;
    present(flip);
}

int hle_screen_open(const char *title, int fullscreen, int headless) {
    unsigned saved_fullscreen, reserved;
    if(d108_read("fullscreen108.cfg",&saved_fullscreen,&reserved) && saved_fullscreen<=1 && reserved==0) {
        fullscreen=(int)saved_fullscreen;
        fprintf(stderr,"[108C3] RESTORE fullscreen=%d\n",fullscreen);
    }
    g_headless = headless, g_fullscreen = fullscreen;
    hle_set_pump_hook(hle_screen_pump);
    hle_input_relative_hook = want_relative;
    hle_gdi_window_hook = present_gdi;                   /* a GDI game's blit shows, pumping or not (a loading bar) */
    if (headless) return 0;
    SDL_SetHint(SDL_HINT_NO_SIGNAL_HANDLERS, "1");      /* SIGINT and SIGTERM end the process: SDL would make them a close the game can refuse */
    SDL_SetHint(SDL_HINT_VIDEO_MAC_FULLSCREEN_SPACES, "1"); /* macOS: full screen in its own Space, as apps do */
    if (SDL_InitSubSystem(SDL_INIT_VIDEO) != 0) { fprintf(stderr, "[screen] SDL: %s\n", SDL_GetError()); return -1; }
    g_win = SDL_CreateWindow(title, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 1280, 960,
                             SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI | (fullscreen ? SDL_WINDOW_FULLSCREEN_DESKTOP : 0)
                             | (hle_screen_gl == 2 ? SDL_WINDOW_VULKAN : hle_screen_gl ? SDL_WINDOW_OPENGL : 0));
    if (!g_win) { fprintf(stderr, "[screen] window: %s\n", SDL_GetError()); return -1; }
    if (hle_screen_gl) {                                 /* the host's GL layer draws; no SDL renderer */
        SDL_ShowCursor(SDL_DISABLE);
        hle_cursor_hook = warp;
        g_video_thread = pthread_self();
        fprintf(stderr, "[screen] %s, %s window (the host draws), fullscreen F11\n", SDL_GetCurrentVideoDriver(),
                hle_screen_gl == 2 ? "Vulkan" : "OpenGL");
        return 0;
    }
#ifdef __EMSCRIPTEN__
    /* In a browser the game runs on a worker thread and the canvas belongs
     * to the page's: SDL's GL renderer would need the WebGL context made
     * current on this thread, which its EGL path (proxied to the page's
     * thread) does not do. The software renderer draws into the window's
     * framebuffer, which SDL hands to the canvas from the page's thread. */
    g_ren = SDL_CreateRenderer(g_win, -1, SDL_RENDERER_SOFTWARE);
#else
    g_ren = SDL_CreateRenderer(g_win, -1, SDL_RENDERER_PRESENTVSYNC);
    if (!g_ren) g_ren = SDL_CreateRenderer(g_win, -1, SDL_RENDERER_SOFTWARE);
#endif
    if (!g_ren) { fprintf(stderr, "[screen] renderer: %s\n", SDL_GetError()); return -1; }
    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "0");
    SDL_ShowCursor(SDL_DISABLE);                         /* the game draws its own */
    hle_cursor_hook = warp;
    SDL_RendererInfo ri;
    SDL_GetRendererInfo(g_ren, &ri);
    g_video_thread = pthread_self();
    a111_screen_probe(g_ren);
    hle_dd_primary_hook = primary_changed;
    fprintf(stderr, "[screen] %s, renderer %s, scaling %s (F12), fullscreen F11%s\n", SDL_GetCurrentVideoDriver(), ri.name,
            k_modes[g_mode], g_confine ? ", mouse held in the picture (" RELEASE_KEYS " lets go)" : "");
    return 0;
}

SDL_Renderer *donald_fmv104_renderer(void) {
    return g_ren && pthread_equal(pthread_self(),g_video_thread) ? g_ren : NULL;
}
void donald_fmv104_restore(void) {
    g_shown_seq=~0u; g_last_present=0;
}

void donald_fmv104b2_state(void) {
    fprintf(stderr,"[FMV104B2] SCREEN window=%p renderer=%p headless=%d gl=%d caller=%lu owner=%lu same=%d\n",
        (void*)g_win,(void*)g_ren,g_headless,hle_screen_gl,(unsigned long)pthread_self(),
        (unsigned long)g_video_thread,g_win ? pthread_equal(pthread_self(),g_video_thread) : 0);
}
