#pragma once
// The status view consumes only endpoint, capture and transport events.
// No PCM, application names or per-user data enter this interface.
#include <windows.h>
#include <wchar.h>
#include <stdint.h>
enum { DM_UNCHECKED, DM_CLEAR, DM_IN_USE, DM_UNKNOWN, DM_MISSING };
enum { DM_START, DM_FIND, DM_IDLE, DM_WANT, DM_SENT, DM_DOWN, DM_BAD_PAIR };
enum { DM_DIRECT, DM_VIRTUAL_IDLE, DM_VIRTUAL_WAIT, DM_VIRTUAL_FLOW, DM_VIRTUAL_ERROR, DM_VIRTUAL_OFF };
enum { DM_CLOSED=0, DM_OPEN_FAILED=-1, DM_CLOSE_FAILED=-2 };
typedef struct { wchar_t mic[64],local[64],mac[64]; } DmLines;
static volatile LONG dmPin;
static volatile LONG64 dmRoute,dmLocal,dmOther;
static inline LONG dmReadPin(void){return InterlockedCompareExchange(&dmPin,0,0);}
static inline void dmDevice(int value){InterlockedExchange(&dmPin,value);}
static inline LONG64 dmPack(int state,ULONGLONG tick){return (LONG64)((tick<<8)|(unsigned char)state);}
static inline void dmMark(volatile LONG64 *slot,int state){
 InterlockedExchange64(slot,dmPack(state,GetTickCount64()));
}
static inline LONG64 dmRead(volatile LONG64 *slot){return InterlockedCompareExchange64(slot,0,0);}
static inline unsigned dmCode(LONG64 v){return (unsigned char)v;}
static inline ULONGLONG dmAge(ULONGLONG tick,LONG64 v){
 ULONGLONG stamp=(ULONGLONG)v>>8;
 return tick>stamp?tick-stamp:0;
}
static void dmDescribe(DmLines *line,LONG pin,LONG64 other,LONG64 local,LONG64 route,ULONGLONG tick){
 unsigned direct=dmCode(other),win=dmCode(local),net=dmCode(route);
 if(dmAge(tick,other)>1600&&direct!=DM_UNCHECKED)direct=DM_UNKNOWN;
 const int busy=direct==DM_IN_USE,unknown=direct==DM_UNKNOWN;
 const wchar_t *hw,*pc,*mac;
 if(pin>0)hw=busy?L"双麦和本机应用占用":L"双麦占用中";
 else if(busy)hw=L"本机应用占用";
 else if(pin==DM_CLOSE_FAILED)hw=L"释放未确认";
 else if(direct==DM_MISSING)hw=L"未检测到设备";
 else if(pin==DM_OPEN_FAILED)hw=L"打开失败";
 else if(direct==DM_UNCHECKED)hw=L"检测中";
 else if(unknown)hw=L"双麦未占用 · 其他占用未知";
 else hw=L"空闲 · 双麦已释放";
 if(busy)pc=(win==DM_VIRTUAL_FLOW&&dmAge(tick,local)<500)?L"直连和虚拟麦均在收音":L"收音中 · 直连";
 else if(win==DM_VIRTUAL_FLOW)pc=dmAge(tick,local)<500?L"收音中 · 虚拟麦":L"虚拟麦送音中断";
 else if(win==DM_VIRTUAL_WAIT)pc=L"虚拟麦等待音频";
 else if(win==DM_VIRTUAL_ERROR)pc=L"虚拟麦不可用";
 else if(direct==DM_MISSING)pc=L"无实体麦";
 else if(unknown)pc=L"直连占用未知";
 else if(direct==DM_UNCHECKED)pc=L"检测中";
 else if(win==DM_VIRTUAL_OFF)pc=L"未收音 · 虚拟麦关闭";
 else pc=L"未收音";
 switch(net){
 case DM_FIND:mac=L"寻找设备";break;
 case DM_IDLE:mac=L"已连接 · 未传音";break;
 case DM_WANT:mac=pin==DM_OPEN_FAILED?L"请求中 · 麦克风不可用":L"已请求 · 等待音频";break;
 case DM_SENT:mac=dmAge(tick,route)<500?L"正在发送音频":L"发送中断";break;
 case DM_DOWN:mac=L"已断开";break;
 case DM_BAD_PAIR:mac=L"配对文件不可用";break;
 default:mac=L"启动中";break;
 }
 swprintf(line->mic,64,L"实体麦克风　%ls",hw);
 swprintf(line->local,64,L"Windows 本地　%ls",pc);
 swprintf(line->mac,64,L"Mac 传输　%ls",mac);
}
static void dmSnapshot(DmLines *line){
 LONG pin=dmReadPin();
 LONG64 other=dmRead(&dmOther),local=dmRead(&dmLocal),route=dmRead(&dmRoute);
 dmDescribe(line,pin,other,local,route,GetTickCount64());
}
