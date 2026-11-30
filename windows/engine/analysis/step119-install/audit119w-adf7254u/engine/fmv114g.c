#ifndef _WIN32
#define DPC_HOST_ABSOLUTE(p) ((p)&&(p)[0]=='/')
#endif
#include "win32hle.h"
#include <SDL2/SDL.h>
#include <libavformat/avformat.h>
#include <libavcodec/avcodec.h>
#include <libavutil/error.h>
#include <libavutil/mathematics.h>
#include <libswscale/swscale.h>
#include <ass/ass.h>
#include <libswresample/swresample.h>
#include <libavutil/channel_layout.h>
#include <libavutil/samplefmt.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <math.h>
#include <limits.h>

extern SDL_Renderer *donald_fmv104_renderer(void);
extern void donald_fmv104_restore(void);
extern void donald_avi_open86(void);
extern int __real_win32hle_register(const win32hle_shim *);
static int registered;
static int busy;
extern int region114g_choice(void);

typedef struct {
    SDL_Renderer *renderer;
    SDL_Texture *texture;
    struct SwsContext *sws;
    AVFormatContext *fmt;
    AVCodecContext *decoder;
    AVFrame *frame;
    AVPacket *packet;
    AVStream *stream;
    uint8_t *pixels;
    int w,h,frames,stop,quit;
    int release[SDL_NUM_SCANCODES];
    uint64_t clock;
    double origin,last,step;
    SDL_AudioDeviceID audio;
    SDL_AudioSpec audio_spec;
    uint32_t audio_total;
    int audio_init_owned, audio_started, audio_fallback;
    double audio_last, audio_progress, audio_offset;
    uint32_t audio_previous_queue;
    unsigned language;
    ASS_Library *ass_lib;
    ASS_Renderer *ass_renderer;
    ASS_Track *ass_track;
    SDL_Texture *sub_texture;
    uint8_t *sub_pixels;
    int sub_w,sub_h,sub_visible,sub_cached;
    unsigned sub_cues;

} Movie;


/* Decode the selected soundtrack before playback, with a separate demuxer.
   The current clips are short enough for a bounded PCM queue. The video
   demuxer remains independent, so video frame pacing cannot starve audio. */
