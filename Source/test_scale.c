#include "resample.h"
#include <assert.h>
#include <stdio.h>
int main(void){
 uint32_t a[]={0xffffffff,0,0,0xffffffff},b[49];
 areaScale(a,2,b,1);assert(b[0]==0x80808080);
 areaScale(a,2,b,7);assert(b[0]==0xffffffff&&b[6]==0&&b[24]==0x80808080);
 areaScale(a,2,b,2);for(int i=0;i<4;i++)assert(a[i]==b[i]);
 puts("Area scaling passed");
}
