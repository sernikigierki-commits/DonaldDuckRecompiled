#include <stdint.h>
#include <stdio.h>
#include <stdatomic.h>
#include <SDL.h>
#include "win32hle.h"
static _Atomic uint64_t calls[3], totals[3], worst[3];
void e19e_note(int i, uint64_t ns) {
    atomic_fetch_add_explicit(&calls[i],1,memory_order_relaxed);
    atomic_fetch_add_explicit(&totals[i],ns,memory_order_relaxed);
    uint64_t m=atomic_load_explicit(&worst[i],memory_order_relaxed);
    while (m<ns && !atomic_compare_exchange_weak_explicit(&worst[i],&m,ns,memory_order_relaxed,memory_order_relaxed)) {}
}
void __real_d3d_raster_flush(void);
void __wrap_d3d_raster_flush(void) {
    uint64_t t=hle_mono_ns(); __real_d3d_raster_flush(); e19e_note(0,hle_mono_ns()-t);
}
void __real_SDL_RenderPresent(SDL_Renderer *r);
void __wrap_SDL_RenderPresent(SDL_Renderer *r) {
    uint64_t t=hle_mono_ns(); __real_SDL_RenderPresent(r); e19e_note(1,hle_mono_ns()-t);
}
static uint64_t prev[2048], delta[2048];
static uint64_t start,last,gap;
static unsigned frames;
extern void e19f_frame_done(void);
extern void res108_tick(void);
void e19e_scene(void) {
    res108_tick();
    e19f_frame_done();
    uint64_t t=hle_mono_ns();
    int n=hle_shim_total(); if(n>2048)n=2048;
    if(!start) {
        start=last=t;
        for(int i=0;i<n;i++)prev[i]=hle_shim_ns_main[i];
        for(int i=0;i<3;i++){atomic_exchange(&calls[i],0);atomic_exchange(&totals[i],0);atomic_exchange(&worst[i],0);}
        return;
    }
    if(t-last>gap)gap=t-last;
    last=t;frames++;
    if(t-start<5000000000ull)return;
    fprintf(stderr,"[E19E] scenes=%u wall_ms=%.2f scenes_s=%.2f max_scene_gap_ms=%.2f\n",frames,(t-start)/1e6,frames*1e9/(t-start),gap/1e6);
    const char *names[]={"raster_flush","SDL_RenderPresent","WaitForVerticalBlank"};
    for(int i=0;i<3;i++) {
        uint64_t c=atomic_exchange(&calls[i],0),sum=atomic_exchange(&totals[i],0),m=atomic_exchange(&worst[i],0);
        fprintf(stderr,"[E19E] %s calls=%llu total_ms=%.3f mean_ms=%.4f max_ms=%.3f ms_per_scene=%.4f\n",names[i],(unsigned long long)c,sum/1e6,c?sum/1e6/c:0.,m/1e6,frames?sum/1e6/frames:0.);
    }
    for(int i=0;i<n;i++){uint64_t v=hle_shim_ns_main[i];delta[i]=v>=prev[i]?v-prev[i]:0;prev[i]=v;}
    for(int k=0;k<10;k++){
        int best=-1;for(int i=0;i<n;i++)if(delta[i] && (best<0||delta[i]>delta[best]))best=i;
        if(best<0)break;
        fprintf(stderr,"[E19E] shim %s total_ms=%.3f ms_per_scene=%.4f\n",hle_shim_name_at(best),delta[best]/1e6,delta[best]/1e6/frames);delta[best]=0;
    }
    start=t;frames=0;gap=0;
}
