// In Edit mode, dragging the name moves the entire branch. The upper and
// lower edges insert beside a row, and its center nests under that row.
static int pressed=-1,moving=-1,landing=-1,zone;
static POINT pressPoint;
static void moveBranch(HWND w,int source,int dest,int where){
 if(source<0||dest<0||source==dest||inBranch(dest,source))return;
 int parent=where?parentIndex[dest]:dest;
 int rank=1;
 for(int j=0;j<projects.total;j++){
  int index=ordered[j];
  if(index==source)continue;
  if(index==dest&&where<0)projects.order[source]=rank++;
  projects.order[index]=rank++;
  if(index==dest&&where>0)projects.order[source]=rank++;
 }
 if(!where)projects.order[source]=rank;
 projects.parent[source]=parent+2;
 if(parent>=0)folded[parent]=FALSE;
 commitProject(w,source);
}
static BOOL organize(HWND list,UINT msg,LPARAM lp){
 if(msg==WM_CAPTURECHANGED||msg==WM_CANCELMODE){
  pressed=moving=landing=-1;
  InvalidateRect(list,NULL,FALSE);
  return FALSE;
 }
 if(!editing||*query)return FALSE;
 if(msg==WM_LBUTTONDOWN){
  int row=SendMessage(list,LB_ITEMFROMPOINT,0,lp);
  if(row<=0||row>visibleRows||LOWORD(lp)<2*px)return FALSE;
  RECT bounds;
  if(SendMessage(list,LB_GETITEMRECT,row,(LPARAM)&bounds)==LB_ERR||HIWORD(lp)>=bounds.bottom)return FALSE;
  pressed=rowIndex[row];
  pressPoint=(POINT){LOWORD(lp),HIWORD(lp)};
  SetFocus(list);SetCapture(list);
  return TRUE;
 }
 if(pressed<0)return FALSE;
 if(msg==WM_MOUSEMOVE){
  POINT pt;GetCursorPos(&pt);ScreenToClient(list,&pt);
  if(moving<0&&abs(pt.x-pressPoint.x)<GetSystemMetrics(SM_CXDRAG)&&
     abs(pt.y-pressPoint.y)<GetSystemMetrics(SM_CYDRAG))return TRUE;
  moving=pressed;
  int row=SendMessage(list,LB_ITEMFROMPOINT,0,lp);
  int previous=landing,oldZone=zone;
  landing=-1;
  if(row>0&&row<=visibleRows&&!inBranch(rowIndex[row],moving)){
   RECT r;
   SendMessage(list,LB_GETITEMRECT,row,(LPARAM)&r);
   landing=rowIndex[row];
   int quarter=(r.bottom-r.top)/4;
   zone=pt.y<r.top+quarter?-1:pt.y>=r.bottom-quarter?1:0;
  }
  if(previous!=landing||oldZone!=zone)InvalidateRect(list,NULL,FALSE);
  SetCursor(LoadCursor(NULL,landing<0?IDC_NO:IDC_HAND));
  return TRUE;
 }
 if(msg==WM_LBUTTONUP){
  int from=pressed,to=landing,drag=moving;
  pressed=moving=landing=-1;
  ReleaseCapture();
  HWND w=GetParent(list);
  if(drag>=0)moveBranch(w,from,to,zone);
  else if(from!=currentProject){
   SendMessage(list,LB_SETCURSEL,indexRow[from],0);
   SendMessage(w,WM_COMMAND,MAKEWPARAM(32,LBN_SELCHANGE),(LPARAM)list);
  }
  return TRUE;
 }
 return FALSE;
}