static const char *audio_language(unsigned id) {
    static const char *const tags[]={"eng","fra","spa","ita","deu","swe","dan","nor","fin","nld"};
    return id==0 ? "pol" : id==13 ? "ces" : id==12 ? "rus" : id==11 ? "por" : id<10 ? tags[id] : "eng";
}
static const char *movie119u_root(unsigned id){
 unsigned region=id==0?1:id==13?5:id==12?4:id==11?3:id>=5&&id<=9?2:0;
 char key[64];snprintf(key,sizeof key,"DONALD_119U_MOVIE_%u",region);
 return getenv(key);
}
static void audio_close(Movie *m) {
    if (m->audio) {
        SDL_PauseAudioDevice(m->audio,1);
        SDL_ClearQueuedAudio(m->audio);
        SDL_CloseAudioDevice(m->audio);
        m->audio=0;
    }
    if (m->audio_init_owned) {
        SDL_QuitSubSystem(SDL_INIT_AUDIO);
        m->audio_init_owned=0;
    }
}
static int queue_pcm(Movie *m, SwrContext *swr, AVFrame *frame) {
    int cap=swr_get_out_samples(swr,frame ? frame->nb_samples : 0);
    if(cap<0 || cap>480000) return -1;
    if(!cap) return 0;
    uint8_t *buf=malloc((size_t)cap*4);
    if(!buf) return -1;
    int n=swr_convert(swr,&buf,cap,frame ? (const uint8_t **)frame->extended_data : NULL,frame ? frame->nb_samples : 0);
    if(n<0) { free(buf); return -1; }
    uint32_t bytes=(uint32_t)n*4u;
    /* Limit native queue to 64 MiB, including pathological inputs. */
    if(bytes>64u*1024u*1024u-m->audio_total || (bytes && SDL_QueueAudio(m->audio,buf,bytes)<0)) { free(buf); return -1; }
    m->audio_total+=bytes;
    free(buf);
    return n;
}
static int audio_drain(Movie *m, AVCodecContext *dec, AVFrame *frame, SwrContext **swr, AVStream *st) {
    for (;;) {
        int r=avcodec_receive_frame(dec,frame);
        if(r==AVERROR(EAGAIN) || r==AVERROR_EOF) return 0;
        if(r<0) return -1;
        if(!*swr) {
            AVChannelLayout output=AV_CHANNEL_LAYOUT_STEREO;
            if(frame->sample_rate<=0 || !av_channel_layout_check(&frame->ch_layout)) return -1;
            if(swr_alloc_set_opts2(swr,&output,AV_SAMPLE_FMT_S16,48000,&frame->ch_layout,(enum AVSampleFormat)frame->format,frame->sample_rate,0,NULL)<0 || swr_init(*swr)<0) return -1;
            fprintf(stderr,"[FMV104C] AUDIO INPUT rate=%d channels=%d first_pts=%lld timebase=%d/%d\n",frame->sample_rate,frame->ch_layout.nb_channels,(long long)frame->best_effort_timestamp,st->time_base.num,st->time_base.den);
        }
        r=queue_pcm(m,*swr,frame);
        av_frame_unref(frame);
        if(r<0) return -1;
    }
}
static int audio_prepare(Movie *m,const char *path) {
    AVFormatContext *fmt=NULL;
    AVCodecContext *dec=NULL;
    AVFrame *frame=NULL;
    AVPacket *packet=NULL;
    SwrContext *swr=NULL;
    int result=-1, index=-1, fallback=-1, r;
    const char *tag=audio_language(m->language);
    if(avformat_open_input(&fmt,path,NULL,NULL)<0 || avformat_find_stream_info(fmt,NULL)<0) goto out;
    for(unsigned i=0;i<fmt->nb_streams;i++) {
        AVStream *st=fmt->streams[i];
        if(st->codecpar->codec_type!=AVMEDIA_TYPE_AUDIO) continue;
        AVDictionaryEntry *lang=av_dict_get(st->metadata,"language",NULL,0);
        if(fallback<0 || (lang && !strcasecmp(lang->value,"eng"))) fallback=(int)i;
        if(lang && !strcasecmp(lang->value,tag)) { index=(int)i; break; }
    }
    if(index<0) index=fallback;
    if(index<0) { fprintf(stderr,"[FMV104C] NO AUDIO STREAM\n"); result=0; goto out; }
    AVStream *st=fmt->streams[index];
    AVDictionaryEntry *actual=av_dict_get(st->metadata,"language",NULL,0);
    fprintf(stderr,"[FMV104C] AUDIO SELECT id=%u requested=%s actual=%s stream=%d\n",m->language,tag,actual?actual->value:"und",index);
    const AVCodec *codec=avcodec_find_decoder(st->codecpar->codec_id);
    if(!codec) goto out;
    dec=avcodec_alloc_context3(codec); frame=av_frame_alloc(); packet=av_packet_alloc();
    if(!dec || !frame || !packet || avcodec_parameters_to_context(dec,st->codecpar)<0 || avcodec_open2(dec,codec,NULL)<0) goto out;
    if(!(SDL_WasInit(SDL_INIT_AUDIO)&SDL_INIT_AUDIO)) {
        if(SDL_InitSubSystem(SDL_INIT_AUDIO)<0) goto out;
        m->audio_init_owned=1;
    }
    SDL_AudioSpec want={0};
    want.freq=48000; want.format=AUDIO_S16SYS; want.channels=2; want.samples=1024;
    m->audio=SDL_OpenAudioDevice(NULL,0,&want,&m->audio_spec,0);
    if(!m->audio) goto out;
    fprintf(stderr,"[FMV104C] AUDIO DEVICE driver=%s rate=%d channels=%u buffer=%u\n",SDL_GetCurrentAudioDriver(),m->audio_spec.freq,m->audio_spec.channels,m->audio_spec.samples);
    while((r=av_read_frame(fmt,packet))>=0) {
        if(packet->stream_index==index) {
            r=avcodec_send_packet(dec,packet);
            if(r==AVERROR(EAGAIN)) {
                if(audio_drain(m,dec,frame,&swr,st)<0) goto out;
                r=avcodec_send_packet(dec,packet);
            }
            if(r<0 || audio_drain(m,dec,frame,&swr,st)<0) goto out;
        }
        av_packet_unref(packet);
    }
    if(r!=AVERROR_EOF) goto out;
    r=avcodec_send_packet(dec,NULL);
    if(r<0 && r!=AVERROR_EOF) goto out;
    if(audio_drain(m,dec,frame,&swr,st)<0 || !swr) goto out;
    do { r=queue_pcm(m,swr,NULL); if(r<0) goto out; } while(r>0);
    if(!m->audio_total) goto out;
    fprintf(stderr,"[FMV104C] AUDIO READY bytes=%u duration=%.3f\n",m->audio_total,m->audio_total/192000.0);
    result=0;
out:
    if(result<0) { fprintf(stderr,"[FMV104C] AUDIO FAILED (silent fallback) SDL=%s\n",SDL_GetError()); audio_close(m); }
    swr_free(&swr); av_packet_free(&packet); av_frame_free(&frame); avcodec_free_context(&dec); avformat_close_input(&fmt);
    return result;
}
static void audio_start(Movie *m) {
    if(!m->audio) return;
    m->audio_started=1;
    m->audio_previous_queue=m->audio_total;
    SDL_PauseAudioDevice(m->audio,0);
    fprintf(stderr,"[FMV104C] AUDIO START\n");
}
static double movie_time(Movie *m) {
    double wall=(double)(SDL_GetPerformanceCounter()-m->clock)/SDL_GetPerformanceFrequency();
    if(!m->audio_started) return wall;
    if(m->audio_fallback) return wall+m->audio_offset;
    uint32_t queued=SDL_GetQueuedAudioSize(m->audio);
    if(queued>m->audio_total) queued=m->audio_total;
    if(queued!=m->audio_previous_queue) {
        m->audio_previous_queue=queued;
        m->audio_progress=wall;
    }
    /* Queue consumption is an estimate of the playback clock. Account for
       one SDL buffer, but not unobservable hardware/server latency. */
    double t=(m->audio_total-queued)/192000.0-m->audio_spec.samples/48000.0;
    if(t<m->audio_last) t=m->audio_last;
    if(!queued || wall-m->audio_progress>1.0) {
        m->audio_fallback=1; m->audio_offset=t-wall;
        fprintf(stderr,"[FMV104C] CLOCK WALL queued=%u audio=%.3f wall=%.3f\n",queued,t,wall);
    }
    m->audio_last=t;
    return t;
}


