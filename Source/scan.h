// Workers own only their private results. The UI merges a complete snapshot.
typedef struct {
 HMODULE moduleRef;
 WCHAR root[MAX_PATH];
 BOOL recursive;
 volatile LONG cancel,refs;
 int used,skipped;
 ScanResult result;
 Entry files[4096];
} ScanJob;
static void releaseJob(ScanJob *job){
 if(!InterlockedDecrement(&job->refs))free(job);
}
static ScanResult collectFiles(ScanJob *job,LPCWSTR root){
 WCHAR path[MAX_PATH];
 size_t prefix=wcslen(root);
 if(!prefix||prefix+3>MAX_PATH)return SCAN_PATH;
 wcscpy(path,root);
 if(path[prefix-1]!=L'\\')path[prefix++]=L'\\';
 wcscpy(path+prefix,L"*");
 WIN32_FIND_DATAW data;
 HANDLE search=FindFirstFileW(path,&data);
 if(search==INVALID_HANDLE_VALUE){
  DWORD error=GetLastError();
  DWORD attrs=GetFileAttributesW(root);
  if(error==ERROR_FILE_NOT_FOUND&&attrs!=INVALID_FILE_ATTRIBUTES&&(attrs&FILE_ATTRIBUTE_DIRECTORY))return SCAN_OK;
  return SCAN_IO;
 }
 ScanResult result=SCAN_OK;
 do{
  if(InterlockedCompareExchange(&job->cancel,0,0)){result=SCAN_CANCEL;break;}
  BOOL dir=(data.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY)!=0;
  if(dir){
   if(!job->recursive||(data.dwFileAttributes&FILE_ATTRIBUTE_REPARSE_POINT)||
      !wcscmp(data.cFileName,L".")||!wcscmp(data.cFileName,L".."))continue;
  }else if(!typeOf(data.cFileName))continue;
  if(prefix+wcslen(data.cFileName)>=MAX_PATH){result=SCAN_PATH;break;}
  wcscpy(path+prefix,data.cFileName);
  if(dir){
   result=collectFiles(job,path);
   if(result!=SCAN_OK)break;
  }else{
   if(job->used>=4096){result=SCAN_LIMIT;break;}
   Entry *entry=&job->files[job->used];
   if(!identify(path,&entry->id)){job->skipped++;continue;}
   wcscpy(entry->path,path);
   job->used++;
  }
 }while(FindNextFileW(search,&data));
 if(result==SCAN_OK&&GetLastError()!=ERROR_NO_MORE_FILES)result=SCAN_IO;
 FindClose(search);
 return result;
}
static DWORD WINAPI scanThread(void *context){
 ScanJob *job=context;
 HMODULE keep=job->moduleRef;
 job->result=collectFiles(job,job->root);
 releaseJob(job);
 FreeLibraryAndExitThread(keep,0);
}
static INT_PTR CALLBACK scanProgress(HWND w,UINT msg,WPARAM wp,LPARAM lp){
 INT_PTR t=themed(w,msg,wp,lp,instance);
 if(t)return t;
 if(msg==WM_INITDIALOG){
  SetWindowLongPtr(w,DWLP_USER,lp);
  SetDlgItemTextW(w,63,TR(L"Checking folders…",L"Verificando pastas…"));
  SetDlgItemTextW(w,IDCANCEL,TR(L"Cancel",L"Cancelar"));
  if(!SetTimer(w,1,50,NULL))EndDialog(w,IDCANCEL);
  return TRUE;
 }
 if(msg==WM_TIMER&&WaitForSingleObject((HANDLE)GetWindowLongPtr(w,DWLP_USER),0)==WAIT_OBJECT_0){
  EndDialog(w,IDOK);return TRUE;
 }
 if(msg==WM_CLOSE||(msg==WM_COMMAND&&LOWORD(wp)==IDCANCEL)){
  EndDialog(w,IDCANCEL);return TRUE;
 }
 return FALSE;
}
static ScanJob *readFolder(HWND w,LPCWSTR root,BOOL recurse){
 ScanJob *job=calloc(1,sizeof(*job));
 if(!job){
  MessageBox(w,TR(L"Insufficient memory to scan folders.",L"Memória insuficiente para verificar pastas."),PROJECT_TITLE,MB_OK);
  return NULL;
 }
 job->refs=2;
 job->recursive=recurse;
 wcscpy(job->root,root);
 // A cancelled worker can outlive the picker while a drive responds.
 HANDLE thread=NULL;
 if(GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS,(LPCWSTR)scanThread,&job->moduleRef))
  thread=CreateThread(NULL,0,scanThread,job,0,NULL);
 if(!thread){
  if(job->moduleRef)FreeLibrary(job->moduleRef);
  free(job);
  MessageBox(w,TR(L"Could not start the folder scan.",L"Não foi possível iniciar a verificação."),PROJECT_TITLE,MB_OK);
  return NULL;
 }
 if(WaitForSingleObject(thread,100)!=WAIT_OBJECT_0&&
    DialogBoxParam(instance,MAKEINTRESOURCE(108),w,scanProgress,(LPARAM)thread)!=IDOK){
  InterlockedExchange(&job->cancel,1);
  releaseJob(job);
  job=NULL;
 }
 CloseHandle(thread);
 return job;
}
