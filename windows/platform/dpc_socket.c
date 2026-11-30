#include "dpc_socket.h"
#include <iphlpapi.h>
#include <stdlib.h>
#include <stdarg.h>
/* Guest SOCKET values are table indices, never truncated Win64 handles. */
static SOCKET handles[65536];static unsigned char active[65536],nonblock[65536];static SRWLOCK lock=SRWLOCK_INIT;
static SOCKET handle(int fd){if(fd<0||fd>=65536||!active[fd]){WSASetLastError(WSAENOTSOCK);return INVALID_SOCKET;}return handles[fd];}
int dpc_sock_init(void){WSADATA d;return WSAStartup(MAKEWORD(2,2),&d);}
int dpc_sock_socket(int af,int type,int proto){SOCKET s=socket(af,type,proto);if(s==INVALID_SOCKET)return -1;AcquireSRWLockExclusive(&lock);int i;for(i=0;i<65536&&active[i];i++);if(i<65536){handles[i]=s;active[i]=1;nonblock[i]=0;}ReleaseSRWLockExclusive(&lock);if(i==65536){closesocket(s);WSASetLastError(WSAEMFILE);return -1;}return i;}
int dpc_sock_close(int fd){SOCKET s=handle(fd);if(s==INVALID_SOCKET)return -1;int rc=closesocket(s);if(!rc){AcquireSRWLockExclusive(&lock);active[fd]=0;ReleaseSRWLockExclusive(&lock);}return rc;}
int dpc_sock_bind(int f,const struct sockaddr *a,int n){return bind(handle(f),a,n);}
int dpc_sock_connect(int f,const struct sockaddr *a,int n){return connect(handle(f),a,n);}
int dpc_sock_listen(int f,int n){return listen(handle(f),n);}
int dpc_sock_send(int f,const void *p,int n,int flags){return send(handle(f),p,n,flags);}
int dpc_sock_sendto(int f,const void *p,int n,int flags,const struct sockaddr *a,int z){return sendto(handle(f),p,n,flags,a,z);}
/* The original receive path uses per-call MSG_DONTWAIT even before AsyncSelect.
 * Poll first, preserving configured blocking mode for subsequent operations. */
static int readable(SOCKET s){WSAPOLLFD p={s,POLLRDNORM,0};int r=WSAPoll(&p,1,0);if(r==0)WSASetLastError(WSAEWOULDBLOCK);return r>0;}
int dpc_sock_recv(int f,void *p,int n,int flags){SOCKET s=handle(f);if(!readable(s))return -1;return recv(s,p,n,flags);}
int dpc_sock_recvfrom(int f,void *p,int n,int flags,struct sockaddr *a,int *z){SOCKET s=handle(f);if(!readable(s))return -1;return recvfrom(s,p,n,flags,a,z);}
int dpc_sock_setsockopt(int f,int l,int o,const void *p,int n){return setsockopt(handle(f),l,o,p,n);}
int dpc_sock_getsockopt(int f,int l,int o,void *p,int *n){return getsockopt(handle(f),l,o,p,n);}
int dpc_sock_getsockname(int f,struct sockaddr *a,int *n){return getsockname(handle(f),a,n);}
int dpc_sock_ioctl(int f,long cmd,unsigned long *n){return ioctlsocket(handle(f),cmd,n);}
int dpc_sock_fcntl(int f,int cmd,...){SOCKET s=handle(f);if(s==INVALID_SOCKET)return -1;if(cmd==F_GETFL)return nonblock[f]?O_NONBLOCK:0;if(cmd==F_SETFL){va_list a;va_start(a,cmd);int flags=va_arg(a,int);va_end(a);unsigned long value=!!(flags&O_NONBLOCK);int rc=ioctlsocket(s,FIONBIO,&value);if(!rc)nonblock[f]=(unsigned char)value;return rc;}WSASetLastError(WSAEINVAL);return -1;}
int dpc_sock_poll(struct pollfd *p,nfds_t n,int ms){WSAPOLLFD *q=calloc(n?n:1,sizeof *q);if(!q){WSASetLastError(WSAENOBUFS);return -1;}for(nfds_t i=0;i<n;i++){q[i].fd=handle((int)p[i].fd);q[i].events=p[i].events;}int r;if(!n){Sleep(ms<0?INFINITE:(DWORD)ms);r=0;}else r=WSAPoll(q,n,ms);for(nfds_t i=0;i<n;i++)p[i].revents=q[i].revents;free(q);return r;}
int dpc_local_ipv4(uint32_t *out,int max){ULONG n=0;GetAdaptersAddresses(AF_INET,0,NULL,NULL,&n);IP_ADAPTER_ADDRESSES *list=malloc(n);if(!list)return 0;int count=0;if(GetAdaptersAddresses(AF_INET,0,NULL,list,&n)==NO_ERROR)for(IP_ADAPTER_ADDRESSES *a=list;a&&count<max;a=a->Next)if(a->OperStatus==IfOperStatusUp&&a->IfType!=IF_TYPE_SOFTWARE_LOOPBACK)for(IP_ADAPTER_UNICAST_ADDRESS *u=a->FirstUnicastAddress;u&&count<max;u=u->Next)if(u->Address.lpSockaddr->sa_family==AF_INET)out[count++]=((struct sockaddr_in*)u->Address.lpSockaddr)->sin_addr.s_addr;free(list);return count;}
