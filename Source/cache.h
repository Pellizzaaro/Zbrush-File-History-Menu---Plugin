typedef struct {
 WCHAR path[MAX_PATH];
 FILETIME modified,created;
 DWORD high,low;
} ImageKey;
static BOOL imageKey(LPCWSTR path,ImageKey *key){
 WIN32_FILE_ATTRIBUTE_DATA info;
 if(!GetFileAttributesExW(path,GetFileExInfoStandard,&info))return FALSE;
 wcscpy(key->path,path);
 key->modified=info.ftLastWriteTime;
 key->created=info.ftCreationTime;
 key->high=info.nFileSizeHigh;
 key->low=info.nFileSizeLow;
 return TRUE;
}
static BOOL matchesImage(const ImageKey *a,const ImageKey *b){
 return a->path[0]&&!_wcsicmp(a->path,b->path)&&a->high==b->high&&a->low==b->low&&
        !CompareFileTime(&a->modified,&b->modified)&&!CompareFileTime(&a->created,&b->created);
}
typedef struct { ImageKey key,companion; HBITMAP image; } PreviewSlot;
static PreviewSlot previews[16];
static unsigned nextPreview;
static HBITMAP cachedPreview(LPCWSTR path){
 ImageKey current;
 if(!imageKey(path,&current))return NULL;
 for(unsigned i=0;i<ARRAYSIZE(previews);i++){
  PreviewSlot *slot=&previews[i];
  if(!slot->image||!matchesImage(&slot->key,&current))continue;
  if(slot->companion.path[0]){
   ImageKey source;
   if(!imageKey(slot->companion.path,&source)||!matchesImage(&slot->companion,&source))continue;
  }
  return slot->image;
 }
 return NULL;
}
static void clearPreviews(void){
 for(unsigned i=0;i<ARRAYSIZE(previews);i++)
  if(previews[i].image)DeleteObject(previews[i].image);
 memset(previews,0,sizeof(previews));
 nextPreview=0;
 bitmap=NULL;
}
