#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <winternl.h>
#include <errno.h>
#include <fcntl.h>
#include <io.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#include <sys/stat.h>
#include "dpc_fs.h"
extern char *dpc_getenv_utf8(const char *);
static wchar_t *wide(const char *s) {
 if(!s){errno=EINVAL;return NULL;} int n=MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,s,-1,NULL,0);
 if(!n){errno=EILSEQ;return NULL;} wchar_t *w=malloc((size_t)n*sizeof *w);
 if(!w){errno=ENOMEM;return NULL;}MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,s,-1,w,n);return w;
}
static char *utf8(const wchar_t *w,char *out,size_t size) {
 int n=WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,w,-1,NULL,0,NULL,NULL);
 if(n<=0){errno=EILSEQ;return NULL;} if(out && size<(size_t)n){errno=ERANGE;return NULL;}
 if(!out){out=malloc(n);if(!out){errno=ENOMEM;return NULL;}}
 WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,w,-1,out,n,NULL,NULL);
 for(char *p=out;*p;++p)if(*p=='\\')*p='/';return out;
}
static int fail(void) {
 DWORD e=GetLastError();errno=e==ERROR_FILE_NOT_FOUND||e==ERROR_PATH_NOT_FOUND?ENOENT:e==ERROR_ALREADY_EXISTS||e==ERROR_FILE_EXISTS?EEXIST:e==ERROR_DIR_NOT_EMPTY?ENOTEMPTY:e==ERROR_DIRECTORY?ENOTDIR:EACCES;return -1;
}
static struct timespec stamp(FILETIME f) { uint64_t t=((uint64_t)f.dwHighDateTime<<32)|f.dwLowDateTime;
 int64_t ns=(int64_t)(t-116444736000000000ULL);return (struct timespec){ns/10000000,(long)((ns%10000000)*100)};
}
static int hstat(HANDLE h,struct dpc_stat *s,int nofollow) {
 BY_HANDLE_FILE_INFORMATION b;if(!GetFileInformationByHandle(h,&b))return fail();memset(s,0,sizeof *s);
 s->st_dev=b.dwVolumeSerialNumber;s->st_ino=((uint64_t)b.nFileIndexHigh<<32)|b.nFileIndexLow;s->st_nlink=b.nNumberOfLinks;
 s->st_size=((uint64_t)b.nFileSizeHigh<<32)|b.nFileSizeLow;
 s->st_mode=(b.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY?0040000:0100000)|0444;
 if(!(b.dwFileAttributes&FILE_ATTRIBUTE_READONLY))s->st_mode|=0222;
 if(nofollow&&(b.dwFileAttributes&FILE_ATTRIBUTE_REPARSE_POINT))s->st_mode=0120000;
 s->st_atim=stamp(b.ftLastAccessTime);s->st_mtim=stamp(b.ftLastWriteTime);
 s->st_atime=s->st_atim.tv_sec;s->st_mtime=s->st_mtim.tv_sec;s->st_ctime=stamp(b.ftCreationTime).tv_sec;return 0;
}
static int pathstat(const char *path,struct dpc_stat *s,int nofollow) {
 wchar_t *w=wide(path);if(!w)return -1;HANDLE h=CreateFileW(w,FILE_READ_ATTRIBUTES,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,NULL,OPEN_EXISTING,FILE_FLAG_BACKUP_SEMANTICS|(nofollow?FILE_FLAG_OPEN_REPARSE_POINT:0),NULL);free(w);
 if(h==INVALID_HANDLE_VALUE)return fail();int r=hstat(h,s,nofollow);CloseHandle(h);return r;
}
int dpc_stat(const char *p,struct dpc_stat *s){return pathstat(p,s,0);}
int dpc_lstat(const char *p,struct dpc_stat *s){return pathstat(p,s,1);}
int dpc_fstat(int fd,struct dpc_stat *s){return hstat((HANDLE)_get_osfhandle(fd),s,0);}
char *dpc_realpath(const char *p,char *out) {
 wchar_t *w=wide(p);if(!w)return NULL;HANDLE h=CreateFileW(w,FILE_READ_ATTRIBUTES,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,NULL,OPEN_EXISTING,FILE_FLAG_BACKUP_SEMANTICS,NULL);free(w);
 if(h==INVALID_HANDLE_VALUE){fail();return NULL;} wchar_t result[32768];DWORD n=GetFinalPathNameByHandleW(h,result,32768,FILE_NAME_NORMALIZED|VOLUME_NAME_DOS);CloseHandle(h);
 if(!n||n>=32768){errno=ENAMETOOLONG;return NULL;}
 /* Canonical form uses slash-separated drive/UNC paths, never Wine Z: assumptions. */
 wchar_t *start=result;if(!wcsncmp(start,L"\\\\?\\UNC\\",8)){start+=6;start[0]=L'\\';}else if(!wcsncmp(start,L"\\\\?\\",4))start+=4;
 return utf8(start,out,4096);
}
char *dpc_getcwd(char *out,size_t n){wchar_t w[32768];if(!GetCurrentDirectoryW(32768,w)){fail();return NULL;}return utf8(w,out,n);}
int dpc_chdir(const char *p){wchar_t *w=wide(p);if(!w)return -1;int ok=SetCurrentDirectoryW(w);free(w);return ok?0:fail();}
int dpc_open(const char *p,int flags,...) {wchar_t *w=wide(p);if(!w)return -1;int mode=0600;if(flags&_O_CREAT){va_list a;va_start(a,flags);mode=va_arg(a,int);va_end(a);}int fd=_wopen(w,flags|_O_BINARY|_O_NOINHERIT,mode);free(w);return fd;}
int dpc_mkdir(const char *p,unsigned mode){(void)mode;wchar_t *w=wide(p);if(!w)return -1;int ok=CreateDirectoryW(w,NULL);free(w);return ok?0:fail();}
int dpc_unlink(const char *p){wchar_t *w=wide(p);if(!w)return -1;int ok=DeleteFileW(w);free(w);return ok?0:fail();}
int dpc_rmdir(const char *p){wchar_t *w=wide(p);if(!w)return -1;int ok=RemoveDirectoryW(w);free(w);return ok?0:fail();}
int dpc_rename(const char *p,const char *q){wchar_t *a=wide(p),*b=wide(q);if(!a||!b){free(a);free(b);return -1;}int ok=MoveFileExW(a,b,MOVEFILE_REPLACE_EXISTING);free(a);free(b);return ok?0:fail();}
int dpc_access_path(const char *p,int m){wchar_t *w=wide(p);if(!w)return -1;int r=_waccess(w,m);free(w);return r;}
struct dpc_dir { HANDLE h;WIN32_FIND_DATAW data;int first;struct dpc_dirent entry; };
DPC_DIR *dpc_opendir(const char *p){struct dpc_stat st;if(dpc_stat(p,&st)||!(st.st_mode&0040000)){errno=ENOTDIR;return NULL;}size_t n=strlen(p);char *pattern=malloc(n+3);if(!pattern)return NULL;memcpy(pattern,p,n);strcpy(pattern+n,"/*");wchar_t *w=wide(pattern);free(pattern);if(!w)return NULL;
 DPC_DIR *d=calloc(1,sizeof *d);if(!d){free(w);return NULL;}d->h=FindFirstFileW(w,&d->data);free(w);d->first=1;if(d->h==INVALID_HANDLE_VALUE){free(d);fail();return NULL;}return d;}
