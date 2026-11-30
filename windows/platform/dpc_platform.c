#define _GNU_SOURCE
#include "dpc_platform.h"
#include <stdlib.h>
#include <string.h>
#include <limits.h>
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <wchar.h>
#include <io.h>
#include "dpc_placeholder.inc"
static DWORD winprot(int p){
 if(p&DPC_EXEC)return p&DPC_WRITE?PAGE_EXECUTE_READWRITE:p&DPC_READ?PAGE_EXECUTE_READ:PAGE_EXECUTE;
 return p&DPC_WRITE?PAGE_READWRITE:p&DPC_READ?PAGE_READONLY:PAGE_NOACCESS;
}
size_t dpc_page_size(void){SYSTEM_INFO s;GetSystemInfo(&s);return s.dwPageSize;}
int dpc_reserve(dpc_memory*m,void*want,size_t n){
 if(!m||m->base||!n)return 0;
 void*p=VirtualAlloc(want,n,MEM_RESERVE,PAGE_NOACCESS);
 if(!p)return 0;
 if(want&&p!=want){VirtualFree(p,0,MEM_RELEASE);return 0;}
 m->base=p;m->size=n;return 1;
}
#else
#include <unistd.h>
#include <sys/mman.h>
#include <sys/uio.h>
#include <time.h>
#include <errno.h>
size_t dpc_page_size(void){return (size_t)sysconf(_SC_PAGESIZE);}
int dpc_reserve(dpc_memory*m,void*want,size_t n){
 if(!m||m->base||!n)return 0;
 int flags=MAP_PRIVATE|MAP_ANONYMOUS|MAP_NORESERVE;
 if(want)flags|=MAP_FIXED_NOREPLACE;
 void*p=mmap(want,n,PROT_NONE,flags,-1,0);
 if(p==MAP_FAILED)return 0;
 if(want&&p!=want){munmap(p,n);return 0;}
 m->base=p;m->size=n;return 1;
}
#endif
static int valid(dpc_memory*m,size_t o,size_t n,int p){size_t page=dpc_page_size();return m&&m->base&&n&&o<=m->size&&n<=m->size-o&&o%page==0&&n%page==0&&(p&~7)==0;}
int dpc_reset(dpc_memory*m,size_t o,size_t n,int p){
 if(!valid(m,o,n,p))return 0;
#ifdef _WIN32
 if(m->placeholders)return ph_reset(m,o,n,p);
 /* Retain the complete4GiB reservation: releasing a subrange would fail
  * and would allow a host DLL to occupy guest addresses. */
 if(!VirtualFree(m->base+o,n,MEM_DECOMMIT))return 0;
 return p==DPC_NONE||VirtualAlloc(m->base+o,n,MEM_COMMIT,winprot(p))==m->base+o;
#else
 return mmap(m->base+o,n,p,MAP_PRIVATE|MAP_ANONYMOUS|MAP_FIXED,-1,0)==m->base+o;
#endif
}
int dpc_protect(dpc_memory*m,size_t o,size_t n,int p){
 if(!valid(m,o,n,p))return 0;
#ifdef _WIN32
 DWORD old;return VirtualProtect(m->base+o,n,winprot(p),&old)!=0;
#else
 return mprotect(m->base+o,n,p)==0;
#endif
}
int dpc_release(dpc_memory*m){
 if(!m||!m->base)return 0;
#ifdef _WIN32
 if(m->placeholders){if(!ph_clear(m,0,m->size))return 0;}
 if(!VirtualFree(m->base,0,MEM_RELEASE))return 0;
#else
 if(munmap(m->base,m->size))return 0;
#endif
 m->base=NULL;m->size=0;return 1;
}
int dpc_access(const void*p,size_t n,int write){
 uintptr_t lo=(uintptr_t)p;if(!n)return 1;if(!lo||n>UINTPTR_MAX-lo)return 0;uintptr_t end=lo+n;
#ifdef _WIN32
 while(lo<end){MEMORY_BASIC_INFORMATION mi;if(!VirtualQuery((void*)lo,&mi,sizeof mi))return 0;
 DWORD q=mi.Protect&0xff;if(mi.State!=MEM_COMMIT||(mi.Protect&PAGE_GUARD))return 0;
 int rd=q==PAGE_READONLY||q==PAGE_READWRITE||q==PAGE_WRITECOPY||q==PAGE_EXECUTE_READ||q==PAGE_EXECUTE_READWRITE||q==PAGE_EXECUTE_WRITECOPY;
 int wr=q==PAGE_READWRITE||q==PAGE_WRITECOPY||q==PAGE_EXECUTE_READWRITE||q==PAGE_EXECUTE_WRITECOPY;
 if(!rd||(write&&!wr))return 0;
 uintptr_t next=(uintptr_t)mi.BaseAddress+mi.RegionSize;if(next<=lo)return 0;lo=next;
 }return 1;
#else
 FILE*f=fopen("/proc/self/maps","r");if(!f)return 0;char line[1024],mode[5];unsigned long long a,b;
 while(lo<end&&fgets(line,sizeof line,f))if(sscanf(line,"%llx-%llx %4s",&a,&b,mode)==3&&b>lo){if(a>lo||mode[0]!='r'||(write&&mode[1]!='w'))break;lo=(uintptr_t)b;}
 fclose(f);return lo>=end;
#endif
}
int dpc_transfer(void*guest,void*buffer,size_t n,int write){
 if(!dpc_access(guest,n,write))return 0;if(!n)return 1;
#ifdef _WIN32
 SIZE_T done=0;BOOL ok=write?WriteProcessMemory(GetCurrentProcess(),guest,buffer,n,&done):ReadProcessMemory(GetCurrentProcess(),guest,buffer,n,&done);return ok&&done==n;
#else
 struct iovec local={buffer,n},remote={guest,n};ssize_t done;
 do{done=write?process_vm_writev(getpid(),&local,1,&remote,1,0):process_vm_readv(getpid(),&local,1,&remote,1,0);}while(done<0&&errno==EINTR);
 return done>=0&&(size_t)done==n;
#endif
}
uint64_t dpc_counter(void){
#ifdef _WIN32
 LARGE_INTEGER t;if(!QueryPerformanceCounter(&t))abort();return (uint64_t)t.QuadPart;
#else
 struct timespec t;if(clock_gettime(CLOCK_MONOTONIC,&t))abort();return(uint64_t)t.tv_sec*1000000000+t.tv_nsec;
#endif
}
uint64_t dpc_frequency(void){
#ifdef _WIN32
 LARGE_INTEGER t;if(!QueryPerformanceFrequency(&t))abort();return(uint64_t)t.QuadPart;
#else
 return 1000000000;
#endif
}
void dpc_sleep_ms(unsigned ms){
#ifdef _WIN32
 Sleep(ms);
#else
 struct timespec t={ms/1000,(long)(ms%1000)*1000000};while(nanosleep(&t,&t)&&errno==EINTR){}
#endif
}
FILE*dpc_fopen_utf8(const char*p,const char*mode){
#ifdef _WIN32
 if(!p||!mode)return NULL;
 int n=MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,p,-1,NULL,0),k=MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,mode,-1,NULL,0);if(!n||!k)return NULL;
 wchar_t*wp=malloc((size_t)n*sizeof*wp),*wm=malloc((size_t)k*sizeof*wm);FILE*f=NULL;
 if(wp&&wm&&MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,p,-1,wp,n)&&MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,mode,-1,wm,k))f=_wfopen(wp,wm);free(wp);free(wm);return f;
#else
 return fopen(p,mode);
#endif
}
