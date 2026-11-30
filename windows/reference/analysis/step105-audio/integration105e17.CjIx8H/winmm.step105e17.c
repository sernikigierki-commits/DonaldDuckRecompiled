/*
 * winmm.c - win32hle WINMM: multimedia timers, joystick, waveOut audio, MCI;
 * no mixer and no recording device.
 * On libc for timing; audio is "accept and retire" (a silent device that
 * completes every buffer immediately, so a game's double-buffered mixer thread
 * keeps cycling without a real sound card); no joystick; MCI stubbed. Real SDL
 * audio can replace the waveOut path later without touching callers.
 */
#define _GNU_SOURCE
#include <stdint.h>
#include <time.h>
#include <unistd.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "win32hle.h"
#include <SDL2/SDL.h>
#include <math.h>
#include <inttypes.h>

#define MMSYSERR_NOERROR  0u
#define MMSYSERR_ERROR    1u
#define JOYERR_UNPLUGGED  167u
#define WHDR_DONE         0x00000001u
#define WHDR_INQUEUE      0x00000010u

/* --- multimedia timer --- */
static void m_timeGetTime(void) {
    struct timespec ts; clock_gettime(CLOCK_MONOTONIC, &ts);
    RET((uint32_t)(ts.tv_sec * 1000u + ts.tv_nsec / 1000000u), 0);
}
static void m_timeBeginPeriod(void) { RET(MMSYSERR_NOERROR, 1); }
static void m_timeGetDevCaps(void) {           /* (&TIMECAPS, size) */
    if (A32(0) && A32(1) >= 8) MEM32(A32(0)) = 1, MEM32(A32(0) + 4) = 1000000;
    RET(MMSYSERR_NOERROR, 2);
}

/* --- multimedia timers ---
 * Each timer is a host thread that calls the guest's callback through
 * hle_call_guest, so the callback runs once it gets the machine, as on
 * Windows it runs on winmm's thread. timeKillEvent returns only once a
 * callback already under way has finished (giving the machine up while it
 * waits): a game frees what its callback uses right after the kill
 * (Tiberian Sun's movie audio, its bring-up log 8). */
#define MAX_MMTIMERS 32
static struct { volatile int used, killed, inflight; uint32_t id, delay, proc, user, flags; pthread_t thread; } g_mmt[MAX_MMTIMERS];
static uint32_t g_mmt_next = 1;
volatile unsigned hle_mmt_fired, hle_mmt_started;      /* a host's diagnostics */
static void *mmtimer(void *arg) {
    __sync_fetch_and_add(&hle_mmt_started, 1);
    int i = (int)(intptr_t)arg;
    uint32_t due = hle_ticks_ms() + g_mmt[i].delay;
    for (;;) {
        int32_t wait = (int32_t)(due - hle_ticks_ms());
        if (wait > 0) usleep((useconds_t)wait * 1000u);
        if (g_mmt[i].killed) break;
        __sync_fetch_and_add(&g_mmt[i].inflight, 1);
        if (!g_mmt[i].killed) {
            if (g_mmt[i].flags & 0x30u) {                /* TIME_CALLBACK_EVENT_SET / _PULSE: proc is an event */
                uint32_t h = g_mmt[i].proc;
                mach_enter();
                hle_set_event(h);
                mach_leave();
            } else {
                uint32_t a[5] = { g_mmt[i].id, 0, g_mmt[i].user, 0, 0 };
                hle_call_guest(g_mmt[i].proc, 5, a);
                __sync_fetch_and_add(&hle_mmt_fired, 1);
            }
        }
        __sync_fetch_and_sub(&g_mmt[i].inflight, 1);
        if (!(g_mmt[i].flags & 1u)) break;               /* TIME_ONESHOT */
        due += g_mmt[i].delay ? g_mmt[i].delay : 1;
        if ((int32_t)(hle_ticks_ms() - due) > 1000) due = hle_ticks_ms();   /* fell far behind: no catch-up storm */
    }
    g_mmt[i].used = 0;
    return NULL;
}
static void m_timeSetEvent(void) {             /* (delay, resolution, proc, user, flags) */
    for (int i = 0; i < MAX_MMTIMERS; i++)
        if (!g_mmt[i].used) {
            g_mmt[i].used = 1, g_mmt[i].killed = 0, g_mmt[i].inflight = 0;
            g_mmt[i].id = g_mmt_next++, g_mmt[i].delay = A32(0), g_mmt[i].proc = A32(2), g_mmt[i].user = A32(3), g_mmt[i].flags = A32(4);
            if (pthread_create(&g_mmt[i].thread, NULL, mmtimer, (void *)(intptr_t)i) != 0) { g_mmt[i].used = 0; RET(0, 5); }
            pthread_detach(g_mmt[i].thread);
            RET(g_mmt[i].id, 5);
        }
    RET(0, 5);
}
static void m_timeKillEvent(void) {
    for (int i = 0; i < MAX_MMTIMERS; i++)
        if (g_mmt[i].used && g_mmt[i].id == A32(0) && !g_mmt[i].killed) {
            g_mmt[i].killed = 1;
            if (!pthread_equal(g_mmt[i].thread, pthread_self()))
                while (g_mmt[i].inflight) { hle_block_begin(); usleep(200); hle_block_end(); }
            RET(MMSYSERR_NOERROR, 1);
        }
    RET(97u /* MMSYSERR_INVALPARAM */, 1);
}
static void m_timeEndPeriod(void)   { RET(MMSYSERR_NOERROR, 1); }

