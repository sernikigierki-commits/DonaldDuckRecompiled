#ifndef DPC_SOCKET_H
#define DPC_SOCKET_H
#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <ws2tcpip.h>
#include <stdint.h>
typedef int socklen_t;
typedef unsigned long nfds_t;
#define MSG_DONTWAIT 0
#define F_GETFL 1
#define F_SETFL 2
#define O_NONBLOCK 0x800
int dpc_sock_socket(int,int,int);
int dpc_sock_close(int);
int dpc_sock_bind(int,const struct sockaddr *,int);
int dpc_sock_connect(int,const struct sockaddr *,int);
int dpc_sock_listen(int,int);
int dpc_sock_send(int,const void *,int,int);
int dpc_sock_sendto(int,const void *,int,int,const struct sockaddr *,int);
int dpc_sock_recv(int,void *,int,int);
int dpc_sock_recvfrom(int,void *,int,int,struct sockaddr *,int *);
int dpc_sock_setsockopt(int,int,int,const void *,int);
int dpc_sock_getsockopt(int,int,int,void *,int *);
int dpc_sock_getsockname(int,struct sockaddr *,int *);
int dpc_sock_ioctl(int,long,unsigned long *);
int dpc_sock_fcntl(int,int,...);
int dpc_sock_poll(struct pollfd *,nfds_t,int);
int dpc_local_ipv4(uint32_t *,int);
int dpc_sock_init(void);
#endif