struct dpc_dirent *dpc_readdir(DPC_DIR *d){if(!d){errno=EINVAL;return NULL;}if(!d->first&&!FindNextFileW(d->h,&d->data))return NULL;d->first=0;if(!utf8(d->data.cFileName,d->entry.d_name,sizeof d->entry.d_name))return NULL;d->entry.d_type=d->data.dwFileAttributes&FILE_ATTRIBUTE_REPARSE_POINT?10:d->data.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY?4:8;return &d->entry;}
int dpc_closedir(DPC_DIR *d){if(!d){errno=EINVAL;return -1;}FindClose(d->h);free(d);return 0;}
int dpc_absolute(const char *p){return p&&((p[0]&&p[1]==':'&&(p[2]=='/'||p[2]=='\\'))||((p[0]=='/'||p[0]=='\\')&&(p[1]=='/'||p[1]=='\\')));}
/* Lexical containment for HLE fopen's existing writable-root policy. Resolve
 * dot components, both separators and Windows ordinal case before comparing.
 * Secure create/delete operations below additionally reject reparse traversal. */
int dpc_path_within(const char *path,const char *root){
 if(!path||!*path||!root||!*root)return 0;
 wchar_t *p=wide(path),*r=wide(root),full[32768],base[32768];
 if(!p||!r){free(p);free(r);return 0;}
 DWORD n=GetFullPathNameW(p,32768,full,NULL),k=GetFullPathNameW(r,32768,base,NULL);free(p);free(r);
 if(!n||!k||n>=32768||k>=32768)return 0;
 for(DWORD i=0;i<n;i++)if(full[i]==L'/')full[i]=L'\\';
 for(DWORD i=0;i<k;i++)if(base[i]==L'/')base[i]=L'\\';
 while(k>3&&base[k-1]==L'\\')base[--k]=0;
 return n>=k&&CompareStringOrdinal(full,k,base,k,TRUE)==CSTR_EQUAL&&(n==k||full[k]==L'\\'||base[k-1]==L'\\');
}
int dpc_beneath(const char *p,const char *r){size_t n=strlen(r);return n&&!_strnicmp(p,r,n)&&(p[n]=='/'||p[n]=='\\'||!p[n]||r[n-1]=='/');}
int dpc_executable_path(char *out,size_t n){wchar_t w[32768];DWORD count=GetModuleFileNameW(NULL,w,32768);if(!count||count>=32768)return -1;return utf8(w,out,n)?(int)strlen(out):-1;}
int dpc_disk_space(const char *p,uint64_t *freebytes,uint64_t *total,uint64_t *available){wchar_t *w=wide(p);if(!w)return -1;ULARGE_INTEGER a,b,c;int ok=GetDiskFreeSpaceExW(w,&a,&b,&c);free(w);if(!ok)return fail();*freebytes=c.QuadPart;*total=b.QuadPart;*available=a.QuadPart;return 0;}
/* No Win32 path concatenation below an opened save root. Each child is opened
 * relative to its parent's HANDLE and every reparse point is refused. Handles
 * omit SHARE_DELETE so a validated parent cannot be renamed during the walk. */
