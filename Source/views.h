#include "resample.h"
static int projectIcon;
static HBITMAP squareDib(int side,DWORD **bits){
 BITMAPINFO bi={0};bi.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);
 bi.bmiHeader.biWidth=side;bi.bmiHeader.biHeight=-side;bi.bmiHeader.biPlanes=1;bi.bmiHeader.biBitCount=32;
 return CreateDIBSection(NULL,&bi,DIB_RGB_COLORS,(void**)bits,NULL,0);
}
static int addHostIcon(HIMAGELIST list,int side){
 WCHAR path[1024];HICON icon=NULL;
 DWORD n=GetModuleFileNameW(NULL,path,1024);
 if(!n||n>=1024||PrivateExtractIconsW(path,0,256,256,&icon,NULL,1,0)!=1||!icon){
  SHFILEINFOW info={0};
  if(SHGetFileInfoW(L".zpr",FILE_ATTRIBUTE_NORMAL,&info,sizeof info,SHGFI_USEFILEATTRIBUTES|SHGFI_ICON|SHGFI_LARGEICON))icon=info.hIcon;
 }
 if(!icon)return -1;
 DWORD *src=NULL,*dst=NULL;int result=-1;
 HBITMAP a=squareDib(256,&src),b=squareDib(side,&dst);
 HDC dc=CreateCompatibleDC(NULL);
 if(dc&&a&&b&&src&&dst){
  memset(src,0,256*256*4);HGDIOBJ old=SelectObject(dc,a);
  DrawIconEx(dc,0,0,icon,256,256,0,NULL,DI_NORMAL);GdiFlush();SelectObject(dc,old);
  BOOL alpha=FALSE;for(int i=0;i<65536;i++)if(src[i]>>24){alpha=TRUE;break;}
  if(alpha){areaScale((const uint32_t*)src,256,(uint32_t*)dst,side);result=ImageList_Add(list,b,NULL);}
 }
 if(dc)DeleteDC(dc);if(a)DeleteObject(a);if(b)DeleteObject(b);
 if(result<0)result=ImageList_AddIcon(list,icon);
 DestroyIcon(icon);return result;
}
static BOOL reportMode,updating;
static int edge;
enum { THUMB_SLOTS=64 };
static int thumbOwner[THUMB_SLOTS],nextSlot;
static ImageKey thumbKeys[THUMB_SLOTS];
static BOOL thumbRequested[ARRAYSIZE(items)],thumbAttempted[ARRAYSIZE(items)];
static int cachedRowImage(LPCWSTR path,int row){
 if(typeOf(path)==1)return projectIcon;
 for(int slot=0;slot<THUMB_SLOTS;slot++){
  if(_wcsicmp(thumbKeys[slot].path,path))continue;
  ImageKey current;
  if(!imageKey(path,&current))break;
  if(!matchesImage(&thumbKeys[slot],&current))continue;
  thumbOwner[slot]=row;
  thumbAttempted[row]=TRUE;
  return slot+2;
 }
 return 0;
}

