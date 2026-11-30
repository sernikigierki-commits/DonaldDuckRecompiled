#pragma once
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#ifdef _WIN32
#include <process.h>
#include <stdatomic.h>
#include <errno.h>
#endif
/* Settings live in this checkpoint's writable overlay, never Original. */
static int d108_path(char *buf,size_t n,const char *name) {
    const char *root=getenv("DONALD_SAVE_OVERLAY");
    if(!root || !*root) return 0;
    int len=snprintf(buf,n,"%s/Data/Options/%s",root,name);
    return len>0 && (size_t)len<n;
}
static int d108_read(const char *name,unsigned *a,unsigned *b) {
    char path[4096],line[128],extra;
    if(!d108_path(path,sizeof path,name)) return 0;
    FILE *f=fopen(path,"r"); if(!f) return 0;
    int ok=fgets(line,sizeof line,f)!=NULL; fclose(f);
    return ok && sscanf(line,"%u %u %c",a,b,&extra)==2;
}
static int d108_write(const char *name,unsigned a,unsigned b) {
    char path[4096],tmp[4160];
    if(!d108_path(path,sizeof path,name)) return 0;
#ifdef _WIN32
    /* The compat layer routes open/rename/unlink through UTF-8 wide calls.
     * mkstemp is ANSI-only on Windows, so keep the temporary name explicit. */
    static atomic_uint sequence;
    int fd=-1;
    for(unsigned attempt=0;attempt<32;attempt++){
        unsigned serial=atomic_fetch_add(&sequence,1);
        int n=snprintf(tmp,sizeof tmp,"%s.tmp.%lu.%u",path,(unsigned long)_getpid(),serial);
        if(n<0 || (size_t)n>=sizeof tmp) return 0;
        fd=open(tmp,_O_WRONLY|_O_CREAT|_O_EXCL,0600);
        if(fd>=0)break;
        if(errno!=EEXIST)return 0;
    }
    if(fd<0)return 0;
    char line[64];int len=snprintf(line,sizeof line,"%u %u\n",a,b);
    int ok=len>0 && (size_t)len<sizeof line && write(fd,line,(size_t)len)==len;
    if(ok && fsync(fd)!=0) ok=0;
    if(close(fd)!=0) ok=0;
    if(ok && rename(tmp,path)==0) return 1;
    unlink(tmp); return 0;
#else
    int n=snprintf(tmp,sizeof tmp,"%s.tmp.XXXXXX",path);
    if(n<0 || (size_t)n>=sizeof tmp) return 0;
    int fd=mkstemp(tmp); if(fd<0) {perror("[108C3] mkstemp");return 0;}
    FILE *f=fdopen(fd,"w"); if(!f){close(fd);unlink(tmp);return 0;}
    int ok=fprintf(f,"%u %u\n",a,b)>0;
    if(fflush(f)!=0) ok=0;
    if(ok && fsync(fd)!=0) ok=0;
    if(fclose(f)!=0) ok=0;
    if(ok && rename(tmp,path)==0) return 1;
    unlink(tmp); return 0;
#endif
}