/* --- joystick: none present, so the game takes its keyboard/mouse path --- */
static void m_joyGetNumDevs(void)   { RET(0, 0); }
static void m_joyGetDevCapsA(void)  { RET(JOYERR_UNPLUGGED, 3); }
static void m_joyGetPos(void)       { RET(JOYERR_UNPLUGGED, 2); }
static void m_joyGetPosEx(void)     { RET(JOYERR_UNPLUGGED, 2); }


/* E17: SDL2 queue + guest-thread WOM_DONE notifications. SDL owns a copy
 * of PCM. Completion polling runs with the machine held, at message-pump
 * and waveOut API boundaries. SDL's queue length excludes its current
 * playback period, so we add one obtained period before retiring a header.
 * This is an approximation, not a hardware sample-position measurement. */
extern int donald_audio_post(uint32_t tid,uint32_t msg,uint32_t w,uint32_t l);
extern int donald_audio_msg_room(unsigned n);
#define E17_BADDEV 2u
#define E17_ALLOCATED 4u
#define E17_BADHANDLE 5u
#define E17_NOMEM 7u
#define E17_NOTSUPPORTED 8u
#define E17_INVAL 11u
#define E17_BADFORMAT 32u
#define E17_STILLPLAYING 33u
#define E17_UNPREPARED 34u
#define E17_PREPARED 2u
#define E17_LOOPFLAGS 12u
#define E17_WOM_OPEN 0x3BBu
#define E17_WOM_CLOSE 0x3BCu
#define E17_WOM_DONE 0x3BDu
#define E17_MAXDEV 4
#define E17_MAXBUF 256
#define E17_MAXQUEUE (4u*1024u*1024u)
typedef struct { uint32_t hdr,len; uint64_t end,ready; } e17_buf;
typedef struct {
    SDL_AudioDeviceID dev; SDL_AudioSpec spec;
    uint32_t handle,tid,volume,frame_bytes,paused;
    uint64_t sent,done_bytes,writes,completed,nonzero,samples;
    uint64_t last_report; unsigned peak,n,queue_full,underruns,was_queued;
    double squares;
    e17_buf fifo[E17_MAXBUF];
    FILE *dump;
} e17_device;
static e17_device e17_devs[E17_MAXDEV];
static uint32_t e17_serial=1;
static int e17_audio_ref;
static uint64_t e17_now(void) { struct timespec ts; clock_gettime(CLOCK_MONOTONIC,&ts); return (uint64_t)ts.tv_sec*1000000000ull+ts.tv_nsec; }
/* The existing HLE exposes VA translation but no allocation-range query.
 * Check NULL, low-page and 32-bit overflow; the guest owns header lifetime. */
