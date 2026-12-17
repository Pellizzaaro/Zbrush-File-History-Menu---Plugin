#include <assert.h>
#include <stdio.h>
#include "backup.h"
typedef struct { int state[SCRIPT_COUNT][3]; int failIndex, failFrom, failTo; } Mock;
static Mock blank(void){
 Mock m={0};m.failIndex=-1;return m;
}
static int exists(void *p,int i,int state){
 Mock *m=p;return m->state[i][state]!=0;
}
static int move(void *p,int i,int from,int to){
 Mock *m=p;
 if(i==m->failIndex&&from==m->failFrom&&to==m->failTo)return 0;
 if(!m->state[i][from]||m->state[i][to])return 0;
 m->state[i][to]=m->state[i][from];m->state[i][from]=0;return 1;
}
int main(void){
 Mock m=blank();
 assert(pauseScripts(&m,exists,move)&&restoreScripts(&m,exists,move));
 m.state[0][SCRIPT_ACTIVE]=10;
 assert(pauseScripts(&m,exists,move)&&m.state[0][SCRIPT_HELD]==10);
 assert(restoreScripts(&m,exists,move)&&m.state[0][SCRIPT_ACTIVE]==10);
 // Interrupted update: adopt the existing rollback copy.
 m=blank();m.state[1][SCRIPT_HELD]=20;
 assert(pauseScripts(&m,exists,move)&&m.state[1][SCRIPT_HELD]==20);
 assert(restoreScripts(&m,exists,move)&&m.state[1][SCRIPT_ACTIVE]==20);
 // Both files exist: archive the stale one, preserve the active version.
 m=blank();m.state[2][SCRIPT_ACTIVE]=30;m.state[2][SCRIPT_HELD]=29;
 assert(pauseScripts(&m,exists,move)&&m.state[2][SCRIPT_ARCHIVED]==29&&m.state[2][SCRIPT_HELD]==30);
 assert(restoreScripts(&m,exists,move)&&m.state[2][SCRIPT_ACTIVE]==30&&m.state[2][SCRIPT_ARCHIVED]==29);
 // Never restore over an active file.
 m=blank();m.state[0][SCRIPT_ACTIVE]=11;m.state[0][SCRIPT_HELD]=10;
 assert(restoreScripts(&m,exists,move)&&m.state[0][SCRIPT_ACTIVE]==11&&m.state[0][SCRIPT_HELD]==10);
 // A later move failure rolls back previous changes and preserves old backups.
 m=blank();m.state[0][SCRIPT_ACTIVE]=10;m.state[1][SCRIPT_HELD]=20;m.state[2][SCRIPT_ACTIVE]=30;
 m.failIndex=2;m.failFrom=SCRIPT_ACTIVE;m.failTo=SCRIPT_HELD;
 assert(!pauseScripts(&m,exists,move)&&m.state[0][SCRIPT_ACTIVE]==10&&m.state[1][SCRIPT_HELD]==20&&m.state[2][SCRIPT_ACTIVE]==30);
 // Archival failure must never overwrite an existing rollback file.
 m=blank();m.state[0][SCRIPT_ACTIVE]=10;m.state[0][SCRIPT_HELD]=9;
 m.failIndex=0;m.failFrom=SCRIPT_HELD;m.failTo=SCRIPT_ARCHIVED;
 assert(!pauseScripts(&m,exists,move)&&m.state[0][SCRIPT_ACTIVE]==10&&m.state[0][SCRIPT_HELD]==9);
 puts("Interrupted update recovery tests passed");
}