typedef NTSTATUS (NTAPI *ntcreate_t)(PHANDLE,ACCESS_MASK,POBJECT_ATTRIBUTES,PIO_STATUS_BLOCK,PLARGE_INTEGER,ULONG,ULONG,ULONG,ULONG,PVOID,ULONG);
static int save_error(void){return errno==ENOENT||errno==ENOTDIR||errno==ENAMETOOLONG?2:errno==EEXIST?17:errno==ENOTEMPTY?41:13;}
static HANDLE child_ex(HANDLE parent,const char *part,int dir,int create,int deleting,int snapshot){
 if(!*part||!strcmp(part,".")||!strcmp(part,"..")||strpbrk(part,"/\\:*?")){errno=EACCES;return INVALID_HANDLE_VALUE;}
 wchar_t *w=wide(part);if(!w)return INVALID_HANDLE_VALUE;
 UNICODE_STRING name={(USHORT)(wcslen(w)*sizeof *w),(USHORT)((wcslen(w)+1)*sizeof *w),w};
 OBJECT_ATTRIBUTES oa={.Length=sizeof oa,.RootDirectory=parent,.ObjectName=&name,.Attributes=OBJ_CASE_INSENSITIVE};IO_STATUS_BLOCK ios;HANDLE h=NULL;
 ntcreate_t fn=(ntcreate_t)GetProcAddress(GetModuleHandleW(L"ntdll.dll"),"NtCreateFile");
 if(!fn){free(w);errno=ENOSYS;return INVALID_HANDLE_VALUE;}
 ULONG opts=0x00200000 /* FILE_OPEN_REPARSE_POINT */ |0x20 /* FILE_SYNCHRONOUS_IO_NONALERT */ |(dir?1:0);
 NTSTATUS rc=fn(&h,FILE_READ_ATTRIBUTES|SYNCHRONIZE|(dir?FILE_LIST_DIRECTORY:(snapshot?FILE_READ_DATA:0))|(deleting?DELETE:0),&oa,&ios,NULL,FILE_ATTRIBUTE_NORMAL,snapshot?FILE_SHARE_READ:(FILE_SHARE_READ|FILE_SHARE_WRITE),create?2:1,opts,NULL,0);free(w);
 if(rc<0){SetLastError(RtlNtStatusToDosError(rc));fail();return INVALID_HANDLE_VALUE;}
 FILE_ATTRIBUTE_TAG_INFO info;
 if(!GetFileInformationByHandleEx(h,FileAttributeTagInfo,&info,sizeof info)||(info.FileAttributes&FILE_ATTRIBUTE_REPARSE_POINT)){CloseHandle(h);errno=EACCES;return INVALID_HANDLE_VALUE;}
 return h;
}
static HANDLE child(HANDLE parent,const char *part,int dir,int create,int deleting){
 return child_ex(parent,part,dir,create,deleting,0);
}
int dpc_save_operation(const char *path,int op,int parents){
 const char *original=dpc_getenv_utf8("DONALD_ORIGINAL_DIR"),*names[]={"DONALD_COMPAT_C","DONALD_SAVE_OVERLAY"};
 char *protected=original?dpc_realpath(original,NULL):NULL;
 if(!protected)return 13;
 wchar_t *w=wide(path),full[32768];if(!w){free(protected);return 13;}
 DWORD n=GetFullPathNameW(w,32768,full,NULL);free(w);char *absolute=n&&n<32768?utf8(full,NULL,0):NULL;
 HANDLE root=INVALID_HANDLE_VALUE;char *canonical=NULL;
 for(int i=0;absolute&&i<2;i++){
  const char *p=dpc_getenv_utf8(names[i]);char *r=p?dpc_realpath(p,NULL):NULL;
  if(r&&!dpc_beneath(protected,r)&&!dpc_beneath(r,protected)&&dpc_beneath(absolute,r)&&strlen(absolute)>strlen(r)){
   wchar_t *rw=wide(r);if(rw){root=CreateFileW(rw,FILE_LIST_DIRECTORY|FILE_READ_ATTRIBUTES,FILE_SHARE_READ|FILE_SHARE_WRITE,NULL,OPEN_EXISTING,FILE_FLAG_BACKUP_SEMANTICS|FILE_FLAG_OPEN_REPARSE_POINT,NULL);free(rw);}
   if(root!=INVALID_HANDLE_VALUE){FILE_ATTRIBUTE_TAG_INFO tag;
    if(GetFileInformationByHandleEx(root,FileAttributeTagInfo,&tag,sizeof tag)&&!(tag.FileAttributes&FILE_ATTRIBUTE_REPARSE_POINT)){canonical=r;break;}
    CloseHandle(root);root=INVALID_HANDLE_VALUE;
   }
  }free(r);
 }
 free(protected);if(root==INVALID_HANDLE_VALUE){free(absolute);return 13;}
 char *part=absolute+strlen(canonical);while(*part=='/')part++;int e=0;char *slash;
 while((slash=strchr(part,'/'))){*slash=0;HANDLE next=child(root,part,1,0,0);
  if(next==INVALID_HANDLE_VALUE&&errno==ENOENT&&op==1&&parents)next=child(root,part,1,1,0);
  if(next==INVALID_HANDLE_VALUE){e=save_error();break;}
  CloseHandle(root);root=next;part=slash+1;
 }
 if(!e){HANDLE h=child(root,part,op!=0,op==1,op!=1);
  if(h==INVALID_HANDLE_VALUE)e=save_error();else{
   if(op!=1){BY_HANDLE_FILE_INFORMATION info;FILE_DISPOSITION_INFO del={TRUE};
    if(!GetFileInformationByHandle(h,&info))e=13;
    else if(info.dwFileAttributes&FILE_ATTRIBUTE_READONLY)e=13;
    else if((op==0)==!!(info.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY))e=op==0?13:41;
    else if(!SetFileInformationByHandle(h,FileDispositionInfo,&del,sizeof del)){fail();e=save_error();}
   }CloseHandle(h);
  }
 }
 CloseHandle(root);free(canonical);free(absolute);return e;
}