static int e17_range(uint32_t va,uint32_t len) { return va>=0x10000u && len && (uint64_t)va+len<=0x100000000ull; }
static e17_device *e17_find(uint32_t h) {
    for(int i=0;i<E17_MAXDEV;i++) if(e17_devs[i].dev && e17_devs[i].handle==h) return &e17_devs[i];
    return NULL;
}
static int e17_post(e17_device *d,uint32_t msg,uint32_t hdr) {
    return !d->tid || donald_audio_post(d->tid,msg,d->handle,hdr);
}
static void e17_report(e17_device *d,const char *why) {
    uint32_t q=SDL_GetQueuedAudioSize(d->dev);
    fprintf(stderr,"[105E17] %s h=%08X submitted=%" PRIu64 " completed=%" PRIu64 " pending=%u queue=%u queue_ms=%.2f nonzero=%" PRIu64 "/%" PRIu64 " peak=%u rms=%.2f underruns=%u queue_full=%u\n",why,d->handle,d->writes,d->completed,d->n,q,1000.0*q/(d->spec.freq*d->frame_bytes),d->nonzero,d->samples,d->peak,d->samples?sqrt(d->squares/d->samples):0.0,d->underruns,d->queue_full);
    if(d->dump) fflush(d->dump);
}
static int e17_retire(e17_device *d,int reset) {
    e17_buf b=d->fifo[0];
    if(!e17_post(d,E17_WOM_DONE,b.hdr)) { d->queue_full++; return 0; }
    /* Machine is held, so the receiver cannot observe message before flags. */
    MEM32(b.hdr+16)=(MEM32(b.hdr+16)|WHDR_DONE)&~WHDR_INQUEUE;
    d->completed++;
    if(!reset) d->done_bytes+=b.len;
    if(d->completed<=12 || d->completed%500==0)
        fprintf(stderr,"[105E17] DONE #%" PRIu64 " tid=%08X h=%08X wh=%08X reset=%d\n",d->completed,d->tid,d->handle,b.hdr,reset);
    memmove(d->fifo,d->fifo+1,(--d->n)*sizeof(d->fifo[0]));
    return 1;
}
void donald_wave_service(void) {
    uint64_t now=e17_now();
    for(int i=0;i<E17_MAXDEV;i++) {
        e17_device *d=&e17_devs[i]; if(!d->dev) continue;
        uint32_t q=SDL_GetQueuedAudioSize(d->dev);
        uint64_t consumed=d->sent>=q?d->sent-q:0;
        if(!d->paused) {
            uint64_t period=(uint64_t)d->spec.samples*1000000000ull/d->spec.freq;
            for(unsigned j=0;j<d->n;j++) {
                e17_buf *b=&d->fifo[j];
                if(b->end>consumed) break;
                if(!b->ready) b->ready=now+period;
            }
            while(d->n && d->fifo[0].ready && d->fifo[0].ready<=now) if(!e17_retire(d,0)) break;
            if(d->was_queued && !q) d->underruns++;
            d->was_queued=q!=0;
        }
        if(now-d->last_report>=2000000000ull) { d->last_report=now; e17_report(d,"STATS"); }
    }
}
static void m_waveOutOpen(void) {
    uint32_t ph=A32(0),id=A32(1),f=A32(2),cb=A32(3),flags=A32(5);
    if(id!=0 && id!=0xFFFFFFFFu) RET(E17_BADDEV,6);
    if(!e17_range(f,16)) RET(E17_INVAL,6);
    unsigned tag=MEM16(f),ch=MEM16(f+2),bits=MEM16(f+14),align=MEM16(f+12);
    uint32_t rate=MEM32(f+4),avg=MEM32(f+8),kind=flags&0x70000u;
    if(tag!=1 || (ch!=1&&ch!=2) || (bits!=8&&bits!=16) || rate<8000 || rate>48000 || align!=ch*(bits/8) || avg!=rate*align) RET(E17_BADFORMAT,6);
    if(flags&1u) RET(0,6); /* WAVE_FORMAT_QUERY */
    if(!e17_range(ph,4)) RET(E17_INVAL,6);
    MEM32(ph)=0;
    if(kind!=0 && kind!=0x20000u) RET(E17_NOTSUPPORTED,6);
    if(kind==0x20000u && !cb) RET(E17_INVAL,6);
    if(kind==0x20000u && !donald_audio_msg_room(1)) RET(E17_NOMEM,6);
    e17_device *d=NULL; for(int i=0;i<E17_MAXDEV;i++) if(!e17_devs[i].dev) {d=&e17_devs[i];break;}
    if(!d) RET(E17_ALLOCATED,6);
    /* Own a process-lifetime SDL audio reference independently of FMVs. */
    if(!e17_audio_ref) {
        if(SDL_InitSubSystem(SDL_INIT_AUDIO)<0) {fprintf(stderr,"[105E17] SDL INIT ERROR %s\n",SDL_GetError());RET(MMSYSERR_ERROR,6);}
        e17_audio_ref=1;
    }
    SDL_AudioSpec want={0},got={0}; want.freq=(int)rate; want.channels=ch; want.format=bits==16?AUDIO_S16LSB:AUDIO_U8; want.samples=256;
    SDL_AudioDeviceID dev=SDL_OpenAudioDevice(NULL,0,&want,&got,0);
    if(!dev) {fprintf(stderr,"[105E17] SDL OPEN ERROR %s\n",SDL_GetError());RET(MMSYSERR_ERROR,6);}
    if(got.freq!=want.freq || got.channels!=want.channels || got.format!=want.format) {SDL_CloseAudioDevice(dev);RET(E17_BADFORMAT,6);}
    memset(d,0,sizeof *d); d->dev=dev; d->spec=got; d->frame_bytes=align; d->tid=kind?cb:0;
    d->handle=0x5A5E0000u|e17_serial++; d->volume=0xFFFFFFFFu; d->last_report=e17_now();
    const char *path=getenv("DONALD_AUDIO_DUMP");
    if(path&&*path) { char name[4096]; int n=snprintf(name,sizeof name,"%s.%08X.pcm",path,d->handle); if(n>0 && n<(int)sizeof name) d->dump=fopen(name,"wb"); }
    if(!e17_post(d,E17_WOM_OPEN,0)) {if(d->dump)fclose(d->dump);SDL_CloseAudioDevice(dev);memset(d,0,sizeof *d);RET(E17_NOMEM,6);}
    MEM32(ph)=d->handle;
    fprintf(stderr,"[105E17] OPEN h=%08X driver=%s rate=%d channels=%u bits=%u period=%u tid=%08X flags=%08X dump=%s\n",d->handle,SDL_GetCurrentAudioDriver(),got.freq,got.channels,bits,got.samples,d->tid,flags,d->dump?"ON":"OFF");
    SDL_PauseAudioDevice(dev,0); RET(0,6);
}
static void m_waveOutPrepareHeader(void) {
    e17_device *d=e17_find(A32(0)); uint32_t h=A32(1);
    if(!d) RET(E17_BADHANDLE,3); if(A32(2)<32||!e17_range(h,32)) RET(E17_INVAL,3);
    if(MEM32(h+16)&WHDR_INQUEUE) RET(E17_STILLPLAYING,3);
    if(!(MEM32(h+16)&E17_PREPARED)) MEM32(h+16)|=E17_PREPARED;
    RET(0,3);
}
static void m_waveOutUnprepareHeader(void) {
    e17_device *d=e17_find(A32(0)); uint32_t h=A32(1);
    if(!d) RET(E17_BADHANDLE,3); if(A32(2)<32||!e17_range(h,32)) RET(E17_INVAL,3);
    donald_wave_service(); if(MEM32(h+16)&WHDR_INQUEUE) RET(E17_STILLPLAYING,3);
    MEM32(h+16)&=~E17_PREPARED; RET(0,3);
}
static void m_waveOutWrite(void) {
    e17_device *d=e17_find(A32(0)); uint32_t h=A32(1);
    if(!d) RET(E17_BADHANDLE,3); if(A32(2)<32||!e17_range(h,32)) RET(E17_INVAL,3);
    donald_wave_service();
    uint32_t fl=MEM32(h+16),p=MEM32(h),n=MEM32(h+4);
    if(!(fl&E17_PREPARED)) RET(E17_UNPREPARED,3);
    if(fl&WHDR_INQUEUE) RET(E17_STILLPLAYING,3);
    if(fl&E17_LOOPFLAGS) RET(E17_NOTSUPPORTED,3);
    if(!e17_range(p,n) || n%d->frame_bytes || n>E17_MAXQUEUE) RET(E17_INVAL,3);
    if(d->n==E17_MAXBUF || SDL_GetQueuedAudioSize(d->dev)>E17_MAXQUEUE-n) RET(E17_NOMEM,3);
    const uint8_t *pcm=hle_ptr(p); uint8_t *scaled=NULL; unsigned bits=SDL_AUDIO_BITSIZE(d->spec.format);
    if(d->volume!=0xFFFFFFFFu) { scaled=malloc(n); if(!scaled) RET(E17_NOMEM,3); }
    unsigned peak=0; uint64_t nz=0,ns=0; double sq=0;
    unsigned step=bits/8;
    for(uint32_t k=0;k<n;k+=step) {
        int v=bits==16?(int)(int16_t)((uint16_t)pcm[k]|((uint16_t)pcm[k+1]<<8)):((int)pcm[k]-128)*256;
        unsigned mag=(unsigned)(v<0?-v:v); if(mag>peak)peak=mag; nz+=v!=0;ns++;sq+=(double)v*v;
        if(scaled) { unsigned c=(k/step)%d->spec.channels; unsigned vol=(d->volume>>(c?16:0))&0xFFFFu; if(d->spec.channels==1) vol=((d->volume&65535u)+(d->volume>>16))/2;
            int x=(int)((int64_t)v*vol/65535); if(bits==16){scaled[k]=(uint8_t)x;scaled[k+1]=(uint8_t)((uint16_t)x>>8);}else scaled[k]=(uint8_t)(128+x/256); }
    }
    if(SDL_QueueAudio(d->dev,scaled?scaled:pcm,n)<0) {free(scaled);fprintf(stderr,"[105E17] QUEUE ERROR %s\n",SDL_GetError());RET(MMSYSERR_ERROR,3);}
    free(scaled); d->sent+=n; d->fifo[d->n++]=(e17_buf){h,n,d->sent,0}; d->writes++;
    MEM32(h+16)=(fl|WHDR_INQUEUE)&~WHDR_DONE;
    if(d->dump && fwrite(pcm,1,n,d->dump)!=n) {fprintf(stderr,"[105E17] DUMP WRITE ERROR\n");fclose(d->dump);d->dump=NULL;}
    if(peak>d->peak)d->peak=peak; d->nonzero+=nz;d->samples+=ns;d->squares+=sq;d->was_queued=1;
    if(d->writes<=12 || d->writes%500==0 || (nz&&d->nonzero==nz)) fprintf(stderr,"[105E17] WRITE #%" PRIu64 " h=%08X wh=%08X bytes=%u nonzero=%" PRIu64 " peak=%u queue=%u\n",d->writes,d->handle,h,n,nz,peak,SDL_GetQueuedAudioSize(d->dev));
    RET(0,3);
}
static void m_waveOutReset(void) {
    e17_device *d=e17_find(A32(0)); if(!d) RET(E17_BADHANDLE,1);
    if(d->tid&&!donald_audio_msg_room(d->n)) RET(E17_NOMEM,1);
    SDL_ClearQueuedAudio(d->dev);
    while(d->n) if(!e17_retire(d,1)) RET(MMSYSERR_ERROR,1);
    d->sent=d->done_bytes=0;d->was_queued=0;
    e17_report(d,"RESET"); RET(0,1);
}
static void m_waveOutClose(void) {
    e17_device *d=e17_find(A32(0)); if(!d) RET(E17_BADHANDLE,1);
    donald_wave_service(); if(d->n) RET(E17_STILLPLAYING,1);
    if(!e17_post(d,E17_WOM_CLOSE,0)) RET(E17_NOMEM,1);
    e17_report(d,"CLOSE"); SDL_CloseAudioDevice(d->dev); if(d->dump)fclose(d->dump); memset(d,0,sizeof *d); RET(0,1);
}
static void m_waveOutPause(void) {
    e17_device *d=e17_find(A32(0)); if(!d) RET(E17_BADHANDLE,1);
    donald_wave_service(); SDL_PauseAudioDevice(d->dev,1); d->paused=1;
    for(unsigned i=0;i<d->n;i++) d->fifo[i].ready=0; RET(0,1);
}
static void m_waveOutRestart(void) {
    e17_device *d=e17_find(A32(0)); if(!d) RET(E17_BADHANDLE,1);
    d->paused=0;SDL_PauseAudioDevice(d->dev,0);RET(0,1);
}
static void m_waveOutGetPosition(void) {
    e17_device *d=e17_find(A32(0)); uint32_t p=A32(1); if(!d)RET(E17_BADHANDLE,3);
    if(A32(2)<12||!e17_range(p,12))RET(E17_INVAL,3); donald_wave_service();
    uint64_t bytes=d->done_bytes; uint32_t type=MEM32(p),v;
    if(type==1) v=(uint32_t)(bytes*1000/(d->spec.freq*d->frame_bytes));
    else if(type==2) v=(uint32_t)(bytes/d->frame_bytes);
    else {type=4;v=(uint32_t)bytes;} MEM32(p)=type;MEM32(p+4)=v;MEM32(p+8)=0;RET(0,3);
}
static void m_waveOutGetNumDevs(void) { RET(1,0); }
static void m_waveOutGetDevCapsA(void) {
    uint32_t dev=A32(0),dst=A32(1),cb=A32(2),n=cb<52?cb:52;
    if(dev!=0 && dev!=0xFFFFFFFFu && !e17_find(dev))RET(E17_BADDEV,3);
    if(!e17_range(dst,n))RET(E17_INVAL,3);
    uint8_t caps[52]={0};caps[0]=1;caps[2]=1;caps[5]=1;
    memcpy(caps+8,"Donald SDL2 PCM",16);caps[40]=0xFF;caps[41]=0x0F;caps[44]=2;caps[48]=12; /* volume + LR volume */
    memcpy(hle_ptr(dst),caps,n);fprintf(stderr,"[105E17] CAPS dev=%08X bytes=%u formats=00000FFF channels=2\n",dev,n);RET(0,3);
}
static void m_waveOutSetVolume(void) { e17_device*d=e17_find(A32(0));if(!d)RET(E17_BADHANDLE,2);d->volume=A32(1);RET(0,2); }
static void m_waveOutGetVolume(void) { e17_device*d=e17_find(A32(0));if(!d)RET(E17_BADHANDLE,2);if(!e17_range(A32(1),4))RET(E17_INVAL,2);MEM32(A32(1))=d->volume;RET(0,2); }
static void m_waveOutGetID(void) { if(!e17_find(A32(0)))RET(E17_BADHANDLE,2);if(!e17_range(A32(1),4))RET(E17_INVAL,2);MEM32(A32(1))=0;RET(0,2); }
static void m_waveOutGetErrorTextA(void) {
    uint32_t e=A32(0),p=A32(1),n=A32(2);if(!e17_range(p,n))RET(E17_INVAL,3);
    const char *s=e==0?"No error":e==E17_BADFORMAT?"Unsupported waveform format":e==E17_STILLPLAYING?"Buffer still playing":e==E17_UNPREPARED?"Unprepared header":e==E17_BADHANDLE?"Invalid handle":e==E17_INVAL?"Invalid parameter":e==E17_NOMEM?"Out of memory":"Multimedia device error";
    snprintf(hle_ptr(p),n,"%s",s);RET(0,3);
}

