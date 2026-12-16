// IDs are positions in ProjectsV5. Never apply positions to another revision.
typedef struct { DWORD revision; BYTE bits[16]; } FoldState;
static FoldState lastFolds;
static FoldState captureFolds(void){
 FoldState state={.revision=projects.revision};
 for(int i=0;i<projects.total;i++)if(folded[i])state.bits[i/8]|=1u<<(i%8);
 return state;
}
static void restoreFolds(HKEY key){
 FoldState state;
 DWORD size=sizeof(state);
 memset(folded,0,sizeof(folded));
 if(!RegGetValueW(key,NULL,L"CollapsedCollections",RRF_RT_REG_BINARY,NULL,&state,&size)&&
    size==sizeof(state)&&state.revision==projects.revision){
  for(int i=0;i<projects.total;i++)folded[i]=!!(state.bits[i/8]&(1u<<(i%8)));
 }
 lastFolds=captureFolds();
}
static void writeFolds(HKEY key,FoldState state){
 if(!RegSetValueExW(key,L"CollapsedCollections",0,REG_BINARY,(BYTE*)&state,sizeof(state)))lastFolds=state;
 else record(L"Could not save collection expansion state");
}
static void saveChangedFolds(void){
 FoldState state=captureFolds();
 if(!memcmp(&state,&lastFolds,sizeof(state)))return;
 HKEY key;
 HANDLE lock=lockHistory(&key);
 if(!lock)return;
 FoldState disk;DWORD size=sizeof(disk);
 LONG status=RegGetValueW(key,NULL,L"CollapsedCollections",RRF_RT_REG_BINARY,NULL,&disk,&size);
 if(status==ERROR_FILE_NOT_FOUND||(!status&&size==sizeof(disk)&&disk.revision==state.revision))
  writeFolds(key,state);
 unlockHistory(lock,key);
}
