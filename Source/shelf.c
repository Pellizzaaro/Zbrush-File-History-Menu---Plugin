#define UNICODE
#define _UNICODE
#define COBJMACROS
#include <windows.h>
#include <dwmapi.h>
#include <stdio.h>
#include <shlobj.h>
#include "language.h"
#include "theme.h"
#include "../Picker.h"
#include <commdlg.h>
#include <wchar.h>
#include <stdlib.h>
#include <string.h>
typedef struct { DWORD volume,hi,lo;FILETIME born; } Identity;
typedef struct { WCHAR path[MAX_PATH]; FILETIME stamp; } LegacyEntry;
typedef struct { WCHAR path[MAX_PATH]; FILETIME stamp; Identity id; } Entry;
enum { GLOBAL_SEARCH_SCOPE=-2, MAX_VIEW_FILES=4096+64 };
static Entry items[MAX_VIEW_FILES],recent[64];
static BOOL searchView;
static int searchTotal;
static WCHAR searchReturnName[64],searchReturnRoot[MAX_PATH];
static int currentProject=-1,recentCount;
static int count,kind;
static FILETIME cutoff;
static char *output;
static int outputCapacity;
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
static BOOL add(Entry *items,int *length,LPCWSTR path,FILETIME stamp){
 if(!typeOf(path)||wcslen(path)>=MAX_PATH)return FALSE;
 DWORD attr=GetFileAttributes(path);
 if(attr==INVALID_FILE_ATTRIBUTES||(attr&FILE_ATTRIBUTE_DIRECTORY))return FALSE;
 int count=*length;
 int i=0;
 while(i<count&&_wcsicmp(items[i].path,path))i++;
 if(i<count&&CompareFileTime(&stamp,&items[i].stamp)<=0)return FALSE;
 if(i==count)count++;
 wcscpy(items[i].path,path);items[i].stamp=stamp;items[i].id=(Identity){0};
 identify(path,&items[i].id);
 qsort(items,count,sizeof(Entry),compare);
 *length=min(count,60);
 return TRUE;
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
      add(items,&count,target,f.ftLastWriteTime);
   IPersistFile_Release(pf);
  }
  IShellLinkW_Release(link);
 }while(FindNextFileW(h,&f));
 FindClose(h);cutoff=latest;
}
/* Serialize registry read/modify/write operations across ZBrush instances.
   The dialog works from a snapshot and never holds the lock while open. */
