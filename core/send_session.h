static void session(FD s){
 unsigned char ctl[8]={0},pkt[FRAME]={0};int used=0;
 uint32_t id=0,manualIP=manual();ms last=now(),lastStatus=0,began=0,first=0,retry=0,latest=0,sent=0,ipCheck=0;
 int line=0;retries=0;writeError=0;int peak=0,skips=0,frames=0,ack=0;
 WSAEVENT ev=WSACreateEvent();if(ev==WSA_INVALID_EVENT)return;
 if(WSAEventSelect(s,ev,FD_READ|FD_CLOSE)){WSACloseEvent(ev);return;}
 dmMark(&dmRoute,DM_IDLE);
 status("双麦 1.3.2 · 已配对 · Mac 待机");
 while(!quit&&!refresh){
  int changed=0;
  for(int j=0;j<32;j++){
   int rc=take(ctl,&used,8);if(rc<0){line=__LINE__;goto end;}
   if(rc==0){if(!mbedtls_ssl_check_pending(&ssl)){line=__LINE__;break;}continue;}
   last=now();used=0;uint32_t want=get32(ctl);
   if(want!=id){
    dmMark(&dmRoute,want?DM_WANT:DM_IDLE);
    releaseMic();id=want;changed=1;began=last;frames=skips=peak=ack=0;retry=first=lastStatus=sent=0;
    SecureZeroMemory(pkt,sizeof pkt);
   }
   uint32_t t=get32(ctl+4);if(t)ack=(int)((uint32_t)now()-t);
  }
  ms t=now();if(t-last>=(id?LEASE:3200)){line=__LINE__;break;}
  if(!id){
   if(changed||!sent||t-sent>=750){
    if(put(pkt,9)){line=__LINE__;break;}
    dmMark(&dmRoute,DM_IDLE);
    status("双麦 1.3.2 · Mac 待机 · 未向 Mac 传音");sent=t;
   }
  }else{
   set32(pkt,id);
   if(!opened&&t>=retry){
    int r=openMic();latest=now();
    if(r){retry=latest+350;pkt[8]=(unsigned char)r;if(put(pkt,9)){line=__LINE__;break;}
     if(t-lastStatus>1500){status(r==2?"Mac 请求收音 · 等待实体麦克风":"打开失败 · 请检查设备权限");lastStatus=t;}}
    else continue; // consume a possible stop before the first frame
   }
   if(opened){
    if(readyPCM()){
     int k=capture(pkt+9,frames>=3);latest=now();
     if(k<0||latest-last>=LEASE){line=__LINE__;break;}
     if(!k){skips++;continue;}
     int g=InterlockedCompareExchange(&gainDb,0,0);
     int v=boostPCM(pkt+9,g);if(v>peak)peak=v;
     pkt[8]=1;set32(pkt+4,(uint32_t)latest);
     if(put(pkt,FRAME)){line=__LINE__;break;}
     dmMark(&dmRoute,DM_SENT);
     if(!frames)first=latest-began;
     frames++;
     if(frames==1||latest-lastStatus>=1000){
      status("传送中 · 1.3.2 · 首帧 %ums · 回执 %dms · 峰值 %d · +%ddB · 跳过 %d · 重试 %u",(unsigned)first,ack,peak,g,skips,retries);
      peak=0;lastStatus=latest;
     }
     continue;
    }
    if(t-latest>1200){line=__LINE__;break;}
   }
  }
  if(t-ipCheck>=1500){ipCheck=t;if(manual()!=manualIP){line=__LINE__;break;}}
  HANDLE events[]={ev,mic.event};
  DWORD k=WaitForMultipleObjects(opened?2:1,events,FALSE,id?20:160);
  if(k==WAIT_OBJECT_0){WSANETWORKEVENTS ne;if(WSAEnumNetworkEvents(s,ev,&ne)||(ne.lNetworkEvents&FD_CLOSE)){line=__LINE__;break;}}
  if(k==WAIT_FAILED){line=__LINE__;break;}
 }
end:
 dmMark(&dmRoute,DM_DOWN);
 releaseMic();
 FILE*log=fopen("link13.txt","wb");if(log){fprintf(log,"end=%d code=%d sent=%d retries=%u skipped=%d elapsed=%llu lastControl=%llu",line,writeError,frames,retries,skips,(unsigned long long)(now()-began),(unsigned long long)(now()-last));fclose(log);}
 SecureZeroMemory(pkt,sizeof pkt);WSAEventSelect(s,NULL,0);WSACloseEvent(ev);
}
