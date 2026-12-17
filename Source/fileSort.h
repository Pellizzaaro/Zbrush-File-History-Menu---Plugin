static int fileOwners[MAX_VIEW_FILES],sortChoice;
static BOOL sortMenu;
static const WCHAR *sortLabels[][2]={
 {L"Last opened",L"Última abertura"},
 {L"Date modified",L"Data de modificação"},
 {L"Date created",L"Data de criação"},
 {L"File size",L"Tamanho do arquivo"},
 {L"Name",L"Nome"},
 {L"File type",L"Tipo de arquivo"}
};
static int chooseSort(int current,int row){
 return current/2==row?current^1:row*2;
}
static BOOL descendingSort(int choice){
 return (choice/2<4)!=(choice%2!=0);
}
typedef struct {
 int source,owner;
 ULONGLONG key;
 BOOL unknown;
 LPCWSTR name;
} FileRank;
static int rankFiles(const void *a,const void *b){
 const FileRank *x=a,*y=b;
 if(x->unknown!=y->unknown)return x->unknown?1:-1;
 int by=sortChoice/2;
 int name=_wcsicmp(x->name,y->name);
 int result=by==4?name:(x->key>y->key)-(x->key<y->key);
 if(result)return descendingSort(sortChoice) ? -result : result;
 if(name)return name;
 int path=_wcsicmp(items[x->source].path,items[y->source].path);
 return path?path:x->owner-y->owner;
}
static ULONGLONG sortTime(FILETIME t){
 return ((ULONGLONG)t.dwHighDateTime<<32)|t.dwLowDateTime;
}
// Resolve metadata once per visible file. Never perform disk I/O in qsort.
static int orderFiles(int preserve){
 static FileRank ranks[MAX_VIEW_FILES];
 static Entry copy[MAX_VIEW_FILES];
 int by=sortChoice/2,pos=0;
 for(int i=0;i<displayCount;i++){
  LPCWSTR path=items[i].path,leaf=wcsrchr(path,L'\\');
  FileRank r={.source=i,.owner=currentProject<0&&!searchView?-1:fileOwners[i],.name=leaf?leaf+1:path};
  if(by==0){r.key=sortTime(items[i].stamp);r.unknown=!r.key;}
  else if(by==5)r.key=typeOf(path);
  else if(by!=4){
   WIN32_FILE_ATTRIBUTE_DATA info;
   if(!GetFileAttributesExW(path,GetFileExInfoStandard,&info))r.unknown=TRUE;
   else if(by==3)r.key=((ULONGLONG)info.nFileSizeHigh<<32)|info.nFileSizeLow;
   else{r.key=sortTime(by==1?info.ftLastWriteTime:info.ftCreationTime);r.unknown=!r.key;}
  }
  ranks[i]=r;
 }
 qsort(ranks,displayCount,sizeof(*ranks),rankFiles);
 for(int i=0;i<displayCount;i++){
  copy[i]=items[ranks[i].source];
  fileOwners[i]=ranks[i].owner;
  if(ranks[i].source==preserve)pos=i;
 }
 memcpy(items,copy,displayCount*sizeof(*items));
 return pos;
}