static int snapshot_relative(const char *rel){
 if(!rel||!*rel||rel[0]=='/'||rel[0]=='\\')return 0;
 for(const char *p=rel;*p;){
  const char *q=strchr(p,'/');size_t n=q?(size_t)(q-p):strlen(p);
  if(!n||(n==1&&p[0]=='.')||(n==2&&p[0]=='.'&&p[1]=='.'))return 0;
  if(memchr(p,':',n)||memchr(p,'\\',n))return 0;
  if(!q)break;p=q+1;if(!*p)return 0;
 }
 return 1;
}
static HANDLE snapshot_root(const char *root,char **canonical_out){
 const char *allowed=dpc_getenv_utf8("DONALD_SAVE_OVERLAY");
 const char *original=dpc_getenv_utf8("DONALD_ORIGINAL_DIR");
 if(!allowed||!*allowed||!original||!*original||!dpc_absolute(root)){errno=EACCES;return INVALID_HANDLE_VALUE;}
 char *canonical=dpc_realpath(root,NULL);
 char *expected=dpc_realpath(allowed,NULL),*protected=dpc_realpath(original,NULL);
 int valid=canonical&&expected&&protected&&dpc_beneath(canonical,expected)&&dpc_beneath(expected,canonical)&&
    !dpc_beneath(canonical,protected)&&!dpc_beneath(protected,canonical);
 free(expected);free(protected);
 if(!valid){free(canonical);errno=EACCES;return INVALID_HANDLE_VALUE;}
 struct dpc_stat st;
 if(dpc_stat(canonical,&st)||!(st.st_mode&0040000)){free(canonical);errno=ENOTDIR;return INVALID_HANDLE_VALUE;}
 wchar_t *w=wide(canonical);
 if(!w){free(canonical);return INVALID_HANDLE_VALUE;}
 HANDLE h=CreateFileW(w,FILE_LIST_DIRECTORY|FILE_READ_ATTRIBUTES,FILE_SHARE_READ|FILE_SHARE_WRITE,NULL,OPEN_EXISTING,FILE_FLAG_BACKUP_SEMANTICS|FILE_FLAG_OPEN_REPARSE_POINT,NULL);
 free(w);
 if(h==INVALID_HANDLE_VALUE){free(canonical);return INVALID_HANDLE_VALUE;}
 FILE_ATTRIBUTE_TAG_INFO tag;
 if(!GetFileInformationByHandleEx(h,FileAttributeTagInfo,&tag,sizeof tag)||(tag.FileAttributes&FILE_ATTRIBUTE_REPARSE_POINT)){
  CloseHandle(h);free(canonical);errno=EACCES;return INVALID_HANDLE_VALUE;
 }
 *canonical_out=canonical;
 return h;
}
int dpc_save_snapshot(const char *root,const char *relative,void *buffer,size_t capacity,size_t *size){
 if(size)*size=0;
 if(!root||!buffer||!size||!capacity||!snapshot_relative(relative)){errno=EINVAL;return -1;}
 char *canonical=NULL;
 HANDLE handles[32];size_t count=0;int result=-1;
 HANDLE file=INVALID_HANDLE_VALUE;
 HANDLE h=snapshot_root(root,&canonical);
 if(h==INVALID_HANDLE_VALUE)return -1;
 free(canonical);handles[count++]=h;
 const char *part=relative;
 for(;;){
  const char *slash=strchr(part,'/');
  if(!slash)break;
  size_t n=(size_t)(slash-part);char name[256];
  if(!n||n>=sizeof name||count>=32){errno=ENAMETOOLONG;goto done;}
  memcpy(name,part,n);name[n]=0;
  HANDLE next=child(h,name,1,0,0);
  if(next==INVALID_HANDLE_VALUE)goto done;
  handles[count++]=next;h=next;part=slash+1;
 }
 file=child_ex(h,part,0,0,0,1);
 if(file==INVALID_HANDLE_VALUE)goto done;
 BY_HANDLE_FILE_INFORMATION first,last;
 if(!GetFileInformationByHandle(file,&first)||
    (first.dwFileAttributes&(FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_REPARSE_POINT))){
  errno=EACCES;goto done;
 }
 uint64_t want=((uint64_t)first.nFileSizeHigh<<32)|first.nFileSizeLow;
 if(!want||want>capacity||want>0xFFFFFFFFull){errno=EIO;goto done;}
 DWORD got=0,tail=0;char extra;
 if(!ReadFile(file,buffer,(DWORD)want,&got,NULL)||got!=(DWORD)want||
    !ReadFile(file,&extra,1,&tail,NULL)||tail){errno=EIO;goto done;}
 if(!GetFileInformationByHandle(file,&last)||
    first.nFileSizeLow!=last.nFileSizeLow||first.nFileSizeHigh!=last.nFileSizeHigh||
    CompareFileTime(&first.ftLastWriteTime,&last.ftLastWriteTime)!=0||
    first.nFileIndexLow!=last.nFileIndexLow||first.nFileIndexHigh!=last.nFileIndexHigh||
    first.dwVolumeSerialNumber!=last.dwVolumeSerialNumber){errno=EIO;goto done;}
 *size=(size_t)want;result=0;
done:
 if(file!=INVALID_HANDLE_VALUE)CloseHandle(file);
 while(count)CloseHandle(handles[--count]);
 return result;
}

