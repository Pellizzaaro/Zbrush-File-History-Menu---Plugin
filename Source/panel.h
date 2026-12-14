#define WELL SURFACE
#define MUTED FG
static BOOL startupOn,busy;
static HBITMAP bitmap;
static WCHAR caption[70];
static int px;
static void fill(HDC dc,RECT r,COLORREF c){
 SetDCBrushColor(dc,c);FillRect(dc,&r,GetStockObject(DC_BRUSH));
}
static void label(HDC dc,RECT r,LPCWSTR s,COLORREF c,UINT flags){
 SetBkMode(dc,TRANSPARENT);SetTextColor(dc,c);
 DrawText(dc,s,-1,&r,DT_NOPREFIX|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS|flags);
}
static HBITMAP thumbnail(WCHAR *path){
 IShellItemImageFactory *f=NULL;HBITMAP bm=NULL;
 SIZE size={512,512};
 if(SUCCEEDED(SHCreateItemFromParsingName(path,NULL,&IID_IShellItemImageFactory,(void**)&f))){
  IShellItemImageFactory_GetImage(f,size,SIIGBF_THUMBNAILONLY|SIIGBF_BIGGERSIZEOK,&bm);
  IShellItemImageFactory_Release(f);
 }
 return bm;
}
#include "embedded.h"
static void preview(HWND w){
 int i=selected(w);
 if(bitmap){DeleteObject(bitmap);bitmap=NULL;}
 wcscpy(caption,L"No preview available");
 if(i>=0){
  WCHAR image[MAX_PATH]={0},*path=items[i].path;
  bitmap=embedded(path);
  if(bitmap)wcscpy(caption,L"Embedded preview");
  if(!bitmap){
   wcscpy(image,path);WCHAR *ext=wcsrchr(image,L'.');
   if(ext&&ext-image<MAX_PATH-5){
    LPCWSTR suffix[]={L".png",L".jpg",L".jpeg"};
    for(int k=0;k<3&&!bitmap;k++){
     if(ext-image+wcslen(suffix[k])>=MAX_PATH)continue;
     wcscpy(ext,suffix[k]);if(GetFileAttributes(image)!=INVALID_FILE_ATTRIBUTES)bitmap=thumbnail(image);
    }
    if(bitmap)wcscpy(caption,L"Companion image");
   }
  }
  if(!bitmap){bitmap=thumbnail(path);if(bitmap)wcscpy(caption,L"File thumbnail");}
 }
 InvalidateRect(GetDlgItem(w,16),NULL,FALSE);
}
static void drawItem(DRAWITEMSTRUCT *d){
 HDC dc=d->hDC;RECT r=d->rcItem;
 int id=d->CtlID,pad=px/2;
 if(id==16){
  fill(dc,r,WELL);RECT area=r;area.bottom-=2*px;InflateRect(&area,-pad,-pad);
  if(bitmap){
   BITMAP bm;GetObject(bitmap,sizeof(bm),&bm);
   if(bm.bmWidth>0&&bm.bmHeight>0){
    int x=area.right-area.left,y=MulDiv(x,bm.bmHeight,bm.bmWidth);
    if(y>area.bottom-area.top){y=area.bottom-area.top;x=MulDiv(y,bm.bmWidth,bm.bmHeight);}
    HDC tmp=CreateCompatibleDC(dc);HGDIOBJ old=SelectObject(tmp,bitmap);
    SetStretchBltMode(dc,HALFTONE);SetBrushOrgEx(dc,0,0,NULL);
    StretchBlt(dc,(area.left+area.right-x)/2,(area.top+area.bottom-y)/2,x,y,tmp,0,0,bm.bmWidth,bm.bmHeight,SRCCOPY);
    SelectObject(tmp,old);DeleteDC(tmp);
   }
   r.top=r.bottom-2*px;
  }
  label(dc,r,caption,MUTED,DT_CENTER);return;
 }
}
