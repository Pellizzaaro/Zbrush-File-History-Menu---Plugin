static INT_PTR CALLBACK dropProjectMenu(HWND w,UINT msg,WPARAM wp,LPARAM lp){
 INT_PTR themedResult=themed(w,msg,wp,lp,instance);
 if(themedResult)return themedResult;
 HWND list=GetDlgItem(w,46);
 if(msg==WM_INITDIALOG){
  SetWindowTextW(w,ADD_TO_PROJECT);
  SetDlgItemTextW(w,48,TR(L"+ New collection...",L"+ Nova coleção..."));
  SetDlgItemTextW(w,IDOK,TR(L"Add",L"Adicionar"));
  SetDlgItemTextW(w,IDCANCEL,TR(L"Cancel",L"Cancelar"));
  WCHAR prompt[80];
  swprintf(prompt,ARRAYSIZE(prompt),TR(L"Choose a collection for %d %ls.",L"Escolha uma coleção para %d %ls."),(int)lp,lp==1?TR(L"file",L"arquivo"):TR(L"files",L"arquivos"));
  SetDlgItemTextW(w,45,prompt);
  SendMessage(list,LB_SETITEMHEIGHT,0,px*2);
  SendMessage(list,WM_SETREDRAW,FALSE,0);
  for(int i=0;i<projects.total;i++)SendMessage(list,LB_ADDSTRING,0,(LPARAM)projects.names[i]);
  if(projects.total)SendMessage(list,LB_SETCURSEL,max(0,currentProject),0);
  SendMessage(list,WM_SETREDRAW,TRUE,0);
  EnableWindow(GetDlgItem(w,IDOK),projects.total>0);
  SetFocus(projects.total?list:GetDlgItem(w,48));
  return FALSE;
 }
 if(msg==WM_DRAWITEM&&(wp==46||wp==47)){
  DRAWITEMSTRUCT *item=(DRAWITEMSTRUCT*)lp;
  if(wp==46&&item->itemID>=(UINT)projects.total)return TRUE;
  RECT r=item->rcItem;
  int width=r.right-r.left,height=r.bottom-r.top;
  HDC buffer=CreateCompatibleDC(item->hDC);
  HBITMAP image=buffer?CreateCompatibleBitmap(item->hDC,width,height):NULL;
  HDC dc=image?buffer:item->hDC;
  HGDIOBJ previous=NULL;
  if(image){
   previous=SelectObject(buffer,image);
   SetViewportOrgEx(buffer,-r.left,-r.top,NULL);
  }
  if(wp==47){
   fill(dc,r,BG);
   fillRoundedHighlight(dc,r,px,SURFACE);
  }else{
   fill(dc,r,SURFACE);
   if(item->itemState&ODS_SELECTED){
    RECT highlight=r;InflateRect(&highlight,-2,-1);
    COLORREF color=dark?RGB(33,47,56):RGB(220,239,251);
    fillRoundedHighlight(dc,highlight,px/2,color);
    if(item->itemState&ODS_FOCUS){
     RECT mark=highlight;
     mark.left+=px/3;mark.right=mark.left+max(2,px/6);
     InflateRect(&mark,0,-px/3);
     fillRoundedHighlight(dc,mark,2,ACCENT);
    }
   }
   SelectObject(dc,(HFONT)SendMessage(w,WM_GETFONT,0,0));
   r.left+=px;r.right-=px;
   label(dc,r,projects.names[item->itemID],FG,DT_LEFT);
  }
  if(image){
   RECT area=item->rcItem;
   BitBlt(item->hDC,area.left,area.top,width,height,buffer,area.left,area.top,SRCCOPY);
   SelectObject(buffer,previous);
   DeleteObject(image);
  }
  if(buffer)DeleteDC(buffer);
  return TRUE;
 }
 if(msg==WM_CLOSE||(msg==WM_COMMAND&&LOWORD(wp)==IDCANCEL)){EndDialog(w,0);return TRUE;}
 if(msg!=WM_COMMAND)return FALSE;
 if(LOWORD(wp)==48){EndDialog(w,1);return TRUE;}
 if(LOWORD(wp)==IDOK||(LOWORD(wp)==46&&HIWORD(wp)==LBN_DBLCLK)){
  int row=(int)SendMessage(list,LB_GETCURSEL,0,0);
  if(row>=0&&row<projects.total)EndDialog(w,row+2);
  return TRUE;
 }
 return FALSE;
}
static void addDroppedFiles(HWND w,HDROP drop){
 UINT total=DragQueryFileW(drop,(UINT)-1,NULL,0);
 int capacity=(int)ARRAYSIZE(projects.links)-projects.used;
 UINT limit=min(total,(UINT)capacity);
 Entry *files=limit?calloc(limit,sizeof(*files)):NULL;
 if(!files){
  DragFinish(drop);
  if(total)MessageBox(w,limit?TR(L"Could not read the dropped files.",L"Não foi possível ler os arquivos arrastados."):TR(L"Collection link limit reached (4096).",L"Limite de vínculos atingido (4096)."),ADD_TO_PROJECT,MB_OK);
  return;
 }
 int count=0;
 for(UINT i=0;i<total&&count<(int)limit;i++){
  UINT length=DragQueryFileW(drop,i,NULL,0);
  if(!length||length>=MAX_PATH)continue;
  Entry file={0};
  if(DragQueryFileW(drop,i,file.path,MAX_PATH)==length&&typeOf(file.path)&&identify(file.path,&file.id))
   files[count++]=file;
 }
 DragFinish(drop);
 if(!count){
  MessageBox(w,TR(L"Drop ZTL or ZPR files to add them to a collection.",L"Arraste arquivos ZTL ou ZPR para adicioná-los a uma coleção."),ADD_TO_PROJECT,MB_OK);
  free(files);return;
 }
 if(datePopup)DestroyWindow(datePopup);
 INT_PTR choice=DialogBoxParam(instance,MAKEINTRESOURCE(105),w,dropProjectMenu,count);
 if(choice<1||(choice==1&&(requestProjectName(w,FALSE,FALSE)!=IDOK))){free(files);return;}
 int target=choice==1?projects.total:(int)choice-2;
 int added=0;
 for(int i=0;i<count;i++)if(linkFile(target,files[i]))added++;
 free(files);
 if(added){
  if(choice==1)wcscpy(projects.names[projects.total++],proposed);
  if(!commitProject(w,target))return;
 }
 if((UINT)added<total)MessageBox(w,TR(L"Skipped files that were already linked, unavailable, unsupported, or beyond the collection limits.",L"Alguns arquivos já estavam vinculados, estavam indisponíveis, tinham formato incompatível ou excederam os limites da coleção."),ADD_TO_PROJECT,MB_OK);
}