/* Separate, transparent subtitle texture. No edits to movie pixels or files. */
static void subtitles_close(Movie *m) {
    if(m->sub_texture) SDL_DestroyTexture(m->sub_texture);
    m->sub_texture=NULL;
    free(m->sub_pixels); m->sub_pixels=NULL;
    if(m->ass_track) ass_free_track(m->ass_track);
    if(m->ass_renderer) ass_renderer_done(m->ass_renderer);
    if(m->ass_lib) ass_library_done(m->ass_lib);
    m->ass_track=NULL; m->ass_renderer=NULL; m->ass_lib=NULL;
}
static void subtitles_prepare(Movie *m,const char *path) {
    const char *name=strrchr(path,'/'); name=name?name+1:path;
    const char *file=NULL;
    if(!strcasecmp(name,"intro_tagged.mkv")) file=m->language==13?"intro_cs.ass":"intro_pl.ass";
    else if(!strcasecmp(name,"ending_tagged.mkv")) file=m->language==13?"ending_cs.ass":"ending_pl.ass";
    if(!file) return;
    if(m->language!=0 && m->language!=13) {
        fprintf(stderr,"[FMV104D] SUB OFF language=%u\n",m->language); return;
    }
    const char *root=getenv(m->language==13?"DONALD_119D_CS_SUB_ROOT":"DONALD_FMV_SUB_ROOT");
    char full[4096];
    int n=root?snprintf(full,sizeof full,"%s/%s",root,file):-1;
    if(n<0 || (size_t)n>=sizeof full) goto fail;
    m->ass_lib=ass_library_init(); if(!m->ass_lib) goto fail;
    m->ass_renderer=ass_renderer_init(m->ass_lib); if(!m->ass_renderer) goto fail;
    ass_set_fonts(m->ass_renderer,NULL,"Arial",ASS_FONTPROVIDER_AUTODETECT,NULL,1);
    m->ass_track=ass_read_file(m->ass_lib,full,NULL); if(!m->ass_track) goto fail;
    fprintf(stderr,"[FMV104D] SUB READY language=%u cues=%d file=%s\n",m->language,m->ass_track->n_events,full);
    return;
fail:
    fprintf(stderr,"[FMV104D] SUB PREPARE FAILED (video/audio continue)\n");
    subtitles_close(m);
}
static int subtitles_size(Movie *m,int w,int h) {
    if(w<=0||h<=0||w>4096||h>4096) return -1;
    if(m->sub_texture&&m->sub_w==w&&m->sub_h==h) return 0;
    if(m->sub_texture) SDL_DestroyTexture(m->sub_texture);
    m->sub_texture=NULL; free(m->sub_pixels); m->sub_pixels=NULL;
    m->sub_w=w; m->sub_h=h; m->sub_cached=0;
    m->sub_pixels=calloc((size_t)w*h,4);
    m->sub_texture=SDL_CreateTexture(m->renderer,SDL_PIXELFORMAT_BGRA32,SDL_TEXTUREACCESS_STREAMING,w,h);
    if(!m->sub_pixels||!m->sub_texture||SDL_SetTextureBlendMode(m->sub_texture,SDL_BLENDMODE_BLEND)<0) return -1;
    ass_set_frame_size(m->ass_renderer,w,h);
    ass_set_storage_size(m->ass_renderer,w,h);
    ass_set_pixel_aspect(m->ass_renderer,1.0);
    fprintf(stderr,"[FMV104D] SUB OUTPUT %dx%d\n",w,h);
    return 0;
}
static void subtitles_blend(Movie *m,ASS_Image *im) {
    /* libass color = RRGGBBAA with inverted alpha. SDL BGRA32 uses straight alpha.
       Compose masks with source-over, including overlapping outline and fill. */
    unsigned red=im->color>>24,green=(im->color>>16)&255,blue=(im->color>>8)&255;
    unsigned opacity=255-(im->color&255);
    int x0=im->dst_x<0?-im->dst_x:0, y0=im->dst_y<0?-im->dst_y:0;
    int x1=im->w,y1=im->h;
    if(im->dst_x+x1>m->sub_w) x1=m->sub_w-im->dst_x;
    if(im->dst_y+y1>m->sub_h) y1=m->sub_h-im->dst_y;
    for(int y=y0;y<y1;y++) for(int x=x0;x<x1;x++) {
        unsigned a=(im->bitmap[(size_t)y*im->stride+x]*opacity+127)/255;
        if(!a) continue;
        uint8_t *p=m->sub_pixels+((size_t)(im->dst_y+y)*m->sub_w+im->dst_x+x)*4;
        unsigned old=(p[3]*(255-a)+127)/255, total=a+old;
        p[0]=(uint8_t)((blue*a+p[0]*old+total/2)/total);
        p[1]=(uint8_t)((green*a+p[1]*old+total/2)/total);
        p[2]=(uint8_t)((red*a+p[2]*old+total/2)/total);
        p[3]=(uint8_t)total;
    }
}
static void subtitles_draw(Movie *m,const SDL_Rect *r,double t) {
    if(!m->ass_track) return;
    if(subtitles_size(m,r->w,r->h)<0) goto fail;
    int change=0;
    long long now=(long long)llround(fmax(0,t)*1000.0);
    ASS_Image *images=ass_render_frame(m->ass_renderer,m->ass_track,now,&change);
    if(!images) {
        if(m->sub_visible) fprintf(stderr,"[FMV104D] SUB HIDE pts=%lld\n",now);
        m->sub_visible=0; m->sub_cached=0; return;
    }
    if(change||!m->sub_cached) {
        memset(m->sub_pixels,0,(size_t)m->sub_w*m->sub_h*4);
        for(ASS_Image *im=images;im;im=im->next) subtitles_blend(m,im);
        if(SDL_UpdateTexture(m->sub_texture,NULL,m->sub_pixels,m->sub_w*4)<0) goto fail;
        m->sub_cached=1;
        if(!m->sub_visible||change) {
            ++m->sub_cues;
            fprintf(stderr,"[FMV104D] SUB DRAW pts=%lld updates=%u\n",now,m->sub_cues);
        }
    }
    m->sub_visible=1;
    if(SDL_RenderCopy(m->renderer,m->sub_texture,NULL,r)<0) goto fail;
    return;
fail:
    fprintf(stderr,"[FMV104D] SUB RENDER FAILED SDL=%s (video/audio continue)\n",SDL_GetError());
    subtitles_close(m);
}

static void events(Movie *m) {
    SDL_Event e;
    while (SDL_PollEvent(&e)) {
        if (e.type==SDL_QUIT || (e.type==SDL_WINDOWEVENT && e.window.event==SDL_WINDOWEVENT_CLOSE)) {
            m->quit=1; m->stop=1;
        } else if (e.type==SDL_KEYUP) {
            int sc=e.key.keysym.scancode;
            if (sc>=0 && sc<SDL_NUM_SCANCODES) m->release[sc]=1;
        } else if (e.type==SDL_KEYDOWN && !e.key.repeat) {
            SDL_Scancode sc=e.key.keysym.scancode;
            if (sc==SDL_SCANCODE_ESCAPE || sc==SDL_SCANCODE_RETURN || sc==SDL_SCANCODE_SPACE) m->stop=1;
            else if (sc==SDL_SCANCODE_F11) {
                int full=0;
                hle_screen_settings(NULL,&full);
                hle_screen_fullscreen(!full);
            }
        }
    }
}

