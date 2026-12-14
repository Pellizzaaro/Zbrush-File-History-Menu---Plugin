#include "decode.h"
static HBITMAP embedded(LPCWSTR name){
 HANDLE f=CreateFile(name,GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,NULL,OPEN_EXISTING,FILE_FLAG_SEQUENTIAL_SCAN,NULL);
 if(f==INVALID_HANDLE_VALUE)return NULL;
 DWORD cap=2*1024*1024,len=0;
 BYTE *src=malloc(cap),*planes=malloc(BUFFER_LIMIT);
 int side=0;
 if(src&&planes&&ReadFile(f,src,cap,&len,NULL))side=decode(src,len,planes);
 CloseHandle(f);free(src);
 HBITMAP result=NULL;
 if(side){
 BITMAPINFO bi={0};bi.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);
 bi.bmiHeader.biWidth=side;bi.bmiHeader.biHeight=-side;
 bi.bmiHeader.biPlanes=1;bi.bmiHeader.biBitCount=32;
 void *bits=NULL;result=CreateDIBSection(NULL,&bi,DIB_RGB_COLORS,&bits,NULL,0);
 if(result&&bits){
 DWORD *dst=bits;int size=side*side;
 for(int i=0;i<size;i++)dst[i]=0xff000000u|((DWORD)planes[2*size+i]<<16)|((DWORD)planes[i]<<8)|planes[size+i];
 }
 }
 free(planes);return result;
}
