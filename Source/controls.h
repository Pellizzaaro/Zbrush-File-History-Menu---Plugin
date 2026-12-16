#include "toolbarIcons.h"
static COLORREF blendCorner(COLORREF inside,COLORREF outside,int coverage){
 int remainder=16-coverage;
 return RGB((GetRValue(inside)*coverage+GetRValue(outside)*remainder+8)/16,
            (GetGValue(inside)*coverage+GetGValue(outside)*remainder+8)/16,
            (GetBValue(inside)*coverage+GetBValue(outside)*remainder+8)/16);
}
/* Paint only the corner pixels. Samples are at the centers of a 4x4 grid. */
static void softenCorners(HDC dc,RECT r,int radius,COLORREF outside,COLORREF inside){
 radius=min(radius,min(r.right-r.left,r.bottom-r.top)/2);
 if(radius<=0)return;
 int center=8*radius,limit=center*center;
 for(int y=0;y<radius;y++)for(int x=0;x<radius;x++){
  int dx=center-8*x,dy=center-8*y;
  if(outside!=CLR_INVALID&&(dx-1)*(dx-1)+(dy-1)*(dy-1)<=limit)continue;
  int coverage=0;
  for(int j=1;j<8;j+=2)for(int i=1;i<8;i+=2)
   coverage+=(dx-i)*(dx-i)+(dy-j)*(dy-j)<=limit;
  int xs[]={r.left+x,r.right-1-x},ys[]={r.top+y,r.bottom-1-y};
  if(!coverage&&outside==CLR_INVALID)continue;
  for(int j=0;j<2;j++)for(int i=0;i<2;i++){
   COLORREF pixel=inside;
   if(coverage&&inside==CLR_INVALID)pixel=GetPixel(dc,xs[i],ys[j]);
   COLORREF background=outside;
   if(outside==CLR_INVALID&&coverage<16)background=GetPixel(dc,xs[i],ys[j]);
   if((!coverage||pixel!=CLR_INVALID)&&(coverage==16||background!=CLR_INVALID))
    SetPixelV(dc,xs[i],ys[j],coverage?blendCorner(pixel,background,coverage):background);
  }
 }
}
static void fillRoundedHighlight(HDC dc,RECT r,int radius,COLORREF color){
 radius=min(radius,min(r.right-r.left,r.bottom-r.top)/2);
 if(radius<=0)return;
 RECT horizontal={r.left,r.top+radius,r.right,r.bottom-radius};
 RECT vertical={r.left+radius,r.top,r.right-radius,r.bottom};
 HBRUSH brush=GetStockObject(DC_BRUSH);
 SetDCBrushColor(dc,color);
 FillRect(dc,&horizontal,brush);
 FillRect(dc,&vertical,brush);
 softenCorners(dc,r,radius,CLR_INVALID,color);
}
/* Paint vector geometry at 4x, then average each pixel. Text stays at native resolution. */
static void chrome(HDC dc,RECT r,int mode,BOOL active,BOOL hot,BOOL focus,COLORREF ink,COLORREF background){
 int w=r.right-r.left,h=r.bottom-r.top;
 if(w<=0||h<=0||w>4096||h>512)return;
 BITMAPINFO bi={0};bi.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);bi.bmiHeader.biWidth=w*4;
 bi.bmiHeader.biHeight=-4*h;bi.bmiHeader.biPlanes=1;bi.bmiHeader.biBitCount=32;
 DWORD *bits=NULL;HBITMAP bmp=CreateDIBSection(dc,&bi,DIB_RGB_COLORS,(void**)&bits,NULL,0);
 HDC m=CreateCompatibleDC(dc);
 if(bmp&&m&&bits){
  HGDIOBJ old=SelectObject(m,bmp);SelectObject(m,GetStockObject(NULL_PEN));SelectObject(m,GetStockObject(DC_BRUSH));
  RECT all={0,0,w*4,h*4};SetDCBrushColor(m,background);FillRect(m,&all,GetStockObject(DC_BRUSH));
  int radius=max(12,h*2);
  COLORREF border=mode==6?(dark?RGB(111,73,77):RGB(189,134,136)):
                           mode==5?(dark?RGB(107,77,80):RGB(183,139,141)):
                           mode==2?(dark?0xbcbcbc:0x666666):(dark?0x595959:0xbababa);
  SetDCBrushColor(m,focus?FG:active?ink:border);
  RoundRect(m,0,0,w*4+1,h*4+1,radius,radius);
  COLORREF face=active?(dark?0xe6e6e6:0x303030):dark?(hot?0x505050:0x363636):(hot?0xe5e5e5:0xffffff);
  if(mode==5)face=dark?(hot?RGB(87,56,61):RGB(68,47,51)):
                       (hot?RGB(233,202,205):RGB(244,222,224));
  if(mode==6)face=dark?(hot?RGB(91,52,58):RGB(71,44,49)):
                       (hot?RGB(237,198,202):RGB(247,219,222));
  int pad=active?0:4;
  SetDCBrushColor(m,face);RoundRect(m,pad,pad,w*4-pad+1,h*4-pad+1,radius-2*pad,radius-2*pad);
  if(mode==1||mode==3||mode==4||(mode>=7&&mode<=13)){
   if((mode==3||mode==4)&&!active&&!focus&&!hot){
    SetDCBrushColor(m,background);
    FillRect(m,&all,GetStockObject(DC_BRUSH));
   }
   toolbarIcon(m,w,h,mode,ink,face);
  }else if(mode==2&&active){
   HPEN pen=CreatePen(PS_SOLID,max(5,h/2),ink);HGDIOBJ prev=SelectObject(m,pen);
   POINT pts[]={{w*9/10,h*2},{w*17/10,h*28/10},{w*31/10,h*12/10}};
   Polyline(m,pts,3);SelectObject(m,prev);DeleteObject(pen);
  }
  GdiFlush();SelectObject(m,old);
  for(int y=0;y<h;y++)for(int x=0;x<w;x++){
   unsigned red=0,green=0,blue=0;
   for(int j=0;j<4;j++)for(int k=0;k<4;k++){
    DWORD pixel=bits[(y*4+j)*4*w+x*4+k];
    red+=(pixel>>16)&255;green+=(pixel>>8)&255;blue+=pixel&255;
   }
   bits[y*w+x]=(((red+8)/16)<<16)|(((green+8)/16)<<8)|((blue+8)/16);
  }
  bi.bmiHeader.biWidth=w;bi.bmiHeader.biHeight=-h;
  SetDIBitsToDevice(dc,r.left,r.top,w,h,0,0,0,h,bits,&bi,DIB_RGB_COLORS);
 }
 if(m)DeleteDC(m);if(bmp)DeleteObject(bmp);
}
static LRESULT CALLBACK checkProc(HWND c,UINT msg,WPARAM a,LPARAM b,UINT_PTR id,DWORD_PTR data){
 if(msg==WM_NCDESTROY)RemoveWindowSubclass(c,checkProc,id);
 if(msg==WM_PAINT||msg==WM_PRINTCLIENT){
  PAINTSTRUCT ps;HDC dc=msg==WM_PAINT?BeginPaint(c,&ps):(HDC)a;int saved=SaveDC(dc);
  RECT r;GetClientRect(c,&r);SetDCBrushColor(dc,BG);FillRect(dc,&r,GetStockObject(DC_BRUSH));
  HFONT font=(HFONT)SendMessage(c,WM_GETFONT,0,0);if(font)SelectObject(dc,font);
  TEXTMETRIC tm;GetTextMetrics(dc,&tm);int n=min(r.bottom-4,max(14,tm.tmHeight)),y=(r.bottom-n)/2;
  RECT box={1,y,1+n,y+n};BOOL checked=SendMessage(c,BM_GETCHECK,0,0)==BST_CHECKED;
  BOOL focus=GetFocus()==c&&!(SendMessage(c,WM_QUERYUISTATE,0,0)&UISF_HIDEFOCUS);
  chrome(dc,box,2,checked,!!(SendMessage(c,BM_GETSTATE,0,0)&(BST_PUSHED|BST_HOT)),focus,BG,BG);
  WCHAR label[256];GetWindowText(c,label,256);SetTextColor(dc,IsWindowEnabled(c)?FG:0x909090);SetBkMode(dc,TRANSPARENT);
  r.left=n+n/2+1;DrawText(dc,label,-1,&r,DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);
  if(focus)DrawFocusRect(dc,&r);
  RestoreDC(dc,saved);if(msg==WM_PAINT)EndPaint(c,&ps);return 0;
 }
 LRESULT result=DefSubclassProc(c,msg,a,b);
 if(msg==BM_SETCHECK||msg==WM_SETFOCUS||msg==WM_KILLFOCUS||msg==WM_SETTEXT||msg==WM_ENABLE)InvalidateRect(c,NULL,FALSE);
 return result;
}
/* Use the native controls for input and accessibility, and paint the
   closed selectors and details header with the active dialog palette. */
