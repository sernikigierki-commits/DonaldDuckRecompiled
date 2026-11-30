#ifndef DPC_FS_H
#define DPC_FS_H
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <time.h>
struct dpc_stat { uint64_t st_dev,st_ino,st_nlink; int64_t st_size; unsigned st_mode; time_t st_atime,st_mtime,st_ctime; struct timespec st_atim,st_mtim; };
struct dpc_dirent { char d_name[1024]; unsigned char d_type; };
typedef struct dpc_dir DPC_DIR;
int dpc_stat(const char *,struct dpc_stat *);
int dpc_lstat(const char *,struct dpc_stat *);
int dpc_fstat(int,struct dpc_stat *);
char *dpc_realpath(const char *,char *);
char *dpc_getcwd(char *,size_t);
int dpc_chdir(const char *);
int dpc_open(const char *,int,...);
int dpc_mkdir(const char *,unsigned);
int dpc_unlink(const char *);
int dpc_rmdir(const char *);
int dpc_rename(const char *,const char *);
int dpc_access_path(const char *,int);
DPC_DIR *dpc_opendir(const char *);
struct dpc_dirent *dpc_readdir(DPC_DIR *);
int dpc_closedir(DPC_DIR *);
int dpc_fullpath(const char *,char *,size_t);
int dpc_input_open(const char *);
int dpc_input_read(int,void *,size_t);
int dpc_absolute(const char *);
int dpc_path_within(const char *,const char *);
int dpc_beneath(const char *,const char *);
/* Protected save roots: walks components using root-relative native handles,
 * rejects reparse points, honors Windows delete sharing. op 0=file delete,
 * 1=mkdir (with optional structural parents), 2=empty-directory removal. */
int dpc_save_operation(const char *path,int op,int parents);
/* Read a small regular file below an allowed save root (canonical root,
 * slash-relative name, no dot components). Rejects reparse escapes through
 * the canonical containment check and verifies the file did not change while
 * it was being read. Returns 0 on success and the exact byte count. */
int dpc_save_snapshot(const char *root,const char *relative,void *buffer,size_t capacity,size_t *size);
int dpc_executable_path(char *,size_t);
int dpc_disk_space(const char *,uint64_t *,uint64_t *,uint64_t *);
#endif
