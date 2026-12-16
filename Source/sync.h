static BOOL folderContains(LPCWSTR root,LPCWSTR path,BOOL recursive){
 size_t n=wcslen(root);
 if(!n||_wcsnicmp(root,path,n))return FALSE;
 if(root[n-1]!=L'\\'&&path[n++]!=L'\\')return FALSE;
 return path[n]&&(recursive||!wcschr(path+n,L'\\'));
}
static void forgetExclusion(int index,Identity id){
 for(int i=0;i<projects.hiddenCount;i++){
  Exclusion *e=&projects.hidden[i];
  if(e->project==index&&same(e->id,id)){
   *e=projects.hidden[--projects.hiddenCount];
   return;
  }
 }
}
// Compare memberships by identity and path, independently of enumeration order.
static BOOL sameMemberships(const Projects *old){
 if(old->total!=projects.total||old->hiddenCount!=projects.hiddenCount||old->used!=projects.used)return FALSE;
 int slots[8192]={0};
 for(int i=0;i<old->used;i++){
  const Membership *link=&old->links[i];
  unsigned slot=(link->file.id.lo*2654435761u+link->project)&8191;
  while(slots[slot])slot=(slot+1)&8191;
  slots[slot]=i+1;
 }
 for(int i=0;i<projects.used;i++){
  const Membership *link=&projects.links[i];
  unsigned slot=(link->file.id.lo*2654435761u+link->project)&8191;
  while(slots[slot]){
   const Membership *prev=&old->links[slots[slot]-1];
   if(link->project==prev->project&&!wcscmp(link->file.path,prev->file.path)&&
      !memcmp(&link->file.id,&prev->file.id,sizeof(Identity)))break;
   slot=(slot+1)&8191;
  }
  if(!slots[slot])return FALSE;
 }
 return TRUE;
}
static BOOL syncFolder(HWND w,int index,BOOL manual){
 LPCWSTR path=projects.roots[index];
 if(!*path)return TRUE;
 int group=projects.recursive[index];
 BOOL branch=group>=2;
 ScanJob *job=readFolder(w,path,branch||group==1);
 if(!job)return FALSE;
 Projects *backup=malloc(sizeof(*backup));
 if(!backup){
  releaseJob(job);
  MessageBox(w,TR(L"Insufficient memory to update.",L"Memória insuficiente para atualizar."),PROJECT_TITLE,MB_OK);
  return FALSE;
 }
 *backup=projects;
 projects.used=0;
 for(int i=0;i<backup->used;i++){
  Membership *link=&backup->links[i];
  int owner=link->project;
  BOOL affected=owner==index||(branch&&projects.recursive[owner]==group&&
      folderContains(path,projects.roots[owner],TRUE));
  if(!affected||!folderContains(projects.roots[owner],link->file.path,group==1))
   projects.links[projects.used++]=*link;
 }
 BOOL complete=mergeScan(w,job,index,group,TRUE);
 releaseJob(job);
 BOOL changed=complete&&!sameMemberships(backup);
 BOOL ok=!changed||storeProjects();
 if(!changed||!ok)projects=*backup;
 free(backup);
 if(!complete)return FALSE;
 if(!ok){
  MessageBox(w,TR(L"Could not save changes. Reopen ZFileManager and retry.",L"Não foi possível salvar. Reabra o ZFileManager e tente novamente."),PROJECT_TITLE,MB_OK);
  return FALSE;
 }
 return TRUE;
}
