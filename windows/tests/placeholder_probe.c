#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
typedef void *(WINAPI *v2)(HANDLE,void*,SIZE_T,ULONG,ULONG,void*,ULONG);
static void query(void *p){MEMORY_BASIC_INFORMATION q;VirtualQuery(p,&q,sizeof q);printf("query %p base=%p allocation=%p length=%llx state=%lx type=%lx protect=%lx allocationprotect=%lx\n",p,q.BaseAddress,q.AllocationBase,(unsigned long long)q.RegionSize,q.State,q.Type,q.Protect,q.AllocationProtect);}
int main(void){v2 f=(v2)GetProcAddress(GetModuleHandleW(L"kernelbase.dll"),"VirtualAlloc2");void*p=f(GetCurrentProcess(),NULL,0x100000,MEM_RESERVE|MEM_RESERVE_PLACEHOLDER,PAGE_NOACCESS,NULL,0);printf("reserve=%p error=%lu\n",p,GetLastError());query(p);BOOL ok=VirtualFree(p,0x10000,MEM_RELEASE|MEM_PRESERVE_PLACEHOLDER);printf("split=%d error=%lu\n",ok,GetLastError());query(p);void*q=f(GetCurrentProcess(),p,0x10000,MEM_RESERVE|MEM_COMMIT|MEM_REPLACE_PLACEHOLDER,PAGE_READWRITE,NULL,0);printf("replace=%p error=%lu\n",q,GetLastError());query(p);ok=VirtualFree(p,0,MEM_RELEASE|MEM_PRESERVE_PLACEHOLDER);printf("free0=%d error=%lu\n",ok,GetLastError());query(p);return 0;}