static HANDLE lockHistory(HKEY *key){
 HANDLE lock=CreateMutexW(NULL,FALSE,L"Local\\ZBrush.FileHistory.Registry");
 if(!lock)return NULL;
 DWORD status=WaitForSingleObject(lock,200);
 if(status==WAIT_OBJECT_0||status==WAIT_ABANDONED){
  if(!RegCreateKeyEx(HKEY_CURRENT_USER,PREFKEY,0,NULL,0,KEY_READ|KEY_WRITE,NULL,key,NULL))return lock;
  ReleaseMutex(lock);
 }
 CloseHandle(lock);
 return NULL;
}
static void unlockHistory(HANDLE lock,HKEY key){
 RegCloseKey(key);
 ReleaseMutex(lock);
 CloseHandle(lock);
}
static int readHistory(HKEY key,Entry *entries){
 DWORD n=sizeof(Entry)*64;
 int length=0;
 LONG status=RegGetValueW(key,NULL,L"TrackedHistory",RRF_RT_REG_BINARY,NULL,entries,&n);
 if(status==ERROR_SUCCESS){
  if(n%sizeof(Entry)||n>60*sizeof(Entry))return -1;
  length=min(n/sizeof(Entry),60);
  for(int i=0;i<length;i++){
   if(!wmemchr(entries[i].path,0,MAX_PATH)||!typeOf(entries[i].path))return -1;
  }
 }else{
  if(status!=ERROR_FILE_NOT_FOUND)return -1;
  LegacyEntry old[64];n=sizeof(old);
  status=RegGetValueW(key,NULL,L"History",RRF_RT_REG_BINARY,NULL,old,&n);
  if(status!=ERROR_FILE_NOT_FOUND){
   if(status||n%sizeof(*old))return -1;
   for(unsigned i=0;i<n/sizeof(*old)&&length<60;i++){
    old[i].path[MAX_PATH-1]=0;
    if(!typeOf(old[i].path))continue;
    entries[length]=(Entry){0};
    wcscpy(entries[length].path,old[i].path);
    entries[length++].stamp=old[i].stamp;
   }
  }
 }
 qsort(entries,length,sizeof(Entry),compare);
 return length;
}
static BOOL writeHistory(HKEY key,const Entry *entries,int length){
 return RegSetValueEx(key,L"TrackedHistory",0,REG_BINARY,(const BYTE*)entries,length*sizeof(*entries))==ERROR_SUCCESS;
}
static BOOL snapshotHistory(void){
 HKEY key;
 HANDLE lock=lockHistory(&key);
 if(!lock)return FALSE;
 count=readHistory(key,items);
 if(count<0){count=0;unlockHistory(lock,key);return FALSE;}
 reconcile(items,&count);
 cutoff=(FILETIME){0};
 DWORD n=sizeof(cutoff);
 RegGetValueW(key,NULL,L"Imported",RRF_RT_REG_BINARY,NULL,&cutoff,&n);
 importRecent();
 reconcile(items,&count);
 BOOL saved=writeHistory(key,items,count);
 if(saved) saved=RegSetValueEx(key,L"Imported",0,REG_BINARY,(BYTE*)&cutoff,sizeof(cutoff))==ERROR_SUCCESS;
 unlockHistory(lock,key);
 return saved;
}
static BOOL rememberFile(LPCWSTR path){
 WCHAR full[MAX_PATH];
 DWORD n=GetFullPathNameW(path,MAX_PATH,full,NULL);
 if(!n||n>=MAX_PATH||!typeOf(full))return TRUE;
 HKEY key;
 HANDLE lock=lockHistory(&key);
 if(!lock)return FALSE;
 Entry entries[64];
 int length=readHistory(key,entries);
 if(length<0){unlockHistory(lock,key);return FALSE;}
 FILETIME now;GetSystemTimeAsFileTime(&now);
 BOOL saved=!add(entries,&length,full,now)||writeHistory(key,entries,length);
 unlockHistory(lock,key);
 return saved;
}
static BOOL removeHistoryEntry(const Entry *entry){
 HKEY key;
 HANDLE lock=lockHistory(&key);
 if(!lock)return FALSE;
 Entry entries[64];
 int length=readHistory(key,entries);
 if(length<0){unlockHistory(lock,key);return FALSE;}
 int index=-1;
 for(int i=0;i<length;i++){
  if(!_wcsicmp(entries[i].path,entry->path)){
   if(CompareFileTime(&entries[i].stamp,&entry->stamp)>0){unlockHistory(lock,key);return FALSE;}
   index=i;break;
  }
  if(same(entries[i].id,entry->id)&&!CompareFileTime(&entries[i].stamp,&entry->stamp))index=i;
 }
 if(index>=0){
  length--;
  memmove(entries+index,entries+index+1,(length-index)*sizeof(Entry));
 }
 BOOL saved=index<0||writeHistory(key,entries,length);
 unlockHistory(lock,key);
 return saved;
}
static void persistRenames(void){
 HKEY key;
 HANDLE lock=lockHistory(&key);
 if(!lock)return;
 Entry entries[64];
 int length=readHistory(key,entries);
 if(length<0){unlockHistory(lock,key);return;}
 if(reconcile(entries,&length))writeHistory(key,entries,length);
 unlockHistory(lock,key);
}
static int selected(HWND w){return ListView_GetNextItem(GetDlgItem(w,11),-1,LVNI_SELECTED);}
static int dateFilter,displayCount,recentVisible;
static WCHAR previewRequest[MAX_PATH];
#include "panes.h"
#include "panel.h"
static BOOL hasCollectionFolder(void);
static void details(HWND w){
 int i=selected(w);
 LPCWSTR path=i>=0?items[i].path:L"";
 wcscpy(previewRequest,path);
 describeSelection(w,i);
 EnableWindow(GetDlgItem(w,61),hasCollectionFolder()||*folder);
 for(int b=14;b<=15;b++)EnableWindow(GetDlgItem(w,b),i>=0);
 EnableWindow(GetDlgItem(w,IDOK),i>=0);

 KillTimer(w,9);
 bitmap=i>=0?cachedPreview(path):NULL;
 wcscpy(caption,i<0?(searchView?TR(L"No matching files.",L"Nenhum arquivo encontrado."):currentProject>=0?TR(L"Use Add files to build this collection",L"Use Adicionar arquivos para preencher esta coleção"):!displayCount?TR(L"No files in this date range",L"Nenhum arquivo neste período"):TR(L"Choose a project or tool",L"Escolha um projeto ou uma ferramenta")):TR(L"Loading preview...",L"Carregando prévia..."));
 if(i>=0&&!bitmap)SetTimer(w,9,55,NULL);
 else InvalidateRect(GetDlgItem(w,16),NULL,FALSE);

}
#include "views.h"
static void record(LPCWSTR state);
#include "projects.h"
static BOOL hasCollectionFolder(void){
 return currentProject>=0&&*projects.roots[currentProject];
}
#include "split.h"
#include "drop.h"
#include "settings.h"
static LRESULT CALLBACK collectionKeys(HWND child,UINT msg,WPARAM wp,LPARAM lp,UINT_PTR id,DWORD_PTR data){
 if(msg==WM_NCDESTROY)RemoveWindowSubclass(child,collectionKeys,id);
 if(msg==WM_KEYDOWN&&wp==VK_F2){
  if(!(lp&(1L<<30)))SendMessage(GetParent(child),WM_COMMAND,34,0);
  return 0;
 }
 return DefSubclassProc(child,msg,wp,lp);
}
// Run after native text editing as a fallback if an EN_CHANGE notification
// is missed. The current query is compared before rebuilding the list.
enum { SEARCH_CHANGED=WM_APP+20 };
static void updateCollectionSearch(HWND w){
 if(!layoutReady)return;
 WCHAR raw[64]={0},next[64];
 GetDlgItemTextW(w,64,raw,64);
 trimQuery(next,raw);
 if(!wcscmp(query,next))return;
 if(!searchView&&*next){
  searchReturnName[0]=searchReturnRoot[0]=0;
  if(currentProject>=0){
   wcscpy(searchReturnName,projects.names[currentProject]);
   wcscpy(searchReturnRoot,projects.roots[currentProject]);
  }
 }
 int scope=GLOBAL_SEARCH_SCOPE;
 if(!*next){
  scope=currentProject;
  if(scope<0){
   scope=-1;
   for(int j=0;*searchReturnName&&j<projects.total;j++)
    if(!_wcsicmp(searchReturnName,projects.names[j])&&!_wcsicmp(searchReturnRoot,projects.roots[j])){scope=j;break;}
  }
 }
 wcscpy(query,next);
 resetMarks();
 selectProject(w,scope);
 SendDlgItemMessage(w,32,LB_SETTOPINDEX,0,0);
}
static LRESULT CALLBACK searchProc(HWND edit,UINT msg,WPARAM wp,LPARAM lp,UINT_PTR id,DWORD_PTR data){
 if(msg==WM_NCDESTROY){RemoveWindowSubclass(edit,searchProc,id);return DefSubclassProc(edit,msg,wp,lp);}
 LRESULT result=DefSubclassProc(edit,msg,wp,lp);
 switch(msg){
 case WM_CHAR:case WM_KEYDOWN:case WM_KEYUP:case WM_PASTE:case WM_CUT:case WM_CLEAR:
 case WM_UNDO:case EM_UNDO:case EM_REPLACESEL:case WM_SETTEXT:case WM_IME_COMPOSITION:
  PostMessageW(GetParent(edit),SEARCH_CHANGED,0,0);break;
 }
 return result;
}
static void choose(HWND w,WCHAR *path){
 DWORD attr=GetFileAttributes(path);
 if(!typeOf(path)||attr==INVALID_FILE_ATTRIBUTES||(attr&FILE_ATTRIBUTE_DIRECTORY)){
  MessageBox(w,TR(L"File unavailable. Use Open file to locate a ZPR or ZTL file.",L"Arquivo indisponível. Use Abrir arquivo para localizar um ZPR ou ZTL."),L"ZFileManager",MB_ICONWARNING);return;
 }
 char buf[MAX_PATH*4];
 int capacity=min(outputCapacity,(int)sizeof(buf));
 if(!WideCharToMultiByte(CP_UTF8,0,path,-1,buf,capacity,NULL,NULL)){
  WCHAR shortPath[MAX_PATH];
  DWORD n=GetShortPathNameW(path,shortPath,MAX_PATH);
  if(!n||n>=MAX_PATH||typeOf(shortPath)!=typeOf(path)||
     !WideCharToMultiByte(CP_UTF8,0,shortPath,-1,buf,capacity,NULL,NULL)){
  MessageBox(w,TR(L"Path exceeds the ZScript limit. Try a shorter path.",L"O caminho excede o limite do ZScript. Use um caminho mais curto."),L"ZFileManager",MB_ICONWARNING);return;
  }
 }
 strcpy(output,buf);kind=typeOf(path);
 if(!rememberFile(path))MessageBox(w,TR(L"Could not save this entry in Recent files.",L"Não foi possível salvar esta entrada em Arquivos recentes."),L"ZFileManager",MB_OK);
 EndDialog(w,IDOK);
}
static BOOL openingAtStartup;
static INT_PTR CALLBACK dialog(HWND w,UINT msg,WPARAM wp,LPARAM lp){
 if(msg==WM_GETMINMAXINFO&&minimumWindow.cx){
  MINMAXINFO *info=(MINMAXINFO*)lp;
  info->ptMinTrackSize.x=minimumWindow.cx;
  info->ptMinTrackSize.y=minimumWindow.cy;
  return TRUE;
 }
 static DWORD initialSize;
 if(msg==WM_ENTERSIZEMOVE&&layoutReady)initialSize=MAKELONG(windowWidth,windowHeight);
 if(msg==WM_EXITSIZEMOVE&&layoutReady&&!IsZoomed(w)&&!IsIconic(w)){
  DWORD size=MAKELONG(windowWidth,windowHeight);
  if(initialSize&&initialSize!=size)savePref(L"WindowClient",size);
  initialSize=0;
 }
 if(msg==WM_SIZE&&layoutReady&&wp!=SIZE_MINIMIZED){
  resizeClient(w);
  return TRUE;
 }
 if(msg==WM_ERASEBKGND){
  paintMainBackground(w,(HDC)wp);
  return TRUE;
 }
 if(msg==WM_DROPFILES){
  if(IsWindowEnabled(w))addDroppedFiles(w,(HDROP)wp);
  else DragFinish((HDROP)wp);
  return TRUE;
 }
 if(dragProject(w,msg,wp))return TRUE;
 if(paneInput(w,msg,lp))return TRUE;
 if(msg==WM_MEASUREITEM&&wp==32){
  ((MEASUREITEMSTRUCT*)lp)->itemHeight=32;
  return TRUE;
 }

 if(msg==WM_NOTIFY&&((NMHDR*)lp)->idFrom==11&&((NMHDR*)lp)->code==NM_CUSTOMDRAW&&!updating){
  SetWindowLongPtr(w,DWLP_MSGRESULT,drawGrid((NMLVCUSTOMDRAW*)lp));
  return TRUE;
 }
 INT_PTR t=themed(w,msg,wp,lp,instance);if(t)return t;
 if(msg==WM_NOTIFY&&((NMHDR*)lp)->idFrom==11&&!updating){
  UINT c=((NMHDR*)lp)->code;
  if(c==LVN_BEGINDRAG&&editing){
   dragging=((NMLISTVIEW*)lp)->iItem;
   if(dragging>=0)SetCapture(w);
   return TRUE;
  }
  if(c==LVN_ITEMCHANGED){
   NMLISTVIEW *change=(NMLISTVIEW*)lp;
   if((change->uChanged&LVIF_STATE)&&((change->uOldState^change->uNewState)&LVIS_SELECTED))
    PostMessage(w,WM_APP+19,0,0);
  }
  if(c==NM_DBLCLK&&((NMITEMACTIVATE*)lp)->iItem>=0)SendMessage(w,WM_COMMAND,IDOK,0);
  return FALSE;
 }
 if(msg==WM_TIMER&&wp==44){if(!updating&&dragging<0)nextThumb(w);return TRUE;}
 if(msg==WM_INITDIALOG){
  portuguese=pref(L"InterfaceLanguage",0)==1;
  query[0]=0;searchView=FALSE;searchTotal=0;searchReturnName[0]=searchReturnRoot[0]=0;
  SendDlgItemMessage(w,64,EM_SETLIMITTEXT,63,0);
  translateMain(w);
  updating=FALSE;previewRequest[0]=0;record(L"Dialog initialized");startupOn=lp!=0;
  CheckDlgButton(w,13,startupOn?BST_CHECKED:BST_UNCHECKED);
  DWORD corner=2;DwmSetWindowAttribute(w,33,&corner,sizeof corner);
  RECT r;GetWindowRect(w,&r);
  minimumWindow=(SIZE){r.right-r.left,r.bottom-r.top};
  HWND parent=GetWindow(w,GW_OWNER);
  MONITORINFO mi={.cbSize=sizeof(mi)};
  if(GetMonitorInfo(MonitorFromWindow(parent,MONITOR_DEFAULTTONEAREST),&mi)){
   RECT area=mi.rcWork,c=area,pr;
   if(parent&&GetWindowRect(parent,&pr)&&!IntersectRect(&c,&pr,&area))c=area;
   int width=r.right-r.left,height=r.bottom-r.top;
   DWORD dims=pref(L"WindowClient",MAKELONG(790,310));
   RECT desired={0,0,LOWORD(dims),HIWORD(dims)},client;
   GetClientRect(w,&client);
   MapDialogRect(w,&desired);
   width=max(width,min(area.right-area.left,width+desired.right-client.right));
   height=max(height,min(area.bottom-area.top,height+desired.bottom-client.bottom));
   int x=max(area.left,min(area.right-width,(c.left+c.right-width)/2));
   int y=max(area.top,min(area.bottom-height,(c.top+c.bottom-height)/2));
   SetWindowPos(w,HWND_TOP,x,y,width,height,SWP_NOACTIVATE);
  }
  SetCursor(LoadCursor(NULL,IDC_ARROW));
  BringWindowToTop(w);
  SetForegroundWindow(w);
  LOGFONT f={0};GetObject((HFONT)SendMessage(w,WM_GETFONT,0,0),sizeof(f),&f);px=abs(f.lfHeight);if(px<10)px=14;
  f.lfWeight=FW_SEMIBOLD;f.lfHeight=-px*5/4;heading=CreateFontIndirectW(&f);
  editing=FALSE;currentProject=dragging=dropTarget=-1;
  recentCount=count;
  memcpy(recent,items,count*sizeof(Entry));
  resetMarks();
  memset(folded,0,sizeof(folded));
  DWORD old=pref(L"PaneWidths",MAKELONG(148,452));
  DWORD panes=pref(L"PaneSides",MAKELONG(LOWORD(old),670-HIWORD(old)));
  preferredLeft=LOWORD(panes);
  preferredPreview=HIWORD(panes);
  resizeClient(w);
  for(HWND child=GetWindow(w,GW_CHILD);child;child=GetWindow(child,GW_HWNDNEXT))
   SetWindowSubclass(child,collectionKeys,78,0);
  SetWindowSubclass(GetDlgItem(w,32),markProc,12,0);
  SetWindowSubclass(GetDlgItem(w,64),searchProc,20,0);
  if(readProjects(w))pruneFolders(w,&currentProject);
  SendDlgItemMessage(w,32,LB_SETITEMHEIGHT,0,px*3+2*max(2,px/4));
  initDates(w);
  DWORD sort=pref(L"FileSort",0);sortChoice=sort<2*ARRAYSIZE(sortLabels)?(int)sort:0;
  sidebar(w);
  DragAcceptFiles(w,TRUE);
  createViews(w);layoutReady=TRUE;ShowWindow(w,SW_SHOW);SetTimer(w,33,1800,NULL);refresh(w,0);SetFocus(GetDlgItem(w,11));return FALSE;
 }
 if(msg==WM_DRAWITEM){
  if(wp==32)drawProject((DRAWITEMSTRUCT*)lp);
  else drawPanel(w,(DRAWITEMSTRUCT*)lp);
  return TRUE;
 }
 if(msg==WM_TIMER&&wp==9){KillTimer(w,9);if(selected(w)>=0)preview(w);return TRUE;}
 if(msg==WM_TIMER&&wp==33){
  if(updating||dragging>=0||splitDrag||!IsWindowEnabled(w))return TRUE;
  int idx=selected(w);
  static unsigned sweep;
  static ULONGLONG lastCheck;
  ULONGLONG now=GetTickCount64();
  if(!editing&&!datePopup&&GetForegroundWindow()==w&&now-lastCheck>=15000){
   lastCheck=now;
   int next=currentProject;
   if(pruneFolders(w,&next)){selectProject(w,next);return TRUE;}
  }
  BOOL changed=idx>=0&&idx<count&&resolve(items+idx);
  for(int n=0;n<3&&n<count;n++){int j=sweep++%count;
   if(j!=idx&&resolve(items+j))changed=TRUE;}
  if(changed&&searchView){
   syncProjectPaths();
   reconcile(recent,&recentCount);
   selectProject(w,currentProject);
  }else{
   if(changed&&currentProject>=0)syncProjectPaths();
   if(changed||filteredCount()!=displayCount)refresh(w,idx>=0?idx:0);
  }
  return TRUE;}
 if(msg==WM_DESTROY){layoutReady=FALSE;minimumWindow.cx=0;DragAcceptFiles(w,FALSE);if(heading)DeleteObject(heading);heading=NULL;updating=TRUE;KillTimer(w,44);KillTimer(w,33);KillTimer(w,9);return FALSE;}
 if(msg==SEARCH_CHANGED){updateCollectionSearch(w);return TRUE;}
 if(msg==WM_APP+19){
  if(wcscmp(previewRequest,selected(w)>=0?items[selected(w)].path:L""))details(w);
  return TRUE;
 }
 if(msg==DATE_CHOSEN){
  if(lp){
   if(wp<ARRAYSIZE(sortLabels)){
    sortChoice=chooseSort(sortChoice,(int)wp);savePref(L"FileSort",sortChoice);
    refresh(w,-1-max(0,selected(w)));
   }
   return TRUE;
  }
  if(wp<ARRAYSIZE(dates)&&dateFilter!=(int)wp){
   dateFilter=(int)wp;
   savePref(L"HistoryDays",dates[dateFilter].days);
   dateLabel(w);
   refresh(w,max(0,selected(w)));
  }
  return TRUE;
 }
 if(msg==WM_CLOSE){EndDialog(w,IDCANCEL);return TRUE;}
 if(msg!=WM_COMMAND)return FALSE;
 if(GetFocus()==GetDlgItem(w,64)){
  if(LOWORD(wp)==IDOK){SetFocus(GetDlgItem(w,32));return TRUE;}
  if(LOWORD(wp)==IDCANCEL&&!lp&&GetWindowTextLengthW(GetDlgItem(w,64))){SetDlgItemTextW(w,64,L"");updateCollectionSearch(w);return TRUE;}
 }
 int i=selected(w);
 switch(LOWORD(wp)){
 case 64:
  if(HIWORD(wp)==EN_CHANGE)updateCollectionSearch(w);
  return TRUE;
 case 49:showSettings(w);return TRUE;
 case 65:
  if(editing){selectVisible();deletionLabel(w);InvalidateRect(GetDlgItem(w,32),NULL,FALSE);}
  return TRUE;
 case 66:
  if(!editing)return TRUE;
  // Fall through to leave selection mode.
 case 31:
  SetFocus(GetDlgItem(w,32));
  resetMarks();
  editing=!editing;
  sidebar(w);
  return TRUE;
 case 32:
  if(HIWORD(wp)==LBN_SELCHANGE){
   int row=SendDlgItemMessage(w,32,LB_GETCURSEL,0,0);
   if(row>=0&&row<=visibleRows&&rowIndex[row]!=currentProject){
    refreshCollection(w,rowIndex[row],FALSE);
   }
  }
  return TRUE;
 case 33:editName(w,FALSE);return TRUE;
 case 34:
  if(markCount>1)return TRUE;
  if(markCount==1)for(int j=0;j<projects.total;j++)if(marked[j]){
   if(currentProject!=j)selectProject(w,j);
   break;
  }
  if(currentProject>=0&&indexRow[currentProject])editName(w,TRUE);
  return TRUE;
 case 35:deleteCollections(w);return TRUE;
 case 61:{
  if(currentProject<0)return TRUE;
  LPCWSTR location=hasCollectionFolder()?projects.roots[currentProject]:folder;
  if(*location&&(INT_PTR)ShellExecute(w,L"open",location,NULL,NULL,SW_SHOWNORMAL)<=32)
   MessageBox(w,TR(L"Folder unavailable.",L"Pasta indisponível."),L"ZFileManager",MB_ICONWARNING);
  return TRUE;
 }
 case 59:
  if(currentProject>=0)refreshCollection(w,currentProject,TRUE);
  return TRUE;
 case 36:if(currentProject>=0)addFiles(w);return TRUE;
 }
 if(LOWORD(wp)==20||LOWORD(wp)==67){showDates(w,LOWORD(wp)==67);return TRUE;}
 if(LOWORD(wp)==14){
  if(i<0||i>=displayCount)return TRUE;
  Entry entry=items[i];
  int owner=(searchView||currentProject>=0)?fileOwners[i]:-1;
  if(owner>=projects.total)return TRUE;
  WCHAR prompt[512];
  if(owner>=0)swprintf(prompt,512,TR(L"Remove from collection \"%ls\"?\n\n%ls",L"Remover da coleção \"%ls\"?\n\n%ls"),projects.names[owner],entry.path);
  else swprintf(prompt,512,TR(L"Remove from Recent files?\n\n%ls",L"Remover dos arquivos recentes?\n\n%ls"),entry.path);
  KillTimer(w,33);
  int answer=MessageBox(w,prompt,owner>=0?TR(L"Remove from collection",L"Remover da coleção"):TR(L"Remove from ZFileManager",L"Remover do ZFileManager"),MB_YESNO|MB_DEFBUTTON2);
  if(answer==IDYES){
   if(owner>=0)unlinkProject(w,&entry,owner);
   else if(removeHistoryEntry(&entry)){
    if(searchView){
     for(int j=0;j<recentCount;j++)if(!_wcsicmp(recent[j].path,entry.path)||same(recent[j].id,entry.id)){
      recentCount--;memmove(recent+j,recent+j+1,(recentCount-j)*sizeof(Entry));break;
     }
     selectProject(w,currentProject);
    }else{
     count--;
     memmove(items+i,items+i+1,(count-i)*sizeof(Entry));
     refresh(w,i);
    }
   }else MessageBox(w,TR(L"Could not update ZFileManager. Please try again.",L"Não foi possível atualizar o ZFileManager. Tente novamente."),L"ZFileManager",MB_OK);
  }
  SetTimer(w,33,1800,NULL);
  return TRUE;
 }
 WCHAR path[MAX_PATH]={0};
 if(i>=0&&i<count){
  BOOL moved=LOWORD(wp)!=IDCANCEL&&resolve(items+i);
  wcscpy(path,items[i].path);
  if(moved){
   if(searchView){
    syncProjectPaths();reconcile(recent,&recentCount);
    selectProject(w,currentProject);
   }else{
    if(currentProject>=0)syncProjectPaths();
    refresh(w,-1-i);
   }
  }
 }
 switch(LOWORD(wp)){
 case 17:case 18:viewMode(w,LOWORD(wp)==18);savePref(L"DetailsView",reportMode);break;
 case IDOK:if(i>=0)choose(w,path);break;
 case IDCANCEL:
  if(editing&&!lp){SendMessage(w,WM_COMMAND,66,0);return TRUE;}
  EndDialog(w,IDCANCEL);break;
 case 10:{
  path[0]=0;
  if(filePicker(w,path,0))choose(w,path);break;}
 case 13:{
  startupOn=IsDlgButtonChecked(w,13)==BST_CHECKED;InvalidateRect(GetDlgItem(w,13),NULL,FALSE);
  savePref(L"Startup",startupOn);break;}
 case 15:if(i>=0){
  WCHAR *p=wcsrchr(path,L'\\');
  if(!p)break;
  p[1]=0;
  if((INT_PTR)ShellExecute(w,L"open",path,NULL,NULL,SW_SHOWNORMAL)<=32)
   MessageBox(w,TR(L"Folder unavailable.",L"Pasta indisponível."),L"ZFileManager",MB_ICONWARNING);
 }break;
 default:return FALSE;
 }
 return TRUE;
}
static void record(LPCWSTR state){
 WCHAR log[MAX_PATH];if(FAILED(SHGetFolderPath(NULL,CSIDL_LOCAL_APPDATA,NULL,0,log))||wcslen(log)>220)return;
 wcscat(log,L"\\ZFileManager-status.txt");
 WIN32_FILE_ATTRIBUTE_DATA info;BOOL rotate=GetFileAttributesEx(log,GetFileExInfoStandard,&info)&&info.nFileSizeLow>65536;
 FILE *f=_wfopen(log,rotate?L"w":L"a");if(!f)return;
 SYSTEMTIME t;GetLocalTime(&t);
 fwprintf(f,L"ZFileManager v1.2 / %04d-%02d-%02d %02d:%02d:%02d / %ls\n",t.wYear,t.wMonth,t.wDay,t.wHour,t.wMinute,t.wSecond,state);fclose(f);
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
 InitCommonControlsEx(&cc);
 INT_PTR status;
 do{
  status=DialogBoxParam(instance,MAKEINTRESOURCE(101),owner,dialog,on);
  clearPreviews();
  if(status==99){
   on=pref(L"Startup",1);
   if(!snapshotHistory()){status=-1;break;}
  }
 }while(status==99);
 if(active)DeactivateActCtx(0,cookie);
 if(ctx!=INVALID_HANDLE_VALUE)ReleaseActCtx(ctx);
 return status==-1?-1:0;
}
__declspec(dllexport) float ShowHistory(char *text,double startup,char *buf,int size,char *second,int len,char **data){
 if(busy)return 0;
 stopLaunch();invoked=TRUE;
 if(!buf||size<256||!userAction(0))return -1;
 DWORD on=pref(L"Startup",1);
 if(startup&&(!on||isDocumentLaunch()))return 0;
 record(startup?L"Startup invoked":L"Manual invocation");busy=TRUE;output=buf;outputCapacity=size;kind=0;
 HRESULT hr=CoInitialize(NULL);
 if(!snapshotHistory()){
  record(L"Could not safely load history");
  if(SUCCEEDED(hr))CoUninitialize();
  output=NULL;busy=FALSE;return -1;
 }
 openingAtStartup=startup!=0;
 INT_PTR result=panel(on);
 record(result==-1?L"Dialog creation failed":kind?L"File selected":L"Dialog dismissed");
 persistRenames();
 if(SUCCEEDED(hr))CoUninitialize();
 output=NULL;busy=FALSE;return result==-1?-1:(float)kind;
}

/* The startup timer runs after FileExecute returned, so it owns the path
   buffer. Use the host's commands only after the user selects a file. */
static void delayedPicker(HWND owner){
 char path[MAX_PATH*4]={0};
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
 if(!opened)MessageBox(owner,TR(L"ZBrush could not open this file automatically. Choose it again under ZPlugin > ZFileManager > Recent Projects.",L"O ZBrush não conseguiu abrir este arquivo automaticamente. Selecione-o novamente em ZPlugin > ZFileManager > Recent Projects."),L"ZFileManager",MB_ICONWARNING);
}
