// Windows-only integration fixture. Never touches physical audio.
#include "common.h"
#include <assert.h>
static ms zero;
static int opens,closes,opened;
static volatile LONG quit,refresh;
static struct {HANDLE event;}mic;
static uint32_t manual(void){return 0;}
static ms nextFrame;
static int total,idx,maxGap;
static int openMic(void){
 ++opens;opened=1;idx=0;
 mic.event=CreateWaitableTimerW(NULL,FALSE,NULL);LARGE_INTEGER due;due.QuadPart=-100000;SetWaitableTimer(mic.event,&due,10,NULL,NULL,FALSE);
 nextFrame=now()+10;return 0;
}
static void releaseMic(void){if(opened){closes++;opened=0;CloseHandle(mic.event);mic.event=NULL;}}
static int readyPCM(void){return opened&&now()>=nextFrame;}
static int capture(unsigned char*dst,int skip){
 ++total;nextFrame+=10;memset(dst,0,960);set32(dst,++idx);return 1;
}
static void status(const char*fmt,...){(void)fmt;}
#include "gain.h"
#include "send_session.h"
static int readers,starts,stops,count,current,firstSeen;
static ms startAt,firstAt,latestFrame;
static int sm_demand(void){
 ms t=now()-zero; if(t>12300)shutdown(socketFD.fd,SD_BOTH);
 if(t<300)return 0;
 if(t<6300){int d=(int)(t-300)%200;return d<50?1:d<100?2:d<140?1:0;}
 if(t<6750)return -812;
 return t<11900?1:0;
}
static int sm_dirty(void){return 1;}
static void sm_stop(void){if(current)stops++;current=0;}
static int sm_open(void){current=1;starts++;count=0;startAt=now();return 0;}
static int sm_start(void){assert(count==3);return 0;}
static void sm_push(const int16_t*buf,int n){
 assert(current&&n==480);ms t=now();
 if(!count){assert(get32(buf)==1);firstSeen++;firstAt+=t-startAt;}
 else if((int)(t-latestFrame)>maxGap)maxGap=(int)(t-latestFrame);
 latestFrame=t;count++;readers++;
}
static void sm_stats(uint32_t*v){memset(v,0,36);v[6]=(uint32_t)count;}
#define receiveSession originalCycle
#include "receive_session.h"
int main(int argc,char**argv){
 gainDb=0;int server=argc>1;
 int rc=configure(server);if(rc)return 1;
 FD s=socket(AF_INET,SOCK_STREAM,0);struct sockaddr_in ip=addr4(htonl(0x7f000001));ip.sin_port=htons(36527);
 int opt=1;setsockopt(s,SOL_SOCKET,SO_REUSEADDR,(char*)&opt,sizeof opt);
 if(server){if(bind(s,(void*)&ip,sizeof(ip))||listen(s,1))return 2;s=accept(s,NULL,NULL);}
 else if(connect(s,(void*)&ip,sizeof(ip)))return 3;
 rc=handshake(s,server);if(rc){printf("handshake %d\n",rc);return 4;}
 zero=now();
 if(server){
 // The watchdog closes this simulated server after the last cycle.
 originalCycle(s);
 printf("receiver starts=%d stops=%d frames=%d first=%d average_first=%llums maxGap=%dms\n",starts,stops,readers,firstSeen,(unsigned long long)(firstAt/(firstSeen?firstSeen:1)),maxGap);
 return starts==31&&stops==31&&firstSeen==31&&readers>800?0:5;
 }
 session(s);printf("sender opens=%d closes=%d frames=%d\n",opens,closes,total);
 return opens==31&&closes==31?0:6;
}
