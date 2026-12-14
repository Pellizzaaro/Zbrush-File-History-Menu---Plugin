#define UNICODE
#define _UNICODE
#define COBJMACROS
#include <windows.h>
#include <dwmapi.h>
#include <stdio.h>
#include <shlobj.h>
#define TR(en,br) (en)
#include "theme.h"
#include "../Picker.h"
#include <commdlg.h>
#include <wchar.h>
#include <stdlib.h>
#include <string.h>
typedef struct { DWORD volume,hi,lo;FILETIME born; } Identity;
typedef struct { WCHAR path[MAX_PATH]; FILETIME stamp; } LegacyEntry;
typedef struct { WCHAR path[MAX_PATH]; FILETIME stamp; Identity id; } Entry;
static Entry items[64];
static int count,kind;
static FILETIME cutoff;
static HKEY key;
static char *output;
static HINSTANCE instance;
BOOL WINAPI DllMain(HINSTANCE h,DWORD reason,LPVOID reserved){
 if(reason==DLL_PROCESS_ATTACH)instance=h;
 return TRUE;
}
static int typeOf(const WCHAR *s){
 const WCHAR *ext=wcsrchr(s,L'.');
 return !ext?0:!_wcsicmp(ext,L".zpr")?1:!_wcsicmp(ext,L".ztl")?2:0;
}
#include "identity.h"
static int compare(const void*a,const void*b){
 return CompareFileTime(&((Entry*)b)->stamp,&((Entry*)a)->stamp);
}
static void add(WCHAR *path, FILETIME stamp){
 if(!typeOf(path)||wcslen(path)>=MAX_PATH||GetFileAttributes(path)==INVALID_FILE_ATTRIBUTES)return;
 int i=0;
 while(i<count&&_wcsicmp(items[i].path,path))i++;
 if(i<count&&CompareFileTime(&stamp,&items[i].stamp)<=0)return;
 if(i==count)count++;
 wcscpy(items[i].path,path);items[i].stamp=stamp;items[i].id=(Identity){0};
 qsort(items,count,sizeof(Entry),compare);
 if(count>60)count=60;
}
static void importRecent(void){
 WCHAR dir[MAX_PATH],pattern[540],file[540],target[MAX_PATH];
 if(FAILED(SHGetFolderPathW(NULL,CSIDL_RECENT,NULL,0,dir)))return;
 swprintf(pattern,540,L"%ls\\*.lnk",dir);
 WIN32_FIND_DATAW f;
 HANDLE h=FindFirstFileW(pattern,&f);
 if(h==INVALID_HANDLE_VALUE)return;
 FILETIME latest=cutoff;
 do{
  if(CompareFileTime(&f.ftLastWriteTime,&cutoff)<=0)continue;
  if(CompareFileTime(&f.ftLastWriteTime,&latest)>0)latest=f.ftLastWriteTime;
  IShellLinkW *link;
  if(FAILED(CoCreateInstance(&CLSID_ShellLink,NULL,CLSCTX_INPROC_SERVER,&IID_IShellLinkW,(void**)&link)))continue;
  IPersistFile *pf;
  if(SUCCEEDED(IShellLinkW_QueryInterface(link,&IID_IPersistFile,(void**)&pf))){
   swprintf(file,540,L"%ls\\%ls",dir,f.cFileName);
   if(SUCCEEDED(IPersistFile_Load(pf,file,STGM_READ))&&
      IShellLinkW_GetPath(link,target,MAX_PATH,NULL,SLGP_RAWPATH)==S_OK)
      add(target,f.ftLastWriteTime);
   IPersistFile_Release(pf);
  }
  IShellLinkW_Release(link);
 }while(FindNextFileW(h,&f));
 FindClose(h);cutoff=latest;
}
static int selected(HWND w){return ListView_GetNextItem(GetDlgItem(w,11),-1,LVNI_SELECTED);}
#include "panel.h"
static void details(HWND w){
 int i=selected(w);
 SetDlgItemText(w,12,i<0?L"Select a recent file or open another ZPR or ZTL.":items[i].path);
 for(int b=14;b<=15;b++)EnableWindow(GetDlgItem(w,b),i>=0);
 EnableWindow(GetDlgItem(w,IDOK),i>=0);
 KillTimer(w,9);
 if(bitmap){DeleteObject(bitmap);bitmap=NULL;}
 wcscpy(caption,i<0?L"Choose a project or tool":L"Loading preview...");
 InvalidateRect(GetDlgItem(w,16),NULL,FALSE);
 if(i>=0)SetTimer(w,9,120,NULL);
 InvalidateRect(w,NULL,FALSE);
}
#include "views.h"
static void choose(HWND w,WCHAR *path){
 DWORD attr=GetFileAttributes(path);
 if(!typeOf(path)||attr==INVALID_FILE_ATTRIBUTES||(attr&FILE_ATTRIBUTE_DIRECTORY)){
  MessageBox(w,L"File unavailable. Use Open another ZPR or ZTL to locate a ZPR or ZTL file.",L"File History",MB_ICONWARNING);return;
 }
 char buf[256];
 if(!WideCharToMultiByte(CP_UTF8,0,path,-1,buf,256,NULL,NULL)){
  MessageBox(w,L"Path exceeds the ZScript limit. Try a shorter path.",L"File History",MB_ICONWARNING);return;
 }
 strcpy(output,buf);kind=typeOf(path);
 FILETIME now;GetSystemTimeAsFileTime(&now);add(path,now);
 EndDialog(w,IDOK);
}
static void record(LPCWSTR state);
static BOOL openingAtStartup;
static INT_PTR CALLBACK dialog(HWND w,UINT msg,WPARAM wp,LPARAM lp){
 INT_PTR t=themed(w,msg,wp,lp,instance);if(t)return t;
 if(msg==WM_NOTIFY&&((NMHDR*)lp)->idFrom==11&&!updating){
  UINT c=((NMHDR*)lp)->code;
  if(c==LVN_ITEMCHANGED&&(((NMLISTVIEW*)lp)->uChanged&LVIF_STATE))details(w);
  if(c==NM_DBLCLK&&((NMITEMACTIVATE*)lp)->iItem>=0)SendMessage(w,WM_COMMAND,IDOK,0);
  return FALSE;
 }
 if(msg==WM_TIMER&&wp==44){nextThumb(w);return TRUE;}
 if(msg==WM_INITDIALOG){
  updating=FALSE;record(L"Dialog initialized");startupOn=lp!=0;
  CheckDlgButton(w,13,startupOn?BST_CHECKED:BST_UNCHECKED);
  DWORD corner=2;DwmSetWindowAttribute(w,33,&corner,sizeof corner);
  RECT r;GetWindowRect(w,&r);
  HWND parent=GetWindow(w,GW_OWNER);
  MONITORINFO mi={.cbSize=sizeof(mi)};
  if(GetMonitorInfo(MonitorFromWindow(parent,MONITOR_DEFAULTTONEAREST),&mi)){
   RECT area=mi.rcWork,c=area,pr;
   if(parent&&GetWindowRect(parent,&pr)&&!IntersectRect(&c,&pr,&area))c=area;
   int width=r.right-r.left,height=r.bottom-r.top;
   int x=max(area.left,min(area.right-width,(c.left+c.right-width)/2));
   int y=max(area.top,min(area.bottom-height,(c.top+c.bottom-height)/2));
   SetWindowPos(w,HWND_TOP,x,y,0,0,SWP_NOSIZE|SWP_SHOWWINDOW);
  }
  SetCursor(LoadCursor(NULL,IDC_ARROW));
  BringWindowToTop(w);
  SetForegroundWindow(w);
  LOGFONT f={0};GetObject((HFONT)SendMessage(w,WM_GETFONT,0,0),sizeof(f),&f);px=abs(f.lfHeight);if(px<10)px=14;
  createViews(w);SetTimer(w,33,1800,NULL);refresh(w,0);SetFocus(GetDlgItem(w,11));return FALSE;
 }
 if(msg==WM_DRAWITEM&&wp==16){drawItem((DRAWITEMSTRUCT*)lp);return TRUE;}
 if(msg==WM_TIMER&&wp==9){KillTimer(w,9);preview(w);return TRUE;}
 if(msg==WM_TIMER&&wp==33){
  int idx=selected(w);
  static unsigned sweep;
  BOOL changed=idx>=0&&idx<count&&resolve(items+idx);
  for(int n=0;n<3&&n<count;n++){int j=sweep++%count;
   if(j!=idx&&resolve(items+j))changed=TRUE;}
  if(changed)refresh(w,idx);
  return TRUE;}
 if(msg==WM_DESTROY){updating=TRUE;KillTimer(w,44);KillTimer(w,33);KillTimer(w,9);return FALSE;}
 if(msg==WM_CLOSE){EndDialog(w,IDCANCEL);return TRUE;}
 if(msg!=WM_COMMAND)return FALSE;
 int i=selected(w);
 if(i>=0&&i<count&&LOWORD(wp)!=IDCANCEL&&resolve(items+i))refresh(w,i);
 WCHAR path[MAX_PATH]={0};
 if(i>=0&&i<count)wcscpy(path,items[i].path);
 switch(LOWORD(wp)){
 case 17:case 18:viewMode(w,LOWORD(wp)==18);savePref(L"DetailsView",reportMode);break;
 case IDOK:if(i>=0)choose(w,path);break;
 case IDCANCEL:EndDialog(w,IDCANCEL);break;
 case 10:{
  path[0]=0;
  if(filePicker(w,path,0))choose(w,path);break;}
 case 13:{
  startupOn=IsDlgButtonChecked(w,13)==BST_CHECKED;DWORD on=startupOn;InvalidateRect(GetDlgItem(w,13),NULL,FALSE);
  RegSetValueEx(key,L"Startup",0,REG_DWORD,(BYTE*)&on,sizeof(on));break;}
 case 14:if(i>=0){count--;memmove(items+i,items+i+1,(count-i)*sizeof(Entry));refresh(w,i);}break;
 case 15:if(i>=0){
  WCHAR *p=wcsrchr(path,L'\\');
  if(!p)break;
  p[1]=0;
  if((INT_PTR)ShellExecute(w,L"open",path,NULL,NULL,SW_SHOWNORMAL)<=32)
   MessageBox(w,L"Folder unavailable.",L"File History",MB_ICONWARNING);
 }break;
 default:return FALSE;
 }
 return TRUE;
}
static void record(LPCWSTR state){
 WCHAR log[MAX_PATH];if(FAILED(SHGetFolderPath(NULL,CSIDL_LOCAL_APPDATA,NULL,0,log))||wcslen(log)>220)return;
 wcscat(log,L"\\FileHistory-status.txt");
 WIN32_FILE_ATTRIBUTE_DATA info;BOOL rotate=GetFileAttributesEx(log,GetFileExInfoStandard,&info)&&info.nFileSizeLow>65536;
 FILE *f=_wfopen(log,rotate?L"w":L"a");if(!f)return;
 SYSTEMTIME t;GetLocalTime(&t);
 fwprintf(f,L"File History v1.0 / %04d-%02d-%02d %02d:%02d:%02d / %ls\n",t.wYear,t.wMonth,t.wDay,t.wHour,t.wMinute,t.wSecond,state);fclose(f);
}
#include "ready.h"
static int panel(DWORD on){
 INITCOMMONCONTROLSEX cc={sizeof(cc),ICC_LISTVIEW_CLASSES};InitCommonControlsEx(&cc);
 HWND owner=findOwner();if(!owner)owner=GetActiveWindow();
 if(owner)owner=GetAncestor(owner,GA_ROOT);
 if(!owner||!IsWindowVisible(owner)||IsIconic(owner))owner=NULL;
 if(openingAtStartup&&owner){UpdateWindow(owner);DwmFlush();}
 WCHAR dllPath[1024];GetModuleFileName(instance,dllPath,1024);
 ACTCTX ac={.cbSize=sizeof(ac),.dwFlags=ACTCTX_FLAG_RESOURCE_NAME_VALID|ACTCTX_FLAG_HMODULE_VALID,.lpSource=dllPath,.lpResourceName=MAKEINTRESOURCE(2),.hModule=instance};
 HANDLE ctx=CreateActCtx(&ac);ULONG_PTR cookie=0;
 BOOL active=ctx!=INVALID_HANDLE_VALUE&&ActivateActCtx(ctx,&cookie);
 InitCommonControlsEx(&cc);INT_PTR status=DialogBoxParam(instance,MAKEINTRESOURCE(101),owner,dialog,on);
 if(bitmap)DeleteObject(bitmap);
 bitmap=NULL;
 if(active)DeactivateActCtx(0,cookie);
 if(ctx!=INVALID_HANDLE_VALUE)ReleaseActCtx(ctx);
 return status==-1?-1:0;
}
__declspec(dllexport) float ShowHistory(char *text,double startup,char *buf,int size,char *second,int len,char **data){
 if(busy)return 0;
 stopLaunch();invoked=TRUE;
 if(!buf||size<256)return -1;
 if(RegCreateKeyEx(HKEY_CURRENT_USER,L"Software\\RecentShelfZB",0,NULL,0,KEY_READ|KEY_WRITE,NULL,&key,NULL))return -1;
 DWORD on=1,n=sizeof(on);
 RegQueryValueEx(key,L"Startup",0,NULL,(BYTE*)&on,&n);
 if(startup&&!on){record(L"Startup disabled in preferences");RegCloseKey(key);return 0;}
 record(startup?L"Startup invoked":L"Manual invocation");busy=TRUE;output=buf;kind=0;count=0;cutoff=(FILETIME){0};
 n=sizeof(items);
 if(!RegQueryValueEx(key,L"TrackedHistory",0,NULL,(BYTE*)items,&n)){
  count=n/sizeof(Entry);if(count>60)count=60;
  for(int i=0;i<count;i++)items[i].path[MAX_PATH-1]=0;
 }
 else{
  LegacyEntry old[64];n=sizeof(old);
  if(!RegQueryValueEx(key,L"History",0,NULL,(BYTE*)old,&n)){
   for(unsigned i=0;i<n/sizeof(*old);i++){old[i].path[MAX_PATH-1]=0;if(typeOf(old[i].path)&&count<60){items[count]=(Entry){0};wcscpy(items[count].path,old[i].path);items[count++].stamp=old[i].stamp;}}
  }
 }
 reconcile();
 n=sizeof(cutoff);RegQueryValueEx(key,L"Imported",0,NULL,(BYTE*)&cutoff,&n);
 HRESULT hr=CoInitialize(NULL);importRecent();reconcile();
 openingAtStartup=startup!=0;
 INT_PTR result=panel(on);
 record(result==-1?L"Dialog creation failed":kind?L"File selected":L"Dialog dismissed");
 reconcile();RegSetValueEx(key,L"TrackedHistory",0,REG_BINARY,(BYTE*)items,count*sizeof(Entry));
 RegSetValueEx(key,L"Imported",0,REG_BINARY,(BYTE*)&cutoff,sizeof(cutoff));
 RegCloseKey(key);if(SUCCEEDED(hr))CoUninitialize();
 output=NULL;busy=FALSE;return result==-1?-1:(float)kind;
}

/* The startup timer runs after FileExecute returned, so it owns the path
   buffer. Use the host's commands only after the user selects a file. */
static void delayedPicker(HWND owner){
 char path[512]={0};
 float choice=ShowHistory(NULL,1,path,sizeof path,NULL,0,NULL);
 if(choice<=0)return;
 BOOL opened=FALSE;
 if(hostReady()){
  int state=py.enter();
  if(!py.error()){
   void *cmd=py.importModule("zbrush.commands");
   if(cmd){
    void *set=py.call(cmd,"set_next_filename","s",path);
    if(set){
     py.drop(set);
     void *action=py.call(cmd,"press","s",choice==1?"File:Open":"Tool:Load Tool");
     if(action){opened=TRUE;py.drop(action);}
    }
    py.drop(cmd);
   }
   if(py.error())py.clear();
  }
  py.leave(state);
 }
 record(opened?L"Startup file command dispatched":L"Host file command unavailable");
 if(!opened)MessageBox(owner,L"ZBrush could not open this file automatically. Choose it again under ZPlugin > File History > Recent Projects.",L"File History",MB_ICONWARNING);
}
