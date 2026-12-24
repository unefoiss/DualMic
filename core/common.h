#pragma once
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
typedef SOCKET FD;
#define BAD INVALID_SOCKET
#define drop closesocket
#else
#include <sys/socket.h>
#include <arpa/inet.h>
#include <netinet/tcp.h>
#include <unistd.h>
#include <signal.h>
typedef int FD;
#define BAD -1
#define drop close
#endif
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <time.h>
#include <string.h>
#include <stdarg.h>
#include <mbedtls/ssl.h>
#include <mbedtls/entropy.h>
#include <mbedtls/ctr_drbg.h>
#include <mbedtls/net_sockets.h>
#include <mbedtls/error.h>
#include <psa/crypto.h>
#define PORT 46753
#define FIND "DM13-find"
#define HERE "DM13-here"
#define LEASE 900
#define FRAME 969
#define PROTO "dualmic/1.3"
typedef uint64_t ms;
static ms now(void){
#ifdef _WIN32
 static LARGE_INTEGER freq;
 LARGE_INTEGER t;if(!freq.QuadPart)QueryPerformanceFrequency(&freq);
 QueryPerformanceCounter(&t);return (ms)t.QuadPart*1000/freq.QuadPart;
#else
 struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec*1000ull+t.tv_nsec/1000000;
#endif
}
static inline int lan(uint32_t ip){
 uint32_t x=ntohl(ip);return x>>24==10||x>>24==127||x>>16==0xc0a8||x>>20==0xac1||x>>16==0xa9fe;
}
static struct sockaddr_in addr4(uint32_t ip){
 struct sockaddr_in a={0};a.sin_family=AF_INET;a.sin_port=htons(PORT);a.sin_addr.s_addr=ip;return a;
}
static int waitIO(FD s,int wr,int delay){
 fd_set f;FD_ZERO(&f);FD_SET(s,&f);
 struct timeval t={delay/1000,delay%1000*1000};
 return select((int)s+1,wr?NULL:&f,wr?&f:NULL,NULL,&t);
}
static mbedtls_ssl_config conf;
static mbedtls_x509_crt own,peer;
static mbedtls_pk_context key;
static mbedtls_entropy_context entropy;
static mbedtls_ctr_drbg_context rng;
static mbedtls_ssl_context ssl;
static mbedtls_net_context socketFD;
static const char* protocols[]={PROTO,NULL};
#define TRY(x) do{int rc=(x);if(rc)return rc;}while(0)
static int configure(int server){
#ifdef _WIN32
 WSADATA w;TRY(WSAStartup(MAKEWORD(2,2),&w));
#else
 signal(SIGPIPE,SIG_IGN);
#endif
 TRY(psa_crypto_init());
 mbedtls_entropy_init(&entropy);mbedtls_ctr_drbg_init(&rng);
 TRY(mbedtls_ctr_drbg_seed(&rng,mbedtls_entropy_func,&entropy,(const unsigned char*)PROTO,strlen(PROTO)));
 mbedtls_x509_crt_init(&own);mbedtls_x509_crt_init(&peer);mbedtls_pk_init(&key);
 TRY(mbedtls_x509_crt_parse_file(&own,"me.crt"));
 TRY(mbedtls_x509_crt_parse_file(&peer,"peer.crt"));
 TRY(mbedtls_pk_parse_keyfile(&key,"me.key",NULL,mbedtls_ctr_drbg_random,&rng));
 TRY(mbedtls_pk_check_pair(&own.pk,&key,mbedtls_ctr_drbg_random,&rng));
 mbedtls_ssl_config_init(&conf);
 TRY(mbedtls_ssl_config_defaults(&conf,server?MBEDTLS_SSL_IS_SERVER:MBEDTLS_SSL_IS_CLIENT,MBEDTLS_SSL_TRANSPORT_STREAM,MBEDTLS_SSL_PRESET_DEFAULT));
 mbedtls_ssl_conf_min_tls_version(&conf,MBEDTLS_SSL_VERSION_TLS1_3);
 mbedtls_ssl_conf_authmode(&conf,MBEDTLS_SSL_VERIFY_REQUIRED);
 mbedtls_ssl_conf_ca_chain(&conf,&peer,NULL);
 mbedtls_ssl_conf_rng(&conf,mbedtls_ctr_drbg_random,&rng);
 TRY(mbedtls_ssl_conf_alpn_protocols(&conf,protocols));
 TRY(mbedtls_ssl_conf_own_cert(&conf,&own,&key));
 return 0;
}
static int handshake(FD s,int server){
 int yes=1;setsockopt(s,IPPROTO_TCP,TCP_NODELAY,(void*)&yes,sizeof(yes));
 socketFD.fd=(int)s;TRY(mbedtls_net_set_nonblock(&socketFD));
 mbedtls_ssl_init(&ssl);TRY(mbedtls_ssl_setup(&ssl,&conf));
 if(!server){TRY(mbedtls_ssl_set_hostname(&ssl,"receiver.local"));}
 mbedtls_ssl_set_bio(&ssl,&socketFD,mbedtls_net_send,mbedtls_net_recv,NULL);
 ms limit=now()+3000;
 for(;;){
  int rc=mbedtls_ssl_handshake(&ssl);if(!rc)break;
  if(rc!=MBEDTLS_ERR_SSL_WANT_READ&&rc!=MBEDTLS_ERR_SSL_WANT_WRITE)return rc;
  if(now()>limit)return -1;
  waitIO(s,rc==MBEDTLS_ERR_SSL_WANT_WRITE,30);
 }
 const mbedtls_x509_crt *got=mbedtls_ssl_get_peer_cert(&ssl);
 const char* proto=mbedtls_ssl_get_alpn_protocol(&ssl);
 if(!proto||strcmp(proto,PROTO)||!got||mbedtls_ssl_get_verify_result(&ssl)||
    got->raw.len!=peer.raw.len||memcmp(got->raw.p,peer.raw.p,peer.raw.len))return -2;
 return 0;
}
static int writeError;
static unsigned retries;
static int put(const void*p,int n){
 ms begin=now();
 for(;;){
  int rc=mbedtls_ssl_write(&ssl,p,n);
  if(rc==n)return 0;
  if((rc!=MBEDTLS_ERR_SSL_WANT_WRITE&&rc!=MBEDTLS_ERR_SSL_WANT_READ)||now()-begin>=120){
   writeError=rc;return -1;
  }
  retries++;
  waitIO((FD)socketFD.fd,rc==MBEDTLS_ERR_SSL_WANT_WRITE,10);
 }
}
static int take(void *buf,int *used,int n){
 int got=mbedtls_ssl_read(&ssl,(unsigned char*)buf+*used,n-*used);
 if(got==MBEDTLS_ERR_SSL_WANT_READ||got==MBEDTLS_ERR_SSL_WANT_WRITE)return 0;
 if(got<=0){writeError=got;return -1;}
 *used+=got;return *used==n?1:0;
}
static void set32(void*p,uint32_t v){memcpy(p,&v,4);}
static uint32_t get32(const void*p){uint32_t v;memcpy(&v,p,4);return v;}
static int matches(uint32_t epoch,const unsigned char*buf){return epoch&&get32(buf)==epoch&&buf[8]==1;}
static void status(const char*fmt,...);
static void saveStatus(const char *text){
 FILE *f=fopen("status13.txt","wb");if(!f)return;
 time_t ts=time(NULL);char date[32];strftime(date,sizeof(date),"%F %T",localtime(&ts));
 fprintf(f,"%s  %s\n",date,text);fclose(f);
}
