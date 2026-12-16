// One premultiplied BGRA surface includes both the border and rounded edge.
static DWORD cornerSample(int x,int y,int radius,COLORREF face,COLORREF border){
 int outer=radius*8,inner=outer-8,n=0,b=0;
 for(int j=1;j<8;j+=2)for(int i=1;i<8;i+=2){
  int dx=max(0,outer-x*8-i),dy=max(0,outer-y*8-j);
  int d=dx*dx+dy*dy;
  if(d<=inner*inner)n++;
  else if(d<=outer*outer)b++;
 }
 DWORD a=((n+b)*255+8)/16;
 DWORD red=(GetRValue(face)*n+GetRValue(border)*b+8)/16;
 DWORD green=(GetGValue(face)*n+GetGValue(border)*b+8)/16;
 DWORD blue=(GetBValue(face)*n+GetBValue(border)*b+8)/16;
 return (a<<24)|(red<<16)|(green<<8)|blue;
}
static BOOL paintPopup(HWND w){
 HWND list=GetDlgItem(w,44);
 RECT rect,child;
 GetWindowRect(w,&rect);GetWindowRect(list,&child);
 int width=rect.right-rect.left,height=rect.bottom-rect.top;
 if(width<=0||height<=0)return FALSE;
 HDC dc=CreateCompatibleDC(NULL);
 if(!dc)return FALSE;
 BITMAPINFO bi={0};bi.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);
 bi.bmiHeader.biWidth=width;bi.bmiHeader.biHeight=-height;bi.bmiHeader.biPlanes=1;
 bi.bmiHeader.biBitCount=32;
 DWORD *pixels=NULL;
 HBITMAP bmp=CreateDIBSection(dc,&bi,DIB_RGB_COLORS,(void**)&pixels,NULL,0);
 if(!bmp){DeleteDC(dc);return FALSE;}
 HGDIOBJ old=SelectObject(dc,bmp),font=SelectObject(dc,(HFONT)SendMessage(list,WM_GETFONT,0,0));
 COLORREF border=dark?0x515151:0xd0d0d0;
 RECT area={0,0,width,height};
 fill(dc,area,border);InflateRect(&area,-1,-1);fill(dc,area,SURFACE);
 int selected=(int)SendMessage(list,LB_GETCURSEL,0,0);
 for(int i=0;i<(int)menuCount();i++){
  DRAWITEMSTRUCT item={.CtlID=44,.CtlType=ODT_LISTBOX,.itemID=i,.hwndItem=list,.hDC=dc,
                       .itemState=i==selected?ODS_SELECTED:0,.itemAction=ODA_DRAWENTIRE};
  if(SendMessage(list,LB_GETITEMRECT,i,(LPARAM)&item.rcItem)==LB_ERR)continue;
  OffsetRect(&item.rcItem,child.left-rect.left,child.top-rect.top);
  SendMessage(w,WM_DRAWITEM,44,(LPARAM)&item);
 }
 GdiFlush();
 for(int i=0;i<width*height;i++)pixels[i]|=0xff000000u;
 int radius=min(px,min(width,height)/2);
 for(int y=0;y<radius;y++)for(int x=0;x<radius;x++){
  DWORD c=cornerSample(x,y,radius,SURFACE,border);
  pixels[y*width+x]=pixels[y*width+width-1-x]=
  pixels[(height-1-y)*width+x]=pixels[(height-y)*width-1-x]=c;
 }
 POINT pos={rect.left,rect.top},origin={0,0};
 SIZE size={width,height};
 BLENDFUNCTION blend={AC_SRC_OVER,0,255,AC_SRC_ALPHA};
 BOOL ok=UpdateLayeredWindow(w,NULL,&pos,&size,dc,&origin,0,&blend,ULW_ALPHA);
 SelectObject(dc,font);SelectObject(dc,old);DeleteObject(bmp);DeleteDC(dc);
 return ok;
}
