#include <commctrl.h>
#include <uxtheme.h>
#include <dwmapi.h>
static BOOL dark=TRUE;
static HINSTANCE module;
#define BG (dark?0x212121:0xf5f5f5)
#define FG (dark?0xeeeeee:0x202020)
#define SURFACE (dark?0x161616:0xffffff)
#define PANEL_DIVIDER (dark?0x353535:0xe1e1e1)
#include "preferences.h"
static DWORD pref(LPCWSTR name,DWORD def){
 DWORD n=sizeof(def),value;
 LONG result=RegGetValueW(HKEY_CURRENT_USER,PREFKEY,name,RRF_RT_REG_DWORD,NULL,&value,&n);
#ifdef SETUP_UI
 if(result==ERROR_FILE_NOT_FOUND){
  n=sizeof(value);
  result=RegGetValueW(HKEY_CURRENT_USER,OLDKEY,name,RRF_RT_REG_DWORD,NULL,&value,&n);
 }
#endif
 return result?def:value;
}
static void savePref(LPCWSTR name,DWORD value){
#ifndef SETUP_UI
 RegSetKeyValueW(HKEY_CURRENT_USER,PREFKEY,name,REG_DWORD,&value,sizeof value);
#endif
}
#include "controls.h"
static void applyTheme(HWND h){
 DWORD corners=2;DwmSetWindowAttribute(h,33,&corners,sizeof corners);
 COLORREF captionColor=BG;DwmSetWindowAttribute(h,35,&captionColor,sizeof captionColor);
 DwmSetWindowAttribute(h,20,&dark,sizeof dark);
 for(HWND c=GetWindow(h,GW_CHILD);c;c=GetWindow(c,GW_HWNDNEXT)){
  WCHAR cls[48];GetClassNameW(c,cls,48);
  if(!lstrcmpiW(cls,L"SysListView32")){
   HWND header=ListView_GetHeader(c);if(header)SetWindowSubclass(header,surfaceProc,2,1);
   ListView_SetBkColor(c,SURFACE);ListView_SetTextBkColor(c,SURFACE);ListView_SetTextColor(c,FG);
   SetWindowTheme(c,dark?L"DarkMode_Explorer":L"Explorer",NULL);
  }else if(!lstrcmpiW(cls,L"ListBox")){
   SetWindowTheme(c,dark?L"DarkMode_Explorer":L"Explorer",NULL);
  }else if(!lstrcmpiW(cls,L"ComboBox")){SetWindowTheme(c,dark?L"DarkMode_CFD":L"Explorer",NULL);SetWindowSubclass(c,surfaceProc,2,0);}
  else if(!lstrcmpiW(cls,L"Button")&&(GetWindowLong(c,GWL_STYLE)&BS_TYPEMASK)==BS_AUTOCHECKBOX)SetWindowSubclass(c,checkProc,1,0);
 }
 RedrawWindow(h,NULL,NULL,RDW_INVALIDATE|RDW_ERASE|RDW_ALLCHILDREN|RDW_FRAME);
}
static INT_PTR themed(HWND h,UINT m,WPARAM a,LPARAM b,HINSTANCE mod){
 if(m==WM_INITDIALOG){
#ifdef SETUP_UI
  static BOOL initialized;
  if(!initialized){dark=!!pref(L"Dark",1);initialized=TRUE;}
#else
  dark=!!pref(L"Dark",1);
#endif
  module=mod;applyTheme(h);
  for(int i=0;i<2;i++){int size=GetSystemMetrics(i?SM_CXICON:SM_CXSMICON);
   SendMessage(h,WM_SETICON,i,(LPARAM)LoadImage(mod,MAKEINTRESOURCE(100),IMAGE_ICON,size,size,LR_SHARED));}
 }
 if(m==WM_COMMAND&&LOWORD(a)==90){
  dark=!dark;savePref(L"Dark",dark);applyTheme(h);
  HWND owner=GetWindow(h,GW_OWNER);
  if(GetDlgItem(h,91)&&owner&&GetDlgItem(owner,90))applyTheme(owner);
  return TRUE;
 }
 if(m==WM_CTLCOLORDLG||m==WM_CTLCOLORSTATIC||m==WM_CTLCOLORBTN||m==WM_CTLCOLORLISTBOX||m==WM_CTLCOLOREDIT){
  HDC dc=(HDC)a;COLORREF bg=m==WM_CTLCOLORLISTBOX||m==WM_CTLCOLOREDIT||
               (m==WM_CTLCOLORSTATIC&&GetDlgCtrlID((HWND)b)==42)?SURFACE:BG;
  if(m==WM_CTLCOLOREDIT&&GetDlgCtrlID((HWND)b)==64)bg=dark?RGB(40,40,39):RGB(240,240,239);
  SetBkColor(dc,bg);SetTextColor(dc,FG);SetDCBrushColor(dc,bg);return (INT_PTR)GetStockObject(DC_BRUSH);
 }
 if(m==WM_NOTIFY&&((NMHDR*)b)->code==NM_CUSTOMDRAW){
  NMCUSTOMDRAW *d=(void*)b;HWND c=d->hdr.hwndFrom;WCHAR cls[32];GetClassName(c,cls,32);
  if(lstrcmpi(cls,L"Button")||d->dwDrawStage!=CDDS_PREPAINT)return 0;
  if((GetWindowLong(c,GWL_STYLE)&BS_TYPEMASK)==BS_AUTOCHECKBOX)return 0;
  HDC dc=d->hdc;RECT r=d->rc;int saved=SaveDC(dc);UINT f=d->uItemState;
  BOOL hot=f&(CDIS_HOT|CDIS_SELECTED),active=d->hdr.idFrom==IDOK||GetPropW(c,L"SelectedView");
  if(!IsWindowEnabled(c))active=FALSE;
  COLORREF ink=!IsWindowEnabled(c)?0x888888:active?BG:FG;
  int style=d->hdr.idFrom==17?3:d->hdr.idFrom==18?4:d->hdr.idFrom==90?1:d->hdr.idFrom==49?7:0;
  BOOL remove=((d->hdr.idFrom==14||d->hdr.idFrom==35)&&GetDlgItem(h,19)&&GetDlgItem(h,16))||d->hdr.idFrom==72;
  if(remove&&IsWindowEnabled(c))ink=dark?RGB(232,207,210):RGB(104,57,63);
  if(remove)style=d->hdr.idFrom==14?6:5;
  UINT_PTR id=d->hdr.idFrom;
  BOOL inPanel=GetDlgItem(h,19)&&((id>=31&&id<=36)||id==65||id==66||id==67||id==17||id==18||id==20||id==59||id==61);
  if(inPanel){
   switch(id){
    case 31:style=active?12:11;break;
    case 33:style=0;break;
    case 59:style=9;break;
    case 61:style=10;break;
    case 67:style=13;break;
   }
  }
  chrome(dc,r,style,active,hot,!!(f&CDIS_FOCUS),ink,inPanel?SURFACE:BG);
  if(style==0||style==5||style==6){
   WCHAR label[128];GetWindowText(c,label,128);SetBkMode(dc,TRANSPARENT);SetTextColor(dc,ink);
   SelectObject(dc,(HFONT)SendMessage(c,WM_GETFONT,0,0));DrawText(dc,label,-1,&r,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
  }
  RestoreDC(dc,saved);SetWindowLongPtr(h,DWLP_MSGRESULT,CDRF_SKIPDEFAULT);return TRUE;
 }
 return 0;
}
typedef struct{LPCWSTR text,heading;UINT flags;} Notice;
static INT_PTR CALLBACK noticeProc(HWND h,UINT m,WPARAM a,LPARAM b){
 INT_PTR t=themed(h,m,a,b,module);if(t)return t;
 if(m==WM_INITDIALOG){
  Notice *p=(Notice*)b;SetWindowText(h,p->heading);SetDlgItemText(h,91,p->text);
  UINT type=p->flags&MB_TYPEMASK;
  SetDlgItemText(h,IDYES,type?TR(L"Yes",L"Sim"):L"OK");SetDlgItemText(h,IDNO,TR(L"No",L"Não"));SetDlgItemText(h,IDCANCEL,TR(L"Cancel",L"Cancelar"));
  if(!type)ShowWindow(GetDlgItem(h,IDNO),SW_HIDE);
  if(type!=MB_YESNOCANCEL)ShowWindow(GetDlgItem(h,IDCANCEL),SW_HIDE);
  if(p->flags&MB_DEFBUTTON2){SendMessage(h,DM_SETDEFID,IDNO,0);SetFocus(GetDlgItem(h,IDNO));return FALSE;}
  return TRUE;
 }
 if(m==WM_COMMAND&&(LOWORD(a)==IDYES||LOWORD(a)==IDNO||LOWORD(a)==IDCANCEL)){EndDialog(h,LOWORD(a));return TRUE;}
 if(m==WM_CLOSE){EndDialog(h,IDCANCEL);return TRUE;}return FALSE;
}
static int notice(HWND owner,LPCWSTR text,LPCWSTR heading,UINT flags){
 Notice p={text,heading,flags};return (int)DialogBoxParam(module,MAKEINTRESOURCE(102),owner,noticeProc,(LPARAM)&p);
}
#undef MessageBox
#define MessageBox notice
