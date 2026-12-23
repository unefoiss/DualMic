// ShuangMai 1.2. Derived from the user's audio.c. SPSC, no allocation or locks in render().
#include <stdint.h>
#include <stdatomic.h>
#include <string.h>
#define N 16384u
#define F 240u
#define RATE 48000
_Static_assert(ATOMIC_INT_LOCK_FREE==2,"lock free counters required");
typedef struct {
 int16_t data[N];
 atomic_uint w,r,loss,skips,zeros,underruns,calls,goal,peak,error;
 unsigned primed,frames,slow,needed;
 double filtered,phase;
 int prev;
} Ring;
static Ring a;
static void initRing(void){
 memset(&a,0,sizeof(a));
 a.needed=35;atomic_store(&a.goal,35);
}
static void pushPCM(const int16_t *s,unsigned n){
 unsigned w=atomic_load(&a.w),r=atomic_load(&a.r);
 if(n>N || w-r>N-n){atomic_fetch_add(&a.skips,1);atomic_fetch_add(&a.loss,n);return;}
 for(unsigned i=0;i<n;i++)a.data[(w+i)&(N-1)]=s[i];
 atomic_store(&a.w,w+n);
}
static void render(int16_t *out){
 unsigned r=atomic_load(&a.r),w=atomic_load(&a.w),left=w-r;
 atomic_fetch_add(&a.calls,1);
 if(left>4800){
  unsigned trim=left-3120;
  r+=trim;left-=trim;atomic_fetch_add(&a.skips,1);atomic_fetch_add(&a.loss,trim);
  a.filtered=0;a.phase=0;
 }
 if(!a.primed && left>=a.needed*48){
  a.primed=1;a.filtered=0;a.phase=0;a.frames=0;
 }
 if(a.primed && left<F+3){
  a.primed=0;a.slow=0;
  a.needed=a.needed<55?a.needed+15:70;
  atomic_fetch_add(&a.underruns,1);atomic_store(&a.goal,a.needed);
 }
 if(!a.primed){
  for(unsigned i=0;i<F;i++){int16_t v=i<48?a.prev*(int)(47-i)/48:0;out[i*2]=out[i*2+1]=v;}
  a.prev=0;atomic_fetch_add(&a.zeros,F);atomic_store(&a.r,r);return;
 }
 // Feedback from queue depth, filtered over ~500 ms. Smooth drift without deleting whole packets.
 if(++a.slow>=15000){a.slow=0;if(a.needed>25)a.needed-=5;atomic_store(&a.goal,a.needed);}
 double err=(double)left-(a.needed-5)*48;
 a.filtered+=0.01*(err-a.filtered);
 double adjust=a.filtered/72000.0;
 if(adjust>0.005)adjust=0.005;
 if(adjust< -0.005)adjust= -0.005;
 double x=a.phase,step=1.0+adjust;unsigned peak=0;
 for(unsigned i=0;i<F;i++,x+=step){
  unsigned j=(unsigned)x;
  int l=a.data[(r+j)&(N-1)],h=a.data[(r+j+1)&(N-1)];
  int v=(int)(l+(h-l)*(x-j));
  if(!a.frames&&i<48)v=v*(int)i/48;
  out[2*i]=out[2*i+1]=(int16_t)v;
  unsigned absval=v<0?-v:v;if(absval>peak)peak=absval;
 }
 a.frames=1;a.prev=out[2*F-1];
 unsigned used=(unsigned)x;a.phase=x-used;
 atomic_store(&a.r,r+used);
 unsigned prev=atomic_load(&a.peak);
 while(prev<peak&&!atomic_compare_exchange_weak(&a.peak,&prev,peak)){}
}