/* --- no mixer, no recording device ---
 * What Windows answers on a PC without either: no devices, an open of device
 * 0 refused as a bad id, and anything given a handle told it is not one. A
 * program that sets its card's levels through the mixer, or enumerates
 * inputs for a record page, carries on without them. */
#define MMSYSERR_BADDEVICEID  2u
#define MMSYSERR_INVALHANDLE  5u
static void m_none0(void)       { RET(0, 0); }                        /* mixerGetNumDevs, waveInGetNumDevs */
static void m_mixerOpen(void)   { if (A32(0)) MEM32(A32(0)) = 0; RET(MMSYSERR_BADDEVICEID, 5); }
static void m_waveInOpen(void)  { if (A32(0)) MEM32(A32(0)) = 0; RET(MMSYSERR_BADDEVICEID, 6); }
static void m_badhandle1(void)  { RET(MMSYSERR_INVALHANDLE, 1); }     /* (h) */
static void m_badhandle3(void)  { RET(MMSYSERR_INVALHANDLE, 3); }     /* (h, struct, size or flags) */

/* --- MCI (CD audio / command strings): not available --- */
static void m_mciSendStringA(void)     { RET(MMSYSERR_ERROR, 4); }
static void m_mciGetErrorStringA(void) { RET(0, 3); }          /* FALSE: no string */

