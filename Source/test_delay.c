#include "delay.h"
#include <assert.h>
#include <stdio.h>
int main(void){
 uint64_t since=0;
 assert(!delayElapsed(100,200,&since,1));
 assert(!delayElapsed(100,1099,&since,1));
 assert(delayElapsed(100,1100,&since,1));
 assert(!delayElapsed(100,6100,&since,0));
 assert(!delayElapsed(100,11000,&since,1));
 assert(!delayElapsed(100,11899,&since,1));
 assert(delayElapsed(100,11900,&since,1));
 puts("Startup timing passed");
}
