#include "delay.h"
static HWND mainWindow;
static ULONGLONG bestArea;
static BOOL CALLBACK findMain(HWND h,LPARAM unused){
 DWORD pid=0;GetWindowThreadProcessId(h,&pid);
 if(pid!=GetCurrentProcessId()||GetWindow(h,GW_OWNER)||!IsWindowVisible(h)||IsIconic(h))return TRUE;
 WCHAR titleText[256];GetWindowText(h,titleText,256);
 RECT r;if(!wcsstr(titleText,L"ZBrush")||wcsstr(titleText,L"Home Page")||wcsstr(titleText,L"Splash")||!GetClientRect(h,&r)||r.right<640||r.bottom<420)return TRUE;
 ULONGLONG area=(ULONGLONG)r.right*r.bottom;
 if(area>bestArea){bestArea=area;mainWindow=h;}return TRUE;
}
static HWND findOwner(void){mainWindow=NULL;bestArea=0;EnumWindows(findMain,0);return mainWindow;}
/* The timer runs on the thread which loaded the ZScript. We use only
   the host's initialized interpreter. Never start or stop an interpreter. */
typedef struct {
 int (*initialized)(void);
 int (*enter)(void);
 void (*leave)(int);
 void *(*importModule)(const char*);
 void *(*call)(void*,const char*,const char*,...);
 void (*drop)(void*);
 void (*clear)(void);
 void *(*error)(void);
} HostPython;
static HostPython py;
static BOOL hostReady(void){
 for(int i=14;i>=9;i--){
  WCHAR name[32];swprintf(name,32,L"python3%d.dll",i);
  HMODULE h=GetModuleHandleW(name);if(!h)continue;
#define API(field,symbol) py.field=(__typeof__(py.field))GetProcAddress(h,symbol);if(!py.field)continued=TRUE
  BOOL continued=FALSE;
  API(initialized,"Py_IsInitialized");API(enter,"PyGILState_Ensure");
  API(leave,"PyGILState_Release");API(importModule,"PyImport_ImportModule");
  API(call,"PyObject_CallMethod");API(drop,"Py_DecRef");
  API(clear,"PyErr_Clear");API(error,"PyErr_Occurred");
#undef API
  if(!continued&&py.initialized())return TRUE;
 }
 return FALSE;
}
static UINT_PTR launchTimer;
static ULONGLONG requested,visibleSince;
static HWND lastOwner;
static BOOL invoked;
static void delayedPicker(HWND owner);
static void stopLaunch(void){
 if(launchTimer){KillTimer(NULL,launchTimer);launchTimer=0;}
}
static void CALLBACK launchTick(HWND unused,UINT msg,UINT_PTR id,DWORD tick){
 if(!launchTimer||id!=launchTimer)return;
 ULONGLONG now=GetTickCount64();
 if(busy||now-requested>120000||!pref(L"Startup",1)){
  stopLaunch();record(L"Delayed startup cancelled or timed out");return;
 }
 HWND h=findOwner();
 if(!h||!IsWindowEnabled(h)||GetWindowThreadProcessId(h,NULL)!=GetCurrentThreadId()){
  visibleSince=0;return;
 }
 if(h!=lastOwner){lastOwner=h;visibleSince=0;record(L"Main window visible");}
 DWORD cloaked=0;
 DwmGetWindowAttribute(h,14,&cloaked,sizeof cloaked);
 if(!delayElapsed(requested,now,&visibleSince,!cloaked&&GetForegroundWindow()==h&&GetCapture()==NULL&&!IsIconic(h)))return;
 stopLaunch();
 UpdateWindow(h);DwmFlush();
 if(!invoked&&!busy&&IsWindow(h)&&IsWindowVisible(h)&&!IsIconic(h))delayedPicker(h);
}
__declspec(dllexport) float ScheduleHistory(char *text,double ignored,char *buf,int size,char *second,int len,char **data){
 if(!pref(L"Startup",1)){record(L"Startup disabled in preferences");return 0;}
 if(launchTimer||invoked||busy)return 0;

 HMODULE keep;
 if(!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_PIN,(LPCWSTR)&launchTick,&keep)){record(L"Cannot retain timer module");return 0;}
 requested=GetTickCount64();visibleSince=0;
 launchTimer=SetTimer(NULL,0,100,launchTick);
 record(launchTimer?L"Native startup timer armed":L"Timer unavailable");
 return 0;
}
