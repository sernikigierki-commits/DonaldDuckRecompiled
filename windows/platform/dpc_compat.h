#ifndef DPC_COMPAT_H
#define DPC_COMPAT_H
#ifdef _WIN32
/* Only the ported HLE sees these aliases. No Windows declarations leak into
 * guest HLE identifiers. Implementations are compiled in separate native TUs. */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <time.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <io.h>
#include <direct.h>
#include <dirent.h>
#include "dpc_platform.h"
#include "dpc_fs.h"
#define DPC_HOST_ABSOLUTE(p) dpc_absolute(p)
char *dpc_getenv_utf8(const char *name);
#define getenv dpc_getenv_utf8
#define fopen dpc_fopen_utf8
#define stat dpc_stat
#define lstat dpc_lstat
#define fstat dpc_fstat
#define realpath dpc_realpath
#define getcwd dpc_getcwd
#define chdir dpc_chdir
#define open dpc_open
#define mkdir dpc_mkdir
#define unlink dpc_unlink
#define rmdir dpc_rmdir
#define rename dpc_rename
#define access dpc_access_path
#define DIR DPC_DIR
#define dirent dpc_dirent
#define opendir dpc_opendir
#define readdir dpc_readdir
#define closedir dpc_closedir
#define DT_UNKNOWN 0
#define DT_DIR 4
#define DT_REG 8
#define DT_LNK 10
#ifndef O_CLOEXEC
#define O_CLOEXEC _O_NOINHERIT
#endif
#ifndef S_ISLNK
#define S_ISLNK(m) (((m)&0170000)==0120000)
#endif
#define timegm _mkgmtime
#define UTIME_OMIT 1073741822L
int dpc_futimens(int,const struct timespec [2]);
ssize_t dpc_getline(char **,size_t *,FILE *);
#define futimens dpc_futimens
#define getline dpc_getline
#define fsync _commit
#define ftruncate _chsize_s
#define fseeko _fseeki64
#define ftello _ftelli64
#define lseek _lseeki64
#define _SC_PAGESIZE 1
#define _SC_NPROCESSORS_ONLN 2
long dpc_sysconf(int);
#define sysconf dpc_sysconf
struct tm *dpc_localtime_r(const time_t *,struct tm *);
struct tm *dpc_gmtime_r(const time_t *,struct tm *);
#define localtime_r dpc_localtime_r
#define gmtime_r dpc_gmtime_r
int dpc_backtrace(void **,int);
void dpc_backtrace_symbols_fd(void *const *,int,int);
#define backtrace dpc_backtrace
#define backtrace_symbols_fd dpc_backtrace_symbols_fd
#endif
#endif
