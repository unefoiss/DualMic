#pragma once
#include "activity.h"
// UI thread only. Preserve the normal static microphone icon.
static HMENU dmMenu;
static DmLines dmLast;
static void dmRefresh(int add){
 DmLines next;dmSnapshot(&next);
 if(!add&&!wcscmp(dmLast.mic,next.mic)&&!wcscmp(dmLast.local,next.local)&&!wcscmp(dmLast.mac,next.mac))return;
 dmLast=next;
 swprintf(tray.szTip,128,L"双麦 " DM_VERSION L"\n%ls\n%ls\n%ls",next.mic,next.local,next.mac);
 tray.szTip[127]=0;
 SetWindowTextW(wnd,tray.szTip);
 tray.hIcon=logo;
 if(!Shell_NotifyIconW(add?NIM_ADD:NIM_MODIFY,&tray))dmLast.mic[0]=0;
 if(dmMenu){
  ModifyMenuW(dmMenu,0,MF_BYPOSITION|MF_DISABLED|MF_STRING,0,next.mic);
  ModifyMenuW(dmMenu,1,MF_BYPOSITION|MF_DISABLED|MF_STRING,0,next.local);
  ModifyMenuW(dmMenu,2,MF_BYPOSITION|MF_DISABLED|MF_STRING,0,next.mac);
 }
}
static void dmMenuHeader(HMENU menu){
 dmRefresh(0);DmLines view;dmSnapshot(&view);
 AppendMenuW(menu,MF_DISABLED,0,view.mic);
 AppendMenuW(menu,MF_DISABLED,0,view.local);
 AppendMenuW(menu,MF_DISABLED,0,view.mac);
 AppendMenuW(menu,MF_STRING,20,L"查看传输详情…");
 AppendMenuW(menu,MF_SEPARATOR,0,NULL);
 dmMenu=menu;
}
static void dmDetail(HWND h){
 wchar_t detail[128];EnterCriticalSection(&tiplock);
 wcscpy(detail,tip);LeaveCriticalSection(&tiplock);
 MessageBoxW(h,detail[0]?detail:L"等待连接信息",L"双麦 · Mac 传输详情",MB_OK);
}
