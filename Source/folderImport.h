static WCHAR importFolder[MAX_PATH],batchPaths[128*MAX_PATH];
static int batchCount;

static void updateImportMode(HWND w){
 BOOL split=batchCount>1||IsDlgButtonChecked(w,62)==BST_CHECKED;
 EnableWindow(GetDlgItem(w,42),!split);
 SetDlgItemTextW(w,41,split?TR(L"Collections use their folder names",L"As coleções usam os nomes das pastas"):
  TR(L"Collection name",L"Nome da coleção"));
}

static void updateImport(HWND w,LPCWSTR path){
 if(!*path)batchCount=0;
 WCHAR name[64];
 GetDlgItemTextW(w,42,name,ARRAYSIZE(name));
 LPCWSTR previous=wcsrchr(importFolder,L'\\');
 LPCWSTR leaf=wcsrchr(path,L'\\');
 if(leaf&&leaf[1]&&(!*name||(previous&&!wcscmp(name,previous+1)))){
  lstrcpynW(name,leaf+1,ARRAYSIZE(name));
  SetDlgItemTextW(w,42,name);
 }
 wcscpy(importFolder,path);
 EnableWindow(GetDlgItem(w,56),*path!=0);
 EnableWindow(GetDlgItem(w,62),*path!=0);
 if(!*path)CheckDlgButton(w,62,BST_UNCHECKED);
 updateImportMode(w);
 InvalidateRect(GetDlgItem(w,57),NULL,FALSE);
}

typedef enum {SCAN_OK,SCAN_IO,SCAN_PATH,SCAN_LIMIT,SCAN_COLLECTION_LIMIT,SCAN_CANCEL} ScanResult;
#include "scan.h"

static void collectionName(int index,LPCWSTR leaf){
 WCHAR *name=projects.names[index];
 for(int suffix=1;;suffix++){
  if(suffix==1)lstrcpynW(name,leaf,64);
  else swprintf(name,64,L"%.54ls (%d)",leaf,suffix);
  BOOL taken=!_wcsicmp(name,L"Recent files")||!_wcsicmp(name,L"Arquivos recentes");
  for(int i=0;i<index&&!taken;i++)taken=!_wcsicmp(name,projects.names[i]);
  if(!taken)return;
 }
}

static BOOL reportImport(HWND w,ScanResult result,int before,int skipped,BOOL syncing){
 LPCWSTR error=NULL;
 if(result==SCAN_LIMIT)error=TR(L"The 4,096 file link limit was reached.",L"O limite de 4.096 vínculos foi atingido.");
 else if(result==SCAN_COLLECTION_LIMIT)error=TR(L"The 128 collection limit was reached.",L"O limite de 128 coleções foi atingido.");
 else if(result==SCAN_PATH)error=TR(L"A folder path is too long.",L"O caminho de uma pasta é muito longo.");
 else if(result==SCAN_IO)error=TR(L"Could not read a folder.",L"Não foi possível ler uma pasta.");
 else if(syncing&&skipped)error=TR(L"Some files could not be read. The saved list was kept.",L"Alguns arquivos não puderam ser lidos. A lista salva foi mantida.");
 else if(!syncing&&projects.used==before)error=TR(L"No accessible ZTL or ZPR files were found.",L"Nenhum arquivo ZTL ou ZPR acessível foi encontrado.");
 if(error){MessageBox(w,error,PROJECT_TITLE,MB_OK);return FALSE;}
 if(!skipped)return TRUE;
 WCHAR message[192];
 swprintf(message,ARRAYSIZE(message),TR(L"%d files could not be read. Import the remaining %d?",L"Não foi possível ler %d arquivos. Importar os %d restantes?"),skipped,projects.used-before);
 return MessageBox(w,message,PROJECT_TITLE,MB_YESNO|MB_DEFBUTTON2)==IDYES;
}

