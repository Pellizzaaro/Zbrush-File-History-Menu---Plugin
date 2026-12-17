/* A held script is an interrupted update's rollback copy. Preserve it if
   there is a newer active script, otherwise reuse it. Never overwrite
   an active script during recovery. Callbacks use no-replace moves. */
enum { SCRIPT_ACTIVE, SCRIPT_HELD, SCRIPT_ARCHIVED };
enum { SCRIPT_COUNT=3 };
typedef int (*ScriptExists)(void *,int,int);
typedef int (*ScriptMove)(void *,int,int,int);
static int pauseScripts(void *ctx,ScriptExists exists,ScriptMove move){
 unsigned moved=0;
 for(int i=0;i<SCRIPT_COUNT;i++){
  if(!exists(ctx,i,SCRIPT_ACTIVE))continue;
  if(exists(ctx,i,SCRIPT_HELD)&&!move(ctx,i,SCRIPT_HELD,SCRIPT_ARCHIVED))goto rollback;
  if(!move(ctx,i,SCRIPT_ACTIVE,SCRIPT_HELD))goto rollback;
  moved|=1u<<i;
 }
 return 1;
rollback:
 for(int i=SCRIPT_COUNT-1;i>=0;i--){
  if(moved&(1u<<i))move(ctx,i,SCRIPT_HELD,SCRIPT_ACTIVE);
 }
 return 0;
}
static int restoreScripts(void *ctx,ScriptExists exists,ScriptMove move){
 int ok=1;
 for(int i=0;i<SCRIPT_COUNT;i++){
  if(exists(ctx,i,SCRIPT_HELD)&&!exists(ctx,i,SCRIPT_ACTIVE))
   if(!move(ctx,i,SCRIPT_HELD,SCRIPT_ACTIVE))ok=0;
 }
 return ok;
}
