#pragma once
#include <mmddk.h>
#include <initguid.h>
#include <mmdeviceapi.h>
#include <audiopolicy.h>
#include "activity.h"

// Match the selected WinMM endpoint, not the system's default device. This
// worker only enumerates session metadata. It never creates an audio stream.
#define DM_DROP(p) do{if(p){(p)->lpVtbl->Release(p);(p)=NULL;}}while(0)
static int dmInspect(IAudioSessionManager2 *mgr){
 IAudioSessionEnumerator *list=NULL;int n=0,answer=DM_CLEAR;
 if(FAILED(IAudioSessionManager2_GetSessionEnumerator(mgr,&list)))return DM_UNKNOWN;
 if(FAILED(IAudioSessionEnumerator_GetCount(list,&n))){DM_DROP(list);return DM_UNKNOWN;}
 for(int i=0;i<n;i++){
  IAudioSessionControl *base=NULL;IAudioSessionControl2 *s=NULL;
  AudioSessionState st;DWORD pid=0;
  if(FAILED(IAudioSessionEnumerator_GetSession(list,i,&base))||
     FAILED(IAudioSessionControl_GetState(base,&st)))answer=DM_UNKNOWN;
  else if(st==AudioSessionStateActive){
   if(FAILED(IAudioSessionControl_QueryInterface(base,&IID_IAudioSessionControl2,(void**)&s))||
      IAudioSessionControl2_GetProcessId(s,&pid)!=S_OK||!pid)answer=DM_UNKNOWN;
   else if(pid!=GetCurrentProcessId())answer=DM_IN_USE;
  }
  DM_DROP(s);DM_DROP(base);
  if(answer==DM_IN_USE)break;
 }
 DM_DROP(list);return answer;
}
static int dmInspectDevice(IMMDeviceEnumerator *en,int id){
 if(id<0)return DM_MISSING;
 if(!en)return DM_UNKNOWN;
 HWAVEIN dev=(HWAVEIN)(UINT_PTR)id;
 DWORD bytes=0,state=0;wchar_t name[512]={0};
 if(waveInMessage(dev,DRV_QUERYFUNCTIONINSTANCEIDSIZE,(DWORD_PTR)&bytes,0)||
    bytes<2||bytes>=sizeof name||bytes%sizeof(wchar_t)||
    waveInMessage(dev,DRV_QUERYFUNCTIONINSTANCEID,(DWORD_PTR)name,bytes))return DM_UNKNOWN;
 IMMDevice *endpoint=NULL;IAudioSessionManager2 *manager=NULL;int result=DM_UNKNOWN;
 if(SUCCEEDED(IMMDeviceEnumerator_GetDevice(en,name,&endpoint))&&
    SUCCEEDED(IMMDevice_GetState(endpoint,&state))&&(state&DEVICE_STATE_ACTIVE)&&
    SUCCEEDED(IMMDevice_Activate(endpoint,&IID_IAudioSessionManager2,CLSCTX_ALL,NULL,(void**)&manager)))
  result=dmInspect(manager);
 DM_DROP(manager);DM_DROP(endpoint);
 return result;
}
static DWORD WINAPI dmWatch(void *unused){
 (void)unused;
 HRESULT hr=CoInitializeEx(NULL,COINIT_MULTITHREADED);
 if(FAILED(hr)){dmMark(&dmOther,DM_UNKNOWN);return 0;}
 IMMDeviceEnumerator *en=NULL;
 while(!quit){
  if(!en)CoCreateInstance(&CLSID_MMDeviceEnumerator,NULL,CLSCTX_ALL,&IID_IMMDeviceEnumerator,(void**)&en);
  LONG pin=dmReadPin();
  int found=dmInspectDevice(en,pin>0?pin-1:chooseMic());
  if(found==DM_UNKNOWN)DM_DROP(en);
  if(pin==dmReadPin())dmMark(&dmOther,found);
  Sleep(400);
 }
 DM_DROP(en);CoUninitialize();return 0;
}
#undef DM_DROP
