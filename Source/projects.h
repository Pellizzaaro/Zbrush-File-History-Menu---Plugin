#include <wctype.h>
typedef struct { int project; Entry file; } Membership;
typedef struct { int project; Identity id; } Exclusion;
typedef struct { DWORD revision; int total,used; WCHAR names[128][64]; Membership links[4096]; } LegacyProjects;
typedef struct {
 DWORD revision;
 int total,used;
 WCHAR names[128][64];
 WCHAR roots[128][MAX_PATH];
 int hiddenCount;
 Exclusion hidden[4096];
 BYTE recursive[128];
 struct {BYTE group; WCHAR path[MAX_PATH];} excludedFolders[256];
 // Zero uses the folder hierarchy. One forces a top-level row.
 BYTE parent[128],order[128];
 Membership links[4096];
} Projects;
typedef struct {
 DWORD revision;
 int total,used;
 WCHAR names[128][64];
 WCHAR roots[128][MAX_PATH];
 int hiddenCount;
 Exclusion hidden[4096];
 Membership links[4096];
} ProjectsV2;
static Projects projects;
static BOOL editing;
static int dragging=-1,dropTarget=-1;
static WCHAR proposed[64];
static int renameIndex;

static BOOL loadProjects(HKEY key,Projects *data){
 memset(data,0,sizeof(*data));
 DWORD size=sizeof(*data);
 LONG status=RegGetValueW(key,NULL,L"ProjectsV5",RRF_RT_REG_BINARY,NULL,data,&size);
 if(status==ERROR_FILE_NOT_FOUND){
  size=sizeof(*data);
  status=RegGetValueW(key,NULL,L"ProjectsV4",RRF_RT_REG_BINARY,NULL,data,&size);
  if(status!=ERROR_FILE_NOT_FOUND){
   size_t start=offsetof(Projects,parent);
   if(status||size<start||data->used<0||data->used>4096||
      size!=start+data->used*sizeof(Membership))return FALSE;
   memmove(data->links,(BYTE*)data+start,data->used*sizeof(Membership));
   memset(data->parent,0,offsetof(Projects,links)-start);
   size=offsetof(Projects,links)+data->used*sizeof(Membership);
  }
 }
 if(status==ERROR_FILE_NOT_FOUND){
  size=sizeof(*data);
  status=RegGetValueW(key,NULL,L"ProjectsV3",RRF_RT_REG_BINARY,NULL,data,&size);
  if(status!=ERROR_FILE_NOT_FOUND){
   size_t start=offsetof(Projects,excludedFolders);
   if(status||size<start||data->used<0||data->used>4096||
      size!=start+data->used*sizeof(Membership))return FALSE;
   memmove(data->links,(BYTE*)data+start,data->used*sizeof(Membership));
   memset(data->excludedFolders,0,offsetof(Projects,links)-start);
   size=offsetof(Projects,links)+data->used*sizeof(Membership);
  }
 }
 if(status==ERROR_FILE_NOT_FOUND){
  size=sizeof(ProjectsV2);
  status=RegGetValueW(key,NULL,L"ProjectsV2",RRF_RT_REG_BINARY,NULL,data,&size);
  if(status!=ERROR_FILE_NOT_FOUND){
   if(status||size<offsetof(ProjectsV2,links)||data->used<0||data->used>4096||
      size!=offsetof(ProjectsV2,links)+data->used*sizeof(Membership))return FALSE;
   memmove(data->links,(BYTE*)data+offsetof(ProjectsV2,links),data->used*sizeof(Membership));
   memset(data->recursive,0,offsetof(Projects,links)-offsetof(Projects,recursive));
   size=offsetof(Projects,links)+data->used*sizeof(Membership);
  }
 }
 if(status==ERROR_FILE_NOT_FOUND){
  size=sizeof(LegacyProjects);
  status=RegGetValueW(key,NULL,L"ProjectsV1",RRF_RT_REG_BINARY,NULL,data,&size);
  if(status==ERROR_FILE_NOT_FOUND)return TRUE;
  if(status||size<offsetof(LegacyProjects,links)||data->used<0||data->used>4096||
     size!=offsetof(LegacyProjects,links)+data->used*sizeof(Membership))return FALSE;
  memmove(data->links,(BYTE*)data+offsetof(LegacyProjects,links),data->used*sizeof(Membership));
  memset(data->roots,0,offsetof(Projects,links)-offsetof(Projects,roots));
  size=offsetof(Projects,links)+data->used*sizeof(Membership);
 }
 if(data->hiddenCount<0||data->hiddenCount>4096)return FALSE;
 for(int i=0;i<128;i++)data->roots[i][MAX_PATH-1]=0;
 if(status||size<offsetof(Projects,links)||data->total<0||data->total>128||
    data->used<0||data->used>4096||size!=offsetof(Projects,links)+data->used*sizeof(Membership))return FALSE;
 for(int i=0;i<256;i++)data->excludedFolders[i].path[MAX_PATH-1]=0;
 for(int i=0;i<data->total;i++)data->names[i][63]=0;
 // Earlier versions identified split imports only by their path ancestry.
 BOOL used[256]={0};
 for(int i=0;i<data->total;i++)used[data->recursive[i]]=TRUE;
 for(int i=0;i<data->total;i++){
  if(!*data->roots[i]||data->recursive[i])continue;
  int root=i;
  for(int j=0;j<data->total;j++){
   if(data->recursive[j]||!*data->roots[j])continue;
   size_t n=wcslen(data->roots[j]);
   if(n<wcslen(data->roots[root])&&!_wcsnicmp(data->roots[j],data->roots[i],n)&&
      (data->roots[j][n-1]==L'\\'||data->roots[i][n]==L'\\'))root=j;
  }
  int group=2;
  while(group<130&&used[group])group++;
  if(group>=130)return FALSE;
  used[group]=TRUE;
  size_t n=wcslen(data->roots[root]);
  for(int j=0;j<data->total;j++){
   if(data->recursive[j]||_wcsnicmp(data->roots[root],data->roots[j],n))continue;
   if(j==root||(wcslen(data->roots[j])>n&&(data->roots[root][n-1]==L'\\'||data->roots[j][n]==L'\\')))
    data->recursive[j]=group;
  }
 }
 for(int i=0;i<data->used;i++){
  Membership *link=&data->links[i];
  link->file.path[MAX_PATH-1]=0;
  if(link->project<0||link->project>=data->total||!typeOf(link->file.path))return FALSE;
 }
 return TRUE;
}
#include "tree.h"
#include "foldState.h"
static BOOL readProjects(HWND w){
 HKEY key;
 HANDLE lock=lockHistory(&key);
 BOOL ok=lock&&loadProjects(key,&projects);
 if(ok)restoreFolds(key);
 if(lock)unlockHistory(lock,key);
 if(!ok){
  memset(&projects,0,sizeof(projects));
  MessageBox(w,TR(L"Could not read saved collections. Reopen ZFileManager to try again.",L"Não foi possível ler as coleções salvas. Reabra o ZFileManager para tentar novamente."),PROJECT_TITLE,MB_OK);
 }
 return ok;
}
static LPCWSTR topCollectionLabel(void){return *query?TR(L"Search results",L"Resultados da busca"):RECENT_FILES;}
static void sidebar(HWND w){
 orderCollections();
 if(!*query&&currentProject>=0&&!indexRow[currentProject]){
  for(int j=parentIndex[currentProject];j>=0;j=parentIndex[j])folded[j]=FALSE;
  orderCollections();
 }
 saveChangedFolds();
 int activeRow=currentProject<0?0:(indexRow[currentProject]?indexRow[currentProject]:-1);
 HWND list=GetDlgItem(w,32);
 RECT inner={12,40,leftEnd,windowHeight-(editing?101:77)};
 MapDialogRect(w,&inner);
 MoveWindow(list,inner.left,inner.top,inner.right-inner.left,inner.bottom-inner.top,TRUE);
 BOOL rebuild=SendMessage(list,LB_GETCOUNT,0,0)!=visibleRows+1;
 if(!rebuild){
  WCHAR first[64];
  SendMessage(list,LB_GETTEXT,0,(LPARAM)first);
  rebuild=wcscmp(first,topCollectionLabel())!=0;
 }
 for(int i=0;!rebuild&&i<visibleRows;i++){
  WCHAR name[64];
  SendMessage(list,LB_GETTEXT,i+1,(LPARAM)name);
  rebuild=wcscmp(name,projects.names[rowIndex[i+1]])!=0;
 }
 if(rebuild){
  SendMessage(list,WM_SETREDRAW,FALSE,0);
  SendMessage(list,LB_RESETCONTENT,0,0);
  SendMessage(list,LB_ADDSTRING,0,(LPARAM)topCollectionLabel());
  for(int i=0;i<visibleRows;i++)SendMessage(list,LB_ADDSTRING,0,(LPARAM)projects.names[rowIndex[i+1]]);
  SendMessage(list,LB_SETCURSEL,activeRow,0);
  SendMessage(list,WM_SETREDRAW,TRUE,0);
  InvalidateRect(list,NULL,FALSE);
 }else if(SendMessage(list,LB_GETCURSEL,0,0)!=activeRow)
  SendMessage(list,LB_SETCURSEL,activeRow,0);
 for(int i=0;i<2;i++){
  ShowWindow(GetDlgItem(w,65+i),editing?SW_SHOW:SW_HIDE);
  ShowWindow(GetDlgItem(w,31+2*i),editing?SW_HIDE:SW_SHOW);
 }
 HWND edit=GetDlgItem(w,31);
 if(editing)SetPropW(edit,L"SelectedView",(HANDLE)1);
 else RemovePropW(edit,L"SelectedView");
 SetWindowTextW(edit,editing?TR(L"Done",L"Concluir"):TR(L"Edit",L"Editar"));
 InvalidateRect(edit,NULL,FALSE);
 for(int id=34;id<=35;id++){
  ShowWindow(GetDlgItem(w,id),editing?SW_SHOW:SW_HIDE);
  EnableWindow(GetDlgItem(w,id),currentProject>=0&&activeRow>0);
 }
 deletionLabel(w);
 InvalidateRect(list,NULL,FALSE);
 ShowWindow(GetDlgItem(w,20),currentProject<0&&!searchView?SW_SHOW:SW_HIDE);
 ShowWindow(GetDlgItem(w,61),currentProject>=0?SW_SHOW:SW_HIDE);
 ShowWindow(GetDlgItem(w,59),currentProject>=0?SW_SHOW:SW_HIDE);
 EnableWindow(GetDlgItem(w,59),currentProject>=0&&*projects.roots[currentProject]);
 ShowWindow(GetDlgItem(w,36),currentProject>=0?SW_SHOW:SW_HIDE);
 SetDlgItemText(w,19,currentProject<0?topCollectionLabel():projects.names[currentProject]);
 InvalidateRect(GetDlgItem(w,19),NULL,FALSE);
}
static BOOL folderContains(LPCWSTR root,LPCWSTR path,BOOL recursive);
static BOOL storeProjects(void);

