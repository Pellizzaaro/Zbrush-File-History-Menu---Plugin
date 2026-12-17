"""Run with Python 3 and GCC on Linux. Exercise the shipped C logic with fake disk/registry APIs."""
from pathlib import Path
import tempfile, subprocess
root=Path(__file__).resolve().parents[1]/'Source'
def part(name,a,b):
 s=(root/name).read_text()
 return s[s.index(a):s.index(b,s.index(a))]
s=r'''
#include <wchar.h>
#include <string.h>
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
typedef int HWND,BOOL;
typedef unsigned DWORD;
typedef unsigned char BYTE;
typedef wchar_t WCHAR;
typedef const WCHAR* LPCWSTR;
typedef struct {int lo;} Identity;
typedef struct {WCHAR path[260];Identity id;int stamp;} Entry;
enum { GLOBAL_SEARCH_SCOPE=-2, MAX_VIEW_FILES=4096+64 };
static Entry items[MAX_VIEW_FILES],recent[64];
static int count,recentCount,searchTotal,fileOwners[MAX_VIEW_FILES];
static int CompareFileTime(const int *a,const int *b){return (*a>*b)-(*a<*b);}
#define TRUE 1
#define FALSE 0
#define MAX_PATH 260
#define _wcsicmp wcscasecmp
#define _wcsnicmp wcsncasecmp
#define FindNLSStringEx(a,b,c,d,e,f,...) (wcsstr(c,e)?0:-1)
#define TR(a,b) a
#define same(a,b) ((a).lo==(b).lo)
#define MessageBox(...) answer
#define IDYES 1
static int answer,currentProject,failSave;
'''
s+=part('projects.h','#include <wctype.h>','static BOOL loadProjects')
s+=root.joinpath('search.h').read_text()
s+=part('tree.h','static WCHAR query','static int selectableCount')
s+=root.joinpath('searchResults.h').read_text()
s+=part('sync.h','static BOOL folderContains','static void forgetExclusion')
s+=r'''
static Projects persisted;
static BOOL storeProjects(void){if(failSave)return 0;persisted=projects;return 1;}
static void readProjects(HWND w){projects=persisted;}
static void record(LPCWSTR msg){}
static BOOL commitProject(HWND w,int next){return storeProjects();}
#define ERROR_FILE_NOT_FOUND 2
#define ERROR_PATH_NOT_FOUND 3
#define ERROR_NO_MORE_FILES 18
#define INVALID_FILE_ATTRIBUTES ((DWORD)-1)
#define INVALID_HANDLE_VALUE (-1)
#define FILE_ATTRIBUTE_DIRECTORY 16
#define FILE_ATTRIBUTE_REPARSE_POINT 1024
#define FILE_ATTRIBUTE_OFFLINE 4096
#define DRIVE_FIXED 3
typedef int HANDLE;
typedef struct {WCHAR cFileName[260],cAlternateFileName[14];} WIN32_FIND_DATAW;
static int mode,error;
#define GetLastError() error
#define GetDriveTypeW(p) (mode==1?4:3)
#define GetVolumeInformationW(p,a,b,v,...) (*(v)=55,mode!=2)
static DWORD GetFileAttributesW(LPCWSTR p){
 if(!wcscmp(p,L"C:\\Art"))return mode==3?1040:16;
 if(!wcscmp(p,L"C:\\Art\\Keep"))return 16;
 error=mode==4?5:3;
 return INVALID_FILE_ATTRIBUTES;
}
static int FindFirstFileW(LPCWSTR p,WIN32_FIND_DATAW *d){
 memset(d,0,sizeof(*d));wcscpy(d->cFileName,mode==5?L"Gone":L"Keep");return mode==6?-1:1;
}
#define FindNextFileW(h,d) (error=mode==7?5:18,0)
#define FindClose(h) ((void)0)
'''
s+=part('projects.h','static void unlinkProject','static void refreshCollection')
s+=r'''
int main(void){
 for(mode=1;mode<=7;mode++)assert(!folderGone(L"C:\\Art\\Gone"));
 mode=0;assert(folderGone(L"C:\\Art\\Gone\\Deep"));
 assert(!folderGone(L"C:\\Art\\Keep")&&!folderGone(L"\\\\share\\offline"));
 projects.total=5;
 projects.used=5;
 for(int i=0;i<5;i++)projects.links[i].project=i;
 projects.parent[0]=4;projects.parent[2]=3;projects.parent[3]=6;
 folded[1]=1;orderCollections();
 currentProject=1;BOOL chosen[128];assert(expandSelection(chosen)==3);
 marked[1]=marked[2]=1;markCount=2;answer=0;
 deleteCollections(0);assert(projects.total==5&&markCount==2);
 answer=1;deleteCollections(0);assert(projects.total==2&&projects.used==2);
 assert(projects.parent[0]==3&&projects.links[1].project==1);
 memset(&projects,0,sizeof projects);
 projects.total=4;
 wcscpy(projects.roots[0],L"C:\\Art");
 wcscpy(projects.roots[1],L"C:\\Art\\Gone");
 wcscpy(projects.roots[2],L"C:\\Art\\Keep");
 for(int i=0;i<3;i++)projects.recursive[i]=2;
 projects.parent[3]=3;
 persisted=projects;failSave=1;
 int next=2;assert(pruneFolders(0,&next)&&next==-1&&projects.total==4);
 failSave=0;next=2;assert(pruneFolders(0,&next)&&next==1&&projects.total==3);
 assert(!projects.parent[2]&&!projects.excludedFolders[0].group);
 assert(!pruneFolders(0,&next));
 projects.total=4;projects.recursive[3]=2;
 wcscpy(projects.roots[3],L"C:\\Art\\Keep\\Child");
 currentProject=1;orderCollections();deleteCollections(0);
 assert(projects.total==2&&!projects.excludedFolders[1].group);
 assert(projects.excludedFolders[0].group==2);
 memset(&projects,0,sizeof projects);projects.total=128;
 for(int i=1;i<128;i++)projects.parent[i]=i+1;
 currentProject=0;orderCollections();assert(expandSelection(chosen)==128);
 deleteCollections(0);assert(!projects.total);

 // Search actual collection-tree order with a collapsed parent.
 memset(&projects,0,sizeof projects);memset(folded,0,sizeof(folded));
 projects.total=4;
 wcscpy(projects.names[0],L"Study");
 wcscpy(projects.names[1],L"Anatomia");
 wcscpy(projects.names[2],L"Escultura");
 wcscpy(projects.names[3],L"Maçã");
 projects.parent[1]=2;projects.parent[3]=2;folded[0]=1;
 query[0]=0;orderCollections();assert(visibleRows==2);
 wcscpy(query,L"NATOM");orderCollections();
 assert(visibleRows==2&&rowIndex[1]==0&&rowIndex[2]==1&&matches[1]&&!matches[0]&&folded[0]);
 wcscpy(query,L"maca");orderCollections();assert(visibleRows==2&&rowIndex[2]==3);
 wcscpy(query,L"irrelevant");orderCollections();assert(visibleRows==0);
 query[0]=0;orderCollections();assert(visibleRows==2&&folded[0]);

 // Global search finds exact filename hits across folders and all history.
 memset(&projects,0,sizeof projects);memset(folded,0,sizeof(folded));
 projects.total=3;projects.used=5;
 wcscpy(projects.names[0],L"Studies");
 wcscpy(projects.names[1],L"Nested");
 wcscpy(projects.names[2],L"Other");
 projects.parent[1]=2;folded[0]=1;
 projects.links[0].project=0;wcscpy(projects.links[0].file.path,L"C:\\Studies\\Knight.ztl");
 projects.links[1].project=1;wcscpy(projects.links[1].file.path,L"C:\\Studies\\Scan_Woman_Bikini_001.ztl");
 projects.links[2].project=2;wcscpy(projects.links[2].file.path,L"D:\\Other\\Scan_Woman_Bikini_002.zpr");
 projects.links[3].project=2;wcscpy(projects.links[3].file.path,L"c:\\studies\\SCAN_WOMAN_BIKINI_001.ZTL");
 projects.links[4].project=2;wcscpy(projects.links[4].file.path,L"C:\\bikini\\NotMatching.ztl");
 recentCount=3;
 wcscpy(recent[0].path,projects.links[1].file.path);recent[0].stamp=123;
 wcscpy(recent[1].path,L"E:\\Recent\\Bikini_003.ztl");recent[1].stamp=50;
 wcscpy(recent[2].path,L"E:\\Recent\\Head.ztl");
 wcscpy(query,L"bikini");orderCollections();buildSearchView(GLOBAL_SEARCH_SCOPE);
 assert(visibleRows==3&&rowIndex[0]==GLOBAL_SEARCH_SCOPE&&folded[0]);
 assert(searchTotal==3&&count==3&&totals[0]==1&&totals[1]==1&&totals[2]==2);
 assert(fileOwners[0]==1&&items[0].stamp==123&&fileOwners[1]==2&&fileOwners[2]==-1);
 for(int i=0;i<count;i++)assert(fileNameMatches(items[i].path,query));
 assert(recentCount==3&&projects.used==5&&!wcscmp(recent[2].path,L"E:\\Recent\\Head.ztl"));
 buildSearchView(0);assert(searchTotal==3&&count==1&&fileOwners[0]==1);
 projects.links[5]=projects.links[1];projects.links[5].project=0;projects.used++;
 orderCollections();buildSearchView(0);
 assert(totals[0]==1&&count==1&&searchTotal==3);
 projects.used--;
 wcscpy(query,L"Bikini_003");orderCollections();buildSearchView(GLOBAL_SEARCH_SCOPE);assert(visibleRows==0&&count==1&&fileOwners[0]==-1);
 wcscpy(query,L"not found");orderCollections();buildSearchView(GLOBAL_SEARCH_SCOPE);assert(visibleRows==0&&count==0);
 query[0]=0;orderCollections();assert(rowIndex[0]==-1&&folded[0]&&projects.used==5&&recentCount==3);
 // Full collection capacity plus recent history still fits the result view.
 memset(&projects,0,sizeof projects);projects.total=1;projects.used=4096;
 for(int i=0;i<4096;i++)swprintf(projects.links[i].file.path,260,L"C:\\art\\Mesh_%d.ztl",i);
 recentCount=64;
 for(int i=0;i<64;i++)swprintf(recent[i].path,260,L"D:\\recent\\Mesh_%d.zpr",i);
 wcscpy(query,L"mesh");orderCollections();buildSearchView(GLOBAL_SEARCH_SCOPE);
 assert(count==4160&&searchTotal==4160);
 puts("Collection deletion, folder availability and global filename search tests passed");
}
'''
with tempfile.TemporaryDirectory() as tmp:
 p=Path(tmp)/'test.c';p.write_text(s)
 subprocess.run(['gcc','-O1','-fsanitize=undefined','-fno-sanitize-recover=all','-I',str(root),str(p),'-o',str(p.with_suffix(''))],check=True)
 subprocess.run([str(p.with_suffix(''))],check=True)
