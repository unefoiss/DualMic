// Compiles the same device filtering logic against controlled HAL properties.
#include <stdint.h>
#include <string.h>
#include <stdatomic.h>
#include <stdio.h>
#include <assert.h>
typedef void *Ref;typedef int32_t Status;
static Ref uid;
#define SYM(h,n,f) (void)(h)
#define dlopen(a,b) (void*)1
#include "demand.h"
static ID ids[]={10,11,12,13};static ID who[4],record[4];static int invalid;
static Status sizeFake(ID o,const Address*k,ID size,const void*q,ID *b){
 *b=k==&procs?sizeof(ids):4;return 0;
}
static Status readFake(ID o,const Address*k,ID size,const void*q,ID *b,void *out){
 ID *v=out;
 if(k==&translate){*v=27;return invalid?-1:0;}
 if(k==&procs){memcpy(out,ids,sizeof(ids));return 0;}
 ID i=o-10;
 if(k==&pidKey)*v=i==0?getpid():getpid()+i;
 if(k==&running)*v=record[i];
 if(k==&inputs){assert(k->scope==0x696e7074);*v=who[i];}
 return 0;
}
static Status listener(ID o,const Address*k,Notice cb,void *ctx){return 0;}
int main(){
 readHAL=readFake;sizeHAL=sizeFake;listenHAL=unlistenHAL=listener;
 assert(!sm_watch_init());
 assert(sm_demand()==0);who[0]=27;record[0]=1;assert(sm_demand()==0);
 who[1]=27;assert(sm_demand()==0);
 who[2]=42;record[2]=1;assert(sm_demand()==0);
 record[1]=1;assert(sm_demand()==1);
 who[3]=27;record[3]=1;assert(sm_demand()==2);
 record[1]=0;assert(sm_demand()==1);
 record[3]=0;assert(sm_demand()==0);
 invalid=1;assert(sm_demand()<0);
 puts("PASS idle, self exclusion, output-only, unrelated mic, two readers, release, unavailable device");
}
