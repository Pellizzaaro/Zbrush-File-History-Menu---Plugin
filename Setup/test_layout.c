#include <assert.h>
#include <stdio.h>
#include <wchar.h>
#define _wcsicmp wcscasecmp
#include "layout.h"
static int exists(const wchar_t *path){
 const wchar_t *paths[]={L"C:\\Users\\User\\AppData\\Roaming\\Maxon\\ZBrush_123\\ZStartup",
  L"C:\\Users\\User\\AppData\\Roaming\\Maxon\\ZBrush_123\\ZStartup\\ZPlugs64",
  L"D:\\Assets\\ZStartup",L"C:\\Other\\ZPlugs64"};
 for(int i=0;i<sizeof(paths)/sizeof(*paths);i++)if(!wcscasecmp(paths[i],path))return 1;
 return 0;
}
int main(void){
 assert(canUseShared(SHARED_STARTUP)&&canUseShared(SHARED_DATA_STARTUP)&&canUseShared(SHARED_DATA));
 assert(!canUseShared(SHARED_NONE));
 assert(defaultShared(2025,1,SHARED_DATA));
 assert(defaultShared(2024,0,SHARED_STARTUP));
 assert(!defaultShared(2026,0,SHARED_DATA_STARTUP));
 assert(!defaultShared(2026,1,SHARED_DATA_STARTUP));
 assert(!defaultShared(2026,2,SHARED_STARTUP));
 assert(!defaultShared(2027,0,SHARED_DATA));
 assert(!defaultShared(2026,-1,SHARED_DATA_STARTUP));
 assert(!defaultShared(2025,1,SHARED_NONE));
 assert(sharedLayout(1,1,1,1,1,1)==SHARED_STARTUP);
 assert(sharedLayout(0,0,1,0,1,1)==SHARED_DATA_STARTUP);
 assert(sharedLayout(0,1,0,0,1,0)==SHARED_DATA);
 assert(sharedLayout(0,0,0,1,1,1)==SHARED_STARTUP);
 assert(sharedLayout(0,0,0,0,1,1)==SHARED_DATA_STARTUP);
 assert(sharedLayout(0,0,0,0,1,0)==SHARED_DATA);
 assert(sharedLayout(0,0,0,0,0,0)==SHARED_NONE);
 assert(!wcscmp(sharedPart(SHARED_DATA_STARTUP),L"ZData\\ZStartup\\ZPlugs64"));
 wchar_t out[1024];
 const wchar_t *asset=L"C:\\Users\\User\\AppData\\Roaming\\Maxon\\ZBrush_123";
 const wchar_t *dest=L"C:\\Users\\User\\AppData\\Roaming\\Maxon\\ZBrush_123\\ZStartup\\ZPlugs64";
 assert(assetTarget(asset,out,1024,exists)&&!wcscmp(out,dest));
 assert(assetTarget(dest,out,1024,exists)&&!wcscmp(out,dest));
 assert(assetTarget(L"C:\\Users\\User\\AppData\\Roaming\\Maxon\\ZBrush_123\\ZStartup\\",out,1024,exists)&&!wcscmp(out,dest));
 assert(assetTarget(L"D:\\Assets",out,1024,exists)&&!wcscmp(out,L"D:\\Assets\\ZStartup\\ZPlugs64"));
 assert(!assetTarget(L"D:\\Assets",out,5,exists));
 assert(!assetTarget(L"C:\\Other\\ZPlugs64",out,1024,exists));
 assert(!assetTarget(L"C:\\Program Files\\Maxon ZBrush 2026",out,1024,exists));
 puts("Version selection and destination layout tests passed");
}
