// A narrow child window tracks the pointer. Reflow the list and preview once on release.
static HWND guide;
static int guideX;
static void moveGuide(HWND w,int x){
 guideX=splitDrag==1?max(114,min(rightStart-248,x)):min(windowWidth-162,max(leftEnd+248,x));
 RECT bounds={guideX,9,guideX+1,PANEL_BOTTOM};
 MapDialogRect(w,&bounds);
 SetWindowPos(guide,HWND_TOP,bounds.left,bounds.top,2,bounds.bottom-bounds.top,SWP_SHOWWINDOW|SWP_NOACTIVATE);
}
static void stopSplit(HWND w){
 splitDrag=0;
 if(guide)DestroyWindow(guide);
 guide=NULL;
 if(GetCapture()==w)ReleaseCapture();
}
static BOOL paneInput(HWND w,UINT msg,LPARAM lp){
 if(splitDrag&&(msg==WM_CAPTURECHANGED||msg==WM_CANCELMODE||msg==WM_DESTROY)){
  stopSplit(w);
  return FALSE;
 }
 if(msg!=WM_LBUTTONDOWN&&msg!=WM_MOUSEMOVE&&msg!=WM_LBUTTONUP&&msg!=WM_SETCURSOR)return FALSE;
 if(msg==WM_SETCURSOR&&LOWORD(lp)!=HTCLIENT)return FALSE;
 POINT p;GetCursorPos(&p);ScreenToClient(w,&p);
 RECT scale={0,0,670,310};MapDialogRect(w,&scale);
 int x=MulDiv(p.x,670,scale.right),y=MulDiv(p.y,310,scale.bottom);
 if(!splitDrag){
  if(y<9||y>=PANEL_BOTTOM)return FALSE;
  int hit=abs(x-leftEnd-4)<=4?1:abs(x-rightStart+4)<=4?2:0;
  if(!hit)return FALSE;
  if(msg==WM_LBUTTONDOWN){
   guide=CreateWindowExW(0,L"STATIC",L"",WS_CHILD|WS_DISABLED|(dark?SS_WHITERECT:SS_BLACKRECT),
                         0,0,0,0,w,NULL,instance,NULL);
   if(!guide)return FALSE;
   splitDrag=hit;
   SetCapture(w);
   moveGuide(w,x);
  }
 }
 SetCursor(LoadCursor(NULL,IDC_SIZEWE));
 if(splitDrag&&msg==WM_MOUSEMOVE&&x!=guideX)moveGuide(w,x);
 if(splitDrag&&msg==WM_LBUTTONUP){
  if(splitDrag==1)leftEnd=guideX-4;
  else rightStart=guideX+4;
  stopSplit(w);
  SendMessage(w,WM_SETREDRAW,FALSE,0);
  layoutPanes(w,editing);
  viewMode(w,reportMode);
  SendMessage(w,WM_SETREDRAW,TRUE,0);
  RedrawWindow(w,NULL,NULL,RDW_INVALIDATE|RDW_ERASE|RDW_ALLCHILDREN|RDW_UPDATENOW);
  preferredLeft=leftEnd;
  preferredPreview=windowWidth-rightStart;
  savePref(L"PaneSides",MAKELONG(preferredLeft,preferredPreview));
 }
 return TRUE;
}

static void resizeClient(HWND w){
 RECT scale={0,0,670,310},client;
 MapDialogRect(w,&scale);
 GetClientRect(w,&client);
 windowWidth=max(670,MulDiv(client.right,670,scale.right));
 windowHeight=max(310,MulDiv(client.bottom,310,scale.bottom));
 leftEnd=max(110,min(preferredLeft,windowWidth-414));
 rightStart=max(leftEnd+252,min(windowWidth-162,windowWidth-preferredPreview));
 layoutPanes(w,editing);
 if(layoutReady)viewMode(w,reportMode);
}
