#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <dbghelp.h>
#include <stdio.h>
#include <time.h>
#include <errno.h>
#include <io.h>
#include <sys/types.h>
#include "dpc_platform.h"
long dpc_sysconf(int key){if(key==1)return (long)dpc_page_size();if(key==2){SYSTEM_INFO s;GetSystemInfo(&s);return s.dwNumberOfProcessors;}errno=EINVAL;return -1;}
struct tm *dpc_localtime_r(const time_t *t,struct tm *r){return localtime_s(r,t)?NULL:r;}
struct tm *dpc_gmtime_r(const time_t *t,struct tm *r){return gmtime_s(r,t)?NULL:r;}
int dpc_backtrace(void **frames,int count){return (int)CaptureStackBackTrace(0,count,frames,NULL);}
void dpc_backtrace_symbols_fd(void *const *frames,int count,int fd){
 (void)fd;HANDLE process=GetCurrentProcess();SymInitialize(process,NULL,TRUE);
 for(int i=0;i<count;i++){char buffer[sizeof(SYMBOL_INFO)+512];SYMBOL_INFO *s=(SYMBOL_INFO*)buffer;s->SizeOfStruct=sizeof *s;s->MaxNameLen=511;DWORD64 off=0;
  if(SymFromAddr(process,(DWORD64)(uintptr_t)frames[i],&off,s))fprintf(stderr,"#%d %p %s+0x%llx\n",i,frames[i],s->Name,(unsigned long long)off);
  else fprintf(stderr,"#%d %p (image base %p)\n",i,frames[i],GetModuleHandleW(NULL));
 }
}
static LONG WINAPI crash(EXCEPTION_POINTERS *e){fprintf(stderr,"[Windows exception] code=%08lx pc=%p guest trace follows in log; host image=%p\n",e->ExceptionRecord->ExceptionCode,e->ExceptionRecord->ExceptionAddress,GetModuleHandleW(NULL));
 CONTEXT c=*e->ContextRecord;STACKFRAME64 f={0};f.AddrPC.Offset=c.Rip;f.AddrPC.Mode=AddrModeFlat;f.AddrStack.Offset=c.Rsp;f.AddrStack.Mode=AddrModeFlat;f.AddrFrame.Offset=c.Rbp;f.AddrFrame.Mode=AddrModeFlat;
 HANDLE p=GetCurrentProcess();SymInitialize(p,NULL,TRUE);void *frames[64];int n=0;
 frames[n++]=(void*)(uintptr_t)c.Rip;
 while(n<64&&StackWalk64(IMAGE_FILE_MACHINE_AMD64,p,GetCurrentThread(),&f,&c,NULL,SymFunctionTableAccess64,SymGetModuleBase64,NULL)&&f.AddrPC.Offset)frames[n++]=(void*)(uintptr_t)f.AddrPC.Offset;
 dpc_backtrace_symbols_fd(frames,n,2);fflush(stderr);return EXCEPTION_EXECUTE_HANDLER;
}
void dpc_install_crash_handler(void){SetUnhandledExceptionFilter(crash);}

int dpc_futimens(int fd,const struct timespec ts[2]){
 FILETIME f[2];FILETIME *p[2]={NULL,NULL};
 for(int i=0;i<2;i++)if(ts[i].tv_nsec!=1073741822L){uint64_t value=(uint64_t)ts[i].tv_sec*10000000+116444736000000000ULL+(uint64_t)ts[i].tv_nsec/100;f[i].dwLowDateTime=(DWORD)value;f[i].dwHighDateTime=(DWORD)(value>>32);p[i]=&f[i];}
 if(!SetFileTime((HANDLE)_get_osfhandle(fd),NULL,p[0],p[1])){errno=EACCES;return -1;}return 0;
}
ssize_t dpc_getline(char **line,size_t *capacity,FILE *f){
 if(!line||!capacity||!f){errno=EINVAL;return -1;}size_t n=0;
 for(;;){int c=fgetc(f);if(c==EOF){if(!n)return -1;break;}
  if(!*line||n+1>=*capacity){size_t next=*line&&*capacity?*capacity*2:128;if(next<=n){errno=ENOMEM;return -1;}char *p=realloc(*line,next);if(!p)return -1;*line=p;*capacity=next;}
  (*line)[n++]=(char)c;if(c=='\n')break;
 }(*line)[n]=0;return (ssize_t)n;
}
