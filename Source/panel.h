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
#include "cache.h"
static void preview(HWND w){
 int i=selected(w);
 bitmap=NULL;
 wcscpy(caption,TR(L"No preview available",L"Prévia indisponível"));
 if(i>=0){
  WCHAR image[MAX_PATH]={0},*path=items[i].path;
  PreviewSlot loaded={0};
  imageKey(path,&loaded.key);
  bitmap=embedded(path);
  if(!bitmap){
   wcscpy(image,path);WCHAR *ext=wcsrchr(image,L'.');
   if(ext&&ext-image<MAX_PATH-5){
    LPCWSTR suffix[]={L".png",L".jpg",L".jpeg"};
    for(int k=0;k<3&&!bitmap;k++){
     if(ext-image+wcslen(suffix[k])>=MAX_PATH)continue;
     wcscpy(ext,suffix[k]);if(GetFileAttributes(image)!=INVALID_FILE_ATTRIBUTES)bitmap=thumbnail(image);
     if(bitmap)imageKey(image,&loaded.companion);
    }
   }
  }
  if(!bitmap)bitmap=thumbnail(path);
  if(bitmap){
   PreviewSlot *slot=&previews[nextPreview++%ARRAYSIZE(previews)];
   if(slot->image)DeleteObject(slot->image);
   loaded.image=bitmap;
   *slot=loaded;
  }
 }
 InvalidateRect(GetDlgItem(w,16),NULL,FALSE);
}
static HFONT heading;
static WCHAR metadata[80],lastOpened[150],folder[MAX_PATH];
#define SECONDARY (dark?0xbfbfbf:0x555555)
#define ACCENT (dark?RGB(135,207,248):RGB(0,96,164))
static LPCWSTR basenameOf(LPCWSTR path){
 LPCWSTR slash=wcsrchr(path,L'\\');
 return slash?slash+1:path;
}
static void describeSelection(HWND w,int index){
 metadata[0]=lastOpened[0]=folder[0]=0;
 if(index>=0){
  Entry *entry=&items[index];
  wcscpy(folder,entry->path);
  WCHAR *slash=wcsrchr(folder,L'\\');
  if(!slash)folder[0]=0;
  else if(slash==folder+2&&folder[1]==L':')slash[1]=0;
  else *slash=0;
  LPCWSTR type=typeOf(entry->path)==1?L"ZPR":L"ZTL";
  wcscpy(metadata,type);
  WIN32_FILE_ATTRIBUTE_DATA info;
  if(GetFileAttributesEx(entry->path,GetFileExInfoStandard,&info)){
   double bytes=info.nFileSizeHigh*4294967296.0+info.nFileSizeLow;
   swprintf(metadata,80,L"%ls   \x00b7   %.1f MB",type,bytes/1048576.0);
  }
  SYSTEMTIME utc,local;
  WCHAR day[64],time[48];
  LCID locale=portuguese?MAKELCID(MAKELANGID(LANG_PORTUGUESE,SUBLANG_PORTUGUESE_BRAZILIAN),SORT_DEFAULT):LOCALE_USER_DEFAULT;
  if((entry->stamp.dwLowDateTime||entry->stamp.dwHighDateTime)&&FileTimeToSystemTime(&entry->stamp,&utc)&&SystemTimeToTzSpecificLocalTimeEx(NULL,&utc,&local)&&
     GetDateFormatW(locale,DATE_SHORTDATE,&local,NULL,day,64)&&
     GetTimeFormatW(locale,TIME_NOSECONDS,&local,NULL,time,48))
   swprintf(lastOpened,150,TR(L"Last opened %ls  %ls",L"Última abertura %ls  %ls"),day,time);
 }
 SetDlgItemText(w,15,*folder?folder:TR(L"Open folder",L"Abrir pasta"));
 InvalidateRect(GetDlgItem(w,15),NULL,FALSE);
}
static void paintMainBackground(HWND w,HDC dc){
 RECT client;
 GetClientRect(w,&client);
 fill(dc,client,BG);
 const RECT columns[]={{12,9,leftEnd,PANEL_BOTTOM},{leftEnd+8,9,rightStart-8,PANEL_BOTTOM}};
 for(unsigned i=0;i<ARRAYSIZE(columns);i++){
  RECT panel=columns[i];
  RECT divider={panel.left+7,36,panel.right-7,37};
  MapDialogRect(w,&panel);
  MapDialogRect(w,&divider);
  fill(dc,panel,SURFACE);
  softenCorners(dc,panel,px,BG,SURFACE);
  divider.bottom=divider.top+1;
  fill(dc,divider,PANEL_DIVIDER);
 }
}
static void paintPanel(HWND w,DRAWITEMSTRUCT *d){
 HDC dc=d->hDC;
 RECT r=d->rcItem;
 int saved=SaveDC(dc);
 HFONT normal=(HFONT)SendMessage(w,WM_GETFONT,0,0);
 SelectObject(dc,normal);
 if(d->CtlID==30){
  fill(dc,r,SURFACE);
  fillRoundedHighlight(dc,r,px/2,SEARCH_FACE);
  int x=px,y=r.bottom/2,rad=max(3,px/3);
  HPEN line=CreatePen(PS_SOLID,max(1,px/8),SECONDARY);
  HGDIOBJ prior=SelectObject(dc,line);
  SelectObject(dc,GetStockObject(NULL_BRUSH));
  Ellipse(dc,x-rad,y-rad,x+rad,y+rad);
  MoveToEx(dc,x+rad/2,y+rad/2,NULL);LineTo(dc,x+rad+rad/2,y+rad+rad/2);
  SelectObject(dc,prior);DeleteObject(line);
 }else if(d->CtlID==19){
  fill(dc,r,SURFACE);
  if(heading)SelectObject(dc,heading);
  WCHAR title[80];
  GetDlgItemText(w,d->CtlID,title,80);
  if(d->CtlID==19){
   WCHAR total[16];swprintf(total,16,L"%d",displayCount);
   SIZE size;
   GetTextExtentPoint32W(dc,title,wcslen(title),&size);
   if(r.right-r.left<px*6){label(dc,r,total,SECONDARY,DT_CENTER);RestoreDC(dc,saved);return;}
   r.right=min(r.right-px*3,r.left+size.cx+2);
   label(dc,r,title,FG,DT_LEFT);
   SelectObject(dc,normal);
   r.left=r.right+px/2;r.right=d->rcItem.right;
   label(dc,r,total,SECONDARY,DT_LEFT);
  }else label(dc,r,title,FG,DT_LEFT);
 }else if(d->CtlID==24){
  fill(dc,r,dark?0x414141:0xd5d5d5);
 }else if(d->CtlID==15){
  fill(dc,r,WELL);
  if(*folder){
   int x=r.left+px,y=(r.top+r.bottom-px)/2;
   SelectObject(dc,GetStockObject(DC_PEN));
   SetDCPenColor(dc,FG);
   SelectObject(dc,GetStockObject(NULL_BRUSH));
   RoundRect(dc,x,y+px/4,x+px*5/4,y+px,max(2,px/4),max(2,px/4));
   MoveToEx(dc,x,y+px/4,NULL);LineTo(dc,x,y);LineTo(dc,x+px/2,y);LineTo(dc,x+px*3/4,y+px/4);
   if(d->itemState&ODS_FOCUS)DrawFocusRect(dc,&r);
   r.left=x+px*2;r.right-=px;
   SetBkMode(dc,TRANSPARENT);SetTextColor(dc,ACCENT);
   DrawTextW(dc,folder,-1,&r,DT_PATH_ELLIPSIS|DT_SINGLELINE|DT_VCENTER|DT_NOPREFIX);
  }
 }else{
  fill(dc,r,WELL);
  int index=selected(w);
  if(index<0||index>=displayCount){
   label(dc,r,caption,SECONDARY,DT_CENTER);
  }else{
   r.left+=px;r.right-=px;
   RECT line=r;
   line.top+=px/2;line.bottom=line.top+2*px;
   if(heading)SelectObject(dc,heading);
   label(dc,line,basenameOf(items[index].path),FG,DT_LEFT);
   SelectObject(dc,normal);
   line.top=line.bottom;line.bottom+=px*3/2;
   label(dc,line,metadata,SECONDARY,DT_LEFT);
   RECT divider={r.left,line.bottom,r.right,line.bottom+1};
   fill(dc,divider,PANEL_DIVIDER);
   r.top=line.bottom+px/2;
   line.bottom=r.bottom;line.top=r.bottom-2*px;
   label(dc,line,lastOpened,SECONDARY,DT_LEFT);
   r.bottom=line.top-px/2;
   if(bitmap){
    BITMAP bm;
    if(GetObject(bitmap,sizeof(bm),&bm)&&bm.bmWidth>0&&bm.bmHeight>0){
     int width=r.right-r.left,height=MulDiv(width,bm.bmHeight,bm.bmWidth);
     if(height>r.bottom-r.top){height=r.bottom-r.top;width=MulDiv(height,bm.bmWidth,bm.bmHeight);}
     HDC tmp=CreateCompatibleDC(dc);
     HGDIOBJ old=SelectObject(tmp,bitmap);
     SetStretchBltMode(dc,HALFTONE);SetBrushOrgEx(dc,0,0,NULL);
     int x=(r.left+r.right-width)/2,y=(r.top+r.bottom-height)/2;
     RECT image={x,y,x+width,y+height};

     StretchBlt(dc,x,y,width,height,tmp,0,0,bm.bmWidth,bm.bmHeight,SRCCOPY);
     SelectObject(tmp,old);DeleteDC(tmp);
     softenCorners(dc,image,px,WELL,CLR_INVALID);
    }
   }else label(dc,r,caption,SECONDARY,DT_CENTER);
  }
 }
 if(d->CtlID==15||d->CtlID==16){
  RECT corners=d->rcItem;
  // The preview and folder link share one continuous surface.
  if(d->CtlID==15)corners.top-=px*2;
  else corners.bottom+=px*2;
  RECT bounds=d->rcItem;
  IntersectClipRect(dc,bounds.left,bounds.top,bounds.right,bounds.bottom);
  softenCorners(dc,corners,px,BG,WELL);
 }
 RestoreDC(dc,saved);
}

static void drawPanel(HWND w,DRAWITEMSTRUCT *d){
 RECT r=d->rcItem;
 int width=r.right-r.left,height=r.bottom-r.top;
 HDC buffer=CreateCompatibleDC(d->hDC);
 HBITMAP frame=buffer?CreateCompatibleBitmap(d->hDC,width,height):NULL;
 if(frame){
  HGDIOBJ old=SelectObject(buffer,frame);
  SetViewportOrgEx(buffer,-r.left,-r.top,NULL);
  DRAWITEMSTRUCT copy=*d;
  copy.hDC=buffer;
  paintPanel(w,&copy);
  BitBlt(d->hDC,r.left,r.top,width,height,buffer,r.left,r.top,SRCCOPY);
  SelectObject(buffer,old);
  DeleteObject(frame);
 }else paintPanel(w,d);
 if(buffer)DeleteDC(buffer);
}
