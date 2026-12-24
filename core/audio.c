// Apple Silicon CoreAudio bridge. Runtime-resolve system symbols for SDK-free cross-builds.
// No foreign runtime, allocation, disk or network in the CoreAudio callback.
#include "ring.h"
#include <dlfcn.h>
#include <stddef.h>
typedef void *Ref;
typedef int32_t Status;
typedef struct {double rate;uint32_t type,flags,bytesPacket,framesPacket,bytesFrame,channels,bits,pad;} Format;
typedef struct {uint32_t cap;void *data;uint32_t size;} *Buffer;
_Static_assert(offsetof(struct {uint32_t cap;void *data;uint32_t size;},size)==16,"ABI");
static Status (*NewOutput)(const Format*,void(*)(void*,Ref,Buffer),void*,Ref,Ref,uint32_t,Ref*);
static Status (*SetProperty)(Ref,uint32_t,const void*,uint32_t);
static Status (*GetProperty)(Ref,uint32_t,void*,uint32_t*);
static Status (*AllocateBuffer)(Ref,uint32_t,Buffer*);
static Status (*EnqueueBuffer)(Ref,Buffer,uint32_t,const void*);
static Status (*Start)(Ref,const void*);
static Status (*Dispose)(Ref,uint8_t);
static Ref (*MakeString)(Ref,const char*,uint32_t);
static void (*Release)(Ref);
static uint8_t (*Equal)(Ref,Ref);
static Ref q,uid;
static atomic_uint active;
#define SYM(H,N,FN) do{FN=dlsym(H,N);if(!FN)return -801;}while(0)
int sm_init(void){
 void *at=dlopen("/System/Library/Frameworks/AudioToolbox.framework/AudioToolbox",RTLD_NOW);
 void *cf=dlopen("/System/Library/Frameworks/CoreFoundation.framework/CoreFoundation",RTLD_NOW);
 if(!at||!cf)return -800;
 SYM(at,"AudioQueueNewOutput",NewOutput);SYM(at,"AudioQueueGetProperty",GetProperty);
 SYM(at,"AudioQueueSetProperty",SetProperty);SYM(at,"AudioQueueAllocateBuffer",AllocateBuffer);
 SYM(at,"AudioQueueEnqueueBuffer",EnqueueBuffer);SYM(at,"AudioQueueStart",Start);SYM(at,"AudioQueueDispose",Dispose);
 SYM(cf,"CFStringCreateWithCString",MakeString);SYM(cf,"CFRelease",Release);SYM(cf,"CFEqual",Equal);
 uid=MakeString(NULL,"BlackHole2ch_UID",0x08000100);
 return uid?0:-802;
}
static void fill(void*unused,Ref aq,Buffer b){
 (void)unused;
 if(!atomic_load(&active))return;
 render(b->data);b->size=F*4;
 Status e=EnqueueBuffer(aq,b,0,NULL);
 if(e)atomic_store(&a.error,(unsigned)e);
}
void sm_stop(void){
 atomic_store(&active,0);
 if(q){Dispose(q,1);q=NULL;}
 initRing();
}
int sm_open(void){
 sm_stop();initRing();
 Format f={RATE,0x6c70636d,12,4,1,4,2,16,0};
 Status e=NewOutput(&f,fill,NULL,NULL,NULL,0,&q);if(e)return e;
 Ref actual=NULL;uint32_t size=sizeof(actual);
 if((e=SetProperty(q,0x61716364,&uid,sizeof(uid))))return e;
 if((e=GetProperty(q,0x61716364,&actual,&size)))return e;
 if(!actual)return -803;
 int match=Equal(actual,uid);Release(actual);
 return match?0:-804;
}
int sm_start(void){
 if(!q)return -805;
 atomic_store(&active,1);
 for(unsigned i=0;i<4;i++){
  Buffer b=NULL;Status e=AllocateBuffer(q,F*4,&b);if(e)return e;
  if(!b||b->cap<F*4)return -806;
  fill(NULL,q,b);if(atomic_load(&a.error))return (int)atomic_load(&a.error);
 }
 return Start(q,NULL);
}
void sm_push(const int16_t *s,uint32_t n){if(n==480||n==960)pushPCM(s,n);}
void sm_stats(uint32_t *out){
 unsigned r=atomic_load(&a.r);out[0]=(atomic_load(&a.w)-r)/48;
 out[1]=atomic_load(&a.skips);out[2]=atomic_load(&a.loss);out[3]=atomic_load(&a.underruns);
 out[4]=atomic_load(&a.zeros);out[5]=atomic_load(&a.goal);out[6]=atomic_load(&a.calls);
 out[7]=atomic_load(&a.error);out[8]=atomic_exchange(&a.peak,0);
}

#include "demand.h"