/* --- mmio: RIFF files (WAVs) for reading ---
 * A file is read whole into memory at mmioOpenA, or a caller's buffer is
 * used as it stands (FOURCC_MEM). The direct-buffer calls (mmioGetInfo,
 * mmioAdvance, mmioSetInfo) then hand out that one buffer, which is the
 * whole file, so an advance never has to refill it. Writing is not done:
 * opening for write fails, as with a read-only disk. */
#define MMIOERR_CANNOTOPEN    257u
#define MMIOERR_CHUNKNOTFOUND 265u
#define FOURCC_MEM  0x204D454Du
#define FOURCC_RIFF 0x46464952u
#define FOURCC_LIST 0x5453494Cu
typedef struct { uint8_t *data; uint32_t len, pos; int owns; } hmmio;
static hmmio *MMIO(uint32_t h) { return (hmmio *)hle_handle_obj(h, HLE_H_MMIO); }
static void mmio_info(const hmmio *m, uint32_t info, uint32_t h) {   /* MMIOINFO over the whole file */
    MEM32(info + 20) = m->len, MEM32(info + 24) = hle_va(m->data);
    MEM32(info + 28) = hle_va(m->data) + m->pos, MEM32(info + 32) = hle_va(m->data) + m->len;
    MEM32(info + 36) = MEM32(info + 32), MEM32(info + 40) = 0, MEM32(info + 44) = m->len, MEM32(info + 68) = h;
}
static void m_mmioOpenA(void) {                          /* (name, MMIOINFO*, flags) */
    const char *name = ASTR(0);
    uint32_t info = A32(1), flags = A32(2);
    hmmio *m = (hmmio *)calloc(1, sizeof *m);
    if (info && MEM32(info + 4) == FOURCC_MEM && MEM32(info + 24)) {
        m->data = (uint8_t *)hle_ptr(MEM32(info + 24)), m->len = MEM32(info + 20);
    } else {
        char host[1024];
        FILE *f = !(flags & 0x1003u) && name && hle_host_path(name, host, sizeof host) ? fopen(host, "rb") : NULL;   /* not WRITE, READWRITE, CREATE */
        long n = -1;
        if (f && fseek(f, 0, SEEK_END) == 0 && (n = ftell(f)) >= 0) rewind(f);
        m->data = f && n >= 0 ? (uint8_t *)hle_alloc((uint32_t)n + 1) : NULL, m->len = (uint32_t)n, m->owns = 1;
        if (!m->data || fread(m->data, 1, (size_t)n, f) != (size_t)n) {
            if (f) fclose(f);
            hle_free(m->data), free(m);
            if (info) MEM32(info + 12) = MMIOERR_CANNOTOPEN;
            RET(0, 3);
        }
        fclose(f);
    }
    uint32_t h = hle_handle_alloc(HLE_H_MMIO, m);
    if (info) MEM32(info + 12) = 0;
    RET(h, 3);
}
static void m_mmioClose(void) {
    hmmio *m = MMIO(A32(0));
    if (!m) RET(MMSYSERR_ERROR, 2);
    if (m->owns) hle_free(m->data);
    free(m);
    hle_handle_close(A32(0));
    RET(0, 2);
}
static void m_mmioRead(void) {                           /* (h, buf, n) */
    hmmio *m = MMIO(A32(0));
    if (!m) RET(0xFFFFFFFFu, 3);
    uint32_t n = A32(2) < m->len - m->pos ? A32(2) : m->len - m->pos;
    memcpy(APTR(1), m->data + m->pos, n);
    m->pos += n;
    RET(n, 3);
}
static void m_mmioWrite(void) { RET(0xFFFFFFFFu, 3); }
static void m_mmioSeek(void) {                           /* (h, offset, origin) */
    hmmio *m = MMIO(A32(0));
    int64_t to = (int32_t)A32(1) + (int64_t)(A32(2) == 1 ? m ? m->pos : 0 : A32(2) == 2 ? m ? m->len : 0 : 0);
    if (!m || to < 0 || to > m->len) RET(0xFFFFFFFFu, 3);
    m->pos = (uint32_t)to;
    RET(m->pos, 3);
}
static void m_mmioDescend(void) {                        /* (h, MMCKINFO*, parent, flags) */
    hmmio *m = MMIO(A32(0));
    uint32_t ck = A32(1), parent = A32(2), flags = A32(3);
    uint32_t end = parent ? MEM32(parent + 12) + MEM32(parent + 4) : m ? m->len : 0;
    if (!m) RET(MMSYSERR_ERROR, 4);
    if (end > m->len) end = m->len;
    for (;;) {
        if (m->pos + 8 > end) RET(MMIOERR_CHUNKNOTFOUND, 4);
        uint32_t id, size, type = 0;
        memcpy(&id, m->data + m->pos, 4), memcpy(&size, m->data + m->pos + 4, 4);
        uint32_t data = m->pos + 8;
        int list = id == FOURCC_RIFF || id == FOURCC_LIST;
        if (list && data + 4 <= end) memcpy(&type, m->data + data, 4);
        int found = flags & 0x10 ? id == MEM32(ck)                                     /* FINDCHUNK */
                  : flags & 0x20 ? id == FOURCC_RIFF && type == MEM32(ck + 8)          /* FINDRIFF */
                  : flags & 0x40 ? id == FOURCC_LIST && type == MEM32(ck + 8) : 1;     /* FINDLIST */
        if (found) {
            MEM32(ck) = id, MEM32(ck + 4) = size, MEM32(ck + 8) = type, MEM32(ck + 12) = data, MEM32(ck + 16) = 0;
            m->pos = data + (list ? 4 : 0);
            RET(0, 4);
        }
        m->pos = data + size + (size & 1);
    }
}
static void m_mmioAscend(void) {                         /* (h, MMCKINFO*, flags) */
    hmmio *m = MMIO(A32(0));
    uint32_t ck = A32(1), to = MEM32(ck + 12) + MEM32(ck + 4);
    if (!m) RET(MMSYSERR_ERROR, 3);
    to += to & 1;
    m->pos = to < m->len ? to : m->len;
    RET(0, 3);
}
static void m_mmioGetInfo(void) {                        /* (h, MMIOINFO*, flags) */
    hmmio *m = MMIO(A32(0));
    if (!m) RET(MMSYSERR_ERROR, 3);
    memset(APTR(1), 0, 72);
    mmio_info(m, A32(1), A32(0));
    RET(0, 3);
}
static void m_mmioSetInfo(void) {                        /* (h, MMIOINFO*, flags): where pchNext got to */
    hmmio *m = MMIO(A32(0));
    if (!m) RET(MMSYSERR_ERROR, 3);
    uint32_t next = MEM32(A32(1) + 28) - hle_va(m->data);
    m->pos = next < m->len ? next : m->len;
    RET(0, 3);
}
static void m_mmioAdvance(void) {                        /* (h, MMIOINFO*, flags) */
    hmmio *m = MMIO(A32(0));
    if (!m) RET(MMSYSERR_ERROR, 3);
    if (A32(1)) { uint32_t next = MEM32(A32(1) + 28) - hle_va(m->data); m->pos = next < m->len ? next : m->len; mmio_info(m, A32(1), A32(0)); }
    RET(0, 3);
}
static void m_mmioSetBuffer(void) { RET(0, 4); }        /* the buffer is the whole file already */