static int show(Movie *m) {
    AVFrame *f=m->frame;
    if (f->width<=0 || f->height<=0 || f->width>4096 || f->height>4096) return -1;
    if (m->w!=f->width || m->h!=f->height || !m->texture) {
        if (m->texture) SDL_DestroyTexture(m->texture);
        m->texture=NULL;
        free(m->pixels); m->pixels=NULL;
        m->w=f->width; m->h=f->height;
        m->pixels=malloc((size_t)m->w*m->h*4);
        m->texture=SDL_CreateTexture(m->renderer,SDL_PIXELFORMAT_BGRA32,SDL_TEXTUREACCESS_STREAMING,m->w,m->h);
        if (!m->pixels || !m->texture) return -1;
        SDL_SetTextureScaleMode(m->texture,SDL_ScaleModeLinear);
        SDL_SetTextureBlendMode(m->texture,SDL_BLENDMODE_NONE);
    }
    m->sws=sws_getCachedContext(m->sws,m->w,m->h,(enum AVPixelFormat)f->format,m->w,m->h,AV_PIX_FMT_BGRA,SWS_BILINEAR,NULL,NULL,NULL);
    if (!m->sws) return -1;
    uint8_t *dst[4]={m->pixels,NULL,NULL,NULL}; int pitch[4]={m->w*4,0,0,0};
    if (sws_scale(m->sws,(const uint8_t *const *)f->data,f->linesize,0,m->h,dst,pitch)<=0) return -1;
    int64_t ts=f->best_effort_timestamp;
    double stamp=ts==AV_NOPTS_VALUE ? (m->frames ? m->last+m->step+m->origin : 0) : ts*av_q2d(m->stream->time_base);
    if (!m->frames) { m->origin=stamp; m->clock=SDL_GetPerformanceCounter(); audio_start(m); }
    double t=stamp-m->origin;
    if (m->frames && (!isfinite(t) || t<=m->last || t-m->last>2.0)) t=m->last+m->step;
    while (!m->stop) {
        events(m);
        double elapsed=movie_time(m);
        if (elapsed>=t || m->stop) break;
        SDL_Delay(2);
    }
    if (m->stop) return 1;
    if (SDL_UpdateTexture(m->texture,NULL,m->pixels,pitch[0])<0) return -1;
    int ww,wh;
    if (SDL_GetRendererOutputSize(m->renderer,&ww,&wh)<0) return -1;
    AVRational sar=av_guess_sample_aspect_ratio(m->fmt,m->stream,f);
    double aspect=(double)m->w/m->h * (sar.num>0 && sar.den>0 ? av_q2d(sar) : 1.0);
    if (ww>0 && wh>0) {
        SDL_Rect r={0,0,ww,wh};
        if ((double)ww/wh>aspect) r.w=(int)(wh*aspect+0.5); else r.h=(int)(ww/aspect+0.5);
        r.x=(ww-r.w)/2; r.y=(wh-r.h)/2;
        SDL_SetRenderDrawColor(m->renderer,0,0,0,255);
        if (SDL_RenderClear(m->renderer)<0 || SDL_RenderCopy(m->renderer,m->texture,NULL,&r)<0) return -1;
        subtitles_draw(m,&r,t);
        SDL_RenderPresent(m->renderer);
        if (!m->frames) fprintf(stderr,"[FMV104B] FIRST FRAME %dx%d SAR=%d:%d DAR=%.4f\n",m->w,m->h,sar.num,sar.den,aspect);
    }
    m->last=t; ++m->frames;
    return 0;
}

static int drain(Movie *m) {
    while (!m->stop) {
        int r=avcodec_receive_frame(m->decoder,m->frame);
        if (r==AVERROR(EAGAIN) || r==AVERROR_EOF) return 0;
        if (r<0) return -1;
        r=show(m);
        av_frame_unref(m->frame);
        if (r) return r;
    }
    return 1;
}

/* 116B: startup card on the existing FMV video-owner thread. No guest memory. */

/* Local bitmap glyphs extracted from the user's own GF archive. */
#define W116_CELL 64
#define W116_BYTES (128*W116_CELL*W116_CELL*4)
static SDL_Surface *warning116_bitmap_line(const unsigned char *atlas,const unsigned char *gw,int gh,const char *str,SDL_Color color){
 int w=0;for(const unsigned char *p=(const unsigned char*)str;*p;p++){
  if(*p>=128||!gw[*p])return NULL;
  w+=gw[*p]+2;
 }
 if(w<=0||w>8192||gh<1||gh>64)return NULL;
 SDL_Surface *s=SDL_CreateRGBSurfaceWithFormat(0,w,gh,32,SDL_PIXELFORMAT_RGBA32);
 if(!s)return NULL;
 if(SDL_LockSurface(s)<0){SDL_FreeSurface(s);return NULL;}
 memset(s->pixels,0,(size_t)s->pitch*gh);
 int x=0;
 for(const unsigned char *p=(const unsigned char*)str;*p;p++){
  const unsigned char *g=atlas+(size_t)*p*64*64*4;
  for(int y=0;y<gh;y++)for(int i=0;i<gw[*p];i++){
   const unsigned char *a=g+(y*64+i)*4;
   unsigned char *d=(unsigned char*)s->pixels+y*s->pitch+(x+i)*4;
   d[0]=(unsigned char)(a[0]*color.r/255);d[1]=(unsigned char)(a[1]*color.g/255);d[2]=(unsigned char)(a[2]*color.b/255);d[3]=a[3];
  }
  x+=gw[*p]+2;
 }
 SDL_UnlockSurface(s);return s;
}


