#include "ring.h"
#include <stdio.h>
#include <assert.h>
static int16_t block[960],out[F*2];
static void run(int n,double ppm,int jitter){
 initRing();double period=n/48.0*(1+ppm/1000000.0),next=0;unsigned t=0,seed=4,k=0,max=0,after=0;
 for(int i=0;i<960;i++)block[i]=1000;
 for(t=0;t<600000;t+=5){
 while(next<=t){
 pushPCM(block,n);k++;
 seed=1664525*seed+1013904223;
 next=period*k+(jitter?(seed%16):0);
 if(jitter&&k%1700==0)next+=46;
 }
 if(t<40)continue;
 render(out);
 if(t>50000&&a.w-a.r>max)max=a.w-a.r;
 for(int i=0;i<F;i++)assert(out[i*2]==out[i*2+1]);
  if(t>599000&&a.peak)after++;
  atomic_store(&a.peak,0);
 }
 printf("10min: %dms, ppm %.0f jitter %d, max waiting %ums, underrun %u, silence %ums, trimmed %ums, active %u\n",n/48,ppm,jitter,max/48,a.underruns,a.zeros/48,a.loss/48,after);
 assert(max<=4800&&after>150);
 if(!jitter)assert(a.underruns==0&&a.loss==0);
 for(int i=0;i<50;i++)render(out);
 assert(out[0]==0&&a.zeros>0);
 for(int i=0;i<5;i++)pushPCM(block,960);
 for(int i=0;i<8;i++)render(out);
 assert(a.peak==1000);
 for(int i=0;i<8;i++)pushPCM(block,960);
 render(out);assert(a.w-a.r<=3120&&a.peak!=0&&a.loss>0);
}
int main(void){for(int n=480;n<=960;n+=480){
 run(n,500,0);run(n,-500,0);run(n,180,1);run(n,-180,1);}
 puts("PASS stereo, jitter, clock drift, 250ms outage, recovery and high-water trim");return 0;}
