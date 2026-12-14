/* gcc -std=c11 -O2 Source/test.c -o test && ./test [sample.ztl] */
#include "decode.h"
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
static unsigned char raw[2097152],out[BUFFER_LIMIT];
static void put32(unsigned char *p,uint32_t value){
 for(int i=0;i<4;i++)p[i]=(unsigned char)(value>>(8*i));
}
int main(int argc,char **argv){
 if(argc>1){
 FILE *f=fopen(argv[1],"rb");if(!f)return 2;
 size_t n=fread(raw,1,sizeof raw,f);fclose(f);
 int s=decode(raw,n,out);printf("Preview %d x %d\n",s,s);
 if(!s)return 1;
 FILE *dest=fopen("sample.ppm","wb");if(!dest)return 2;
 fprintf(dest,"P6\n%d %d\n255\n",s,s);
 for(int i=0;i<s*s;i++){fputc(out[2*s*s+i],dest);fputc(out[i],dest);fputc(out[s*s+i],dest);}
 fclose(dest);return 0;}
 unsigned char *h=raw+357;
 size_t n=96*96*3,k=32;
 put32(h,n);
 for(size_t i=0;i<n;i+=96){h[k++]=96;h[k++]=(unsigned char)(i/96);}
 put32(h+20,k-32+8);
 assert(decode(raw,k+361,out)==96);
 for(size_t i=0;i<n;i++)assert(out[i]==(unsigned char)(i/96));
 for(size_t i=0;i<361+k;i++)assert(!decode(raw,i,out));
 put32(h+20,0xffffffff);assert(!decode(raw,sizeof raw,out));
 assert(unpack((unsigned char[]){254,3,4,2,5},5,out,4)==5);
 assert(out[0]==3&&out[1]==4&&out[2]==5&&out[3]==5);
 for(int i=0;i<5000;i++){
 for(int j=0;j<512;j++)raw[j]=rand()%256;
 unpack(raw,i%512,out,i%500+1);decode(raw,512,out);
 }
 puts("Decoder tests passed");
}
