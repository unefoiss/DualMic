#include "mac_common.h"
#include "audio.c"
#include <pthread.h>
static void status(const char*fmt,...){
 char s[512];va_list args;va_start(args,fmt);vsnprintf(s,sizeof s,fmt,args);va_end(args);saveStatus(s);
}
#include "receive_session.h"
static void* advertise(void*unused){
 FD s=socket(AF_INET,SOCK_DGRAM,0);if(s<0)return NULL;
 struct sockaddr_in a=addr4(INADDR_ANY);
 if(bind(s,(void*)&a,sizeof a)){drop(s);return NULL;}
 for(;;){
  struct sockaddr_in peerAddr;char b[48];socklen_t len=sizeof(peerAddr);
  int k=recvfrom(s,b,sizeof b,0,(void*)&peerAddr,&len);
  if(k==(int)strlen(FIND)&&!memcmp(FIND,b,k)&&lan(peerAddr.sin_addr.s_addr))sendto(s,HERE,strlen(HERE),0,(void*)&peerAddr,len);
 }
}
int main(int argc,char**argv){
 const char *base=getenv("SM_DATA");if(!base||chdir(base))return 1;
 int e=sm_init();if(!e)e=sm_watch_init();
 if(e){fprintf(stderr,"CoreAudio %d\n",e);return 2;}
 if(argc==2&&!strcmp(argv[1],"--probe")){
  int prev=-9999;
  while(1){int n=sm_demand();if(prev!=n){
    printf("BlackHole 2ch 输入进程数 %d （负数表示检测失败）\n",n);fflush(stdout);prev=n;}
    usleep(20000);}
 }
 if((e=configure(1))){fprintf(stderr,"配对文件异常 %d\n",e);return 3;}
 if(argc==2&&!strcmp(argv[1],"--check")){
  if((e=sm_demand())<0){fprintf(stderr,"输入检测不可用 %d\n",e);return 4;}
  if((e=sm_open())||(e=sm_start())){fprintf(stderr,"BlackHole %d\n",e);sm_stop();return 5;}
  uint32_t a0[9],a1[9];usleep(400000);sm_stats(a0);sleep(3);sm_stats(a1);sm_stop();
  return a1[7]||a1[6]-a0[6]<200?6:0;
 }
 FD s=socket(AF_INET,SOCK_STREAM,0);if(s<0)return 7;
 int yes=1;setsockopt(s,SOL_SOCKET,SO_REUSEADDR,&yes,sizeof yes);
 struct sockaddr_in a=addr4(INADDR_ANY);
 if(bind(s,(void*)&a,sizeof a)||listen(s,3)){status("端口 46753 已占用");return 8;}
 pthread_t thread;if(!pthread_create(&thread,NULL,advertise,NULL))pthread_detach(thread);
 status("双麦 1.3.1 · 等待 Windows 1.3 · 未请求收音");
 for(;;){
  struct sockaddr_in addr;socklen_t n=sizeof(addr);
  FD c=accept(s,(void*)&addr,&n);if(c<0){usleep(50000);continue;}
  if(lan(addr.sin_addr.s_addr)){
   if(!handshake(c,1))receiveSession(c);
   mbedtls_ssl_free(&ssl);
  }
  drop(c);
 }
}
