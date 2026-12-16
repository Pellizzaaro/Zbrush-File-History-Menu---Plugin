static BOOL identify(LPCWSTR path,Identity *out){
 HANDLE h=CreateFile(path,FILE_READ_ATTRIBUTES,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,NULL,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,NULL);
 if(h==INVALID_HANDLE_VALUE)return FALSE;
 BY_HANDLE_FILE_INFORMATION info;
 BOOL ok=GetFileInformationByHandle(h,&info);
 CloseHandle(h);
 if(!ok||!(info.nFileIndexHigh||info.nFileIndexLow)||(info.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY))return FALSE;
 *out=(Identity){info.dwVolumeSerialNumber,info.nFileIndexHigh,info.nFileIndexLow,info.ftCreationTime};
 return TRUE;
}
static BOOL same(Identity a,Identity b){
 return (a.hi||a.lo)&&a.volume==b.volume&&a.hi==b.hi&&a.lo==b.lo&&!CompareFileTime(&a.born,&b.born);
}
static BOOL resolve(Entry *e){
 Identity now={0};
 WCHAR *name=wcsrchr(e->path,L'\\');
 if(!name||!typeOf(e->path))return FALSE;
 if(identify(e->path,&now)&&(!(e->id.hi||e->id.lo)||same(e->id,now))){
  e->id=now;
  WIN32_FIND_DATA d;HANDLE f=FindFirstFile(e->path,&d);
  if(f!=INVALID_HANDLE_VALUE){FindClose(f);
   if(!_wcsicmp(name+1,d.cFileName)&&wcscmp(name+1,d.cFileName)){
    wcscpy(name+1,d.cFileName);return TRUE;}}
  return FALSE;
 }
 if(!(e->id.hi||e->id.lo))return FALSE;
 WCHAR candidate[2*MAX_PATH],match[MAX_PATH]={0};
 size_t prefix=name+1-e->path;
 wmemcpy(candidate,e->path,prefix);wcscpy(candidate+prefix,L"*");
 WIN32_FIND_DATA d;HANDLE f=FindFirstFile(candidate,&d);
 if(f==INVALID_HANDLE_VALUE)return FALSE;
 do{
 if(!typeOf(d.cFileName)||prefix+wcslen(d.cFileName)>=MAX_PATH||
    (d.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY)||CompareFileTime(&d.ftCreationTime,&e->id.born))continue;
 wcscpy(candidate+prefix,d.cFileName);Identity id;
 if(identify(candidate,&id)&&same(e->id,id)){
  if(*match){*match=0;break;}
  wcscpy(match,candidate);
 }
 }while(FindNextFile(f,&d));
 FindClose(f);
 if(*match){wcscpy(e->path,match);return TRUE;}
 if(now.hi||now.lo)e->id=now;
 return FALSE;
}
static BOOL reconcile(Entry *items,int *length){
 int count=*length;
 BOOL changed=FALSE;
 for(int i=0;i<count;i++){
  if(resolve(items+i))changed=TRUE;
  for(int j=0;j<i;j++)if(!_wcsicmp(items[i].path,items[j].path)){
   count--;memmove(items+i,items+i+1,(count-i)*sizeof(Entry));i--;changed=TRUE;break;
  }
 }
 *length=count;
 return changed;
}