static const struct { LPCWSTR en,br; int days; } dates[]={
 {L"Today",L"Hoje",1},
 {L"Last 3 days",L"Últimos 3 dias",3},
 {L"Last 7 days",L"Últimos 7 dias",7},
 {L"Last 30 days",L"Últimos 30 dias",30},
 {L"All time",L"Todo o período",0}
};
static LPCWSTR dateText(int index){return TR(dates[index].en,dates[index].br);}
static ULONGLONG calendarDay(SYSTEMTIME time){
 FILETIME date;
 time.wHour=time.wMinute=time.wSecond=time.wMilliseconds=0;
 if(!SystemTimeToFileTime(&time,&date))return 0;
 return (((ULONGLONG)date.dwHighDateTime<<32)|date.dwLowDateTime)/864000000000ULL;
}
#include "fileSort.h"
static int filteredCount(void){
 if(searchView||currentProject>=0)return count;
 int days=dates[dateFilter].days;
 if(!days)return count;
 SYSTEMTIME now;GetLocalTime(&now);
 ULONGLONG first=calendarDay(now)+1-days;
 int visible=0;
 for(int i=0;i<count;i++){
  SYSTEMTIME utc,local;
  if(!FileTimeToSystemTime(&items[i].stamp,&utc)||
     !SystemTimeToTzSpecificLocalTimeEx(NULL,&utc,&local)||calendarDay(local)<first)continue;
  visible++;
 }
 return visible;
}
static HIMAGELIST large,small;
static void viewMode(HWND w,BOOL report){
 HWND v=GetDlgItem(w,11);int i=selected(w);
 reportMode=report;
 ListView_SetView(v,report?LV_VIEW_DETAILS:LV_VIEW_ICON);
 for(int j=17;j<=18;j++){
  HWND c=GetDlgItem(w,j);
  if(j==17+report)SetPropW(c,L"SelectedView",(HANDLE)1);else RemovePropW(c,L"SelectedView");
  InvalidateRect(c,NULL,TRUE);
 }
 RECT r;GetClientRect(v,&r);
 if(report){ListView_SetColumnWidth(v,0,r.right*3/4);ListView_SetColumnWidth(v,1,r.right-r.right*3/4-3);}
 else{int available=r.right-GetSystemMetrics(SM_CXVSCROLL)-4;
 int cols=max(1,available/(edge+px*3));
 ListView_SetIconSpacing(v,available/cols,edge+px*4);ListView_Arrange(v,LVA_DEFAULT);}
 if(i>=0){
  ListView_SetItemState(v,i,LVIS_SELECTED|LVIS_FOCUSED,LVIS_SELECTED|LVIS_FOCUSED);
  ListView_EnsureVisible(v,i,FALSE);
 }
 HWND hdr=ListView_GetHeader(v);if(hdr)SetWindowSubclass(hdr,surfaceProc,2,1);
}
static HWND viewTips;
static void updateViewLabels(HWND w,BOOL createTips){
 HWND list=GetDlgItem(w,11);
 LVCOLUMN column={.mask=LVCF_TEXT,.pszText=(LPWSTR)TR(L"Name",L"Nome")};
 ListView_SetColumn(list,0,&column);
 column.pszText=(LPWSTR)TR(L"Type",L"Tipo");
 ListView_SetColumn(list,1,&column);
 if(!viewTips)return;
 int ids[]={17,18,90,10,15,31,49,33,59,61,67};
 LPCWSTR labels[]={TR(L"Icons",L"Ícones"),TR(L"Details",L"Detalhes"),
  TR(L"Switch theme",L"Alternar tema"),TR(L"Open a ZPR or ZTL file",L"Abrir um arquivo ZPR ou ZTL"),
  TR(L"Open containing folder",L"Abrir pasta do arquivo"),
  TR(L"Drag files onto collections, rename or delete collections",L"Arraste arquivos para coleções, renomeie ou exclua coleções"),
  SETTINGS_TITLE,TR(L"New collection",L"Nova coleção"),
  TR(L"Update collection",L"Atualizar coleção"),
  TR(L"Open imported folder or selected file location",L"Abrir pasta importada ou local do arquivo selecionado"),TR(L"Sort files",L"Ordenar arquivos")};
 for(unsigned i=0;i<ARRAYSIZE(ids);i++){
  TOOLINFOW tip={.cbSize=sizeof(tip),.uFlags=TTF_IDISHWND|TTF_SUBCLASS,
   .hwnd=w,.uId=(UINT_PTR)GetDlgItem(w,ids[i]),.lpszText=(LPWSTR)labels[i]};
  SendMessageW(viewTips,createTips?TTM_ADDTOOL:TTM_UPDATETIPTEXT,0,(LPARAM)&tip);
 }
}
static void createViews(HWND w){
 viewTips=CreateWindowExW(WS_EX_TOPMOST,TOOLTIPS_CLASSW,NULL,WS_POPUP|TTS_ALWAYSTIP|TTS_NOPREFIX,
                         CW_USEDEFAULT,CW_USEDEFAULT,CW_USEDEFAULT,CW_USEDEFAULT,w,NULL,instance,NULL);
 HWND v=GetDlgItem(w,11);
 ListView_SetExtendedListViewStyle(v,LVS_EX_FULLROWSELECT|LVS_EX_DOUBLEBUFFER|LVS_EX_LABELTIP);
 RECT grid;
 GetClientRect(v,&grid);
 edge=max(px*4,min(px*8,(grid.right-GetSystemMetrics(SM_CXVSCROLL)-4)/3-px*2));
 nextSlot=0;
 memset(thumbKeys,0,sizeof(thumbKeys));
 large=ImageList_Create(edge,edge,ILC_COLOR32,4,8);
 small=ImageList_Create(px,px,ILC_COLOR32,1,1);
 HICON icon=LoadIcon(instance,MAKEINTRESOURCE(100));
 ImageList_AddIcon(large,icon);ImageList_AddIcon(small,icon);
 projectIcon=addHostIcon(large,edge);
 if(projectIcon<0)projectIcon=ImageList_AddIcon(large,icon);
 if(addHostIcon(small,px)<0)ImageList_AddIcon(small,icon);
 ListView_SetImageList(v,large,LVSIL_NORMAL);ListView_SetImageList(v,small,LVSIL_SMALL);
 LVCOLUMN col={.mask=LVCF_TEXT|LVCF_WIDTH,.pszText=L"Name",.cx=200};
 ListView_InsertColumn(v,0,&col);col.pszText=L"Type";col.cx=75;ListView_InsertColumn(v,1,&col);
 updateViewLabels(w,TRUE);
 viewMode(w,!!pref(L"DetailsView",0));
}
static void setRowImage(HWND list,int index,int image){
 LVITEM row={.mask=LVIF_IMAGE,.iItem=index,.iImage=image};
 ListView_SetItem(list,&row);
}
static void nextThumb(HWND w){
 HWND v=GetDlgItem(w,11);
 if(reportMode){KillTimer(w,44);memset(thumbRequested,0,sizeof(thumbRequested));return;}
 int i=0;
 for(;i<displayCount;i++){
  if(!thumbRequested[i])continue;
  thumbRequested[i]=FALSE;
  if(ListView_IsItemVisible(v,i))break;
 }
 if(i==displayCount){KillTimer(w,44);return;}
 thumbAttempted[i]=TRUE;
 HBITMAP src=embedded(items[i].path);
 if(!src)return;
 BITMAP info;GetObject(src,sizeof(info),&info);
 DWORD *pixels=NULL;HBITMAP dst=squareDib(edge,&pixels);
 if(dst&&pixels&&info.bmBits&&info.bmWidth==info.bmHeight&&info.bmBitsPixel==32){
  areaScale(info.bmBits,info.bmWidth,(uint32_t*)pixels,edge);
  int slot=nextSlot;
  int image=slot+2;
  BOOL installed=FALSE;
  if(image==ImageList_GetImageCount(large)){
   installed=ImageList_Add(large,dst,NULL)==image;
   if(installed)ImageList_AddIcon(small,LoadIcon(instance,MAKEINTRESOURCE(100)));
  }else{
   installed=ImageList_Replace(large,image,dst,NULL);
   if(installed){
    int old=thumbOwner[slot];
    if(old>=0&&old<displayCount){
     thumbAttempted[old]=FALSE;
     setRowImage(v,old,0);
    }
   }
  }
  if(installed){
   thumbKeys[slot]=(ImageKey){0};
   imageKey(items[i].path,&thumbKeys[slot]);
   thumbOwner[slot]=i;
   nextSlot=(slot+1)%THUMB_SLOTS;
   setRowImage(v,i,image);
  }
 }
 if(dst)DeleteObject(dst);DeleteObject(src);
}
static void refresh(HWND w,int pos){
 HWND v=GetDlgItem(w,11);updating=TRUE;
 SendMessage(v,WM_SETREDRAW,FALSE,0);
 ListView_DeleteAllItems(v);
 for(int i=0;i<THUMB_SLOTS;i++)thumbOwner[i]=-1;
 memset(thumbRequested,0,sizeof(thumbRequested));
 memset(thumbAttempted,0,sizeof(thumbAttempted));
 // Restore chronological order before taking the date-filtered prefix.
 BOOL keep=pos<0;
 int prior=keep?-pos-1:-1;
 Entry saved={0};
 if(prior>=0&&prior<count)saved=items[prior];
 if(currentProject<0&&!searchView){
  qsort(items,count,sizeof(Entry),compare);
  if(keep)for(int j=0;j<count;j++)if(!_wcsicmp(saved.path,items[j].path)){prior=j;break;}
 }
 displayCount=filteredCount();
 int after=orderFiles(prior);
 if(keep)pos=after;
 if(currentProject<0&&!searchView){recentVisible=displayCount;InvalidateRect(GetDlgItem(w,32),NULL,FALSE);}
 InvalidateRect(GetDlgItem(w,19),NULL,FALSE);
 for(int i=0;i<displayCount;i++){
  WCHAR *p=wcsrchr(items[i].path,L'\\');
  LVITEM row={.mask=LVIF_TEXT|LVIF_IMAGE,.iItem=i,.iImage=cachedRowImage(items[i].path,i),.pszText=p?p+1:items[i].path};
  ListView_InsertItem(v,&row);
  WCHAR *ext=typeOf(items[i].path)==1?L"ZPR":L"ZTL";ListView_SetItemText(v,i,1,ext);
 }
 if(displayCount)ListView_SetItemState(v,min(pos,displayCount-1),LVIS_SELECTED|LVIS_FOCUSED,LVIS_SELECTED|LVIS_FOCUSED);
 viewMode(w,reportMode);
 SendMessage(v,WM_SETREDRAW,TRUE,0);
 updating=FALSE;
 InvalidateRect(v,NULL,FALSE);
 details(w);
}
static HWND datePopup;
static DWORD menuToggleTime;
enum { DATE_CHOSEN=WM_APP+18 };
static void dateLabel(HWND w){
 WCHAR title[32];
 swprintf(title,32,L"%ls  \x25be",dateText(dateFilter));
 SetDlgItemTextW(w,20,title);
}
static void initDates(HWND w){
 DWORD days=pref(L"HistoryDays",3);
 dateFilter=1;
 for(int i=0;i<(int)ARRAYSIZE(dates);i++)
  if(days==(DWORD)dates[i].days)dateFilter=i;
 dateLabel(w);
}
static unsigned menuCount(void){return sortMenu?ARRAYSIZE(sortLabels):ARRAYSIZE(dates);}
static LPCWSTR menuText(int index){return sortMenu?sortLabels[index][portuguese?1:0]:dateText(index);}
static void closeDates(HWND w,BOOL commit){
 HWND owner=GetWindow(w,GW_OWNER);
 int choice=(int)SendDlgItemMessage(w,44,LB_GETCURSEL,0,0);
 DestroyWindow(w);
 SetFocus(GetDlgItem(owner,sortMenu?67:20));
 if(commit&&choice>=0&&choice<(int)menuCount())
  SendMessage(owner,DATE_CHOSEN,choice,sortMenu);
}
static LRESULT CALLBACK dateKeys(HWND c,UINT msg,WPARAM wp,LPARAM lp,UINT_PTR id,DWORD_PTR unused){
 if(msg==WM_NCDESTROY)RemoveWindowSubclass(c,dateKeys,id);
 if(msg==WM_GETDLGCODE&&lp){
  MSG *key=(MSG*)lp;
  if(key->message==WM_KEYDOWN&&(key->wParam==VK_RETURN||key->wParam==VK_ESCAPE))
   return DLGC_WANTALLKEYS;
 }
 if(msg==WM_KEYDOWN&&(wp==VK_RETURN||wp==VK_ESCAPE)){
  closeDates(GetParent(c),wp==VK_RETURN);
  return 0;
 }
 if(msg==WM_LBUTTONUP){
  DWORD hit=SendMessage(c,LB_ITEMFROMPOINT,0,lp);
  if(!HIWORD(hit)){
   SendMessage(c,LB_SETCURSEL,LOWORD(hit),0);
   closeDates(GetParent(c),TRUE);
  }
  return 0;
 }
 return DefSubclassProc(c,msg,wp,lp);
}
#include "popupFrame.h"
static INT_PTR CALLBACK dateProc(HWND w,UINT msg,WPARAM wp,LPARAM lp){
 if(msg==WM_INITDIALOG){
  HWND list=GetDlgItem(w,44);
  RECT anchor,area;
  GetWindowRect(GetDlgItem((HWND)lp,sortMenu?67:20),&anchor);
  MONITORINFO monitor={.cbSize=sizeof(monitor)};
  if(GetMonitorInfo(MonitorFromRect(&anchor,MONITOR_DEFAULTTONEAREST),&monitor))area=monitor.rcWork;
  else SystemParametersInfo(SPI_GETWORKAREA,0,&area,0);
  int pad=max(6,px/2),row=px*2,width=anchor.right-anchor.left;
  if(sortMenu)width=min(area.right-area.left,px*16);
  int height=row*(int)menuCount()+pad*2;
  int y=anchor.bottom+pad;
  if(y+height>area.bottom)y=anchor.top-height-pad;
  y=max(area.top,min(area.bottom-height,y));
  MoveWindow(list,pad,pad,width-2*pad,height-2*pad,FALSE);
  SendMessage(list,LB_SETITEMHEIGHT,0,row);
  for(int i=0;i<(int)menuCount();i++)SendMessage(list,LB_ADDSTRING,0,(LPARAM)menuText(i));
  SendMessage(list,LB_SETCURSEL,(sortMenu?sortChoice/2:dateFilter),0);
  SetWindowSubclass(list,dateKeys,1,0);
  SetWindowPos(w,HWND_TOP,sortMenu?max(area.left,min(area.right,anchor.right)-width):anchor.left,y,width,height,SWP_NOACTIVATE);

  return TRUE;
 }
 if(msg==WM_COMMAND&&LOWORD(wp)==44&&HIWORD(wp)==LBN_SELCHANGE){
  if(GetWindowLongW(w,GWL_EXSTYLE)&WS_EX_LAYERED)paintPopup(w);
  return TRUE;
 }
 if(msg==WM_ACTIVATE&&LOWORD(wp)==WA_INACTIVE){
  RECT button;
  POINT cursor;
  if((GetKeyState(VK_LBUTTON)&0x8000)&&GetCursorPos(&cursor)&&
     GetWindowRect(GetDlgItem(GetWindow(w,GW_OWNER),sortMenu?67:20),&button)&&PtInRect(&button,cursor))
   menuToggleTime=GetTickCount();
  DestroyWindow(w);
  return TRUE;
 }
 if(msg==WM_NCDESTROY){datePopup=NULL;return FALSE;}
 if(msg==WM_CLOSE||(msg==WM_COMMAND&&LOWORD(wp)==IDCANCEL)){closeDates(w,FALSE);return TRUE;}
 if(msg==WM_ERASEBKGND){
  RECT area;GetClientRect(w,&area);
  HDC dc=(HDC)wp;
  COLORREF border=dark?0x515151:0xd0d0d0;
  fill(dc,area,border);
  InflateRect(&area,-1,-1);
  fill(dc,area,SURFACE);
  return TRUE;
 }
 if(msg==WM_CTLCOLORLISTBOX){
  SetDCBrushColor((HDC)wp,SURFACE);
  return (INT_PTR)GetStockObject(DC_BRUSH);
 }
 if(msg==WM_DRAWITEM&&wp==44){
  DRAWITEMSTRUCT *d=(DRAWITEMSTRUCT*)lp;
  if(d->itemID>=menuCount())return TRUE;
  RECT r=d->rcItem;
  fill(d->hDC,r,SURFACE);
  if(d->itemState&ODS_SELECTED){
   RECT row=r;InflateRect(&row,-1,-1);
   fillRoundedHighlight(d->hDC,row,px/2,dark?0x373737:0xe8e8e8);
  }
  if(d->itemID==(UINT)(sortMenu?sortChoice/2:dateFilter)){
   RECT check=r;check.right=check.left+px*2;
   label(d->hDC,check,L"\x2713",ACCENT,DT_CENTER);
   if(sortMenu){
    RECT arrow=r;arrow.left=r.right-2*px;
    label(d->hDC,arrow,descendingSort(sortChoice)?L"\x2193":L"\x2191",ACCENT,DT_CENTER);
    r.right=arrow.left;
   }
  }
  r.left+=px*2;
  label(d->hDC,r,menuText(d->itemID),FG,DT_LEFT);
  return TRUE;
 }
 return FALSE;
}
static void showDates(HWND w,BOOL sorting){
 if(menuToggleTime){
  DWORD elapsed=GetTickCount()-menuToggleTime;
  menuToggleTime=0;
  if(elapsed<350&&sortMenu==sorting)return;
 }
 if(datePopup){DestroyWindow(datePopup);return;}
 sortMenu=sorting;
 datePopup=CreateDialogParam(instance,MAKEINTRESOURCE(104),w,dateProc,(LPARAM)w);
 if(datePopup){
  LONG ex=GetWindowLongW(datePopup,GWL_EXSTYLE);
  SetWindowLongW(datePopup,GWL_EXSTYLE,ex|WS_EX_LAYERED);
  if(!paintPopup(datePopup)){
   SetWindowLongW(datePopup,GWL_EXSTYLE,ex);
   DWORD corners=2;
   DwmSetWindowAttribute(datePopup,33,&corners,sizeof corners);
  }
  ShowWindow(datePopup,SW_SHOW);
  if(datePopup)SetFocus(GetDlgItem(datePopup,44));
 }
}
static LRESULT drawGrid(NMLVCUSTOMDRAW *draw){
 NMCUSTOMDRAW *custom=&draw->nmcd;
 if(custom->dwDrawStage==CDDS_PREPAINT)return reportMode?CDRF_DODEFAULT:CDRF_NOTIFYITEMDRAW;
 if(custom->dwDrawStage!=CDDS_ITEMPREPAINT||custom->dwItemSpec>=(DWORD_PTR)displayCount)return CDRF_DODEFAULT;
 HWND list=custom->hdr.hwndFrom;
 int index=(int)custom->dwItemSpec;
 if(!thumbAttempted[index]&&!thumbRequested[index]&&typeOf(items[index].path)==2){
  thumbRequested[index]=TRUE;
  SetTimer(GetParent(list),44,55,NULL);
 }
 RECT icon;
 LVITEM item={.mask=LVIF_IMAGE|LVIF_STATE,.iItem=index,.stateMask=LVIS_SELECTED};
 if(!ListView_GetItem(list,&item)||!ListView_GetItemRect(list,index,&icon,LVIR_ICON))return CDRF_DODEFAULT;
 HDC dc=custom->hdc;
 int saved=SaveDC(dc);
 int center=(icon.left+icon.right)/2;
 int half=LOWORD(ListView_GetItemSpacing(list,FALSE))/2-px/3;
 int y=icon.top+px/2;
 int imageX=center-edge/2;
 RECT image={imageX,y,imageX+edge,y+edge};
 BOOL active=item.state&LVIS_SELECTED;
 COLORREF face=SURFACE;
 if(active||ListView_GetHotItem(list)==index){
  face=active?(dark?RGB(33,47,56):RGB(220,239,251)):(dark?0x2b2b2b:0xf1f1f1);
  RECT highlight=image;
  int padding=px/2;
  InflateRect(&highlight,padding,padding);
  fill(dc,highlight,active?ACCENT:face);
  softenCorners(dc,highlight,px/2+padding,SURFACE,active?ACCENT:face);
  if(active){
   InflateRect(&highlight,-1,-1);
   fillRoundedHighlight(dc,highlight,max(1,px/2+padding-1),face);
  }
 }
 ImageList_Draw(large,item.iImage,dc,imageX,y,ILD_TRANSPARENT);
 softenCorners(dc,image,px/2,face,CLR_INVALID);
 RECT name={center-half,y+edge+px/2,center+half,y+edge+px*5/2};
 SelectObject(dc,(HFONT)SendMessage(list,WM_GETFONT,0,0));
 label(dc,name,basenameOf(items[index].path),FG,DT_CENTER);
 RestoreDC(dc,saved);
 return CDRF_SKIPDEFAULT;
}
