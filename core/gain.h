// Pointwise gain, no lookahead. Floating headroom above 0.67 FS uses a soft knee.
static volatile LONG gainDb=9;
static int boostPCM(unsigned char*data,int db){
 int scale=db==12?4077:db==9?2886:db==6?2043:1024;
 int peak=0;
 for(int j=0;j<960;j+=2){
 int x=(int16_t)(data[j]|(data[j+1]<<8));int v=abs(x);
 if(db){
 v=(v*scale+512)/1024;
 if(v>22000){int over=v-22000;v=22000+(over*10000)/(over+10000);}
 int16_t y=(int16_t)(x<0?-v:v);
 memcpy(data+j,&y,2);
 }
 if(v>peak)peak=v;
 }
 return peak;
}