static Membership sortedLinks[4096];
static int byRecent(const void *a,const void *b){
 const Membership *left=a,*right=b;
 int order=compare(&left->file,&right->file);
 return order?order:_wcsicmp(left->file.path,right->file.path);
}
#include "searchResults.h"
static void selectProject(HWND w,int index){
 orderCollections();
 if(currentProject==-1&&!searchView){
  recentCount=count;
  memcpy(recent,items,count*sizeof(Entry));
 }
 searchView=!!*query;
 if(searchView){
  if(index<0||index>=projects.total)index=GLOBAL_SEARCH_SCOPE;
  buildSearchView(index);
 }else if(index<0){
  index=-1;
  count=recentCount;
  memcpy(items,recent,count*sizeof(Entry));
 }else{
  count=0;
  BOOL renamed=FALSE;
  for(int i=0;i<projects.used;i++){
   Membership *link=&projects.links[i];
   if(!inBranch(link->project,index))continue;
   Entry file=link->file;
   if(!*projects.roots[link->project]&&resolve(&file))renamed=TRUE;
   link->file=file;
   for(int j=0;j<recentCount;j++)
    if(!_wcsicmp(file.path,recent[j].path))file.stamp=recent[j].stamp;
   sortedLinks[count++]=(Membership){link->project,file};
  }
  if(renamed&&!storeProjects())record(L"Collection rename deferred");
  qsort(sortedLinks,count,sizeof(Membership),byRecent);
  for(int j=0;j<count;j++){
   items[j]=sortedLinks[j].file;
   fileOwners[j]=sortedLinks[j].project;
  }
 }
 currentProject=index;
 sidebar(w);
 refresh(w,0);
}
static BOOL storeProjects(void){
 // Reject stale edits from another ZBrush window before replacing the snapshot.
 Projects *disk=malloc(sizeof(*disk));
 HKEY key;
 HANDLE lock=lockHistory(&key);
 BOOL ok=FALSE;
 if(lock&&disk&&loadProjects(key,disk)&&disk->revision==projects.revision){
  projects.revision++;
  DWORD bytes=offsetof(Projects,links)+projects.used*sizeof(Membership);
  ok=RegSetValueExW(key,L"ProjectsV5",0,REG_BINARY,(BYTE*)&projects,bytes)==ERROR_SUCCESS;
  if(!ok)projects.revision--;
  else writeFolds(key,captureFolds());
 }
 if(lock)unlockHistory(lock,key);
 free(disk);
 return ok;
}
static void syncProjectPaths(void){
 BOOL changed=FALSE;
 for(int i=0;i<projects.used;i++){
  Membership *link=&projects.links[i];
  if(currentProject!=GLOBAL_SEARCH_SCOPE&&!inBranch(link->project,currentProject))continue;
  for(int j=0;j<count;j++){
   if(!same(link->file.id,items[j].id))continue;
   if(wcscmp(link->file.path,items[j].path)){
    wcscpy(link->file.path,items[j].path);
    changed=TRUE;
   }
   break;
  }
 }
 if(changed&&!storeProjects())record(L"Collection path update deferred");
}
static BOOL commitProject(HWND w,int next){
 BOOL ok=storeProjects();
 if(!ok){
  resetMarks();
  memset(folded,0,sizeof(folded));
  readProjects(w);
  next=-1;
  MessageBox(w,TR(L"Collections changed or could not be saved. Review the list and retry.",L"As coleções foram alteradas ou não puderam ser salvas. Revise a lista e tente novamente."),PROJECT_TITLE,MB_OK);
 }
 selectProject(w,next);
 return ok;
}
static void forgetExclusion(int index,Identity id);
static BOOL linkFile(int target,Entry file){
 for(int i=0;i<projects.used;i++){
  Membership *link=&projects.links[i];
  if(link->project==target&&(!_wcsicmp(link->file.path,file.path)||same(link->file.id,file.id)))return FALSE;
 }
 if(projects.used>=4096)return FALSE;
 forgetExclusion(target,file.id);
 projects.links[projects.used++]=(Membership){target,file};
 return TRUE;
}
#include "folderImport.h"
#include "sync.h"
static INT_PTR CALLBACK projectName(HWND w,UINT msg,WPARAM wp,LPARAM lp){
 INT_PTR result=themed(w,msg,wp,lp,instance);
 if(result)return result;
 if(msg==WM_INITDIALOG){
  if(GetDlgItem(w,55)){
   SetDlgItemTextW(w,55,TR(L"Import folders...",L"Importar pastas..."));
   SetDlgItemTextW(w,56,TR(L"Clear",L"Limpar"));
   SetDlgItemTextW(w,62,TR(L"Import subfolders as collections",L"Importar subpastas como coleções"));
   updateImport(w,L"");
  }
  renameIndex=lp?currentProject:-1;
  SetDlgItemTextW(w,41,TR(L"Collection name",L"Nome da coleção"));
  SetDlgItemTextW(w,IDOK,TR(L"Save",L"Salvar"));
  SetDlgItemTextW(w,IDCANCEL,TR(L"Cancel",L"Cancelar"));
  SetWindowText(w,lp?TR(L"Rename collection",L"Renomear coleção"):TR(L"New collection",L"Nova coleção"));
  SendDlgItemMessage(w,42,EM_SETLIMITTEXT,63,0);
  SetDlgItemText(w,42,proposed);
  SendDlgItemMessage(w,42,EM_SETSEL,0,-1);
  SetFocus(GetDlgItem(w,42));
  return FALSE;
 }
 if(msg==WM_COMMAND&&LOWORD(wp)==55){
  static WCHAR paths[128*MAX_PATH];
  if(filePicker(w,paths,4)){
   if(batchCount>1||pickedCount>1)SetDlgItemTextW(w,42,L"");
   batchCount=pickedCount;
   memcpy(batchPaths,paths,batchCount*MAX_PATH*sizeof(WCHAR));
   updateImport(w,paths);
   if(batchCount>1)SetDlgItemTextW(w,42,TR(L"One collection per folder",L"Uma coleção por pasta"));
  }
  return TRUE;
 }
 if(msg==WM_COMMAND&&LOWORD(wp)==62){updateImportMode(w);return TRUE;}
 if(msg==WM_COMMAND&&LOWORD(wp)==56){
  if(batchCount>1)SetDlgItemTextW(w,42,L"");
  updateImport(w,L"");
  return TRUE;
 }
 if(msg==WM_DRAWITEM&&(wp==57||wp==58)){
  DRAWITEMSTRUCT *item=(DRAWITEMSTRUCT*)lp;
  RECT r=item->rcItem;
  fill(item->hDC,r,BG);
  LPCWSTR text=*importFolder?importFolder:TR(L"Optional folder",L"Pasta opcional");
  WCHAR summary[80];
  if(batchCount>1){
   swprintf(summary,80,TR(L"%d folders selected",L"%d pastas selecionadas"),batchCount);
   text=summary;
  }
  if(wp==58)text=TR(L"Includes ZTL and ZPR files in subfolders",L"Inclui arquivos ZTL e ZPR das subpastas");
  SetBkMode(item->hDC,TRANSPARENT);
  SetTextColor(item->hDC,wp==57&&*importFolder?FG:SECONDARY);
  DrawTextW(item->hDC,text,-1,&r,DT_SINGLELINE|DT_VCENTER|DT_PATH_ELLIPSIS|DT_NOPREFIX);
  return TRUE;
 }
 if(msg==WM_DRAWITEM&&wp==43){
  DRAWITEMSTRUCT *item=(DRAWITEMSTRUCT*)lp;
  RECT r=item->rcItem;
  fill(item->hDC,r,BG);
  COLORREF outline=GetFocus()==GetDlgItem(w,42)?(dark?0x8e7762:0xa68b73):(dark?0x585858:0xbcbcbc);
  fillRoundedHighlight(item->hDC,r,7,outline);
  InflateRect(&r,-1,-1);
  fillRoundedHighlight(item->hDC,r,6,SURFACE);
  return TRUE;
 }
 if(msg==WM_COMMAND&&LOWORD(wp)==42&&(HIWORD(wp)==EN_SETFOCUS||HIWORD(wp)==EN_KILLFOCUS)){
  InvalidateRect(GetDlgItem(w,43),NULL,FALSE);
  return TRUE;
 }
 if(msg==WM_CLOSE||(msg==WM_COMMAND&&LOWORD(wp)==IDCANCEL)){EndDialog(w,IDCANCEL);return TRUE;}
 if(msg!=WM_COMMAND||LOWORD(wp)!=IDOK)return FALSE;
 if(GetDlgItem(w,62)&&batchCount>1){
  int first=projects.total;
  if(importBatch(w,IsDlgButtonChecked(w,62)==BST_CHECKED))EndDialog(w,first+10);
  return TRUE;
 }
 if(GetDlgItem(w,62)&&*importFolder&&IsDlgButtonChecked(w,62)==BST_CHECKED){
  int first=projects.total;
  if(!importFolders(w,TRUE))return TRUE;
  EndDialog(w,first+10);
  return TRUE;
 }
 GetDlgItemText(w,42,proposed,64);
 WCHAR *start=proposed;
 while(iswspace(*start))start++;
 size_t n=wcslen(start);
 while(n&&iswspace(start[n-1]))n--;
 memmove(proposed,start,n*sizeof(WCHAR));proposed[n]=0;
 BOOL invalid=!n||!_wcsicmp(proposed,L"Recent files")||!_wcsicmp(proposed,L"Arquivos recentes");
 for(int i=0;i<projects.total;i++)if(i!=renameIndex&&!_wcsicmp(proposed,projects.names[i]))invalid=TRUE;
 if(invalid){SetDlgItemText(w,41,TR(L"Enter a new, unique collection name",L"Digite um nome de coleção diferente"));return TRUE;}
 if(GetDlgItem(w,55)&&*importFolder&&!importFolders(w,FALSE))return TRUE;
 EndDialog(w,IDOK);return TRUE;
}
static INT_PTR requestProjectName(HWND w,BOOL rename,BOOL allowFolder){
 if(rename&&currentProject<0)return FALSE;
 if(!rename&&projects.total>=128){MessageBox(w,TR(L"Collection limit reached (128).",L"Limite de coleções atingido (128)."),PROJECT_TITLE,MB_OK);return FALSE;}
 wcscpy(proposed,rename?projects.names[currentProject]:L"");
 return DialogBoxParam(instance,MAKEINTRESOURCE(allowFolder?107:103),w,projectName,rename);
}
static void editName(HWND w,BOOL rename){
 INT_PTR result=requestProjectName(w,rename,!rename);
 if(result>=10){
  editing=FALSE;
  orderCollections();
  int root=(int)result-10;
  while(parentIndex[root]>=0)root=parentIndex[root];
  commitProject(w,root);
  return;
 }
 if(result!=IDOK)return;
 if(rename&&!wcscmp(proposed,projects.names[currentProject]))return;
 int index=rename?currentProject:projects.total++;
 if(!rename){
  wcscpy(projects.roots[index],importFolder);
  projects.recursive[index]=*importFolder!=0;
 }
 wcscpy(projects.names[index],proposed);
 if(!rename)editing=!*importFolder;
 commitProject(w,index);
}
static void unlinkProject(HWND w,const Entry *file,int owner){
 if(file&&folderContains(projects.roots[owner],file->path,projects.recursive[owner]==1)){
  if(projects.hiddenCount>=4096){
   MessageBox(w,TR(L"Folder exclusion limit reached.",L"Limite de exclusões atingido."),PROJECT_TITLE,MB_OK);
   return;
  }
  projects.hidden[projects.hiddenCount++]=(Exclusion){owner,file->id};
 }
 if(!file){
  int remaining=0;
  for(int i=0;i<projects.hiddenCount;i++){
   Exclusion e=projects.hidden[i];
   if(e.project==owner)continue;
   if(e.project>owner)e.project--;
   projects.hidden[remaining++]=e;
  }
  projects.hiddenCount=remaining;
  for(int j=0;j<projects.total;j++){
   if(projects.parent[j]==owner+2)projects.parent[j]=0;
   else if(projects.parent[j]>owner+2)projects.parent[j]--;
  }
  for(int j=owner;j+1<projects.total;j++){
   projects.parent[j]=projects.parent[j+1];
   projects.order[j]=projects.order[j+1];
   wcscpy(projects.roots[j],projects.roots[j+1]);
   projects.recursive[j]=projects.recursive[j+1];
   folded[j]=folded[j+1];
  }
  projects.parent[projects.total-1]=projects.order[projects.total-1]=0;
  folded[projects.total-1]=FALSE;
  projects.recursive[projects.total-1]=0;
  projects.roots[projects.total-1][0]=0;
 }
 int kept=0;
 for(int i=0;i<projects.used;i++){
  Membership link=projects.links[i];
  if(link.project==owner&&(!file||!_wcsicmp(file->path,link.file.path)||same(file->id,link.file.id)))continue;
  if(!file&&link.project>owner)link.project--;
  projects.links[kept++]=link;
 }
 projects.used=kept;
 if(!file){
  projects.total--;
  memmove(projects.names+owner,projects.names+owner+1,
          (projects.total-owner)*sizeof(projects.names[0]));
 }
 if(file)commitProject(w,currentProject);
}
static BOOL rememberRemovedBranches(void){
 int freeSlots=0,needed=0;
 BOOL keep[128]={0};
 for(int i=0;i<256;i++)if(!projects.excludedFolders[i].group)freeSlots++;
 for(int i=0;i<projects.total;i++){
  if(!marked[i])continue;
  // Sidebar moves do not change which disk ancestor can rediscover a folder.
  int group=projects.recursive[i];
  if(group<2)continue;
  for(int j=0;j<projects.total;j++){
   if(!marked[j]&&projects.recursive[j]==group&&
      folderContains(projects.roots[j],projects.roots[i],TRUE)){
    keep[i]=TRUE;needed++;break;
   }
  }
 }
 // A single exclusion covers the entire physical subtree unless a retained
 // descendant independently synchronizes part of that tree.
 for(int i=0;i<projects.total;i++)if(keep[i]){
  size_t longest=0;
  BOOL covered=FALSE;
  for(int j=0;j<projects.total;j++){
   if(projects.recursive[j]!=projects.recursive[i])continue;
   size_t n=wcslen(projects.roots[j]);
   if(n>longest&&folderContains(projects.roots[j],projects.roots[i],TRUE)){
    longest=n;covered=marked[j];
   }
  }
  if(covered){keep[i]=FALSE;needed--;}
 }
 if(needed>freeSlots)return FALSE;
 int slot=0;
 for(int i=0;i<projects.total;i++)if(keep[i]){
  while(projects.excludedFolders[slot].group)slot++;
  projects.excludedFolders[slot].group=projects.recursive[i];
  wcscpy(projects.excludedFolders[slot].path,projects.roots[i]);
 }
 return TRUE;
}
static void removeRows(HWND w,const BOOL *removeSet){
 for(int i=projects.total-1;i>=0;i--)if(removeSet[i]){
  unlinkProject(w,NULL,i);
 }
 for(int i=0;i<256;i++){
  int group=projects.excludedFolders[i].group;
  if(!group)continue;
  BOOL needed=FALSE;
  for(int j=0;j<projects.total;j++)
   if(projects.recursive[j]==group&&folderContains(projects.roots[j],projects.excludedFolders[i].path,TRUE))needed=TRUE;
  if(!needed)projects.excludedFolders[i].group=0;
 }
 resetMarks();
}
static int expandSelection(BOOL *removeSet){
 int total=0;
 for(int i=0;i<projects.total;i++){
  removeSet[i]=FALSE;
  for(int j=i;j>=0;j=parentIndex[j]){
   if(markCount?marked[j]:j==currentProject){
    removeSet[i]=TRUE;total++;break;
   }
  }
 }
 return total;
}
static void deleteCollections(HWND w){
 if(!markCount&&currentProject<0)return;
 orderCollections();
 BOOL removeSet[128],saved[128];
 int total=expandSelection(removeSet);
 if(!total)return;
 WCHAR question[320];
 if(total==1){
  int i=0;while(!removeSet[i])i++;
  swprintf(question,320,TR(L"Remove collection “%ls”?",L"Remover a coleção “%ls”?"),projects.names[i]);
 }else swprintf(question,320,TR(L"Remove %d collections in total, including all nested subcollections?",L"Remover %d coleções no total, incluindo todas as subcoleções aninhadas?"),total);
 if(MessageBox(w,question,PROJECT_TITLE,MB_YESNO|MB_DEFBUTTON2)!=IDYES)return;
 memcpy(saved,marked,sizeof(saved));memcpy(marked,removeSet,sizeof(marked));
 if(!rememberRemovedBranches()){
  memcpy(marked,saved,sizeof(saved));
  MessageBox(w,TR(L"Folder exclusion limit reached.",L"Limite de exclusões atingido."),PROJECT_TITLE,MB_OK);
  return;
 }
 removeRows(w,removeSet);
 commitProject(w,-1);
}
#include "folderPresence.h"
// Automatic cleanup must not permanently exclude paths that may be recreated.
static BOOL pruneFolders(HWND w,int *next){
 BOOL gone[128]={0};
 int removed=0,index=*next;
 for(int i=0;i<projects.total;i++){
  if(!*projects.roots[i]||!folderGone(projects.roots[i]))continue;
  gone[i]=TRUE;removed++;
  if(i==*next)index=-1;
  else if(i<*next)index--;
 }
 if(!removed)return FALSE;
 removeRows(w,gone);
 if(!storeProjects()){
  readProjects(w);index=-1;
  record(L"Folder cleanup could not be saved; collections reloaded");
 }
 *next=index;
 orderCollections();
 return TRUE;
}
static void refreshCollection(HWND w,int index,BOOL manual){
 KillTimer(w,33);
 pruneFolders(w,&index);
 if(index>=0)syncFolder(w,index,manual);
 selectProject(w,index);
 SetTimer(w,33,1800,NULL);
}
static void addFiles(HWND w){
 WCHAR *paths=calloc(65536,sizeof(WCHAR));
 if(!paths){MessageBox(w,TR(L"Could not allocate the file selection buffer.",L"Não foi possível reservar memória para selecionar arquivos."),TR(L"Add files",L"Adicionar arquivos"),MB_OK);return;}
 OPENFILENAMEW picker={.lStructSize=sizeof(picker),.hwndOwner=w,.lpstrFile=paths,.nMaxFile=65536,
  .lpstrTitle=TR(L"Add files to collection",L"Adicionar arquivos à coleção"),.lpstrFilter=TR(L"ZBrush files (*.ztl, *.zpr)\0*.ztl;*.zpr\0",L"Arquivos do ZBrush (*.ztl, *.zpr)\0*.ztl;*.zpr\0"),
  .Flags=OFN_EXPLORER|OFN_ALLOWMULTISELECT|OFN_FILEMUSTEXIST|OFN_NOCHANGEDIR|OFN_DONTADDTORECENT};
 if(GetOpenFileNameW(&picker)){
  int before=projects.used,skipped=0;
  WCHAR *name=paths+wcslen(paths)+1;
  BOOL multiple=picker.nFileOffset==wcslen(paths)+1;
  do{
   Entry file={0};
   int length=multiple?swprintf(file.path,MAX_PATH,L"%ls\\%ls",paths,name):swprintf(file.path,MAX_PATH,L"%ls",paths);
   if(length<=0||length>=MAX_PATH||!typeOf(file.path)||!identify(file.path,&file.id)||
      !linkFile(currentProject,file))skipped++;
   if(!multiple)break;
   name+=wcslen(name)+1;
  }while(*name);
  if(before!=projects.used)commitProject(w,currentProject);
  if(skipped)MessageBox(w,TR(L"Some files were already included, unavailable, or exceeded the path or collection limit.",L"Alguns arquivos já estavam na coleção, estavam indisponíveis ou excederam os limites de caminho ou de vínculos."),TR(L"Add files",L"Adicionar arquivos"),MB_OK);
 }else if(CommDlgExtendedError())MessageBox(w,TR(L"Could not read the selection. Try a smaller batch.",L"Não foi possível ler a seleção. Tente selecionar menos arquivos."),TR(L"Add files",L"Adicionar arquivos"),MB_OK);
 free(paths);
}
static void drawProject(DRAWITEMSTRUCT *d){
 if(d->itemID==(UINT)-1||d->itemID>(UINT)visibleRows)return;
 int index=rowIndex[d->itemID];
 int width=d->rcItem.right-d->rcItem.left;
 int height=d->rcItem.bottom-d->rcItem.top;
 if(width<=0||height<=0)return;
 HDC buffer=CreateCompatibleDC(d->hDC);
 HBITMAP frame=buffer?CreateCompatibleBitmap(d->hDC,width,height):NULL;
 HDC dc=frame?buffer:d->hDC;
 int saved=SaveDC(dc);
 RECT row=d->rcItem;
 if(frame){
  SelectObject(dc,frame);
  OffsetRect(&row,-row.left,-row.top);
 }
 SelectObject(dc,(HFONT)SendMessage(d->hwndItem,WM_GETFONT,0,0));
 fill(dc,row,SURFACE);
 BOOL target=index>=0&&(index==dropTarget||(index==landing&&zone==0));
 BOOL selectedRow=(d->itemState&ODS_SELECTED)!=0;
 COLORREF accent=RGB(23,99,200);
 COLORREF face=target?RGB(17,76,155):selectedRow?accent:SURFACE;
 COLORREF ink=selectedRow||target?RGB(255,255,255):FG;
 int gap=max(2,px/4);
 RECT highlight=row;
 InflateRect(&highlight,0,-gap);
 fill(dc,highlight,face);
 if(d->itemID<(UINT)visibleRows&&depth[rowIndex[d->itemID+1]]==0){
  RECT line={row.left+px,row.bottom-1,row.right-px,row.bottom};
  fill(dc,line,PANEL_DIVIDER);
 }
 if(index>=0&&editing){
  int size=min(height-4,(px*4+1)/3),top=row.top+(height-size)/2;
  RECT box={row.left+px/3,top,row.left+px/3+size,top+size};
  chrome(dc,box,2,marked[index],FALSE,FALSE,BG,face);
 }
 if(index>=0){
  row.left=arrowOffset(index);
  if(hasChild[index]){
   int x=row.left+px/2,y=(row.top+row.bottom)/2,d=max(3,px/4);
   POINT down[]={{x-d,y-d/2},{x+d,y-d/2},{x,y+d}};
   POINT side[]={{x-d/2,y-d},{x+d,y},{x-d/2,y+d}};
   SelectObject(dc,GetStockObject(NULL_PEN));
   SelectObject(dc,GetStockObject(DC_BRUSH));
   SetDCBrushColor(dc,selectedRow||target?ink:SECONDARY);
   Polygon(dc,folded[index]&&!*query?side:down,3);
  }
  row.left+=px*3/2;
 }else row.left+=px;
 row.right-=px;
 WCHAR number[16];
 swprintf(number,16,L"%d",index<0?(searchView?searchTotal:recentVisible):totals[index]);
 SIZE digits;
 GetTextExtentPoint32W(dc,number,wcslen(number),&digits);
 label(dc,row,number,selectedRow||target?ink:SECONDARY,DT_RIGHT);
 row.right-=digits.cx+px;
 label(dc,row,index<0?topCollectionLabel():projects.names[index],ink,DT_LEFT);
 if(index>=0&&index==landing&&zone){
  int y=zone<0?0:height-2;
  fill(dc,(RECT){0,y,width,y+2},accent);
 }
 if(frame)BitBlt(d->hDC,d->rcItem.left,d->rcItem.top,width,height,dc,0,0,SRCCOPY);
 RestoreDC(dc,saved);
 if(frame)DeleteObject(frame);
 if(buffer)DeleteDC(buffer);
}
static BOOL dragProject(HWND w,UINT msg,WPARAM wp){
 if(dragging<0)return FALSE;
 if(msg==WM_MOUSEMOVE||msg==WM_LBUTTONUP){
  HWND list=GetDlgItem(w,32);
  POINT pt;GetCursorPos(&pt);ScreenToClient(list,&pt);
  DWORD hit=SendMessage(list,LB_ITEMFROMPOINT,0,MAKELPARAM(pt.x,pt.y));
  int target=LOWORD(hit)<=visibleRows?rowIndex[LOWORD(hit)]:-1;
  RECT row;
  if(HIWORD(hit)||target<0||target==currentProject||target>=projects.total||
     SendMessage(list,LB_GETITEMRECT,indexRow[target],(LPARAM)&row)==LB_ERR||!PtInRect(&row,pt))target=-1;
  if(msg==WM_MOUSEMOVE&&!HIWORD(hit)){
   RECT bounds;GetClientRect(list,&bounds);
   int top=SendMessage(list,LB_GETTOPINDEX,0,0);
   if(pt.y<px&&top>0)SendMessage(list,LB_SETTOPINDEX,top-1,0);
   if(pt.y>bounds.bottom-px&&LOWORD(hit)<visibleRows)SendMessage(list,LB_SETTOPINDEX,top+1,0);
  }
  if(msg==WM_MOUSEMOVE&&target>=0){
   SendMessage(list,LB_GETITEMRECT,indexRow[target],(LPARAM)&row);
   if(!PtInRect(&row,pt))target=-1;
  }
  if(target!=dropTarget){dropTarget=target;InvalidateRect(list,NULL,FALSE);}
  SetCursor(LoadCursor(NULL,target>=0?IDC_HAND:IDC_NO));
  if(msg==WM_MOUSEMOVE)return TRUE;
  int index=dragging;
  dragging=dropTarget=-1;ReleaseCapture();
  InvalidateRect(list,NULL,FALSE);
  if(target>=0&&index<displayCount){
   if(linkFile(target,items[index]))commitProject(w,target);
   else MessageBox(w,projects.used>=4096?TR(L"Collection link limit reached (4096).",L"Limite de vínculos atingido (4096)."):TR(L"This file is already in the collection.",L"Este arquivo já está na coleção."),PROJECT_TITLE,MB_OK);
  }
  return TRUE;
 }
 if(msg==WM_CAPTURECHANGED||msg==WM_CANCELMODE||(msg==WM_COMMAND&&LOWORD(wp)==IDCANCEL)){
  dragging=dropTarget=-1;
  if(GetCapture()==w)ReleaseCapture();
  InvalidateRect(GetDlgItem(w,32),NULL,FALSE);
  return TRUE;
 }
 return FALSE;
}
