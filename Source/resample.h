/* Exact area filter for square, premultiplied BGRA bitmaps. */
#include <stdint.h>
static void areaScale(const uint32_t *src,int n,uint32_t *out,int size){
 uint64_t total=(uint64_t)n*n;
 for(int y=0;y<size;y++)for(int x=0;x<size;x++){
  uint64_t sum[4]={0};
  int u=x*n,v=y*n;
  for(int j=v/size;j*size<v+n;j++){
   int a=j*size>v?j*size:v,b=(j+1)*size<v+n?(j+1)*size:v+n;
   for(int i=u/size;i*size<u+n;i++){
    int c=i*size>u?i*size:u,d=(i+1)*size<u+n?(i+1)*size:u+n;
    uint32_t p=src[j*n+i];uint64_t weight=(b-a)*(d-c);
    for(int k=0;k<4;k++)sum[k]+=weight*((p>>(8*k))&255);
   }
  }
  uint32_t pixel=0;
  for(int k=0;k<4;k++)pixel|=(uint32_t)((sum[k]+total/2)/total)<<(8*k);
  out[y*size+x]=pixel;
 }
}