int dpc_fullpath(const char *path,char *out,size_t size){wchar_t *w=wide(path),full[32768];if(!w)return 0;DWORD n=GetFullPathNameW(w,32768,full,NULL);free(w);return n&&n<32768&&utf8(full,out,size)!=NULL;}
/* Diagnostic transport only: native named pipe, same key-event text protocol. */
static HANDLE input_pipe=INVALID_HANDLE_VALUE;
int dpc_input_open(const char *path){
 if(strncmp(path,"\\\\.\\pipe\\",9)){errno=EINVAL;return -1;}
 wchar_t *w=wide(path);if(!w)return -1;input_pipe=CreateNamedPipeW(w,PIPE_ACCESS_DUPLEX,PIPE_TYPE_BYTE|PIPE_READMODE_BYTE|PIPE_NOWAIT,1,4096,4096,0,NULL);free(w);if(input_pipe==INVALID_HANDLE_VALUE)return fail();return 1;
}
int dpc_input_read(int fd,void *buf,size_t size){(void)fd;ConnectNamedPipe(input_pipe,NULL);DWORD n=0;
 if(ReadFile(input_pipe,buf,(DWORD)size,&n,NULL))return n;
 DWORD e=GetLastError();if(e==ERROR_NO_DATA||e==ERROR_PIPE_LISTENING||e==ERROR_PIPE_NOT_CONNECTED||e==ERROR_BROKEN_PIPE){if(e==ERROR_BROKEN_PIPE||e==ERROR_NO_DATA)DisconnectNamedPipe(input_pipe);errno=EAGAIN;return -1;}return fail();
}
