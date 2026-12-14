#include <stdint.h>
/* A fresh foreground interval is required after any interruption. */
static int delayElapsed(uint64_t start,uint64_t now,uint64_t *since,int ready){
 if(!ready){*since=0;return 0;}
 if(!*since)*since=now;
 return now-start>=900 && now-*since>=900;
}
