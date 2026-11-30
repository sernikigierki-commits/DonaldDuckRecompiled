#include "dpc_platform.h"
#include <assert.h>
#include <string.h>
#include <stdio.h>
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
extern char *dpc_getenv_utf8(const char *);
static void env_test(void){
 const wchar_t *key=L"DPC_TEST_żółć";
 const char *utf8key="DPC_TEST_żółć";
 assert(SetEnvironmentVariableW(key,L"C:\\żółć\\Игра"));
 char *a=dpc_getenv_utf8(utf8key);assert(a&&!strcmp(a,"C:\\żółć\\Игра"));
 assert(SetEnvironmentVariableW(key,L"other"));assert(!strcmp(dpc_getenv_utf8(utf8key),"other"));
 assert(!strcmp(a,"C:\\żółć\\Игра"));
 assert(SetEnvironmentVariableW(key,L""));assert(!strcmp(dpc_getenv_utf8(utf8key),""));
 assert(SetEnvironmentVariableW(key,NULL));assert(!dpc_getenv_utf8(utf8key));
 assert(!dpc_getenv_utf8(""));assert(!dpc_getenv_utf8("BAD=KEY"));
 puts("PASS: Windows wide environment UTF8, mutation, retained pointers, empty, missing");
}
#endif
int dpc_main(int argc,char**argv){
#ifdef _WIN32
 env_test();
#endif
 const char*value="za\xC5\xBC\xC3\xB3\xC5\x82\xC4\x87 space \"quote\" \\";
 if(argc>1&&!strcmp(argv[1],"--child"))return argc==4&&!strcmp(argv[2],value)&&!strcmp(argv[3],"")?37:38;
 if(argc>1&&!strcmp(argv[1],"--sleep")){dpc_sleep_ms(5000);return 0;}
 uint32_t code=0;assert(dpc_run_process((const char*[]){argv[0],"--child",value,"",NULL},5000,&code)==0&&code==37);
 assert(dpc_run_process((const char*[]){argv[0],"--sleep",NULL},50,&code)==1);printf("timeout child status=%u\n",code);
 assert(dpc_run_process((const char*[]){"dpc-definitely-missing-120.exe",NULL},100,&code)==-1);
#ifdef _WIN32
 void*h=dpc_library_open_utf8("kernel32.dll");assert(h&&dpc_library_symbol(h,"GetCurrentProcessId"));
#else
 void*h=dpc_library_open_utf8("libc.so.6");assert(h&&dpc_library_symbol(h,"getpid"));
#endif
 assert(!dpc_library_symbol(h,"dpc_missing_symbol_120"));dpc_library_close(h);puts("PASS: native child UTF8/quotes/spaces/trailing-backslash/emptyargv,exit37,timeout,missingprogram,dynamiclibrary");return 0;
}
