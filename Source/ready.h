#include "delay.h"
#include <stddef.h>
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
 int (*finalizing)(void);
 int (*enter)(void);
 void (*leave)(int);
 void *(*importModule)(const char*);
 void *(*call)(void*,const char*,const char*,...);
 void (*drop)(void*);
 void (*clear)(void);
 void *(*error)(void);
 ptrdiff_t (*wide)(void*,WCHAR*,ptrdiff_t);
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
  py.wide=(__typeof__(py.wide))GetProcAddress(h,"PyUnicode_AsWideChar");
#undef API
  py.finalizing=(__typeof__(py.finalizing))GetProcAddress(h,"Py_IsFinalizing");
  if(!py.finalizing)py.finalizing=(__typeof__(py.finalizing))GetProcAddress(h,"_Py_IsFinalizing");
  if(!continued&&py.initialized()&&(!py.finalizing||!py.finalizing()))return TRUE;
 }
 return FALSE;
}
static BOOL isDocumentLaunch(void){
 static BOOL checked,document;
 if(checked)return document;
 int argc=0;
 LPWSTR *args=CommandLineToArgvW(GetCommandLineW(),&argc);
 if(!args)return FALSE;
 BOOL wasDocument=document;
 checked=TRUE;
 for(int i=1;i<argc;i++){
  if(args[i][0]==L'-'||args[i][0]==L'/'||!typeOf(args[i]))continue;
  document=TRUE;
  if(!rememberFile(args[i]))checked=FALSE;
 }
 LocalFree(args);
 if(document&&!wasDocument)record(L"Startup picker skipped for a document launch");
 return document;
}
static UINT_PTR trackingTimer;
static void CALLBACK trackTick(HWND unused,UINT msg,UINT_PTR id,DWORD tick){
 static WCHAR previous[MAX_PATH];
 if(id!=trackingTimer||busy)return;
 isDocumentLaunch();
 if(!hostReady()||!py.wide)return;

 /* Read the host's latest file action on its UI thread. ZBrush exposes
    the same filename for native open and save commands. */
 WCHAR path[MAX_PATH]={0};
 BOOL sampled=FALSE;
 int state=py.enter();
 if(!py.error()){
  void *commands=py.importModule("zbrush.commands");
  if(commands){
   void *name=py.call(commands,"get_last_used_filename",NULL);
   if(name){
    ptrdiff_t length=py.wide(name,path,MAX_PATH);
    if(length>=0){
     if(length>=MAX_PATH)path[0]=0;
     sampled=TRUE;
    }
    py.drop(name);
   }
   py.drop(commands);
  }
  if(py.error())py.clear();
 }
 py.leave(state);
 if(sampled&&_wcsicmp(previous,path)&&(!typeOf(path)||rememberFile(path)))wcscpy(previous,path);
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
 if(busy||!userAction(0))return 0;
 BOOL document=isDocumentLaunch();

 HMODULE keep;
 if(!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_PIN,(LPCWSTR)&launchTick,&keep)){record(L"Cannot retain timer module");return 0;}
 if(!trackingTimer)trackingTimer=SetTimer(NULL,0,150,trackTick);
 if(document||launchTimer||invoked)return 0;
 if(!pref(L"Startup",1)){record(L"Startup disabled in preferences");return 0;}

 requested=GetTickCount64();visibleSince=0;
 launchTimer=SetTimer(NULL,0,100,launchTick);
 record(launchTimer?L"Native startup timer armed":L"Timer unavailable");
 return 0;
}
