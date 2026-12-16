#define PREFKEY L"Software\\ZFileManager"
#define OLDKEY L"Software\\RecentShelfZB"
enum { RESET_UI=70, CLEAR_RECENT, RESET_DATA, PURGE_DATA };
static BOOL absentOrOK(LONG status){
 return status==ERROR_SUCCESS||status==ERROR_FILE_NOT_FOUND;
}
// Rename in place so a failed migration cannot leave a half-copied library.
static BOOL migrateUser(void){
 HKEY key;
 LONG r=RegOpenKeyExW(HKEY_CURRENT_USER,PREFKEY,0,KEY_READ,&key);
 if(!r){RegCloseKey(key);return TRUE;}
 if(r!=ERROR_FILE_NOT_FOUND)return FALSE;
 r=RegOpenKeyExW(HKEY_CURRENT_USER,OLDKEY,0,KEY_READ|KEY_WRITE|DELETE,&key);
 if(r==ERROR_FILE_NOT_FOUND){
  // A new profile (including a reinstall after purge) starts tracking now.
  FILETIME cutoff;GetSystemTimeAsFileTime(&cutoff);
  return RegSetKeyValueW(HKEY_CURRENT_USER,PREFKEY,L"Imported",REG_BINARY,&cutoff,sizeof(cutoff))==ERROR_SUCCESS;
 }
 if(r)return FALSE;

 LONG (WINAPI *renameKey)(HKEY,LPCWSTR,LPCWSTR)=(void*)GetProcAddress(GetModuleHandleW(L"advapi32.dll"),"RegRenameKey");
 BOOL ok=renameKey&&renameKey(key,NULL,L"ZFileManager")==ERROR_SUCCESS;
 RegCloseKey(key);
 return ok;
}
static BOOL resetUser(int action){
 if(action<RESET_UI||action>PURGE_DATA)return FALSE;
 BOOL ok=TRUE;
 if(action>=RESET_DATA){
  // The plugin only stores values directly under its two per-user keys.
  // Never recurse into an unexpected subkey.
  if(!absentOrOK(RegDeleteKeyW(HKEY_CURRENT_USER,OLDKEY)))return FALSE;
  if(!absentOrOK(RegDeleteKeyW(HKEY_CURRENT_USER,PREFKEY)))return FALSE;
  if(action==PURGE_DATA)return TRUE;
 }
 HKEY key;
 if(RegCreateKeyExW(HKEY_CURRENT_USER,PREFKEY,0,NULL,0,KEY_SET_VALUE,NULL,&key,NULL))return FALSE;
 if(action==RESET_UI){
  LPCWSTR names[]={L"Dark",L"InterfaceLanguage",L"WindowClient",L"PaneSides",L"PaneWidths",L"DetailsView",L"HistoryDays",L"FileSort",L"CollapsedCollections"};
  for(unsigned i=0;i<sizeof(names)/sizeof(*names);i++)
   if(!absentOrOK(RegDeleteValueW(key,names[i])))ok=FALSE;
 }else{
  FILETIME cutoff;GetSystemTimeAsFileTime(&cutoff);
  if(RegSetValueExW(key,L"Imported",0,REG_BINARY,(BYTE*)&cutoff,sizeof(cutoff)))ok=FALSE;
  if(ok&&!absentOrOK(RegDeleteValueW(key,L"History")))ok=FALSE;
  if(ok&&!absentOrOK(RegDeleteValueW(key,L"TrackedHistory")))ok=FALSE;
 }
 RegCloseKey(key);
 return ok;
}
static BOOL userAction(int action){
 HANDLE mutex=CreateMutexW(NULL,FALSE,L"Local\\ZBrush.FileHistory.Registry");
 if(!mutex)return FALSE;
 DWORD result=WaitForSingleObject(mutex,3000);
 BOOL ok=FALSE;
 if(result==WAIT_OBJECT_0||result==WAIT_ABANDONED){
  ok=action?resetUser(action):migrateUser();
  ReleaseMutex(mutex);
 }
 CloseHandle(mutex);
 return ok;
}
