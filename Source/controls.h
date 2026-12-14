/* Paint vector geometry at 4x, then average each pixel. Text stays at native resolution. */
static void chrome(HDC dc,RECT r,int mode,BOOL active,BOOL hot,BOOL focus,COLORREF ink){
 int w=r.right-r.left,h=r.bottom-r.top;
 if(w<=0||h<=0||w>4096||h>512)return;
 BITMAPINFO bi={0};bi.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);bi.bmiHeader.biWidth=w*4;
 bi.bmiHeader.biHeight=-4*h;bi.bmiHeader.biPlanes=1;bi.bmiHeader.biBitCount=32;
 DWORD *bits=NULL;HBITMAP bmp=CreateDIBSection(dc,&bi,DIB_RGB_COLORS,(void**)&bits,NULL,0);
 HDC m=CreateCompatibleDC(dc);
 if(bmp&&m&&bits){
  HGDIOBJ old=SelectObject(m,bmp);SelectObject(m,GetStockObject(NULL_PEN));SelectObject(m,GetStockObject(DC_BRUSH));
  RECT all={0,0,w*4,h*4};SetDCBrushColor(m,BG);FillRect(m,&all,GetStockObject(DC_BRUSH));
  int radius=max(10,h*(mode==2?2:1));
  SetDCBrushColor(m,focus?FG:active?ink:mode==2?(dark?0xbcbcbc:0x666666):dark?0x595959:0xbababa);
  RoundRect(m,0,0,w*4+1,h*4+1,radius,radius);
  COLORREF face=active?(dark?0xe6e6e6:0x303030):dark?(hot?0x505050:0x363636):(hot?0xe5e5e5:0xffffff);
  int pad=active?0:4;
  SetDCBrushColor(m,face);RoundRect(m,pad,pad,w*4-pad+1,h*4-pad+1,radius-2*pad,radius-2*pad);
  if(mode==3||mode==4){
   int x=2*w,y=2*h,q=h;
   if(!active&&!focus&&!hot){SetDCBrushColor(m,BG);FillRect(m,&all,GetStockObject(DC_BRUSH));}
   SetDCBrushColor(m,ink);
   if(mode==3){
    for(int j=0;j<2;j++)for(int i=0;i<2;i++){
     int l=x-q+i*(q+q/7),t=y-q+j*(q+q/7);
     RoundRect(m,l,t,l+q-q/7,t+q-q/7,q/5,q/5);
    }
   }else for(int j=-1;j<=1;j++){
    int t=y+j*(q*3/4),d=max(3,q/8);
    RoundRect(m,x-q,t-d,x-q+2*d,t+d,d,d);
    RoundRect(m,x-q+4*d,t-d,x+q,t+d,d,d);
   }
  }else if(mode==1){
   int x=2*w,y=2*h,s=h;
   SetDCBrushColor(m,ink);Ellipse(m,x-s,y-s,x+s+1,y+s+1);
   SetDCBrushColor(m,face);int t=s-max(5,h/7);
   IntersectClipRect(m,x,y-s,x+s+1,y+s+1);Ellipse(m,x-t,y-t,x+t+1,y+t+1);
  }else if(mode==2&&active){
   HPEN pen=CreatePen(PS_SOLID,max(5,h/2),ink);HGDIOBJ prev=SelectObject(m,pen);
   POINT pts[]={{w*9/10,h*2},{w*17/10,h*28/10},{w*31/10,h*12/10}};
   Polyline(m,pts,3);SelectObject(m,prev);DeleteObject(pen);
  }
  GdiFlush();SelectObject(m,old);
  for(int y=0;y<h;y++)for(int x=0;x<w;x++){
   unsigned sum=0;
   for(int j=0;j<4;j++)for(int k=0;k<4;k++)sum+=bits[(y*4+j)*4*w+x*4+k]&255;
   bits[y*w+x]=((sum+8)/16)*0x010101;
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
  chrome(dc,box,2,checked,!!(SendMessage(c,BM_GETSTATE,0,0)&(BST_PUSHED|BST_HOT)),focus,BG);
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
   chrome(dc,r,0,FALSE,FALSE,GetFocus()==c,FG);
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
