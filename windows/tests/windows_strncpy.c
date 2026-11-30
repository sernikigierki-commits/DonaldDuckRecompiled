/* Original step73 fixture; only host mapping calls adapted to Windows. */
#define _GNU_SOURCE
#include <assert.h>
#include <setjmp.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <windows.h>
#include "dpc_platform.h"
#define PROT_NONE 0
#define PROT_READ 1
#define PROT_WRITE 2
#include <unistd.h>
#include "win32hle.h"

uint32_t g_eax, g_ecx, g_edx, g_esp, g_ebx, g_esi, g_edi, g_ebp, g_cur_func;
double g_st[8];
int g_fp_top;
uint16_t g_fpu_cw;
ptrdiff_t g_mem_base;
extern void donald_crt_strncpy(void);
enum { SRC=0x20000000, DST=0x21000000, STACK=0x22000000, REGION=0x10000 };
static const uint32_t HIGH=0xFFFF0000u;
static size_t page;
static jmp_buf failure;
static int rejecting;
static char diagnostic[512];
static unsigned passed;

void hle_fatal(const char *fmt, ...) {
    va_list args; va_start(args, fmt);
    vsnprintf(diagnostic, sizeof diagnostic, fmt, args);
    va_end(args);
    if (!rejecting) { fprintf(stderr, "Unexpected fatal: %s\n", diagnostic); abort(); }
    longjmp(failure, 1);
}
static void protect(uint32_t va, size_t n, int prot) {
    DWORD old;assert(VirtualProtect(hle_ptr(va),n,prot&PROT_WRITE?PAGE_READWRITE:prot&PROT_READ?PAGE_READONLY:PAGE_NOACCESS,&old));
}
static void reset(void) {
    const uint32_t regions[] = {SRC,DST,STACK,HIGH};
    for (unsigned i=0; i<4; ++i) protect(regions[i], REGION, PROT_READ|PROT_WRITE);
    memset(hle_ptr(SRC), 's', REGION);
    memset(hle_ptr(DST), 0xA5, REGION);
    memset(hle_ptr(STACK), 0xBC, REGION);
    memset(hle_ptr(HIGH), 'h', REGION);
    g_eax=1; g_ecx=2; g_edx=3; g_ebx=4; g_esi=5; g_edi=6; g_ebp=7;
    g_cur_func=0x455D50; g_esp=STACK+0x100;
    g_fp_top=3; g_fpu_cw=0x027F;
    for (unsigned i=0; i<8; ++i) { g_st[i]=100+i; g_st_i64[i]=200+i; }
}
static void unchanged(void) {
    assert(g_ecx==2 && g_edx==3 && g_ebx==4 && g_esi==5 && g_edi==6 && g_ebp==7);
    assert(g_cur_func==0x455D50 && g_fp_top==3 && g_fpu_cw==0x027F);
    for (unsigned i=0; i<8; ++i) { assert(g_st[i]==100+i); assert(g_st_i64[i]==200+i); }
}
static void frame(uint32_t d, uint32_t s, uint32_t n) {
    uint32_t words[]={0xDEADBEEF,d,s,n};
    memcpy(hle_ptr(g_esp), words, sizeof words);
}
static void call_ok(uint32_t d, uint32_t s, uint32_t n) {
    frame(d,s,n);
    uint32_t sp=g_esp, old[4]; memcpy(old,hle_ptr(sp),sizeof old);
    donald_crt_strncpy();
    assert(g_eax==d && g_esp==sp+4);
    assert(memcmp(old,hle_ptr(sp),sizeof old)==0);
    unchanged();
    g_esp+=12; assert(g_esp==sp+16); /* actual caller cleanup */
    ++passed;
}
static void reject_call(const char *why) {
    uint32_t sp=g_esp;
    rejecting=1;
    if (!setjmp(failure)) { donald_crt_strncpy(); assert(!"expected fatal"); }
    rejecting=0;
    assert(strstr(diagnostic,why));
    assert(g_esp==sp && g_eax==1);
    unchanged(); ++passed;
}
static void bad(uint32_t d, uint32_t s, uint32_t n, const char *why) {
    frame(d,s,n); reject_call(why);
}

