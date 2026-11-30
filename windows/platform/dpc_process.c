#define _GNU_SOURCE
#include "dpc_platform.h"
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
static wchar_t*wide(const char*s){if(!s)return NULL;int n=MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,s,-1,NULL,0);if(!n)return NULL;wchar_t*w=malloc((size_t)n*sizeof*w);if(w&&!MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,s,-1,w,n)){free(w);w=NULL;}return w;}
void*dpc_library_open_utf8(const char*s){wchar_t*w=wide(s);if(!w)return NULL;HMODULE h=LoadLibraryW(w);free(w);return(void*)h;}
void*dpc_library_symbol(void*h,const char*n){return(void*)(uintptr_t)GetProcAddress((HMODULE)h,n);}
void dpc_library_close(void*h){if(h)FreeLibrary((HMODULE)h);}
int dpc_run_process(const char*const argv[],unsigned timeout,uint32_t*code){
 if(!argv||!argv[0]||!code)return -1;size_t capacity=1;
 for(size_t i=0;argv[i];++i){size_t n=strlen(argv[i]);if(n>(SIZE_MAX-capacity-4)/2)return -1;capacity+=2*n+4;}
 char*cmd=malloc(capacity);if(!cmd)return -1;char*p=cmd;
 /* Windows CRT argv quoting: backslashes only double before a quote/end. */
 for(size_t i=0;argv[i];++i){if(i)*p++=' ';*p++='"';size_t bs=0;
  for(const char*s=argv[i];;s++){
   if(*s=='\\'){bs++;continue;}
   size_t emit=(*s=='"'||!*s)?bs*2:bs;while(emit--)*p++='\\';bs=0;
   if(!*s)break;if(*s=='"')*p++='\\';*p++=*s;
  }*p++='"';
 }*p=0;
 wchar_t*application=wide(argv[0]),*command=wide(cmd);free(cmd);if(!application||!command){free(application);free(command);return -1;}
 STARTUPINFOW si={0};si.cb=sizeof si;PROCESS_INFORMATION pi={0};
 BOOL ok=CreateProcessW(application,command,NULL,NULL,FALSE,CREATE_NO_WINDOW,NULL,NULL,&si,&pi);free(application);free(command);if(!ok)return -1;CloseHandle(pi.hThread);
 DWORD r=WaitForSingleObject(pi.hProcess,timeout);int result=0;
 if(r==WAIT_TIMEOUT){result=1;if(!TerminateProcess(pi.hProcess,124)){DWORD e;if(!GetExitCodeProcess(pi.hProcess,&e)||e==STILL_ACTIVE)result=-1;}WaitForSingleObject(pi.hProcess,INFINITE);}
 else if(r!=WAIT_OBJECT_0)result=-1;
 DWORD exitcode;if(!GetExitCodeProcess(pi.hProcess,&exitcode))result=-1;else *code=exitcode;CloseHandle(pi.hProcess);return result;
}
#else
#include <dlfcn.h>
#include <spawn.h>
#include <sys/wait.h>
#include <signal.h>
#include <errno.h>
extern char **environ;
void*dpc_library_open_utf8(const char*s){return dlopen(s,RTLD_NOW|RTLD_LOCAL);}
void*dpc_library_symbol(void*h,const char*n){return dlsym(h,n);}
void dpc_library_close(void*h){if(h)dlclose(h);}
int dpc_run_process(const char*const argv[],unsigned timeout,uint32_t*code){
 if(!argv||!argv[0]||!code)return -1;pid_t pid;int error=posix_spawnp(&pid,argv[0],NULL,NULL,(char*const*)argv,environ);if(error){errno=error;return -1;}
 uint64_t start=dpc_counter();int result=0,status;
 for(;;){pid_t done=waitpid(pid,&status,WNOHANG);if(done==pid)break;if(done<0&&errno!=EINTR)return -1;
  if((double)(dpc_counter()-start)*1000.0/dpc_frequency()>=timeout){if(kill(pid,SIGKILL)&&errno!=ESRCH)return -1;while(waitpid(pid,&status,0)<0)if(errno!=EINTR)return -1;result=1;break;}dpc_sleep_ms(1);
 }
 *code=WIFEXITED(status)?(uint32_t)WEXITSTATUS(status):128u+(uint32_t)WTERMSIG(status);return result;
}
#endif
