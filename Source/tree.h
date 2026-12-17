#include "search.h"
static WCHAR query[64];
static int ordered[128],totals[128];
static BOOL included[128],matches[128];
static BOOL commitProject(HWND w,int next);
static BOOL folded[128],hasChild[128];
static int visibleRows;
static void sidebar(HWND w);
static void selectProject(HWND w,int index);
static int rowIndex[129],indexRow[128],depth[128],parentIndex[128];
static BOOL marked[128];
static int markCount;
static BOOL inBranch(int index,int ancestor){
 for(int i=index;i>=0;i=parentIndex[i])if(i==ancestor)return TRUE;
 return FALSE;
}
static void addBranch(int parent,int level,int *row){
 for(int j=0;j<projects.total;j++){
  int i=ordered[j];
  if(parentIndex[i]!=parent||!included[i])continue;
  depth[i]=level;
  indexRow[i]=++*row;
  rowIndex[*row]=i;
  if(*query||!folded[i])addBranch(i,level+1,row);
 }
}
static int bySearchPath(const void *a,const void *b){
 const Membership *x=*(const Membership *const *)a,*y=*(const Membership *const *)b;
 return _wcsicmp(x->file.path,y->file.path);
}
static void orderCollections(void){
 memset(hasChild,0,sizeof(hasChild));
 memset(indexRow,0,sizeof(indexRow));
 for(int i=0;i<projects.total;i++){
  parentIndex[i]=-1;
  size_t best=0;
  for(int j=0;j<projects.total;j++){
   if(projects.recursive[j]==1||projects.recursive[j]!=projects.recursive[i])continue;
   size_t n=wcslen(projects.roots[j]);
   if(n<=best||n>=wcslen(projects.roots[i]))continue;
   if(!_wcsnicmp(projects.roots[i],projects.roots[j],n)&&
      (projects.roots[j][n-1]==L'\\'||projects.roots[i][n]==L'\\')){
    parentIndex[i]=j;
    best=n;
   }
  }
 }
 memset(totals,0,sizeof(totals));
 memset(included,0,sizeof(included));
 for(int i=0;i<projects.total;i++){
  int override=projects.parent[i];
  if(override&&override<=projects.total+1)parentIndex[i]=override-2;
  int pos=i,key=projects.order[i]?projects.order[i]:256;
  while(pos>0){
   int prior=projects.order[ordered[pos-1]];
   if((prior?prior:256)<=key)break;
   ordered[pos]=ordered[pos-1];pos--;
  }
  ordered[pos]=i;
 }
 for(int i=0;i<projects.total;i++){
  int steps=0;
  for(int j=i;j>=0;j=parentIndex[j]){
   if(++steps>projects.total){parentIndex[i]=-1;break;}
  }
 }
 for(int i=0;i<projects.total;i++){
  if(parentIndex[i]>=0)hasChild[parentIndex[i]]=TRUE;
  matches[i]=collectionNameMatches(projects.names[i],query);
 }
 if(*query){
  // A file can be in several collections within the same branch. Count
  // unique matching paths, just as the search-result grid does.
  const Membership *hits[4096];int n=0;
  for(int i=0;i<projects.used;i++)if(fileNameMatches(projects.links[i].file.path,query)){
   hits[n++]=&projects.links[i];
   matches[projects.links[i].project]=TRUE;
  }
  qsort(hits,n,sizeof(*hits),bySearchPath);
  BOOL tallied[128]={0};
  for(int i=0;i<n;i++){
   if(!i||_wcsicmp(hits[i-1]->file.path,hits[i]->file.path))memset(tallied,0,sizeof(tallied));
   for(int j=hits[i]->project;j>=0;j=parentIndex[j]){
    if(tallied[j])break;
    totals[j]++;tallied[j]=TRUE;
   }
  }
 }else{
  for(int i=0;i<projects.used;i++)
   for(int j=projects.links[i].project;j>=0;j=parentIndex[j])totals[j]++;
 }
 for(int i=0;i<projects.total;i++)if(matches[i])
  for(int j=i;j>=0;j=parentIndex[j])included[j]=TRUE;
 int row=0;
 rowIndex[0]=*query?GLOBAL_SEARCH_SCOPE:-1;
 addBranch(-1,0,&row);
 visibleRows=row;
}
static void resetMarks(void){
 memset(marked,0,sizeof(marked));
 markCount=0;
}
static int selectableCount(void){
 int n=0;
 for(int row=1;row<=visibleRows;row++)if(matches[rowIndex[row]])n++;
 return n;
}
static BOOL allSelected(void){
 if(!markCount)return FALSE;
 for(int row=1;row<=visibleRows;row++){
  int i=rowIndex[row];
  if(matches[i]&&!marked[i])return FALSE;
 }
 return TRUE;
}
static void selectVisible(void){
 BOOL clear=allSelected();
 resetMarks();
 if(clear)return;
 for(int row=1;row<=visibleRows;row++){
  int i=rowIndex[row];
  if(matches[i]){marked[i]=TRUE;markCount++;}
 }
}
static void deletionLabel(HWND w){
 int n=selectableCount();
 SetDlgItemTextW(w,65,allSelected()?TR(L"Clear all",L"Limpar"):TR(L"Select all",L"Sel. tudo"));
 EnableWindow(GetDlgItem(w,65),n>0);
 EnableWindow(GetDlgItem(w,34),markCount==1||(!markCount&&currentProject>=0&&indexRow[currentProject]));
 WCHAR text[48];
 if(markCount)swprintf(text,48,TR(L"Delete (%d)",L"Excluir (%d)"),markCount);
 else wcscpy(text,TR(L"Delete",L"Excluir"));
 SetDlgItemTextW(w,35,text);
 EnableWindow(GetDlgItem(w,35),markCount||(currentProject>=0&&indexRow[currentProject]));
}
static int arrowOffset(int index){
 return (editing?2*px:px/2)+min(depth[index],5)*px;
}
static void toggleBranch(HWND w,int index){
 folded[index]=!folded[index];
 if(folded[index]){
  for(int i=0;i<projects.total;i++){
   if(!marked[i])continue;
   for(int j=parentIndex[i];j>=0;j=parentIndex[j]){
    if(j==index){marked[i]=FALSE;markCount--;break;}
   }
  }
  for(int j=currentProject;j>=0;j=parentIndex[j]){
   if(parentIndex[j]==index){selectProject(w,index);return;}
  }
 }
 sidebar(w);
}
#include "organize.h"
static LRESULT CALLBACK markProc(HWND list,UINT msg,WPARAM wp,LPARAM lp,UINT_PTR id,DWORD_PTR data){
 if(msg==WM_NCDESTROY)RemoveWindowSubclass(list,markProc,id);
 if(msg==WM_LBUTTONDOWN||msg==WM_LBUTTONDBLCLK||(msg==WM_KEYDOWN&&(wp==VK_LEFT||wp==VK_RIGHT))){
  int row=msg==WM_KEYDOWN?SendMessage(list,LB_GETCURSEL,0,0):SendMessage(list,LB_ITEMFROMPOINT,0,lp);
  RECT bounds;
  if(row>0&&row<=visibleRows&&SendMessage(list,LB_GETITEMRECT,row,(LPARAM)&bounds)!=LB_ERR){
   int index=rowIndex[row];
   int x=arrowOffset(index);
   BOOL hit=msg==WM_KEYDOWN?(folded[index]==(wp==VK_RIGHT)):
    LOWORD(lp)>=x&&LOWORD(lp)<x+px*3/2&&HIWORD(lp)<bounds.bottom;
   if(!*query&&hasChild[index]&&hit){
    if(msg!=WM_LBUTTONDBLCLK)toggleBranch(GetParent(list),index);
    return 0;
   }
  }
 }
 if(editing&&msg==WM_KEYDOWN&&wp=='A'&&(GetKeyState(VK_CONTROL)&0x8000)){
  SendMessage(GetParent(list),WM_COMMAND,65,0);return 0;
 }
 if(editing&&((msg==WM_LBUTTONDOWN&&LOWORD(lp)<2*px)||(msg==WM_KEYDOWN&&wp==VK_SPACE))){
  int row=msg==WM_KEYDOWN?SendMessage(list,LB_GETCURSEL,0,0):SendMessage(list,LB_ITEMFROMPOINT,0,lp);
  RECT r;
  if(row>0&&row<=visibleRows&&SendMessage(list,LB_GETITEMRECT,row,(LPARAM)&r)!=LB_ERR&&
     (msg==WM_KEYDOWN||HIWORD(lp)<r.bottom)){
   int index=rowIndex[row];
   marked[index]=!marked[index];
   markCount+=marked[index]?1:-1;
   deletionLabel(GetParent(list));
   InvalidateRect(list,&r,FALSE);
   return 0;
  }
 }
 if(organize(list,msg,lp))return 0;
 return DefSubclassProc(list,msg,wp,lp);
}
