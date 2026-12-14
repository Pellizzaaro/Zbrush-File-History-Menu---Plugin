#include <assert.h>
#include <stdio.h>
#include "layout.h"
int main(void){
 assert(defaultShared(2025,1,0,1));
 assert(defaultShared(2024,0,1,1));
 assert(defaultShared(2026,0,1,1));
 assert(!defaultShared(2026,2,0,1));
 assert(!defaultShared(2027,0,0,1));
 assert(sharedLayout(1,1,1,1)==1);
 assert(sharedLayout(0,1,0,1)==2);
 assert(sharedLayout(0,0,1,1)==1);
 assert(sharedLayout(0,0,0,1)==2);
 assert(!sharedLayout(0,0,0,0));
 puts("Layout tests passed");
}
