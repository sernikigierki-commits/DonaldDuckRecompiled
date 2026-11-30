#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <io.h>
#include "dpc_platform.h"
#include "dpc_fs.h"
static void put_utf8(const wchar_t *name,const char *value){
 wchar_t wide[4096];assert(MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,value,-1,wide,4096));assert(SetEnvironmentVariableW(name,wide));
}
int main(void){
 assert(dpc_path_within("C:/żółć/save/file", "c:\\ŻÓŁĆ\\save\\"));
 assert(!dpc_path_within("C:/żółć/save2/file", "c:\\ŻÓŁĆ\\save"));
 assert(!dpc_path_within("C:/żółć/save/../original/file", "C:/żółć/save"));
 assert(!dpc_path_within("D:/żółć/save/file", "C:/żółć/save"));
 assert(!dpc_path_within("C:/file", ""));

 dpc_memory m={0};assert(dpc_reserve_guest(&m,NULL,0x100000));
 assert(dpc_reset(&m,0,65536,DPC_READ|DPC_WRITE));assert(dpc_reset(&m,65536,65536,DPC_READ|DPC_WRITE));assert(dpc_reset(&m,131072,65536,DPC_READ|DPC_WRITE));
 int fd=dpc_open("mapping.tmp",_O_RDWR|_O_CREAT|_O_EXCL,0600);assert(fd>=0);assert(!_chsize_s(fd,8192));
 void *h=dpc_file_mapping_create(fd,8192,1);assert(h);
 assert(dpc_map_file(&m,0,65536,8192,h,0,1,0));assert(dpc_map_file(&m,65536,65536,8192,h,0,1,0));
 m.base[100]=37;assert(m.base[65536+100]==37);assert(dpc_map_file(&m,131072,65536,8192,h,0,1,1));
 m.base[131072+100]=91;assert(m.base[100]==37&&m.base[65536+100]==37);assert(FlushViewOfFile(m.base,8192));
 assert(dpc_reset(&m,0,65536,DPC_NONE));assert(!dpc_access(m.base,1,0));assert(m.base[65536+100]==37);
 assert(dpc_reset(&m,0,65536,DPC_READ|DPC_WRITE));assert(m.base[100]==0);
 assert(dpc_release(&m));dpc_file_mapping_close(h);_lseeki64(fd,100,SEEK_SET);char b;assert(_read(fd,&b,1)==1&&b==37);_close(fd);
 puts("PASS: placeholder file views, shared aliases, copy-on-write, persisted file, unmap, reuse");
 assert(!dpc_mkdir("original-żółć",0700));assert(!dpc_mkdir("saves-żółć",0700));assert(!dpc_mkdir("compat-żółć",0700));
 char *orig=dpc_realpath("original-żółć",NULL),*saves=dpc_realpath("saves-żółć",NULL),*compat=dpc_realpath("compat-żółć",NULL);assert(orig&&saves&&compat);
 put_utf8(L"DONALD_ORIGINAL_DIR",orig);put_utf8(L"DONALD_SAVE_OVERLAY",saves);put_utf8(L"DONALD_COMPAT_C",compat);
 char path[4096];snprintf(path,sizeof path,"%s/\xC5\xBC\xC3\xB3\xC5\x82\xC4\x87",saves);assert(!dpc_save_operation(path,1,0));struct dpc_stat st;assert(!dpc_stat(path,&st)&&(st.st_mode&0040000));
 assert(!dpc_save_operation(path,2,0));assert(dpc_stat(path,&st));
 snprintf(path,sizeof path,"%s/protected",orig);FILE *f=dpc_fopen_utf8(path,"wb");assert(f);fputs("original",f);fclose(f);assert(dpc_save_operation(path,0,0)==13);
 snprintf(path,sizeof path,"%s/file",saves);fd=dpc_open(path,_O_RDWR|_O_CREAT|_O_EXCL,0600);assert(fd>=0);assert(dpc_save_operation(path,0,0)==13);_close(fd);assert(!dpc_save_operation(path,0,0));
 char link[4096];snprintf(link,sizeof link,"%s/escape",saves);wchar_t wl[4096],wo[4096];MultiByteToWideChar(CP_UTF8,0,link,-1,wl,4096);MultiByteToWideChar(CP_UTF8,0,orig,-1,wo,4096);
 assert(CreateSymbolicLinkW(wl,wo,SYMBOLIC_LINK_FLAG_DIRECTORY|SYMBOLIC_LINK_FLAG_ALLOW_UNPRIVILEGED_CREATE));
 snprintf(path,sizeof path,"%s/escape/protected",saves);assert(dpc_save_operation(path,0,0)==13);
 snprintf(path,sizeof path,"%s/escape/new",saves);assert(dpc_save_operation(path,1,0)==13);
 snprintf(path,sizeof path,"%s/protected",orig);assert(!dpc_stat(path,&st)&&st.st_size==8);
 put_utf8(L"DONALD_SAVE_OVERLAY",orig);assert(dpc_save_operation(path,0,0)==13);
 puts("PASS: UTF8 save operations, original protection, overlapping roots, open-handle sharing, reparse escape rejection");free(orig);free(saves);free(compat);return 0;
}
