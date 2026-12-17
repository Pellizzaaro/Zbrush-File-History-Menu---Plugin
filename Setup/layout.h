/* Shared plug-in layouts used by older ZBrush installations. */
enum { SHARED_NONE, SHARED_STARTUP, SHARED_DATA, SHARED_DATA_STARTUP };
static int sharedLayout(int startupPlugins,int dataPlugins,int nestedPlugins,
                        int startup,int data,int nested){
 if(startupPlugins)return SHARED_STARTUP;
 if(nestedPlugins)return SHARED_DATA_STARTUP;
 if(dataPlugins)return SHARED_DATA;
 if(startup)return SHARED_STARTUP;
 if(nested)return SHARED_DATA_STARTUP;
 return data?SHARED_DATA:SHARED_NONE;
}
static const wchar_t *sharedPart(int kind){
 switch(kind){
 case SHARED_STARTUP:return L"ZStartup\\ZPlugs64";
 case SHARED_DATA:return L"ZData\\ZPlugs64";
 case SHARED_DATA_STARTUP:return L"ZData\\ZStartup\\ZPlugs64";
 default:return L"";
 }
}
static int recommendsAssets(int year,int minor){
 (void)minor;
 return year>=2026&&year<=2099;
}
static int canUseShared(int kind){return kind!=SHARED_NONE;}
static int defaultShared(int year,int minor,int kind){
 if(recommendsAssets(year,minor)||!canUseShared(kind))return 0;
 return 1;
}
static int assetTarget(const wchar_t *path,wchar_t *out,size_t capacity,
                       int (*exists)(const wchar_t *)){
 wchar_t base[1024];
 size_t n=wcslen(path);
 if(!n||n>=sizeof(base)/sizeof(*base))return 0;
 wcscpy(base,path);
 while(n>3&&base[n-1]==L'\\')base[--n]=0;
 const wchar_t *leaf=wcsrchr(base,L'\\');
 if(!leaf)return 0;
 if(!_wcsicmp(leaf+1,L"ZPlugs64")){
  wchar_t parent[1024];wcscpy(parent,base);
  *wcsrchr(parent,L'\\')=0;
  const wchar_t *last=wcsrchr(parent,L'\\');
  if(!last||_wcsicmp(last+1,L"ZStartup")||!exists(parent))return 0;
  if(!exists(base)||n>=capacity)return 0;
  wcscpy(out,base);return 1;
 }
 if(_wcsicmp(leaf+1,L"ZStartup")){
  if(n+9>=sizeof(base)/sizeof(*base))return 0;
  wcscat(base,L"\\ZStartup");
 }
 if(!exists(base)||wcslen(base)+10>=capacity)return 0;
 wcscpy(out,base);wcscat(out,L"\\ZPlugs64");return 1;
}
