#ifndef DPC_GL_H
#define DPC_GL_H
#include <SDL2/SDL_opengl.h>
#include <SDL2/SDL_opengl_glext.h>
void *dpc_gl_current_context(void);
void *dpc_gl_current_drawable(void);
int dpc_gl_make_current(void *,void *);
int dpc_gl_create(void *share,void *share_drawable,void **context,void **drawable,void **window);
void dpc_gl_destroy(void *context,void *drawable,void *window);
int dpc_gl_load(void);
#include "dpc_gl_functions.h"
#endif
