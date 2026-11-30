#ifndef DPC_PLATFORM_H
#define DPC_PLATFORM_H
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
enum { DPC_NONE=0,DPC_READ=1,DPC_WRITE=2,DPC_EXEC=4 };
typedef struct { unsigned char *base; size_t size; int placeholders; } dpc_memory;
size_t dpc_page_size(void);
int dpc_reserve_guest(dpc_memory *m,void *preferred,size_t size);
void *dpc_file_mapping_create(int fd,uint64_t size,int writable);
void dpc_file_mapping_close(void *mapping);
int dpc_map_file(dpc_memory *m,size_t offset,size_t reserved,size_t length,void *mapping,uint64_t file_offset,int writable,int copy);
int dpc_reserve(dpc_memory *m,void *preferred,size_t size);
int dpc_reset(dpc_memory *m,size_t offset,size_t size,int protection);
int dpc_protect(dpc_memory *m,size_t offset,size_t size,int protection);
int dpc_release(dpc_memory *m);
int dpc_access(const void *p,size_t size,int write);
int dpc_transfer(void *guest,void *buffer,size_t size,int write);
uint64_t dpc_counter(void);
uint64_t dpc_frequency(void);
void dpc_sleep_ms(unsigned ms);
FILE *dpc_fopen_utf8(const char *path,const char *mode);
/* Host libraries only; original PE32 game DLLs stay in the guest loader. */
void *dpc_library_open_utf8(const char *name);
void *dpc_library_symbol(void *library,const char *name);
void dpc_library_close(void *library);
/* No shell.0=child exited,1=deadline terminated child,-1=launch/wait failure. */
int dpc_run_process(const char *const argv[],unsigned timeout_ms,uint32_t *exit_code);

#endif