typedef struct { const char *text; int y, size, color; } Warning116Line;
static const Warning116Line warning116_lines[]={
 {"WARNING",49,54,1},
 {"THIS IS A COMPLETELY NON-COMMERCIAL FAN RECOMP MADE OUT OF",126,27,0},
 {"NOSTALGIA AND LOVE FOR DONALD DUCK: QUACK ATTACK.",155,27,0},
 {"THIS GAME WAS A HUGE PART OF MY CHILDHOOD. THIS PROJECT IS MY WAY",199,27,0},
 {"OF KEEPING THOSE MEMORIES ALIVE AND A SMALL TRIBUTE TO THE",228,27,0},
 {"TALENTED PEOPLE AT UBISOFT WHO CREATED THE ORIGINAL GAME.",257,27,0},
 {"I AM NOT AFFILIATED WITH, SPONSORED BY, OR ENDORSED BY DISNEY,",301,27,0},
 {"UBISOFT, OR ANY COMPANY CONNECTED TO THE ORIGINAL RELEASE.",330,27,0},
 {"THIS PROJECT IS NOT FOR SALE AND IS ONLY INTENDED TO HELP FANS",363,26,0},
 {"RUN THEIR OWN COPY OF THE GAME ON MODERN HARDWARE.",389,26,0},
 {"AND SERIOUSLY, DISNEY?",426,34,1},
 {"YOU GIVE US TOY STORY RETRO ROUNDUP, BUT WHAT ABOUT",460,26,0},
 {"DONALD DUCK: QUACK ATTACK? HAVE YOU FORGOTTEN ABOUT YOUR OTHER CLASSICS?",487,26,0},
 {"IF THIS GAME EVER GETS AN OFFICIAL RE-RELEASE, I'LL BE FIRST IN LINE TO BUY IT.",529,26,0},
 {"UNTIL THEN, SOMEONE HAS TO KEEP THE DUCK ALIVE.",570,32,1},
 {"DONALD DUCK, QUACK ATTACK, GOIN' QUACKERS AND ALL RELATED MATERIALS",619,22,0},
 {"BELONG TO THEIR RESPECTIVE OWNERS.",643,22,0},
 {"PRESS ANY BUTTON TO CONTINUE",686,24,2}
};
static int warning116_seen;
static int warning116_logo(const char *path){
 const char *name=strrchr(path,'/');name=name?name+1:path;
 return !strcasecmp(name,"Ubi400X300.avi")||!strcasecmp(name,"ubi logo.avi");
}
static Uint8 warning116_fade(Uint32 elapsed,Uint32 duration){
 if(elapsed<450)return (Uint8)(elapsed*255/450);
 if(elapsed>=duration)return 0;
 if(duration-elapsed<450)return (Uint8)((duration-elapsed)*255/450);
 return 255;
}
static int warning116_show(Movie *m,const char *path){
 if(warning116_seen||!warning116_logo(path))return 0;
 warning116_seen=1;
 const char *enabled=getenv("DONALD_116B_WARNING");if(enabled&&!strcmp(enabled,"0"))return 0;
 const char *fontpath=getenv("DONALD_116B_FONT");
 if(!fontpath||!*fontpath){fprintf(stderr,"[116B] WARNING_SKIPPED no usable font\n");return 0;}
 unsigned char header[8],gw[128];int gh=0;
 unsigned char *atlas=malloc(W116_BYTES);FILE *fp=fopen(fontpath,"rb");
 int valid=atlas&&fp&&fread(header,1,8,fp)==8&&!memcmp(header,"DGF116B",7)&&header[7]>=1&&header[7]<=64&&fread(gw,1,128,fp)==128&&fread(atlas,1,W116_BYTES,fp)==W116_BYTES&&fgetc(fp)==EOF;
 if(fp)fclose(fp);
 if(valid){gh=header[7];for(int i=0;i<128;i++)if(gw[i]>64)valid=0;}
 if(!valid){free(atlas);fprintf(stderr,"[116B] INVALID_GLYPH_PACK %s\n",fontpath);return 0;}
 enum{N=sizeof(warning116_lines)/sizeof(warning116_lines[0])};
 SDL_Texture *textures[N];memset(textures,0,sizeof textures);int widths[N],heights[N];
 SDL_Color palette[3]={{255,255,255,255},{255,218,36,255},{36,116,232,255}};
 int ok=1,quit=0,shown=0,changed_state=0;
 const char *why="timeout";
 for(int i=0;i<N;i++){
  const Warning116Line *line=&warning116_lines[i];
  SDL_Surface *surface=warning116_bitmap_line(atlas,gw,gh,line->text,palette[line->color]);
  if(!surface){ok=0;break;}
  textures[i]=SDL_CreateTextureFromSurface(m->renderer,surface);widths[i]=surface->w;heights[i]=surface->h;SDL_FreeSurface(surface);
  if(!textures[i]||SDL_SetTextureBlendMode(textures[i],SDL_BLENDMODE_BLEND)<0){ok=0;break;}
 }
 if(!ok){fprintf(stderr,"[116B] WARNING_TEXTURE_FAILED %s\n",SDL_GetError());goto cleanup;}
 SDL_Rect viewport,clip;int logical_w,logical_h;float sx,sy;Uint8 red,green,blue,alpha;SDL_BlendMode blend;
 SDL_RenderGetViewport(m->renderer,&viewport);SDL_RenderGetClipRect(m->renderer,&clip);SDL_bool clipped=SDL_RenderIsClipEnabled(m->renderer);
 SDL_RenderGetLogicalSize(m->renderer,&logical_w,&logical_h);SDL_RenderGetScale(m->renderer,&sx,&sy);
 SDL_GetRenderDrawColor(m->renderer,&red,&green,&blue,&alpha);SDL_GetRenderDrawBlendMode(m->renderer,&blend);
 changed_state=1;
 if(SDL_RenderSetLogicalSize(m->renderer,0,0)<0||SDL_RenderSetScale(m->renderer,1,1)<0||SDL_RenderSetViewport(m->renderer,NULL)<0||SDL_RenderSetClipRect(m->renderer,NULL)<0){ok=0;goto restore;}
 SDL_SetRenderDrawBlendMode(m->renderer,SDL_BLENDMODE_NONE);
 unsigned duration=20000;const char *seconds=getenv("DONALD_116B_SECONDS");if(seconds){long n=strtol(seconds,NULL,10);if(n>=5&&n<=120)duration=(unsigned)n*1000;}
 Uint32 start=SDL_GetTicks(),fade_start=0;int skipping=0;
 fprintf(stderr,"[116B] WARNING_BEGIN font=%s source=%s duration_ms=%u\n",fontpath,getenv("DONALD_116B_FONT_SOURCE")?getenv("DONALD_116B_FONT_SOURCE"):"unknown",duration);
 for(;;){
  Uint32 elapsed=SDL_GetTicks()-start;
  SDL_Event e;while(SDL_PollEvent(&e)){
   if(e.type==SDL_QUIT||(e.type==SDL_WINDOWEVENT&&e.window.event==SDL_WINDOWEVENT_CLOSE)){quit=1;why="quit";break;}
   if(e.type==SDL_KEYUP){int sc=e.key.keysym.scancode;if(sc>=0&&sc<SDL_NUM_SCANCODES)m->release[sc]=1;}
   int press=(e.type==SDL_KEYDOWN&&!e.key.repeat)||e.type==SDL_JOYBUTTONDOWN||e.type==SDL_CONTROLLERBUTTONDOWN||e.type==SDL_MOUSEBUTTONDOWN;
   if(press&&shown&&elapsed>=500&&!skipping){skipping=1;fade_start=elapsed;why="input";}
  }
  if(quit||elapsed>=duration||(skipping&&elapsed-fade_start>=450))break;
  Uint8 a=warning116_fade(elapsed,duration);
  if(skipping){Uint8 b=(Uint8)((450-(elapsed-fade_start))*255/450);if(b<a)a=b;}
  int w=0,h=0;if(SDL_GetRendererOutputSize(m->renderer,&w,&h)<0){ok=0;break;}if(w<=0||h<=0){SDL_Delay(10);continue;}
  float scale=fminf(w/1280.f,h/720.f);int ox=(int)((w-1280*scale)/2),oy=(int)((h-720*scale)/2);
  SDL_SetRenderDrawColor(m->renderer,0,0,0,255);if(SDL_RenderClear(m->renderer)<0){ok=0;break;}
  SDL_Rect line={ox+(int)(70*scale),oy+(int)(92*scale),(int)(1140*scale),(int)fmaxf(1,3*scale)};
  SDL_SetRenderDrawColor(m->renderer,36*a/255,116*a/255,232*a/255,255);SDL_RenderFillRect(m->renderer,&line);
  for(int i=0;i<N;i++){
   float fs=scale*warning116_lines[i].size*0.82f/heights[i];if(widths[i]*fs>1140*scale)fs=1140*scale/widths[i];
   SDL_Rect dst={ox+(int)(640*scale-widths[i]*fs/2),oy+(int)(warning116_lines[i].y*scale-heights[i]*fs/2),(int)fmaxf(1,widths[i]*fs),(int)fmaxf(1,heights[i]*fs)};
   Uint8 opacity=a;if(i==N-1)opacity=(Uint8)(a*(0.72+0.28*cos(elapsed*0.004))/1.0);
   SDL_SetTextureAlphaMod(textures[i],opacity);if(SDL_RenderCopy(m->renderer,textures[i],NULL,&dst)<0){ok=0;break;}
  }
  if(!ok)break;SDL_RenderPresent(m->renderer);shown=1;SDL_Delay(15);
 }
restore:
 if(changed_state){SDL_RenderSetLogicalSize(m->renderer,logical_w,logical_h);SDL_RenderSetScale(m->renderer,sx,sy);SDL_RenderSetViewport(m->renderer,&viewport);SDL_RenderSetClipRect(m->renderer,clipped?&clip:NULL);SDL_SetRenderDrawColor(m->renderer,red,green,blue,alpha);SDL_SetRenderDrawBlendMode(m->renderer,blend);}
cleanup:
 for(int i=0;i<N;i++)if(textures[i])SDL_DestroyTexture(textures[i]);
 free(atlas);
 fprintf(stderr,"[116B] WARNING_END shown=%d ok=%d reason=%s\n",shown,ok,ok?why:"render-error");
 if(quit){m->quit=1;m->stop=1;return 1;}
 return 0;
}

