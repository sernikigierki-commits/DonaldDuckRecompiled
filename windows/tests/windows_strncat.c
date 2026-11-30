/* Original step74 fixture; only host mapping calls adapted to Windows. */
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
#define PROT_EXEC 4
#include <unistd.h>
#include "win32hle.h"

uint32_t g_eax, g_ecx, g_edx, g_esp, g_ebx, g_esi, g_edi, g_ebp, g_cur_func;
double g_st[8];
int g_fp_top;
uint16_t g_fpu_cw;
ptrdiff_t g_mem_base;
extern void donald_crt_strncat(void);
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
    DWORD old;assert(VirtualProtect(hle_ptr(va),n,prot&PROT_EXEC?PAGE_EXECUTE_READWRITE:prot&PROT_WRITE?PAGE_READWRITE:prot&PROT_READ?PAGE_READONLY:PAGE_NOACCESS,&old));
}
static void reset(void) {
    const uint32_t regions[] = {SRC,DST,STACK,HIGH};
    for (unsigned i=0; i<4; ++i) protect(regions[i], REGION, PROT_READ|PROT_WRITE);
    memset(hle_ptr(SRC), 's', REGION);
    memset(hle_ptr(DST), 0xA5, REGION);
    MEM8(DST)=0;
    memset(hle_ptr(STACK), 0xBC, REGION);
    memset(hle_ptr(HIGH), 'h', REGION);
    g_eax=1; g_ecx=2; g_edx=3; g_ebx=4; g_esi=5; g_edi=6; g_ebp=7;
    g_cur_func=0x45A060; g_esp=STACK+0x100;
    g_fp_top=3; g_fpu_cw=0x027F;
    for (unsigned i=0; i<8; ++i) { g_st[i]=100+i; g_st_i64[i]=200+i; }
}
static void unchanged(void) {
    assert(g_ecx==2 && g_edx==3 && g_ebx==4 && g_esi==5 && g_edi==6 && g_ebp==7);
    assert(g_cur_func==0x45A060 && g_fp_top==3 && g_fpu_cw==0x027F);
    for (unsigned i=0; i<8; ++i) { assert(g_st[i]==100+i); assert(g_st_i64[i]==200+i); }
}
static void frame(uint32_t d, uint32_t s, uint32_t n) {
    uint32_t words[]={0xDEADBEEF,d,s,n};
    memcpy(hle_ptr(g_esp), words, sizeof words);
}
static void call_ok(uint32_t d, uint32_t s, uint32_t n) {
    frame(d,s,n);
    uint32_t sp=g_esp, old[4]; memcpy(old,hle_ptr(sp),sizeof old);
    donald_crt_strncat();
    assert(g_eax==d && g_esp==sp+4);
    assert(memcmp(old,hle_ptr(sp),sizeof old)==0);
    unchanged();
    g_esp+=12; assert(g_esp==sp+16); /* actual caller cleanup */
    ++passed;
}
static void reject_call(const char *why) {
    uint32_t sp=g_esp;
    rejecting=1;
    if (!setjmp(failure)) { donald_crt_strncat(); assert(!"expected fatal"); }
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
    const unsigned lengths[]={0,1,255,256,257,511};
    const uint32_t counts[]={0,1,2,255,256,257,600,UINT32_MAX};
    for(unsigned d=0;d<6;++d) for(unsigned s=0;s<6;++s) for(unsigned c=0;c<8;++c) {
        reset();
        unsigned dl=lengths[d], sl=lengths[s], n=counts[c]<sl?counts[c]:sl;
        memset(hle_ptr(DST),'d',dl); MEM8(DST+dl)=0;
        memset(hle_ptr(SRC),'s',sl); MEM8(SRC+sl)=0;
        unsigned char expected[1024];
        memset(expected,'d',dl); memset(expected+dl,'s',n); expected[dl+n]=0;
        call_ok(DST,SRC,counts[c]);
        assert(memcmp(hle_ptr(DST),expected,dl+n+1)==0);
        assert(MEM8(DST+dl+n+1)==0xA5); /* no padding, no extra write */
        for(unsigned i=0;i<sl;++i) assert(MEM8(SRC+i)=='s');
        assert(MEM8(SRC+sl)==0);
    }
    reset(); memcpy(hle_ptr(DST),"abc",4);
    MEM8(SRC)=0xFF; MEM8(SRC+1)=0x80; MEM8(SRC+2)=0;
    call_ok(DST,SRC,10);
    assert(memcmp(hle_ptr(DST),"abc\xFF\x80",6)==0 && MEM8(DST+6)==0xA5);
    /* count=0: valid destination remains NUL terminated; no source access. */
    reset(); memcpy(hle_ptr(DST),"abc",4); protect(SRC,page,PROT_NONE);
    call_ok(DST,SRC,0); assert(memcmp(hle_ptr(DST),"abc",4)==0);
    reset(); MEM8(DST+page-1)=0; protect(DST+page,page,PROT_NONE);
    call_ok(DST+page-1,SRC,0); assert(MEM8(DST+page-1)==0);
    /* A large count does not require count writable bytes when src is short. */
    reset(); MEM8(DST+page-2)=0; MEM8(SRC)='x'; MEM8(SRC+1)=0;
    protect(DST+page,page,PROT_NONE); call_ok(DST+page-2,SRC,UINT32_MAX);
    assert(memcmp(hle_ptr(DST+page-2),"x",2)==0);
    /* Source NUL just before a guard; or count stops exactly at the guard. */
    reset(); MEM8(SRC+page-1)=0; protect(SRC+page,page,PROT_NONE);
    call_ok(DST,SRC+page-3,600); assert(memcmp(hle_ptr(DST),"ss",3)==0);
    reset(); protect(SRC+page,page,PROT_NONE);
    call_ok(DST,SRC+page-3,3); assert(memcmp(hle_ptr(DST),"sss",4)==0);
    reset(); protect(SRC+page,page,PROT_NONE);
    bad(DST,SRC+page-3,4,"read"); assert(MEM8(DST)==0 && MEM8(DST+1)==0xA5);
    /* Adjacent mappings, destination scan and append both cross boundaries. */
    reset(); memset(hle_ptr(DST+page-8),'d',12); MEM8(DST+page+4)=0;
    MEM8(SRC+page+5)=0; protect(SRC+page,page,PROT_READ);
    protect(DST,page,PROT_READ); /* prefix need not be writable */
    call_ok(DST+page-8,SRC+page-5,30);
    assert(memcmp(hle_ptr(DST+page-8),"ddddddddddddssssssssss",23)==0);
    reset(); MEM8(DST+page-2)=0;
    protect(DST+page,page,PROT_READ|PROT_WRITE|PROT_EXEC);
    call_ok(DST+page-2,SRC,8);
    assert(memcmp(hle_ptr(DST+page-2),"ssssssss",9)==0);
    /* The appended NUL needs its own byte; preflight must include it. */
    reset(); MEM8(DST+page-3)=0; protect(DST+page,page,PROT_NONE);
    bad(DST+page-3,SRC,3,"destination"); assert(MEM8(DST+page-3)==0);
    reset(); MEM8(DST+page-4)=0; protect(DST+page,page,PROT_NONE);
    call_ok(DST+page-4,SRC,3); assert(memcmp(hle_ptr(DST+page-4),"sss",4)==0);
    reset(); MEM8(SRC)=0; MEM8(DST+page-1)=0; protect(DST+page,page,PROT_NONE);
    call_ok(DST+page-1,SRC,UINT32_MAX); assert(MEM8(DST+page-1)==0);
    /* An interior hole must not be missed even if the end is writable. */
    reset(); protect(DST+page,page,PROT_NONE); bad(DST,SRC,page*3,"destination");
    assert(MEM8(DST)==0 && MEM8(DST+page*2)==0xA5);
    reset(); protect(DST,page,PROT_READ); bad(DST,SRC,1,"destination"); assert(MEM8(DST)==0);
    /* Windows has no write-only page protection: PAGE_READWRITE is readable. */ assert(MEM8(DST)==0);

    /* No destination NUL before inaccessible memory, and missing src mapping. */
    reset(); memset(hle_ptr(DST),'d',page); protect(DST+page,page,PROT_NONE);
    bad(DST,SRC,1,"read"); assert(MEM8(DST)=='d');
    reset(); bad(0,SRC,1,"range");
    reset(); bad(DST,0,1,"range"); assert(MEM8(DST)==0);
    reset(); bad(DST,0x7F000000,1,"read");
    reset(); bad(0x23000000,SRC,1,"read");
    reset(); hle_vm_release(SRC,REGION); bad(DST,SRC,1,"read");
    assert(hle_vm_reserve(SRC,REGION)==SRC);
    reset(); assert(VirtualFree(hle_ptr(DST+page),page,MEM_DECOMMIT)); MEM8(DST+page-2)=0;
    bad(DST+page-2,SRC,2,"destination"); assert(MEM8(DST+page-2)==0);
    assert(VirtualAlloc(hle_ptr(DST+page),page,MEM_COMMIT,PAGE_READWRITE)==hle_ptr(DST+page));
    /* End of 32-bit space, overflow and early NUL with UINT32_MAX count. */
    reset(); MEM8(0xFFFFFFFF)=0;
    call_ok(DST,0xFFFFFFFE,UINT32_MAX); assert(memcmp(hle_ptr(DST),"h",2)==0);
    reset(); bad(DST,0xFFFFFFFE,3,"range"); assert(MEM8(DST)==0);
    reset(); MEM8(0xFFFFFFFF)=0; MEM8(SRC)=0;
    call_ok(0xFFFFFFFE,SRC,UINT32_MAX); assert(MEM8(0xFFFFFFFE)=='h' && MEM8(0xFFFFFFFF)==0);
    reset(); MEM8(0xFFFFFFFF)=0;
    bad(0xFFFFFFFE,SRC,1,"range"); assert(MEM8(0xFFFFFFFE)=='h' && MEM8(0xFFFFFFFF)==0);
    reset(); MEM8(0xFFFFFFFE)=0;
    call_ok(0xFFFFFFFE,SRC,1); assert(MEM8(0xFFFFFFFE)=='s' && MEM8(0xFFFFFFFF)==0);
    reset(); bad(0xFFFFFFFE,SRC,1,"range"); assert(MEM8(0xFFFFFFFE)=='h');
    /* Safe ABI frame decoding on a boundary, inaccessible stack, wrap. */
    reset(); g_esp=STACK+page-8; call_ok(DST,SRC,1); assert(memcmp(hle_ptr(DST),"s",2)==0);
    reset(); g_esp=STACK+page-8; frame(DST,SRC,1); protect(STACK+page,page,PROT_NONE);
    reject_call("read"); assert(MEM8(DST)==0);
    reset(); g_esp=0xFFFFFFF8; reject_call("range");
    reset(); g_esp=0; reject_call("range");
    printf("PASS: %u strncat ABI/result/mapping/protection cases with real guest_mem\n",passed);
    return 0;
}

