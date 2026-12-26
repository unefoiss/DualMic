static int control(uint32_t id,uint32_t ack){
 unsigned char ctl[8];set32(ctl,id);set32(ctl+4,ack);return put(ctl,8);
}
static void receiveSession(FD s){
 unsigned char pkt[FRAME]={0};int used=0,need=9;
 uint32_t seq=0,id=0,ack=0,calls=0;
 int readers=0,primed=0,peak=0,frames=0,expired=0,error=0;
 ms lastPoll=0,cmd=0,started=0,last=now(),report=0,first=0,playing=0,late=0;
 int32_t minimum=0;
 status("双麦 1.3.1 · 已配对 · 检测输入中");
 for(;;){
  ms t=now();
  if(sm_dirty()||t-lastPoll>=60){
   lastPoll=t;readers=sm_demand();
   if(readers>0&&!id){
    id=++seq;if(!id)id=++seq;
    if(control(id,0))break;
    cmd=started=t;first=playing=late=0;peak=frames=primed=expired=0;calls=ack=0;
    if((error=sm_open()))break;
   }else if(readers<=0&&id){
    id=0;ack=0;if(control(0,0))break;
    cmd=t;sm_stop();primed=0;report=0;
    status("收音已停 · 等待发送端确认");
   }
  }
  if(t-cmd>=(id?180:750)){if(control(id,ack))break;cmd=t;ack=0;}
  if(t-last>3500)break;
  if(!mbedtls_ssl_check_pending(&ssl)&&waitIO(s,0,5)==0)continue;
  int rc=take(pkt,&used,need);
  if(rc<0)break;
  if(!rc)continue;
  if(need==9&&pkt[8]==1){need=FRAME;continue;}
  used=0;need=9;last=now();
  if(get32(pkt)!=id)continue;
  if(!id){
   if(last-report>=1500||!report){
    if(readers<0)status("设备无法确认 (%d) · 不请求麦克风",readers);
    else status("Mac 待机 · 未接收音频 · Windows 占用请看托盘");
    report=last;
   }
   continue;
  }
  if(!matches(id,pkt)){
   if(!report||last-report>1000){status(pkt[8]==2?"Windows 等待实体麦克风":"Windows 麦克风不可用");report=last;}
   continue;
  }
  ack=get32(pkt+4);
  int32_t offset=(int32_t)((uint32_t)last-ack);
  if(!frames||offset<minimum)minimum=offset;
  if(frames>=3&&offset-minimum>=90){
   if(!late)late=last;
   if(last-late<250){expired++;continue;}
   minimum=offset;
  }
  late=0;
  int16_t tmp[480];memcpy(tmp,pkt+9,960);
  if(!frames)first=last-started;
  for(int i=0;i<480;i++){int v=abs((int)tmp[i]);if(v>peak)peak=v;}
  sm_push(tmp,480);frames++;
  if(!primed&&frames>=3){
   if((error=sm_start()))break;
   primed=1;playing=now()-started;report=0;
  }
  if(primed&&(!report||last-report>=1000)){
   uint32_t v[9];sm_stats(v);
   if(v[7]||v[6]==calls){error=-820;break;}
   calls=v[6];
   status("收音中 · %d 个进程 · 首帧 %ums · 启动播放 %ums · 峰值 %d · 待播 %ums · 丢弃 %ums · 补静音 %ums · 过期 %d 帧",readers,(unsigned)first,(unsigned)playing,peak,v[0],v[2]/48,v[4]/48,expired);
   report=last;peak=0;
  }
 }
 if(id)control(0,0);
 sm_stop();memset(pkt,0,sizeof pkt);
 status("等待重连 · 音频已停止 (%d)",error);
}
