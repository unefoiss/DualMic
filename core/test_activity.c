#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "activity.h"
static int tests;
static void check(int pin,int direct,int local,int route,ULONGLONG elapsed,
 const wchar_t *hw,const wchar_t *pc,const wchar_t *mac){
 DmLines s;
 dmDescribe(&s,pin,dmPack(direct,3000),dmPack(local,3000),dmPack(route,3000),3000+elapsed);
 assert(wcsstr(s.mic,hw)&&wcsstr(s.local,pc)&&wcsstr(s.mac,mac));
 assert(wcslen(s.mic)+wcslen(s.local)+wcslen(s.mac)<100);tests++;
}
int main(void){
 check(0,DM_CLEAR,0,DM_IDLE,0,L"空闲",L"未收音",L"未传音");
 check(0,DM_IN_USE,0,DM_IDLE,0,L"本机应用占用",L"直连",L"未传音");
 check(1,DM_CLEAR,0,DM_SENT,5,L"双麦占用",L"未收音",L"正在发送");
 check(1,DM_IN_USE,0,DM_SENT,5,L"双麦和本机应用",L"直连",L"正在发送");
 check(2,DM_CLEAR,DM_VIRTUAL_FLOW,DM_IDLE,15,L"双麦占用",L"收音中",L"未传音");
 check(2,DM_CLEAR,DM_VIRTUAL_FLOW,DM_SENT,15,L"双麦占用",L"收音中",L"正在发送");
 check(2,DM_CLEAR,DM_VIRTUAL_FLOW,DM_DOWN,15,L"双麦占用",L"收音中",L"断开");
 check(0,DM_CLEAR,DM_VIRTUAL_IDLE,DM_DOWN,15,L"空闲",L"未收音",L"断开");
 check(0,DM_MISSING,0,DM_WANT,115,L"未检测到",L"无实体",L"等待音频");
 check(0,DM_UNKNOWN,0,DM_FIND,10,L"未知",L"未知",L"寻找");
 check(0,DM_CLEAR,DM_VIRTUAL_ERROR,DM_BAD_PAIR,0,L"空闲",L"不可用",L"配对");
 check(1,DM_CLEAR,DM_VIRTUAL_WAIT,DM_WANT,22,L"占用中",L"等待",L"等待");
 check(1,DM_CLEAR,DM_VIRTUAL_FLOW,DM_SENT,500,L"占用中",L"中断",L"中断");
 check(0,DM_CLEAR,0,DM_IDLE,1800,L"未知",L"未知",L"未传音");
 check(DM_OPEN_FAILED,DM_CLEAR,0,DM_WANT,80,L"打开失败",L"未收音",L"不可用");
 check(DM_CLOSE_FAILED,DM_CLEAR,0,DM_IDLE,80,L"释放未确认",L"未收音",L"未传音");
 check(0,DM_IN_USE,DM_VIRTUAL_OFF,DM_DOWN,15,L"本机应用占用",L"直连",L"断开");
 check(1,DM_IN_USE,DM_VIRTUAL_FLOW,DM_SENT,15,L"本机应用",L"均在收音",L"正在发送");
 dmMark(&dmRoute,DM_IDLE);dmMark(&dmOther,DM_CLEAR);dmDevice(3);
 DmLines snap;dmSnapshot(&snap);assert(wcsstr(snap.mic,L"双麦占用"));
 printf("PASS: %d scenarios and atomic snapshot\n",tests);return 0;
}
