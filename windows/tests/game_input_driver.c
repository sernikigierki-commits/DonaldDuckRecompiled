/* Test utility: injects ordinary Win32 keyboard messages into the actual SDL
 * game window. It never reads/writes guest state or replaces the game engine. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
int main(int argc,char **argv){if(argc!=2)return 2;FILE *f=fopen(argv[1],"r");if(!f)return 3;
 HWND w=NULL;DWORD start=GetTickCount();while(!(w=FindWindowW(NULL,L"DonaldPCRecomp"))){if(GetTickCount()-start>15000)return 4;Sleep(20);}start=GetTickCount();
 unsigned ms,key,down;while(fscanf(f,"%u %u %u",&ms,&key,&down)==3){while(GetTickCount()-start<ms)Sleep(5);UINT scan=MapVirtualKeyW(key,MAPVK_VK_TO_VSC);LPARAM flags=1|((LPARAM)scan<<16)|((key>=VK_PRIOR&&key<=VK_DOWN)?((LPARAM)1<<24):0)|(down?0:((LPARAM)3<<30));if(!PostMessageW(w,down?WM_KEYDOWN:WM_KEYUP,key,flags))return 5;printf("input elapsed=%lu vk=%u down=%u\n",GetTickCount()-start,key,down);fflush(stdout);}fclose(f);return 0;}
