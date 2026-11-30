#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <SDL2/SDL.h>
#include <stdio.h>
#include "dpc_gl.h"
#include "dpc_gl_functions.inc"
void *dpc_gl_current_context(void){return wglGetCurrentContext();}
void *dpc_gl_current_drawable(void){return wglGetCurrentDC();}
int dpc_gl_make_current(void *dc,void *ctx){return wglMakeCurrent((HDC)dc,(HGLRC)ctx)!=0;}
static INIT_ONCE once=INIT_ONCE_STATIC_INIT;
static BOOL CALLBACK register_window(PINIT_ONCE o,PVOID p,PVOID *c){(void)o;(void)p;(void)c;WNDCLASSW w={0};w.style=CS_OWNDC;w.lpfnWndProc=DefWindowProcW;w.hInstance=GetModuleHandleW(NULL);w.lpszClassName=L"DonaldNativeOffscreenGL";return RegisterClassW(&w)!=0;}
int dpc_gl_create(void *share,void *share_dc,void **context,void **drawable,void **window){
 if(!InitOnceExecuteOnce(&once,register_window,NULL,NULL))return 0;
 HWND hwnd=CreateWindowW(L"DonaldNativeOffscreenGL",L"Donald raster context",WS_POPUP,0,0,64,64,NULL,NULL,GetModuleHandleW(NULL),NULL);if(!hwnd)return 0;
 HDC dc=GetDC(hwnd);PIXELFORMATDESCRIPTOR pf={sizeof pf,1,PFD_DRAW_TO_WINDOW|PFD_SUPPORT_OPENGL|PFD_DOUBLEBUFFER,PFD_TYPE_RGBA,32,0,0,0,0,0,0,8,0,0,0,0,0,24,8,0,PFD_MAIN_PLANE,0,0,0,0};
 int format=share_dc?GetPixelFormat(share_dc):ChoosePixelFormat(dc,&pf);if(share_dc)DescribePixelFormat(share_dc,format,sizeof pf,&pf);
 if(!format||!SetPixelFormat(dc,format,&pf)){ReleaseDC(hwnd,dc);DestroyWindow(hwnd);return 0;}
 HDC saved_dc=wglGetCurrentDC();HGLRC saved=wglGetCurrentContext(),bootstrap=wglCreateContext(dc),ctx=NULL;
 if(!bootstrap||!wglMakeCurrent(dc,bootstrap))goto failed;
 typedef HGLRC (WINAPI *create_t)(HDC,HGLRC,const int *);
 create_t create=(create_t)wglGetProcAddress("wglCreateContextAttribsARB");
 const int attrs[]={0x2091,3,0x2092,3,0x9126,1,0};
 if(create)ctx=create(dc,(HGLRC)share,attrs);
 if(!wglMakeCurrent(saved_dc,saved))goto failed;
 wglDeleteContext(bootstrap);bootstrap=NULL;
 if(!ctx)goto failed;
 *context=ctx;*drawable=dc;*window=hwnd;return 1;
failed:
 fprintf(stderr,"[Windows GL] context creation failed error=%lu\n",GetLastError());
 wglMakeCurrent(saved_dc,saved);if(bootstrap)wglDeleteContext(bootstrap);if(ctx)wglDeleteContext(ctx);ReleaseDC(hwnd,dc);DestroyWindow(hwnd);return 0;
}
void dpc_gl_destroy(void *ctx,void *dc,void *window){if(ctx)wglDeleteContext(ctx);if(dc&&window)ReleaseDC(window,dc);if(window)DestroyWindow(window);}
