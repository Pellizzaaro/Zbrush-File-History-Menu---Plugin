// A 24-unit drawing grid keeps the icons aligned across Windows scaling levels.
static void toolbarIcon(HDC dc,int width,int height,int mode,COLORREF ink,COLORREF face){
 int saved=SaveDC(dc);
 int extent=min(width,height)*2;
 SetMapMode(dc,MM_ANISOTROPIC);
 SetWindowExtEx(dc,24,24,NULL);
 SetViewportExtEx(dc,extent,extent,NULL);
 SetViewportOrgEx(dc,2*width-extent/2,2*height-extent/2,NULL);
 LOGBRUSH brush={BS_SOLID,ink,0};
 HPEN stroke=ExtCreatePen(PS_GEOMETRIC|PS_SOLID|PS_ENDCAP_ROUND|PS_JOIN_ROUND,2,&brush,0,NULL);
 SelectObject(dc,stroke);
 SelectObject(dc,GetStockObject(NULL_BRUSH));
 switch(mode){
 case 1:
  Ellipse(dc,2,2,22,22);
  SelectObject(dc,GetStockObject(DC_BRUSH));
  SetDCBrushColor(dc,ink);
  Pie(dc,2,2,22,22,12,2,12,22);
  break;
 case 3:
  for(int row=0;row<2;row++)for(int col=0;col<2;col++){
   int x=2+col*12,y=2+row*12;
   RoundRect(dc,x,y,x+8,y+8,4,4);
  }
  break;
 case 4:
  SelectObject(dc,GetStockObject(DC_BRUSH));
  SetDCBrushColor(dc,ink);
  for(int y=5;y<=19;y+=7){
   Ellipse(dc,2,y-1,4,y+1);
   MoveToEx(dc,9,y,NULL);LineTo(dc,22,y);
  }
  break;
 case 7:{
  POINT gear[]={{10,2},{14,2},{15,5},{17,6},{20,6},{22,10},{20,12},
   {20,13},{22,15},{20,19},{17,18},{15,19},{14,22},{10,22},{9,19},
   {7,18},{4,19},{2,15},{4,13},{4,11},{2,9},{4,5},{7,6},{9,5},{10,2}};
  Polyline(dc,gear,ARRAYSIZE(gear));
  Ellipse(dc,8,8,16,16);
  break;
 }
 case 8:
  MoveToEx(dc,3,12,NULL);LineTo(dc,21,12);
  MoveToEx(dc,12,3,NULL);LineTo(dc,12,21);
  break;
 case 9:{
  POINT upper[]={{2,11},{3,3},{14,-1},{21,9}};
  POINT lower[]={{22,13},{21,21},{10,25},{3,15}};
  POINT topArrow[]={{21,3},{21,9},{15,9}};
  POINT bottomArrow[]={{3,21},{3,15},{9,15}};
  PolyBezier(dc,upper,4);PolyBezier(dc,lower,4);
  Polyline(dc,topArrow,3);Polyline(dc,bottomArrow,3);
  break;
 }
 case 10:{
  POINT tab[]={{2,11},{2,6},{3,4},{9,4},{12,7},{20,7},{22,9},{22,11}};
  Polyline(dc,tab,ARRAYSIZE(tab));
  SelectObject(dc,GetStockObject(DC_BRUSH));
  SetDCBrushColor(dc,face);
  RoundRect(dc,2,10,22,21,4,4);
  break;
 }
 case 11:{
  POINT pencil[]={{3,21},{4,16},{17,3},{19,3},{22,6},{21,8},{8,20},{3,21}};
  POINT cap[]={{14,6},{19,11}};
  Polyline(dc,pencil,ARRAYSIZE(pencil));Polyline(dc,cap,2);
  MoveToEx(dc,13,21,NULL);LineTo(dc,22,21);
  break;
 }
 case 13:{
  POINT arrow[]={{14,16},{18,20},{22,16}};
  MoveToEx(dc,18,4,NULL);LineTo(dc,18,20);Polyline(dc,arrow,3);
  for(int i=0;i<3;i++){MoveToEx(dc,2,5+i*6,NULL);LineTo(dc,13-3*i,5+i*6);}
  break;
 }
 case 12:{
  POINT tick[]={{3,12},{9,18},{21,5}};
  Polyline(dc,tick,3);
  break;
 }
 }
 RestoreDC(dc,saved);
 DeleteObject(stroke);
}
