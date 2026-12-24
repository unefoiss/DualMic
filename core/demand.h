// CoreAudio HAL process input scope, macOS 14.2+. Do not use device-wide
// running state: our own output would otherwise keep the sender latched on.
#include <unistd.h>
typedef uint32_t ID;
typedef struct { ID selector,scope,element; } Address;
#define HAL_GLOBAL 0x676c6f62u
#define HAL_INPUT  0x696e7074u
static const Address procs={0x70727323,HAL_GLOBAL,0}; // prs#
static const Address running={0x70697269,HAL_GLOBAL,0}; // piri
static const Address inputs={0x70647623,HAL_INPUT,0}; // pdv#
static const Address pidKey={0x70706964,HAL_GLOBAL,0};
static const Address translate={0x75696464,HAL_GLOBAL,0};
typedef Status (*Notice)(ID,ID,const Address*,void*);
static Status (*readHAL)(ID,const Address*,ID,const void*,ID*,void*);
static Status (*sizeHAL)(ID,const Address*,ID,const void*,ID*);
static Status (*listenHAL)(ID,const Address*,Notice,void*);
static Status (*unlistenHAL)(ID,const Address*,Notice,void*);
static atomic_uint dirty;
static ID tracked[512],trackedN;
static Status changed(ID id,ID n,const Address*addr,void*ctx){
 (void)id;(void)n;(void)addr;(void)ctx; atomic_store(&dirty,1);return 0;
}
static int listHAL(ID obj,const Address*k,ID *dst,ID count){
 ID bytes=0;
 if(sizeHAL(obj,k,0,NULL,&bytes)||bytes>count*4||bytes%4)return -1;
 if(!bytes)return 0;
 if(readHAL(obj,k,0,NULL,&bytes,dst))return -1;
 return bytes/4;
}
static int contains(const ID*v,int n,ID id){
 for(int i=0;i<n;i++)if(v[i]==id)return 1;
 return 0;
}
static void watches(ID *items,int n){
 for(unsigned i=0;i<trackedN;i++)if(!contains(items,n,tracked[i])){
  unlistenHAL(tracked[i],&running,changed,NULL);
  unlistenHAL(tracked[i],&inputs,changed,NULL);
 }
 for(int i=0;i<n;i++)if(!contains(tracked,(int)trackedN,items[i])){
  listenHAL(items[i],&running,changed,NULL);listenHAL(items[i],&inputs,changed,NULL);
 }
 memcpy(tracked,items,n*sizeof(ID));trackedN=(ID)n;
}
int sm_watch_init(void){
 void *hal=dlopen("/System/Library/Frameworks/CoreAudio.framework/CoreAudio",RTLD_NOW);
 if(!hal)return -810;
 SYM(hal,"AudioObjectGetPropertyData",readHAL);
 SYM(hal,"AudioObjectGetPropertyDataSize",sizeHAL);
 SYM(hal,"AudioObjectAddPropertyListener",listenHAL);
 SYM(hal,"AudioObjectRemovePropertyListener",unlistenHAL);
 ID bytes=0;if(sizeHAL(1,&procs,0,NULL,&bytes))return -811;
 listenHAL(1,&procs,changed,NULL);
 atomic_store(&dirty,1);return 0;
}
int sm_dirty(void){return (int)atomic_exchange(&dirty,0);}
int sm_demand(void){
 ID dev=0,bytes=4,ids[512],devices[128];
 if(readHAL(1,&translate,sizeof(uid),&uid,&bytes,&dev)||!dev)return -812;
 int n=listHAL(1,&procs,ids,512);
 if(n<0)return -813;
 watches(ids,n);
 int readers=0,unknown=0;
 for(int i=0;i<n;i++){
  ID on=0,pid=0;bytes=4;
  if(readHAL(ids[i],&running,0,NULL,&bytes,&on)||!on)continue;
  bytes=4;
  if(readHAL(ids[i],&pidKey,0,NULL,&bytes,&pid)||!pid||pid==(ID)getpid())continue;
  int k=listHAL(ids[i],&inputs,devices,128);
  if(k<0){unknown=1;continue;}
  if(contains(devices,k,dev))readers++;
 }
 return readers?readers:(unknown?-814:0);
}