static int play(const char *path, unsigned language) {
    Movie m={0}; int result=-1, index, r; m.language=language;
    m.renderer=donald_fmv104_renderer();
    if (!m.renderer) { fprintf(stderr,"[FMV104B] NO RENDERER ON CALLING THREAD\n"); return -1; }
    if (SDL_GetRenderTarget(m.renderer)!=NULL) { fprintf(stderr,"[FMV104B] RENDER TARGET BUSY\n"); return -1; }
    if(warning116_show(&m,path)){result=1;goto end;}
    fprintf(stderr,"[FMV104B] BEGIN %s (video + selected audio)\n",path);
    if (avformat_open_input(&m.fmt,path,NULL,NULL)<0 || avformat_find_stream_info(m.fmt,NULL)<0) goto end;
    const AVCodec *codec=NULL;
    index=av_find_best_stream(m.fmt,AVMEDIA_TYPE_VIDEO,-1,-1,&codec,0);
    if (index<0 || !codec) goto end;
    m.stream=m.fmt->streams[index];
    m.decoder=avcodec_alloc_context3(codec);
    m.frame=av_frame_alloc(); m.packet=av_packet_alloc();
    if (!m.decoder || !m.frame || !m.packet || avcodec_parameters_to_context(m.decoder,m.stream->codecpar)<0 || avcodec_open2(m.decoder,codec,NULL)<0) goto end;
    AVRational rate=av_guess_frame_rate(m.fmt,m.stream,NULL);
    m.step=rate.num>0 && rate.den>0 ? av_q2d(av_inv_q(rate)) : 1.0/25.0;
    subtitles_prepare(&m,path);
    /* Only these two silent AVI assets receive verified sidecar PCM. */
    const char *audio117=path;
    const char *name117=strrchr(path,'/');name117=name117?name117+1:path;
    const char *side117=NULL;char side119u[4096];
    const char *root119u=movie119u_root(m.language);
    const char *which119u=!strcasecmp(name117,"GameOver.avi")?"gameover.wav":(!strcasecmp(name117,"Ubi400X300.avi")||!strcasecmp(name117,"ubi logo.avi"))?"ubisoft.wav":NULL;
    if(root119u&&which119u){int n=snprintf(side119u,sizeof side119u,"%s/%s",root119u,which119u);if(n>=0&&(size_t)n<sizeof side119u)side117=side119u;}
    if(side117){audio117=side117;fprintf(stderr,"[119U] FMV_AUDIO %s -> %s\n",name117,audio117);}
    audio_prepare(&m,audio117);
    while (!m.stop && (r=av_read_frame(m.fmt,m.packet))>=0) {
        events(&m);
        if (m.stop) break;
        if (m.packet->stream_index==index) {
            int sent=avcodec_send_packet(m.decoder,m.packet);
            if (sent==AVERROR(EAGAIN)) {
                int d=drain(&m); if(d<0) goto end; if(d>0) break;
                sent=avcodec_send_packet(m.decoder,m.packet);
            }
            if (sent<0) goto end;
            int d=drain(&m); if(d<0) goto end; if(d>0) break;
        }
        av_packet_unref(m.packet);
    }
    if (!m.stop) {
        if (r!=AVERROR_EOF) goto end;
        if (avcodec_send_packet(m.decoder,NULL)<0 || drain(&m)<0) goto end;
    }
    /* Hold the last video frame for its duration and allow a short audio tail. */
    if(!m.stop && m.frames) {
        double target=m.last+m.step;
        if(m.audio_started) {
            double duration=m.audio_total/192000.0;
            if(duration>target && duration<target+1.0) target=duration;
        }
        while(!m.stop && movie_time(&m)<target) { events(&m); SDL_Delay(2); }
    }
    result=m.stop ? 1 : (m.frames ? 0 : -1);
end:
    if(m.audio) fprintf(stderr,"[FMV104C] AUDIO STOP queued=%u status=%s\n",SDL_GetQueuedAudioSize(m.audio),result==0?"EOF":result==1?"SKIP":"ERROR");
    audio_close(&m);
    fprintf(stderr,"[FMV104D] SUB END updates=%u\n",m.sub_cues);
    subtitles_close(&m);
    if (m.texture) SDL_DestroyTexture(m.texture);
    free(m.pixels); sws_freeContext(m.sws);
    av_packet_free(&m.packet); av_frame_free(&m.frame);
    avcodec_free_context(&m.decoder); avformat_close_input(&m.fmt);
    donald_fmv104_restore();
    /* Pass releases back to the normal pump so a key pressed before the movie
       does not remain stuck in the guest. Do not deliver movie keydowns. */
    for (int i=0;i<SDL_NUM_SCANCODES;i++) if (m.release[i]) {
        SDL_Event e={0}; e.type=SDL_KEYUP; e.key.state=SDL_RELEASED;
        e.key.keysym.scancode=(SDL_Scancode)i; e.key.keysym.sym=SDL_GetKeyFromScancode((SDL_Scancode)i);
        SDL_PushEvent(&e);
    }
    if (m.quit) { SDL_Event e={0}; e.type=SDL_QUIT; SDL_PushEvent(&e); }
    fprintf(stderr,"[FMV104B] END status=%s frames=%d\n",result==0?"EOF":result==1?"SKIP":"ERROR",m.frames);
    return result;
}