// 0 = legacy direct folder, 1 = combined recursive folder, 2..129 = independent trees.
static int newTreeId(void){
 BOOL used[256]={0};
 for(int i=0;i<projects.total;i++)used[projects.recursive[i]]=TRUE;
 for(int i=2;i<130;i++)if(!used[i])return i;
 return 0;
}
static int folderNode(LPCWSTR path,int group){
 for(int i=0;i<256;i++)
  if(projects.excludedFolders[i].group==group&&!_wcsicmp(projects.excludedFolders[i].path,path))return -2;
 for(int i=0;i<projects.total;i++)
  if(projects.recursive[i]==group&&!_wcsicmp(projects.roots[i],path))return i;
 if(projects.total>=128)return -1;
 int i=projects.total++;
 projects.recursive[i]=group;
 wcscpy(projects.roots[i],path);
 LPCWSTR leaf=wcsrchr(path,L'\\');
 collectionName(i,leaf&&leaf[1]?leaf+1:path);
 return i;
}
static int ensureBranch(WCHAR *path,size_t rootLength,int group){
 // Keep explicitly retained child collections, but never recreate a removed branch.
 size_t blocked=0;
 for(int i=0;i<256;i++){
  if(projects.excludedFolders[i].group!=group)continue;
  LPCWSTR ex=projects.excludedFolders[i].path;
  size_t n=wcslen(ex);
  if(n>=rootLength&&n>blocked&&(!_wcsicmp(ex,path)||folderContains(ex,path,TRUE)))blocked=n;
 }
 if(blocked){
  for(int i=0;i<projects.total;i++){
   if(projects.recursive[i]!=group)continue;
   LPCWSTR root=projects.roots[i];
   size_t n=wcslen(root);
   if(n>blocked&&n>rootLength&&(!_wcsicmp(root,path)||folderContains(root,path,TRUE)))rootLength=n;
  }
  if(rootLength<=blocked)return -2;
 }
 for(WCHAR *p=path+rootLength;*p;p++){
  if(*p!=L'\\')continue;
  *p=0;
  int node=folderNode(path,group);
  *p=L'\\';
  if(node<0)return node;
 }
 return folderNode(path,group);
}
static BOOL mergeScan(HWND w,ScanJob *job,int target,int group,BOOL syncing){
 if(job->result==SCAN_CANCEL)return FALSE;
 int before=projects.used;
 ScanResult result=job->result;
 BOOL seen[4096]={0};
 BOOL scanned[128]={0};
 if(target>=0)scanned[target]=TRUE;
 if(syncing&&group>=2){
  for(int i=0;i<projects.total;i++){
   if(projects.recursive[i]==group&&folderContains(job->root,projects.roots[i],TRUE))scanned[i]=TRUE;
  }
 }
 int prior=projects.hiddenCount;
 size_t length=wcslen(job->root);
 for(int k=0;k<job->used&&result==SCAN_OK;k++){
  Entry *file=&job->files[k];
  if(group>=2){
   WCHAR dir[MAX_PATH];wcscpy(dir,file->path);
   WCHAR *end=wcsrchr(dir,L'\\');
   if((size_t)(end-dir)<length)wcscpy(dir,job->root);
   else *end=0;
   if(job->root[length-1]==L'\\'&&folderNode(job->root,group)==-1){result=SCAN_COLLECTION_LIMIT;break;}
   target=ensureBranch(dir,length,group);
   if(target==-2)continue;
   if(target<0){result=SCAN_COLLECTION_LIMIT;break;}
   scanned[target]=TRUE;
  }
  BOOL skip=FALSE;
  for(int i=0;i<prior;i++){
   Exclusion *e=&projects.hidden[i];
   if(e->project==target&&same(e->id,file->id)){seen[i]=TRUE;skip=TRUE;break;}
  }
  if(skip)continue;
  if(projects.used>=4096){result=SCAN_LIMIT;break;}
  linkFile(target,*file);
 }
 if(!reportImport(w,result,before,job->skipped,syncing))return FALSE;
 if(syncing){
  int kept=0;
  for(int i=0;i<prior;i++){
   Exclusion e=projects.hidden[i];
   if(e.project>=0&&e.project<projects.total&&(!scanned[e.project]||seen[i]))projects.hidden[kept++]=e;
  }
  projects.hiddenCount=kept;
 }
 return TRUE;
}
static BOOL alreadyLinked(LPCWSTR path){
 for(int i=0;i<projects.total;i++)
  if(!_wcsicmp(projects.roots[i],path))return TRUE;
 return FALSE;
}
static BOOL duplicateNotice(HWND w){
 MessageBox(w,TR(L"These folders are already linked. Use Refresh to check for changes.",L"Estas pastas já estão vinculadas. Use Atualizar para verificar alterações."),PROJECT_TITLE,MB_OK);
 return FALSE;
}
static BOOL importBatch(HWND w,BOOL split){
 int first=projects.total,before=projects.used;
 for(int k=0;k<batchCount;k++){
  if(alreadyLinked(batchPaths+k*MAX_PATH))continue;
  if(projects.total>=128){
   reportImport(w,SCAN_COLLECTION_LIMIT,before,0,FALSE);
   goto rollback;
  }
  ScanJob *job=readFolder(w,batchPaths+k*MAX_PATH,TRUE);
  if(!job)goto rollback;
  int group=split?newTreeId():1;
  int next=projects.total;
  int target=folderNode(job->root,group);
  BOOL ok=FALSE;
  if(target<next){
   MessageBox(w,TR(L"A selected folder is already imported.",L"Uma pasta selecionada já foi importada."),PROJECT_TITLE,MB_OK);
  }else if(job->result==SCAN_OK&&!job->used){
   // A readable empty root stays linked for future refreshes.
   ok=TRUE;
   if(job->skipped){
    WCHAR warning[512];
    swprintf(warning,512,TR(L"No readable ZTL or ZPR files in %ls. Keep this collection empty and continue?",L"Nenhum ZTL ou ZPR legível em %ls. Manter a coleção vazia e continuar?"),job->root);
    ok=MessageBox(w,warning,PROJECT_TITLE,MB_YESNO|MB_DEFBUTTON2)==IDYES;
   }
  }else if(job->result!=SCAN_CANCEL)ok=mergeScan(w,job,target,group,FALSE);
  releaseJob(job);
  if(!ok)goto rollback;
 }
 if(projects.total==first)return duplicateNotice(w);
 return TRUE;
rollback:
 projects.used=before;
 while(projects.total>first){
  int i=--projects.total;
  projects.roots[i][0]=projects.names[i][0]=0;
  projects.recursive[i]=0;
 }
 return FALSE;
}
static BOOL importFolders(HWND w,BOOL split){
 if(alreadyLinked(importFolder))return duplicateNotice(w);
 ScanJob *job=readFolder(w,importFolder,TRUE);
 if(!job)return FALSE;
 int before=projects.used,first=projects.total;
 BOOL ok=mergeScan(w,job,first,split?newTreeId():1,FALSE);
 releaseJob(job);
 if(!ok){
  projects.used=before;
  for(int i=first;i<projects.total;i++){
   projects.roots[i][0]=0;
   projects.recursive[i]=0;
  }
  projects.total=first;
 }
 return ok;
}
