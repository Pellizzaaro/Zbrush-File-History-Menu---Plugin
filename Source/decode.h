/* Bounded ZBrush thumbnail reader. Only examines the leading file data.
   Layout reference for older ZBR streams: Jens Restemeier's zbrformat
   investigation, https://github.com/JensRestemeier/zbrformat . */
#include <stdint.h>
#include <stdlib.h>
#include <stddef.h>
#include <string.h>
static uint32_t word32(const unsigned char *p){
 return (uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);
}
static size_t unpack(const unsigned char *src,size_t avail,unsigned char *out,size_t capacity){
 size_t at=0,left=capacity;
 while(left&&at<avail){
  unsigned cmd=src[at++];
  size_t n=cmd>=128?256-cmd:cmd;
  if(n>left)return 0;
  if(cmd>=128){
   if(n>avail-at)return 0;
   memcpy(out,src+at,n);at+=n;
  }else{
   if(at>=avail)return 0;
   memset(out,src[at++],n);
  }
  out+=n;left-=n;
 }
 return left?0:at;
}
#define PIXEL_LIMIT (512u*512u)
#define BUFFER_LIMIT (4u*PIXEL_LIMIT)
static int decode(const unsigned char *src,size_t bytes,unsigned char *planes){
 unsigned attempts=0;
 for(size_t pos=0;pos+32<=bytes;pos++){
  if(src[pos]!=0)continue;
  const unsigned char *h=src+pos;
  uint32_t n=word32(h);
  int side=0;
  static const int sizes[]={512,96,128,64,192,256,32};
  for(size_t j=0;j<sizeof(sizes)/sizeof(sizes[0]);j++){
   unsigned pixels=sizes[j]*sizes[j];
   if(n==3*pixels||n==4*pixels){side=sizes[j];break;}
  }
  if(!side)continue;
  size_t area=side*side,channels=n/area,block=word32(h+12),entries=word32(h+16);
  if(entries<3||entries>66){entries=3;block=n;}
  if(entries==3)block=n;
  if(!block||block%channels||block>n||(n+block-1)/block!=entries-2)continue;
  size_t cursor=entries==3&&word32(h+16)!=3?28:20+4*entries,remain=bytes-pos;
  if(cursor>remain||word32(h+20)<9)continue;
  if(++attempts>24)return 0;
  size_t done=0;
  for(size_t k=0;k<entries-2;k++){
   size_t len=word32(h+20+4*k);
   size_t expected=n-done<block?n-done:block;
   if(len<=8||len>remain-cursor||len>2*expected+8)break;
   if(unpack(h+cursor+4,len-8,planes+done,expected)!=len-8)break;
   done+=expected;cursor+=len;
  }
  if(done!=n)continue;
  if(entries>3){
   unsigned char *copy=malloc(n);if(!copy)return 0;
   memcpy(copy,planes,n);
   for(size_t base=0;base<n;base+=block){
    size_t span=(n-base<block?n-base:block)/channels;
    for(size_t c=0;c<channels;c++)memcpy(planes+c*area+base/channels,copy+base+c*span,span);
   }
   free(copy);
  }
  return side;
 }
 return 0;
}