int main(void) {
    page=dpc_page_size(); assert(page>=256 && page*4<=REGION);
    hle_mem_init();
    assert(hle_vm_reserve(SRC,REGION)==SRC);
    assert(hle_vm_reserve(DST,REGION)==DST);
    assert(hle_vm_reserve(STACK,REGION)==STACK);
    assert(hle_vm_reserve(HIGH,REGION)==HIGH);
    /* Semantics: no write past count, no guaranteed NUL, zero fill, bytes. */
    reset(); memcpy(hle_ptr(SRC),"abc",4); call_ok(DST,SRC,8);
    assert(memcmp(hle_ptr(DST),"abc\0\0\0\0\0",8)==0 && MEM8(DST+8)==0xA5);
    reset(); memcpy(hle_ptr(SRC),"abcdef",7); call_ok(DST,SRC,3);
    assert(memcmp(hle_ptr(DST),"abc",3)==0 && MEM8(DST+3)==0xA5);
    reset(); memcpy(hle_ptr(SRC),"abc",4); call_ok(DST,SRC,3);
    assert(memcmp(hle_ptr(DST),"abc",3)==0 && MEM8(DST+3)==0xA5);
    reset(); MEM8(SRC)=0; call_ok(DST,SRC,600);
    for(unsigned i=0;i<600;++i) assert(MEM8(DST+i)==0);
    assert(MEM8(DST+600)==0xA5);
    reset(); MEM8(SRC)=0xFF; MEM8(SRC+1)=0x80; MEM8(SRC+2)=0; call_ok(DST,SRC,4);
    assert(MEM8(DST)==0xFF && MEM8(DST+1)==0x80 && MEM8(DST+2)==0 && MEM8(DST+3)==0);
    reset(); call_ok(DST,SRC,1); assert(MEM8(DST)=='s' && MEM8(DST+1)==0xA5);
    reset(); call_ok(0,0,0); assert(MEM8(DST)==0xA5);
    reset(); call_ok(0xFFFFFFFF,0xFFFFFFFF,0);
    /* Adjacent mappings with different permissions; neither is one buffer. */
    reset(); protect(SRC+page,page,PROT_READ); protect(DST,page,PROT_WRITE);
    call_ok(DST+page-7,SRC+page-11,80);
    protect(DST,page,PROT_READ|PROT_WRITE);
    for(unsigned i=0;i<80;++i) assert(MEM8(DST+page-7+i)=='s');
    assert(MEM8(DST+page-8)==0xA5 && MEM8(DST+page+73)==0xA5);
    /* A NUL on the final readable byte must not probe the guard page. */
    reset(); MEM8(SRC+page-1)=0; protect(SRC+page,page,PROT_NONE);
    call_ok(DST,SRC+page-3,600);
    assert(MEM8(DST)=='s' && MEM8(DST+1)=='s');
    for(unsigned i=2;i<600;++i) assert(MEM8(DST+i)==0);
    reset(); protect(SRC+page,page,PROT_NONE); call_ok(DST,SRC+page-3,3);
    assert(memcmp(hle_ptr(DST),"sss",3)==0 && MEM8(DST+3)==0xA5);
    reset(); protect(DST+page,page,PROT_NONE); call_ok(DST+page-3,SRC,3);
    assert(memcmp(hle_ptr(DST+page-3),"sss",3)==0);
    /* Full destination preflight: failures must not write even the prefix. */
    reset(); protect(DST+page,page,PROT_NONE); bad(DST+page-3,SRC,4,"destination");
    assert(MEM8(DST+page-3)==0xA5);
    reset(); protect(DST+page,page,PROT_READ); bad(DST+page-3,SRC,4,"destination");
    assert(MEM8(DST+page-3)==0xA5 && MEM8(DST+page)==0xA5);
    reset(); protect(DST+page,page,PROT_NONE); bad(DST,SRC,page*3,"destination");
    assert(MEM8(DST)==0xA5 && MEM8(DST+page*2)==0xA5);
    reset(); protect(DST,page,PROT_READ); bad(DST,SRC,1,"destination");
    reset(); bad(0,SRC,1,"destination");
    /* Bad source: no result, and no host SIGSEGV. A prefix can have been
     * written before a later source fault, just like a non-atomic copy. */
    reset(); protect(SRC+page,page,PROT_NONE); bad(DST,SRC+page-3,4,"read");
    assert(memcmp(hle_ptr(DST),"sss",3)==0 && MEM8(DST+3)==0xA5);
    /* Windows has no write-only page protection: PAGE_READWRITE is readable. */
    reset(); bad(DST,0,1,"range");
    reset(); bad(DST,0x7F000000,1,"read");
    reset(); bad(DST,0x23000000,1,"read");
    /* True unmapped hole, not just PROT_NONE. Restore only our own page. */
    reset(); assert(VirtualFree(hle_ptr(DST+page),page,MEM_DECOMMIT));
    bad(DST+page-2,SRC,4,"destination");
    assert(MEM8(DST+page-2)==0xA5);
    assert(VirtualAlloc(hle_ptr(DST+page),page,MEM_COMMIT,PAGE_READWRITE)==hle_ptr(DST+page));
    /* Released reservation is inaccessible. */
    reset(); hle_vm_release(SRC,REGION); bad(DST,SRC,1,"read");
    assert(hle_vm_reserve(SRC,REGION)==SRC);
    /* Address arithmetic must never wrap into low guest addresses. */
    reset(); bad(0xFFFFFFFE,SRC,3,"destination"); assert(MEM8(0xFFFFFFFE)=='h');
    reset(); bad(DST,SRC,UINT32_MAX,"destination"); assert(MEM8(DST)==0xA5);
    reset(); MEM8(0xFFFFFFFF)=0; call_ok(DST,0xFFFFFFFF,600);
    for(unsigned i=0;i<600;++i) assert(MEM8(DST+i)==0);
    reset(); bad(DST,0xFFFFFFFE,3,"range");
    assert(MEM8(DST)=='h' && MEM8(DST+1)=='h' && MEM8(DST+2)==0xA5);
    reset(); call_ok(0xFFFFFFFF,SRC,1); assert(MEM8(0xFFFFFFFF)=='s');
    /* Safe stack decoding: valid adjacent mappings, guard and 32-bit wrap. */
    reset(); g_esp=STACK+page-8; call_ok(DST,SRC,1);
    reset(); g_esp=STACK+page-8; frame(DST,SRC,1); protect(STACK+page,page,PROT_NONE);
    reject_call("read"); assert(MEM8(DST)==0xA5);
    reset(); g_esp=0xFFFFFFF8; reject_call("range");
    reset(); g_esp=0; reject_call("range");
    printf("PASS: %u strncpy ABI/semantics/mapping/protection cases using real guest_mem mappings\n",passed);
    return 0;
}
