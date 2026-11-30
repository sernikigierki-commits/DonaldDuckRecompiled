#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <wchar.h>
#include <stdio.h>
/* GUI launcher uses the private embedded interpreter. No system Python search. */
int WINAPI wWinMain(HINSTANCE a,HINSTANCE b,wchar_t *args,int show){(void)a;(void)b;(void)args;(void)show;
 wchar_t root[32768],python[32768],script[32768],cmd[65536],logs[32768],logfile[32768];if(!GetModuleFileNameW(NULL,root,32768))return 1;
 wchar_t *slash=wcsrchr(root,L'\\');if(!slash)return 1;*slash=0;
#ifdef DPC_PLAY_LAUNCHER
 swprintf(python,32768,L"%ls\\runtime\\python.exe",root);swprintf(script,32768,L"%ls\\play.py",root);
#else
 swprintf(python,32768,L"%ls\\runtime\\pythonw.exe",root);swprintf(script,32768,L"%ls\\app\\setup_gui.py",root);
#endif
 swprintf(cmd,65536,L"\"%ls\" -X utf8 -u \"%ls\"",python,script);STARTUPINFOW si={.cb=sizeof si};PROCESS_INFORMATION pi;
 swprintf(logs,32768,L"%ls\\logs",root);CreateDirectoryW(logs,NULL);
 swprintf(logfile,32768,L"%ls\\bootstrap-%lu-%llu.log",logs,GetCurrentProcessId(),(unsigned long long)GetTickCount64());
 SECURITY_ATTRIBUTES sa={sizeof sa,NULL,TRUE};HANDLE output=CreateFileW(logfile,GENERIC_WRITE,FILE_SHARE_READ,&sa,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,NULL),input=CreateFileW(L"NUL",GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE,&sa,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,NULL);
 if(output==INVALID_HANDLE_VALUE||input==INVALID_HANDLE_VALUE){MessageBoxW(NULL,L"Cannot create the startup log.",L"DonaldPCRecomp",MB_ICONERROR);return 3;}
 si.dwFlags=STARTF_USESTDHANDLES;si.hStdInput=input;si.hStdOutput=output;si.hStdError=output;SetEnvironmentVariableW(L"PYTHONUTF8",L"1");SetEnvironmentVariableW(L"PYTHONIOENCODING",L"utf-8");
 if(!CreateProcessW(python,cmd,NULL,NULL,TRUE,CREATE_UNICODE_ENVIRONMENT|CREATE_NO_WINDOW,NULL,root,&si,&pi)){MessageBoxW(NULL,L"The packaged runtime could not start. Please reinstall this package.",L"DonaldPCRecomp",MB_ICONERROR);return 2;}
 CloseHandle(output);CloseHandle(input);CloseHandle(pi.hThread);WaitForSingleObject(pi.hProcess,INFINITE);DWORD code=1;GetExitCodeProcess(pi.hProcess,&code);CloseHandle(pi.hProcess);return (int)code;}
