static int leftEnd=122,rightStart=425,splitDrag;
static int windowWidth=670,windowHeight=310;
static int preferredLeft=148,preferredPreview=218;
static BOOL layoutReady;
static SIZE minimumWindow;
#define PANEL_BOTTOM (windowHeight-49)
#define SEARCH_FACE (dark?RGB(40,40,39):RGB(240,240,239))
static void placePaneItem(HWND w,int id,int x,int y,int width,int height){
 RECT r={x,y,x+width,y+height};
 MapDialogRect(w,&r);
 MoveWindow(GetDlgItem(w,id),r.left,r.top,r.right-r.left,r.bottom-r.top,FALSE);
}
static void layoutPanes(HWND w,BOOL edit){
 int mid=leftEnd+8, width=rightStart-mid-8;
 int pair=(leftEnd+12)/2;
 int dy=windowHeight-310;
 placePaneItem(w,30,17,13,leftEnd-22,20);
 placePaneItem(w,64,32,17,leftEnd-42,12);
 placePaneItem(w,32,12,40,leftEnd-12,dy+(edit?169:193));
 placePaneItem(w,33,17,237+dy,leftEnd-51,20);
 placePaneItem(w,31,leftEnd-30,237+dy,25,20);
 placePaneItem(w,65,17,213+dy,pair-19,20);
 placePaneItem(w,34,pair+2,213+dy,leftEnd-pair-7,20);
 placePaneItem(w,35,17,237+dy,pair-19,20);
 placePaneItem(w,66,pair+2,237+dy,leftEnd-pair-7,20);
 placePaneItem(w,36,mid+6,13,54,20);
 placePaneItem(w,59,mid+64,13,25,20);
 placePaneItem(w,61,mid+93,13,25,20);
 placePaneItem(w,20,mid+6,13,112,20);
 placePaneItem(w,17,mid+124,13,25,20);
 placePaneItem(w,18,mid+152,13,25,20);
 placePaneItem(w,19,mid+182,13,width-218,20);
 placePaneItem(w,67,mid+width-31,13,25,20);
 placePaneItem(w,11,mid+4,40,width-8,217+dy);
 placePaneItem(w,16,rightStart,9,windowWidth-12-rightStart,229+dy);
 placePaneItem(w,15,rightStart,238+dy,windowWidth-12-rightStart,23);
 placePaneItem(w,24,12,269+dy,windowWidth-24,1);
 placePaneItem(w,13,12,278+dy,76,22);
 placePaneItem(w,10,96,278+dy,84,22);
 placePaneItem(w,90,186,278+dy,27,22);
 placePaneItem(w,49,219,278+dy,27,22);
 placePaneItem(w,IDOK,windowWidth-240,278+dy,72,22);
 placePaneItem(w,14,windowWidth-162,278+dy,72,22);
 placePaneItem(w,IDCANCEL,windowWidth-84,278+dy,72,22);
 RedrawWindow(w,NULL,NULL,RDW_INVALIDATE|RDW_ERASE|RDW_ALLCHILDREN);
}
