// Only a complete listing of an accessible local parent can prove absence.
// Never follow junctions, disconnected shares, offline placeholders or aliases.
static BOOL pathMissing(DWORD error){
 return error==ERROR_FILE_NOT_FOUND||error==ERROR_PATH_NOT_FOUND;
}
static BOOL folderGone(LPCWSTR path){
 if(!path[0]||path[1]!=L':'||path[2]!=L'\\'||!path[3])return FALSE;
 WCHAR parent[MAX_PATH]={path[0],L':',L'\\',0};
 if(GetDriveTypeW(parent)!=DRIVE_FIXED)return FALSE;
 if(GetFileAttributesW(path)!=INVALID_FILE_ATTRIBUTES||!pathMissing(GetLastError()))return FALSE;
 DWORD volume,after;
 if(!GetVolumeInformationW(parent,NULL,0,&volume,NULL,NULL,NULL,0))return FALSE;
 WCHAR drive[4];wcscpy(drive,parent);
 for(LPCWSTR part=path+3;*part;){
  LPCWSTR slash=wcschr(part,L'\\');
  size_t n=slash?(size_t)(slash-part):wcslen(part),start=part-path;
  if(!n||start+n>=MAX_PATH||part[n-1]==L'.'||part[n-1]==L' ')return FALSE;
  wmemcpy(parent+start,part,n);parent[start+n]=0;
  DWORD attrs=GetFileAttributesW(parent);
  if(attrs==INVALID_FILE_ATTRIBUTES){
   if(!pathMissing(GetLastError())||start+1>=MAX_PATH)return FALSE;
   parent[start]=L'*';parent[start+1]=0;
   WIN32_FIND_DATAW data;
   HANDLE find=FindFirstFileW(parent,&data);
   if(find==INVALID_HANDLE_VALUE)return FALSE;
   BOOL absent=TRUE;
   do{
    if((wcslen(data.cFileName)==n&&!_wcsnicmp(data.cFileName,part,n))||
       (wcslen(data.cAlternateFileName)==n&&!_wcsnicmp(data.cAlternateFileName,part,n))){
     absent=FALSE;break;
    }
   }while(FindNextFileW(find,&data));
   DWORD status=GetLastError();FindClose(find);
   return absent&&status==ERROR_NO_MORE_FILES&&
    GetVolumeInformationW(drive,NULL,0,&after,NULL,NULL,NULL,0)&&after==volume&&
    GetFileAttributesW(path)==INVALID_FILE_ATTRIBUTES&&pathMissing(GetLastError());
  }
  if(!(attrs&FILE_ATTRIBUTE_DIRECTORY)||(attrs&(FILE_ATTRIBUTE_REPARSE_POINT|FILE_ATTRIBUTE_OFFLINE))||!slash)return FALSE;
  parent[start+n]=L'\\';part=slash+1;
 }
 return FALSE;
}