/* mmioStringToFOURCCA(str, flags): the first four characters, padded with
 * spaces; MMIO_TOUPPER (0x10) upper-cases them. */
static void m_mmioStringToFOURCCA(void) {
    const char *s = ASTR(0);
    uint32_t fcc = 0;
    for (int i = 0, end = 0; i < 4; i++) {
        char c = !end && s && s[i] ? s[i] : (end = 1, ' ');
        if ((A32(1) & 0x10) && c >= 'a' && c <= 'z') c = (char)(c - 32);
        fcc |= (uint32_t)(uint8_t)c << (8 * i);
    }
    RET(fcc, 2);
}

const win32hle_shim win32hle_winmm[] = {
    { "mmioStringToFOURCCA",    m_mmioStringToFOURCCA },
    { "mmioOpenA", m_mmioOpenA }, { "mmioClose", m_mmioClose }, { "mmioRead", m_mmioRead }, { "mmioWrite", m_mmioWrite },
    { "mmioSeek", m_mmioSeek }, { "mmioDescend", m_mmioDescend }, { "mmioAscend", m_mmioAscend },
    { "mmioGetInfo", m_mmioGetInfo }, { "mmioSetInfo", m_mmioSetInfo }, { "mmioAdvance", m_mmioAdvance },
    { "mmioSetBuffer", m_mmioSetBuffer },
    { "timeGetTime",            m_timeGetTime },
    { "timeBeginPeriod",        m_timeBeginPeriod },
    { "timeEndPeriod",          m_timeEndPeriod },
    { "timeGetDevCaps",         m_timeGetDevCaps },
    { "timeSetEvent",           m_timeSetEvent },
    { "timeKillEvent",          m_timeKillEvent },
    { "joyGetNumDevs",          m_joyGetNumDevs },
    { "joyGetDevCapsA",         m_joyGetDevCapsA },
    { "joyGetPos",              m_joyGetPos },
    { "joyGetPosEx",            m_joyGetPosEx },
    { "waveOutOpen",            m_waveOutOpen },
    { "waveOutWrite",           m_waveOutWrite },
    { "waveOutPrepareHeader",   m_waveOutPrepareHeader },
    { "waveOutUnprepareHeader", m_waveOutUnprepareHeader },
    { "waveOutReset",           m_waveOutReset },
    { "waveOutClose",           m_waveOutClose },
    { "waveOutGetNumDevs",      m_waveOutGetNumDevs },
    { "waveOutGetDevCapsA",     m_waveOutGetDevCapsA },
    { "waveOutSetVolume",       m_waveOutSetVolume },
    { "waveOutGetVolume",       m_waveOutGetVolume },
    { "waveOutGetID",           m_waveOutGetID },
    { "waveOutPause",           m_waveOutPause },
    { "waveOutRestart",         m_waveOutRestart },
    { "waveOutGetPosition",     m_waveOutGetPosition },
    { "waveOutGetErrorTextA",   m_waveOutGetErrorTextA },
    { "mixerGetNumDevs",        m_none0 },
    { "mixerOpen",              m_mixerOpen },
    { "mixerClose",             m_badhandle1 },
    { "mixerGetLineInfoA",      m_badhandle3 },
    { "mixerGetLineControlsA",  m_badhandle3 },
    { "mixerGetControlDetailsA", m_badhandle3 },
    { "mixerSetControlDetails", m_badhandle3 },
    { "waveInGetNumDevs",       m_none0 },
    { "waveInOpen",             m_waveInOpen },
    { "waveInClose",            m_badhandle1 },
    { "waveInReset",            m_badhandle1 },
    { "waveInStart",            m_badhandle1 },
    { "waveInStop",             m_badhandle1 },
    { "waveInPrepareHeader",    m_badhandle3 },
    { "waveInUnprepareHeader",  m_badhandle3 },
    { "waveInAddBuffer",        m_badhandle3 },
    { "waveInGetPosition",      m_badhandle3 },
    { "mciSendStringA",         m_mciSendStringA },
    { "mciGetErrorStringA",     m_mciGetErrorStringA },
    { 0, 0 }
};
