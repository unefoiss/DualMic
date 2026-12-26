#define COBJMACROS
#include "common.h"
#include <mmsystem.h>
#include <iphlpapi.h>
#include <shellapi.h>
#include <wchar.h>
#include "activity.h"
#define DM_VERSION L"1.3.2"
static HWND wnd;
static HICON logo;
static wchar_t path[MAX_PATH],tip[128];
static CRITICAL_SECTION tiplock;
static volatile LONG quit,refresh;
static void status(const char*fmt,...){
 char s[512];va_list arg;va_start(arg,fmt);vsnprintf(s,sizeof s,fmt,arg);va_end(arg);
 saveStatus(s);
 EnterCriticalSection(&tiplock);
 MultiByteToWideChar(CP_UTF8,0,s,-1,tip,128);LeaveCriticalSection(&tiplock);
 if(wnd)PostMessageW(wnd,WM_APP+2,0,0);
}
static FD dial(uint32_t ip){
 if(!lan(ip))return BAD;
 FD s=socket(AF_INET,SOCK_STREAM,0);if(s==BAD)return BAD;
 struct sockaddr_in a=addr4(ip);
 u_long on=1;ioctlsocket(s,FIONBIO,&on);
 int rc=connect(s,(void*)&a,sizeof(a));
 if(rc&&WSAGetLastError()!=WSAEWOULDBLOCK){drop(s);return BAD;}
 if(rc){int err=1,len=sizeof(err);
 if(waitIO(s,1,650)<=0||getsockopt(s,SOL_SOCKET,SO_ERROR,(char*)&err,&len)||err){drop(s);return BAD;}}
 int cap=32768;setsockopt(s,SOL_SOCKET,SO_SNDBUF,(char*)&cap,sizeof cap);
 return s;
}
static uint32_t manual(void){
 FILE*f=fopen("Mac-IP.txt","rb");if(!f)return 0;char s[80]={0};fread(s,1,79,f);fclose(f);
 char*p=s;if(!memcmp(p,"\xef\xbb\xbf",3))p+=3;p[strcspn(p," \t\r\n")]=0;
 struct in_addr a={0};if(inet_pton(AF_INET,p,&a)!=1||!lan(a.s_addr))return 0;return a.s_addr;
}
static FD discover(void){
 uint32_t ip=manual();if(ip){FD c=dial(ip);if(c!=BAD)return c;}
 ULONG size=0;GetAdaptersAddresses(AF_INET,0,NULL,NULL,&size);
 IP_ADAPTER_ADDRESSES *buf=calloc(1,size);if(!buf)return BAD;
 FD list[32],chosen=BAD;int n=0;
 if(!GetAdaptersAddresses(AF_INET,0,NULL,buf,&size)){
 for(int pass=0;pass<2;pass++)for(IP_ADAPTER_ADDRESSES*i=buf;i&&n<32;i=i->Next){
 if(i->OperStatus!=IfOperStatusUp||i->IfType==IF_TYPE_SOFTWARE_LOOPBACK||((i->IfType==IF_TYPE_ETHERNET_CSMACD)!=(pass==0)))continue;
 for(IP_ADAPTER_UNICAST_ADDRESS *u=i->FirstUnicastAddress;u&&n<32;u=u->Next){
 if(u->Address.lpSockaddr->sa_family!=AF_INET)continue;
 uint32_t host=((struct sockaddr_in*)u->Address.lpSockaddr)->sin_addr.s_addr;
 int prefix=u->OnLinkPrefixLength;if(prefix<=0||prefix>=31||!lan(host))continue;
 FD s=socket(AF_INET,SOCK_DGRAM,0);if(s==BAD)continue;
 int one=1;setsockopt(s,SOL_SOCKET,SO_BROADCAST,(char*)&one,sizeof(one));
 struct sockaddr_in src=addr4(host);src.sin_port=0;
 struct sockaddr_in dest=addr4(host|htonl(UINT32_MAX>>prefix));
 if(bind(s,(void*)&src,sizeof(src))||sendto(s,FIND,strlen(FIND),0,(void*)&dest,sizeof(dest))<0){drop(s);continue;}
 list[n++]=s;
 }}}
 free(buf);
 ms end=now()+550;
 while(n&&now()<end&&!quit){
 fd_set f;FD_ZERO(&f);for(int i=0;i<n;i++)FD_SET(list[i],&f);
 struct timeval timeout={0,80000};if(select(0,&f,NULL,NULL,&timeout)<=0)continue;
 for(int i=0;i<n;i++)if(FD_ISSET(list[i],&f)){
 char tmp[48];struct sockaddr_in remote={0};int z=sizeof(remote);
 int k=recvfrom(list[i],tmp,sizeof tmp,0,(void*)&remote,&z);
 if(k==(int)strlen(HERE)&&!memcmp(tmp,HERE,k)){
 chosen=dial(remote.sin_addr.s_addr);if(chosen!=BAD)goto done;
 }
 }}
done:for(int i=0;i<n;i++)drop(list[i]);return chosen;
}
#define SLOT 8
static struct {
 HWAVEIN h;HANDLE event;WAVEHDR hdr[SLOT];int16_t pcm[SLOT][480];unsigned index,prepared;
} mic;
static int opened;
static void releaseMic(void){
 if(mic.h){
 waveInReset(mic.h);
 for(unsigned j=0;j<mic.prepared;j++)waveInUnprepareHeader(mic.h,&mic.hdr[j],sizeof(WAVEHDR));
 dmDevice(waveInClose(mic.h)==MMSYSERR_NOERROR?DM_CLOSED:DM_CLOSE_FAILED);}
 if(mic.event)CloseHandle(mic.event);SecureZeroMemory(&mic,sizeof mic);opened=0;
}
static int chooseMic(void){
 int id=-1,score=0;UINT n=waveInGetNumDevs();
 for(UINT i=0;i<n;i++){
 WAVEINCAPSW info={0};if(waveInGetDevCapsW(i,&info,sizeof(info)))continue;
 wchar_t *s=info.szPname;CharLowerBuffW(s,(DWORD)wcslen(s));
 if(wcsstr(s,L"todesk")||wcsstr(s,L"virtual")||wcsstr(s,L"stereo mix")||wcsstr(s,L"立体声混音")||wcsstr(s,L"线性输入")||wcsstr(s,L"line in")||wcsstr(s,L"cable output"))continue;
 int rank=1+2*(wcsstr(s,L"mic")||wcsstr(s,L"麦克风"))+(wcsstr(s,L"usb")!=NULL);
 if(rank>score){score=rank;id=(int)i;}
 }
 return id;
}
static int openMic(void){
 int id=chooseMic();if(id<0){dmDevice(DM_OPEN_FAILED);return 2;}
 WAVEFORMATEX fmt={WAVE_FORMAT_PCM,1,48000,96000,2,16,0};
 mic.event=CreateEventW(NULL,FALSE,FALSE,NULL);if(!mic.event){dmDevice(DM_OPEN_FAILED);return 3;}
 if(waveInOpen(&mic.h,(UINT)id,&fmt,(DWORD_PTR)mic.event,0,CALLBACK_EVENT))goto fail;
 dmDevice(id+1);
 for(int i=0;i<SLOT;i++){
 WAVEHDR *b=&mic.hdr[i];b->lpData=(char*)mic.pcm[i];b->dwBufferLength=960;
 if(waveInPrepareHeader(mic.h,b,sizeof *b))goto fail;
 mic.prepared++;if(waveInAddBuffer(mic.h,b,sizeof *b))goto fail;
 }
 if(waveInStart(mic.h))goto fail;
 opened=1;return 0;
fail: releaseMic();if(dmReadPin()!=DM_CLOSE_FAILED)dmDevice(DM_OPEN_FAILED);return 3;
}
static int readyPCM(void){return opened&&(mic.hdr[mic.index].dwFlags&WHDR_DONE);}
static int capture(unsigned char*dst,int canSkip){
 unsigned i=mic.index;
 WAVEHDR*b=&mic.hdr[i];if(b->dwBytesRecorded!=960)return -1;
 int skip=canSkip&&(mic.hdr[(i+2)%SLOT].dwFlags&WHDR_DONE);
 if(!skip)memcpy(dst,mic.pcm[i],960);
 b->dwBytesRecorded=0;mic.index=(i+1)%SLOT;
 if(waveInAddBuffer(mic.h,b,sizeof *b))return -1;
 return skip?0:1;
}
#include "gain.h"
#include "watch_capture.h"
#include "send_session.h"
static DWORD WINAPI worker(void*arg){
 int rc=configure(0);
 if(rc){dmMark(&dmRoute,DM_BAD_PAIR);status("配对文件不可用 (%d)",rc);return 1;}
 while(!quit){
 refresh=0;dmMark(&dmRoute,DM_FIND);status("双麦 1.3.2 · 寻找 Mac 1.3 · Mac 未传音");
 FD s=discover();
 if(s!=BAD){
 if(!handshake(s,0)){session(s);}
 dmMark(&dmRoute,DM_DOWN);releaseMic();mbedtls_ssl_free(&ssl);drop(s);
 status("双麦 1.3.2 · 已断开 · Mac 未传音");
 }
 for(int i=0;i<10&&!quit&&!refresh;i++)Sleep(100);
 }
 return 0;
}
static int boot(int mode){
 HKEY k;wchar_t cmd[MAX_PATH+4],stored[MAX_PATH+4]={0};DWORD len=sizeof stored;
 swprintf(cmd,MAX_PATH+4,L"\"%ls\"",path);
 if(RegOpenKeyExW(HKEY_CURRENT_USER,L"Software\\Microsoft\\Windows\\CurrentVersion\\Run",0,KEY_QUERY_VALUE|KEY_SET_VALUE,&k))return 0;
 if(mode==1)RegSetValueExW(k,L"ShuangMai",0,REG_SZ,(BYTE*)cmd,(DWORD)(wcslen(cmd)+1)*2);
 if(mode==0)RegDeleteValueW(k,L"ShuangMai");
 int on=RegQueryValueExW(k,L"ShuangMai",NULL,NULL,(BYTE*)stored,&len)==0&&!_wcsicmp(cmd,stored);
 RegCloseKey(k);return on;
}
static NOTIFYICONDATAW tray;
static UINT taskbar;
#include "tray_status.h"
static LRESULT CALLBACK proc(HWND h,UINT m,WPARAM w,LPARAM l){
 if(m==WM_APP+2||m==taskbar||(m==WM_TIMER&&w==51)){
  dmRefresh(m==taskbar);return 0;
 }
 if(m==WM_APP+1&&(l==WM_RBUTTONUP||l==WM_LBUTTONUP||l==WM_CONTEXTMENU)){
 HMENU menu=CreatePopupMenu();POINT pt;GetCursorPos(&pt);
 dmMenuHeader(menu);
 int val=InterlockedCompareExchange(&gainDb,0,0);
 AppendMenuW(menu,val==0?MF_CHECKED:0,6,L"Mac 原声");AppendMenuW(menu,val==6?MF_CHECKED:0,7,L"Mac 增强 +6 dB");
 AppendMenuW(menu,val==9?MF_CHECKED:0,8,L"Mac 增强 +9 dB");AppendMenuW(menu,val==12?MF_CHECKED:0,9,L"Mac 增强 +12 dB");
 AppendMenuW(menu,MF_SEPARATOR,0,NULL);
 AppendMenuW(menu,MF_STRING,1,L"手动填写 Mac IP（保存后点重新连接）");
 AppendMenuW(menu,MF_STRING,2,L"恢复自动发现");AppendMenuW(menu,MF_STRING,3,L"重新连接");
 AppendMenuW(menu,boot(-1)?MF_CHECKED:0,4,L"登录时自动启动");AppendMenuW(menu,0,5,L"退出双麦");
 SetForegroundWindow(h);int action=TrackPopupMenu(menu,TPM_RETURNCMD|TPM_RIGHTBUTTON,pt.x,pt.y,0,h,NULL);dmMenu=NULL;DestroyMenu(menu);
 if(action==20)dmDetail(h);
 if(action>=6&&action<=9){int levels[]={0,6,9,12};int g=levels[action-6];InterlockedExchange(&gainDb,g);
 FILE*f=fopen("gain13.txt","wb");if(f){fprintf(f,"%d",g);fclose(f);}}
 if(action==1){FILE*f=fopen("Mac-IP.txt","ab");if(f)fclose(f);wchar_t file[MAX_PATH];GetFullPathNameW(L"Mac-IP.txt",MAX_PATH,file,NULL);ShellExecuteW(NULL,L"open",file,NULL,NULL,SW_SHOW);}
 if(action==2){FILE*f=fopen("Mac-IP.txt","wb");if(f)fclose(f);refresh=1;}
 if(action==3)refresh=1;if(action==4)boot(!boot(-1));if(action==5)PostQuitMessage(0);
 return 0;
 }
 if(m==WM_CLOSE){PostQuitMessage(0);return 0;}
 return DefWindowProcW(h,m,w,l);
}
int WINAPI WinMain(HINSTANCE inst,HINSTANCE prev,LPSTR args,int show){
 GetModuleFileNameW(NULL,path,MAX_PATH);wchar_t dir[MAX_PATH];wcscpy(dir,path);
 *wcsrchr(dir,L'\\')=0;if(!SetCurrentDirectoryW(dir))return 1;
 if(!CreateMutexW(NULL,FALSE,L"Local\\ShuangMaiSenderV1")||GetLastError()==ERROR_ALREADY_EXISTS)return 0;
 InitializeCriticalSection(&tiplock);
 FILE*cfg=fopen("gain13.txt","rb");if(cfg){int g;if(fscanf(cfg,"%d",&g)==1&&(g==0||g==6||g==9||g==12))gainDb=g;fclose(cfg);}
 logo=(HICON)LoadImageW(inst,MAKEINTRESOURCEW(101),IMAGE_ICON,GetSystemMetrics(SM_CXSMICON),GetSystemMetrics(SM_CYSMICON),LR_SHARED);
 if(!logo)logo=LoadIconW(inst,MAKEINTRESOURCEW(101));
 if(!logo)return 3;
 WNDCLASSW wc={0};wc.hIcon=logo;wc.lpfnWndProc=proc;wc.hInstance=inst;wc.lpszClassName=L"DualMic13Window";
 RegisterClassW(&wc);taskbar=RegisterWindowMessageW(L"TaskbarCreated");
 wnd=CreateWindowExW(0,wc.lpszClassName,L"DualMic",0,0,0,0,0,NULL,NULL,inst,NULL);if(!wnd)return 1;
 tray.cbSize=sizeof tray;tray.hWnd=wnd;tray.uID=1;tray.uFlags=NIF_ICON|NIF_MESSAGE|NIF_TIP;tray.uCallbackMessage=WM_APP+1;
 SendMessageW(wnd,taskbar,0,0);
 SetTimer(wnd,51,200,NULL);
 HANDLE monitor=CreateThread(NULL,0,dmWatch,NULL,0,NULL);
 if(!monitor)dmMark(&dmOther,DM_UNKNOWN);
 HANDLE th=CreateThread(NULL,0,worker,NULL,0,NULL);if(!th)return 1;
 MSG msg;while(GetMessageW(&msg,NULL,0,0)>0){TranslateMessage(&msg);DispatchMessageW(&msg);}
 quit=1;KillTimer(wnd,51);WaitForSingleObject(th,1800);Shell_NotifyIconW(NIM_DELETE,&tray);
 if(monitor){WaitForSingleObject(monitor,500);CloseHandle(monitor);}return 0;
}