/* A single synchronous request. Never hold the queue lock while taking the
   guest machine lock or running SDL. All SDL playback stays on video owner. */
#include <pthread.h>
#include <time.h>
#include <errno.h>
extern void donald_fmv104b2_state(void);
static pthread_mutex_t fmvq_mutex = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t fmvq_cond = PTHREAD_COND_INITIALIZER;
enum { Q_IDLE, Q_PENDING, Q_RUNNING, Q_DONE };
static int fmvq_state, fmvq_result;
static char fmvq_path[4096];
static unsigned fmvq_language;

void donald_fmv104b2_service(void) {
    if (!donald_fmv104_renderer()) return;
    pthread_mutex_lock(&fmvq_mutex);
    if (fmvq_state != Q_PENDING) {
        pthread_mutex_unlock(&fmvq_mutex);
        return;
    }
    fmvq_state = Q_RUNNING;
    pthread_mutex_unlock(&fmvq_mutex);
    fprintf(stderr, "[FMV104B2] SERVICE owner=%lu path=%s\n", (unsigned long)pthread_self(), fmvq_path);
    int result = play(fmvq_path,fmvq_language);
    pthread_mutex_lock(&fmvq_mutex);
    fmvq_result = result;
    fmvq_state = Q_DONE;
    pthread_cond_broadcast(&fmvq_cond);
    pthread_mutex_unlock(&fmvq_mutex);
}