static LRESULT CALLBACK surfaceProc(HWND c,UINT msg,WPARAM a,LPARAM b,UINT_PTR id,DWORD_PTR header){
 if(msg==WM_NCDESTROY)RemoveWindowSubclass(c,surfaceProc,id);
 if(msg==WM_ERASEBKGND)return 1;
 if(msg==WM_PAINT||msg==WM_PRINTCLIENT){
  PAINTSTRUCT ps;HDC dc=msg==WM_PAINT?BeginPaint(c,&ps):(HDC)a;
  int saved=SaveDC(dc);RECT r;GetClientRect(c,&r);
  HFONT font=(HFONT)SendMessage(c,WM_GETFONT,0,0);if(font)SelectObject(dc,font);
  SetTextColor(dc,IsWindowEnabled(c)?FG:0x909090);SetBkMode(dc,TRANSPARENT);
  WCHAR text[1024]={0};
  if(header){
   SetDCBrushColor(dc,dark?0x303030:0xeaeaea);FillRect(dc,&r,GetStockObject(DC_BRUSH));
   for(int i=0;i<Header_GetItemCount(c);i++){
    RECT col;HDITEM it={.mask=HDI_TEXT,.pszText=text,.cchTextMax=1024};
    if(!Header_GetItem(c,i,&it)||!Header_GetItemRect(c,i,&col))continue;
    col.left+=8;col.right-=4;DrawText(dc,text,-1,&col,DT_SINGLELINE|DT_VCENTER|DT_END_ELLIPSIS|DT_NOPREFIX);
   }
  }else{
   BOOL focus=GetFocus()==c&&!(SendMessage(c,WM_QUERYUISTATE,0,0)&UISF_HIDEFOCUS);
   chrome(dc,r,0,FALSE,FALSE,focus,FG,BG);
   GetWindowText(c,text,1024);int height=r.bottom;
   r.left+=height/3;r.right-=height;
   DrawText(dc,text,-1,&r,DT_SINGLELINE|DT_VCENTER|DT_PATH_ELLIPSIS|DT_NOPREFIX);
   int x=r.right+height/2,y=height/2,d=max(3,height/7);
   HPEN pen=CreatePen(PS_SOLID,max(1,height/17),FG);HGDIOBJ old=SelectObject(dc,pen);
   POINT arrow[]={{x-d,y-d/2},{x,y+d/2},{x+d,y-d/2}};Polyline(dc,arrow,3);
   SelectObject(dc,old);DeleteObject(pen);
  }
  RestoreDC(dc,saved);if(msg==WM_PAINT)EndPaint(c,&ps);return 0;
 }
 LRESULT result=DefSubclassProc(c,msg,a,b);
 if(msg==CB_SETCURSEL||msg==WM_KILLFOCUS||msg==WM_SETFOCUS||msg==WM_ENABLE||msg==WM_LBUTTONUP||msg==WM_KEYUP)InvalidateRect(c,NULL,FALSE);
 return result;
}
