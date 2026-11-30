#pragma once
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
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
    char path[4096],tmp[4128];
    if(!d108_path(path,sizeof path,name)) return 0;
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
}
