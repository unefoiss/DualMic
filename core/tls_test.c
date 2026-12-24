#include "common.h"
int main(int argc,char**argv){
 int server=argc>1;int rc=configure(server);
 if(rc){printf("config %d\n",rc);return 1;}
 FD s=socket(AF_INET,SOCK_STREAM,0);struct sockaddr_in a=addr4(htonl(0x7f000001));a.sin_port=htons(36718);
 if(server){if(bind(s,(void*)&a,sizeof(a))||listen(s,1)){printf("bind failed %d",WSAGetLastError());return 2;}s=accept(s,NULL,NULL);}
 else if(connect(s,(void*)&a,sizeof(a)))return 3;
 rc=handshake(s,server);if(rc){char e[256];mbedtls_strerror(rc,e,sizeof(e));printf("handshake %d %s\n",rc,e);return 4;}
 printf("TLS connected %s %s\n",mbedtls_ssl_get_version(&ssl),mbedtls_ssl_get_alpn_protocol(&ssl));
 int n=0;char b[4]={0};
 if(server){if(put("test",4))return 5;waitIO(s,0,300);return 0;}
 ms end=now()+1500;
 while(now()<end){rc=take(b,&n,4);if(rc<0)return 6;if(rc==1)return memcmp(b,"test",4)!=0;waitIO(s,0,10);}
 return 7;
}