static int play_on_owner(const char *path,unsigned language) {
    donald_fmv104b2_state();
    if (donald_fmv104_renderer()) {
        fprintf(stderr, "[FMV104B2] DIRECT owner=%lu\n", (unsigned long)pthread_self());
        return play(path,language);
    }
    pthread_mutex_lock(&fmvq_mutex);
    if (fmvq_state != Q_IDLE || strlen(path) >= sizeof(fmvq_path)) {
        pthread_mutex_unlock(&fmvq_mutex);
        return -1;
    }
    strcpy(fmvq_path, path);
    fmvq_language=language;
    fmvq_state = Q_PENDING;
    pthread_mutex_unlock(&fmvq_mutex);
    fprintf(stderr, "[FMV104B2] QUEUED caller=%lu\n", (unsigned long)pthread_self());
    /* The import shim owns the guest registers. Release them during the wait,
       using the runtime's own context-save protocol. No guest access here. */
    hle_block_begin();
    struct timespec deadline;
    clock_gettime(CLOCK_REALTIME, &deadline);
    deadline.tv_sec += 5;
    pthread_mutex_lock(&fmvq_mutex);
    while (fmvq_state == Q_PENDING) {
        int rc = pthread_cond_timedwait(&fmvq_cond, &fmvq_mutex, &deadline);
        if (rc != 0 && fmvq_state == Q_PENDING) {
            fmvq_state = Q_IDLE;
            pthread_mutex_unlock(&fmvq_mutex);
            hle_block_end();
            fprintf(stderr, "[FMV104B2] NO OWNER PUMP (wait=%d)\n",rc);
            return -1;
        }
    }
    while (fmvq_state == Q_RUNNING)
        pthread_cond_wait(&fmvq_cond, &fmvq_mutex);
    int result = fmvq_result;
    fmvq_state = Q_IDLE;
    pthread_mutex_unlock(&fmvq_mutex);
    hle_block_end();
    fprintf(stderr, "[FMV104B2] REQUEST COMPLETE result=%d\n",result);
    return result;
}

static const char *asset(const char *guest) {
    const char *name=guest;
    for(const char *p=guest;*p;p++) if(*p=='/'||*p=='\\') name=p+1;
    if(!strcasecmp(name,"IntroGame.avi")) return "intro_tagged.mkv";
    if(!strcasecmp(name,"EndGame.avi")) return "ending_tagged.mkv";
    if(!strcasecmp(name,"GameOver.avi")) return "pc/GameOver.avi";
    if(!strcasecmp(name,"Ubi400X300.avi")) return "pc/Ubi400X300.avi";
    return NULL;
}

static void fmv_open(void) {
    const char *root=getenv("DONALD_FMV_ROOT");
    if(!root || !DPC_HOST_ABSOLUTE(root) || busy || !A32(0) || !A32(1) || A32(2) || A32(3)) { donald_avi_open86(); return; }
    char guest[260]; unsigned i;
    for(i=0;i<sizeof guest;i++){ guest[i]=(char)MEM8(A32(1)+i); if(!guest[i]) break; }
    if(i==sizeof guest){donald_avi_open86();return;}
    const char *movie=asset(guest);
    if(!movie){donald_avi_open86();return;}
    const char *pack=getenv("DONALD_FMV_115C_ROOT");
    if(pack && DPC_HOST_ABSOLUTE(pack) && (!strcmp(movie,"intro_tagged.mkv") || !strcmp(movie,"ending_tagged.mkv")))root=pack;
    char path[4096]; int n=snprintf(path,sizeof path,"%s/%s",root,movie);
    if(n<0 || (size_t)n>=sizeof path){donald_avi_open86();return;}
    fprintf(stderr,"[FMV104B] AVI REQUEST %s caller=%08X lang=%u\n",guest,MEM32(g_esp),(unsigned)MEM8(0x5AEEC8));
    unsigned language=MEM8(0x5AEEC8);
    int choice=region114g_choice();
    static const unsigned ids[]={10,0,1,2,3,4,9,5,6,7,8};
    static const char *const codes[]={"en","pl","fr","es","it","de","nl","sv","da","no","fi"};
    const char *ptboot=getenv("DONALD_114F_LANGUAGE");
    int czech119d=(choice==13 || (choice<0 && ptboot && !strcmp(ptboot,"cs")));
    if(czech119d) language=13;
    else if(choice==12 || (choice<0 && ptboot && !strcmp(ptboot,"ru"))) language=12;
    else if(choice==11 || (choice<0 && ptboot && !strcmp(ptboot,"pt"))) language=11;
    else if(choice>=0 && choice<11) language=ids[choice];
    else {const char *code=getenv("DONALD_114F_LANGUAGE");if(code)for(int i=0;i<11;i++)if(!strcmp(code,codes[i])){language=ids[i];break;}}
    fprintf(stderr,"[114G] FMV choice=%d fmv_id=%u polish_subtitles=%d\n",choice,language,language==0);
    if(!strncmp(movie,"pc/",3)){
        const char *regional=movie119u_root(language);
        if(!regional||!DPC_HOST_ABSOLUTE(regional)){fprintf(stderr,"[119U] FMV_REGION_MISSING id=%u\n",language);donald_avi_open86();return;}
        int n=snprintf(path,sizeof path,"%s/%s",regional,movie);
        if(n<0||(size_t)n>=sizeof path){donald_avi_open86();return;}
    }
    busy=1; int result=play_on_owner(path,language); busy=0;
    MEM32(A32(0))=0;
    /* Prototype only: never hand the guest a fake AVI handle. Return the
       already-supported AVI open-failure path after the native movie. */
    fprintf(stderr,"[FMV104B] GUEST RETURN AVIERR_FILEOPEN playback=%d\n",result);
    RET(0x8004406Fu,4);
}

int __wrap_win32hle_register(const win32hle_shim *shims) {
    size_t n=0; int found=0;
    for(;shims[n].name;n++) if(!strcmp(shims[n].name,"AVIFileOpenA") && shims[n].fn==donald_avi_open86) found=1;
    if(!found) return __real_win32hle_register(shims);
    win32hle_shim *copy=malloc((n+1)*sizeof *copy);
    if(!copy) return __real_win32hle_register(shims);
    memcpy(copy,shims,(n+1)*sizeof *copy);
    for(size_t i=0;i<n;i++) if(!strcmp(copy[i].name,"AVIFileOpenA") && copy[i].fn==donald_avi_open86) copy[i].fn=fmv_open;
    /* Registry may retain this array; keep it alive for the process. */
    fprintf(stderr,"[FMV104B] AVI86 HOOK REGISTERED %d\n",++registered);
    return __real_win32hle_register(copy);
}
