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
static int thumbIndex,edge;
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
 else{ListView_SetIconSpacing(v,(r.right-GetSystemMetrics(SM_CXVSCROLL)-4)/3,edge+px*3);ListView_Arrange(v,LVA_DEFAULT);}
 if(i>=0){
  ListView_SetItemState(v,i,LVIS_SELECTED|LVIS_FOCUSED,LVIS_SELECTED|LVIS_FOCUSED);
  ListView_EnsureVisible(v,i,FALSE);
 }
 HWND hdr=ListView_GetHeader(v);if(hdr)SetWindowSubclass(hdr,surfaceProc,2,1);
}
static void createViews(HWND w){
 HWND tips=CreateWindowExW(WS_EX_TOPMOST,TOOLTIPS_CLASSW,NULL,WS_POPUP|TTS_ALWAYSTIP|TTS_NOPREFIX,CW_USEDEFAULT,CW_USEDEFAULT,CW_USEDEFAULT,CW_USEDEFAULT,w,NULL,instance,NULL);
 if(tips){
  int ids[]={17,18,90};WCHAR *labels[]={L"Icons",L"Details",L"Switch theme"};
  for(int i=0;i<3;i++){
   TOOLINFO ti={.cbSize=sizeof(ti),.uFlags=TTF_IDISHWND|TTF_SUBCLASS,.hwnd=w,.uId=(UINT_PTR)GetDlgItem(w,ids[i]),.lpszText=labels[i]};
   SendMessage(tips,TTM_ADDTOOL,0,(LPARAM)&ti);
  }
 }
 HWND v=GetDlgItem(w,11);
 ListView_SetExtendedListViewStyle(v,LVS_EX_FULLROWSELECT|LVS_EX_DOUBLEBUFFER|LVS_EX_LABELTIP);
 edge=px*5;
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
 viewMode(w,!!pref(L"DetailsView",0));
}
static void nextThumb(HWND w){
 HWND v=GetDlgItem(w,11);
 if(thumbIndex>=count){KillTimer(w,44);return;}
 int i=thumbIndex++;if(typeOf(items[i].path)==1)return;
 HBITMAP src=embedded(items[i].path);
 if(!src)return;
 BITMAP info;GetObject(src,sizeof(info),&info);
 DWORD *pixels=NULL;HBITMAP dst=squareDib(edge,&pixels);
 if(dst&&pixels&&info.bmBits&&info.bmWidth==info.bmHeight&&info.bmBitsPixel==32){
  areaScale(info.bmBits,info.bmWidth,(uint32_t*)pixels,edge);
  int image=ImageList_Add(large,dst,NULL);
  if(image>0){
   ImageList_AddIcon(small,LoadIcon(instance,MAKEINTRESOURCE(100)));
   LVITEM row={.mask=LVIF_IMAGE,.iItem=i,.iImage=image};ListView_SetItem(v,&row);
  }
 }
 if(dst)DeleteObject(dst);DeleteObject(src);
}
static void refresh(HWND w,int pos){
 HWND v=GetDlgItem(w,11);updating=TRUE;
 ListView_DeleteAllItems(v);
 while(ImageList_GetImageCount(large)>2)ImageList_Remove(large,ImageList_GetImageCount(large)-1);
 while(ImageList_GetImageCount(small)>2)ImageList_Remove(small,ImageList_GetImageCount(small)-1);
 for(int i=0;i<count;i++){
  WCHAR *p=wcsrchr(items[i].path,L'\\');
  LVITEM row={.mask=LVIF_TEXT|LVIF_IMAGE,.iItem=i,.iImage=typeOf(items[i].path)==1?projectIcon:0,.pszText=p?p+1:items[i].path};
  ListView_InsertItem(v,&row);
  WCHAR *ext=typeOf(items[i].path)==1?L"ZPR":L"ZTL";ListView_SetItemText(v,i,1,ext);
 }
 if(count)ListView_SetItemState(v,min(pos,count-1),LVIS_SELECTED|LVIS_FOCUSED,LVIS_SELECTED|LVIS_FOCUSED);
 updating=FALSE;thumbIndex=0;SetTimer(w,44,55,NULL);viewMode(w,reportMode);details(w);
}
