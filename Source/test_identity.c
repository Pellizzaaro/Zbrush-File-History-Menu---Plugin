/* Portable simulation of Win32 directory entries for identity.h. */
#include <assert.h>
#include <stdio.h>
#include <stdint.h>
#include <wchar.h>
#include <string.h>
typedef int BOOL,HANDLE,FILETIME;
typedef wchar_t WCHAR;
typedef const WCHAR *LPCWSTR;
typedef struct{int volume,hi,lo;FILETIME born;} Identity;
typedef struct{WCHAR path[260];FILETIME stamp;Identity id;}Entry;
typedef struct{int dwVolumeSerialNumber,nFileIndexHigh,nFileIndexLow,ftCreationTime,dwFileAttributes;}BY_HANDLE_FILE_INFORMATION;
typedef struct{WCHAR cFileName[260];int dwFileAttributes,ftCreationTime;}WIN32_FIND_DATA;
#define TRUE 1
#define FALSE 0
#define MAX_PATH 260
#define INVALID_HANDLE_VALUE -1
#define FILE_ATTRIBUTE_DIRECTORY 16
#define _wcsicmp wcscasecmp
#define CompareFileTime(a,b) (*(a)-*(b))
#define FindClose(x) ((void)0)
#define CloseHandle(x) ((void)0)
static Entry items[64];static int count;
static WCHAR *files[4];static int ids[]={71,72,73,74},cursor;
static int typeOf(LPCWSTR path){WCHAR *p=wcsrchr(path,L'.');return p&&(!_wcsicmp(p,L".ztl")||!_wcsicmp(p,L".zpr"));}
static int CreateFile(LPCWSTR p,...){
 for(int k=0;k<4;k++)if(files[k]&&!_wcsicmp(wcsrchr(p,L'\\')+1,files[k]))return k;
 return -1;
}
static int GetFileInformationByHandle(int k,BY_HANDLE_FILE_INFORMATION *b){
 *b=(BY_HANDLE_FILE_INFORMATION){77,0,ids[k],19,0};return TRUE;}
static int FindNextFile(int h,WIN32_FIND_DATA *d){
 while(++cursor<4)if(files[cursor]){wcscpy(d->cFileName,files[cursor]);d->ftCreationTime=19;d->dwFileAttributes=0;return TRUE;}return FALSE;}
static int FindFirstFile(LPCWSTR p,WIN32_FIND_DATA *d){
 cursor=wcschr(p,L'*')?-1:CreateFile(p)-1;return cursor>=-1&&FindNextFile(1,d)?1:-1;}
#define CreateFile(p,...) CreateFile(p)
#include "identity.h"
int main(void){
 count=1;files[0]=L"One.ztl";wcscpy(items[0].path,L"C:\\One.ztl");
 assert(!reconcile(items,&count)&&items[0].id.lo==71);
 files[0]=L"TWO.ZTL";files[1]=L"One.ztl";
 assert(reconcile(items,&count)&&!wcscmp(items[0].path,L"C:\\TWO.ZTL"));
 files[0]=L"two.ztl";assert(reconcile(items,&count)&&!wcscmp(items[0].path,L"C:\\two.ztl"));
 files[0]=NULL;assert(!reconcile(items,&count)&&!wcscmp(items[0].path,L"C:\\two.ztl"));
 files[0]=L"Three.ztl";files[2]=L"Alias.ztl";ids[2]=71;assert(!reconcile(items,&count));
 files[2]=NULL;items[1]=items[0];count=2;assert(reconcile(items,&count)&&count==1);
 assert(!wcscmp(items[0].path,L"C:\\Three.ztl"));
 files[0]=L"Different.txt";assert(!reconcile(items,&count));puts("Identity simulation passed");
}
