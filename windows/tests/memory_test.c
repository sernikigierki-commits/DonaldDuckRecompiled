#include "win32hle.h"
#include "dpc_platform.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <string.h>
#include <pthread.h>
ptrdiff_t g_mem_base;
extern void hle_mem_dump_stats(const char*tag);
void hle_fatal(const char*f,...){va_list a;va_start(a,f);vfprintf(stderr,f,a);va_end(a);abort();}
static void*worker(void*arg){uintptr_t id=(uintptr_t)arg;for(int i=0;i<2000;++i){unsigned char*p=hle_heap_alloc(200+(unsigned)id,1);assert(p);assert(hle_va(p));p[100]=(unsigned char)id;assert(p[99]==0);hle_heap_free(p);}return NULL;}
int main(void){
 _Static_assert(sizeof(void*)==8,"requires native x64");_Static_assert(sizeof(uint32_t)==4,"guest word");
 dpc_memory m={0},collision={0};size_t page=dpc_page_size();assert(dpc_reserve(&m,NULL,0x100000));assert(!dpc_reserve(&collision,m.base,0x10000));assert(!dpc_access(m.base,page,0));
 assert(!dpc_reset(&m,m.size-1,page,DPC_READ));assert(!dpc_reset(&m,0,SIZE_MAX,DPC_READ));
 assert(dpc_reset(&m,0,2*page,DPC_READ|DPC_WRITE));unsigned char bytes[32],readback[32];memset(bytes,0xDA,sizeof bytes);assert(dpc_transfer(m.base+page-16,bytes,32,1));assert(dpc_transfer(m.base+page-16,readback,32,0)&&!memcmp(bytes,readback,32));
 assert(dpc_protect(&m,page,page,DPC_READ));assert(!dpc_transfer(m.base+page-16,bytes,32,1));assert(dpc_transfer(m.base+page-16,readback,32,0));
 assert(dpc_reset(&m,page,page,DPC_NONE));assert(!dpc_transfer(m.base+page-16,readback,32,0));assert(dpc_reset(&m,page,page,DPC_READ|DPC_WRITE));assert(m.base[page]==0);assert(dpc_release(&m));
 hle_mem_init();printf("guest_base=%p host_main=%p\n",(void*)g_mem_base,(void*)(uintptr_t)&main);assert(g_mem_base);assert(!dpc_access((void*)g_mem_base,4096,0));
 uint32_t addresses[]={0x00400000,0x10000000,0x30000000,0x31000000,0x7F000000,0xFFFF0000};
 for(unsigned i=0;i<6;++i){uint32_t a=addresses[i];assert(hle_vm_reserve(a,65536)==a);assert(hle_va(hle_ptr(a))==a);MEM32(a)=0x12345678;assert(!hle_vm_reserve(a,65536));hle_vm_zero(a,65536);assert(MEM32(a)==0);hle_vm_release(a,0);assert(!dpc_access(hle_ptr(a),4,0));assert(hle_vm_reserve(a,65536)==a&&MEM32(a)==0);hle_vm_release(a,0);}
 assert(!hle_vm_reserve(1,4096));assert(!hle_vm_reserve(0xFFFF0000,0x20000));
 pthread_t threads[4];for(uintptr_t i=0;i<4;++i)assert(!pthread_create(&threads[i],NULL,worker,(void*)i));for(unsigned i=0;i<4;++i)assert(!pthread_join(threads[i],NULL));
 uint64_t t=dpc_counter();dpc_sleep_ms(20);assert(dpc_counter()>t&&dpc_frequency()>0);
 const char*name="unicode-\xC5\xBC\xC3\xB3\xC5\x82\xC4\x87-\xE4\xB8\xAD.tmp";FILE*f=dpc_fopen_utf8(name,"wb");assert(f);assert(fwrite(bytes,1,32,f)==32&&!fclose(f));f=dpc_fopen_utf8(name,"rb");assert(f);assert(fread(readback,1,32,f)==32&&!fclose(f)&&!memcmp(bytes,readback,32));
 hle_mem_dump_stats("120C-test");puts("PASS: original guest allocator,4GiB,6 fixedguestVA,collision,zero/recommit,protection,cross-page transfer,8000 concurrent heap cycles,clock,UTF8 file");return 0;
}
