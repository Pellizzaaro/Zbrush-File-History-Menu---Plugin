#include "hook.h"
static BOOL scriptPath(Path p){
 LPCWSTR dirs[]={L"ZData",L"ZScripts",L"ZData\\ZScripts"};
 for(int i=0;i<3;i++){
 swprintf(p,1024,L"%ls\\%ls\\DefaultZScript.txt",root,dirs[i]);
 if(file(p))return TRUE;
 }
 return FALSE;
}
static BOOL patch(BOOL remove){
 Path p,tmp,bak;if(!scriptPath(p))return remove;
 if(GetFileAttributes(p)&FILE_ATTRIBUTE_REPARSE_POINT)return FALSE;
 HANDLE f=CreateFile(p,GENERIC_READ,FILE_SHARE_READ,NULL,OPEN_EXISTING,0,NULL);
 if(f==INVALID_HANDLE_VALUE)return FALSE;
 DWORD n=GetFileSize(f,NULL),got=0;
 char *src=n<1048576?calloc(n+1,1):NULL;
 BOOL ok=src&&ReadFile(f,src,n,&got,NULL)&&got==n&&strlen(src)==n;
 CloseHandle(f);
 if(!ok){free(src);return FALSE;}
 char *updated=editScript(src,remove);
 if(!updated){free(src);return FALSE;}
 if(!strcmp(src,updated)){free(src);free(updated);return TRUE;}
 free(src);
 swprintf(tmp,1024,L"%ls.ZFileManager-%lu.tmp",p,GetCurrentProcessId());
 swprintf(bak,1024,L"%ls.ZFileManager-%llu.bak",p,(unsigned long long)GetTickCount64());
 f=CreateFile(tmp,GENERIC_WRITE,0,NULL,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,NULL);
 if(f==INVALID_HANDLE_VALUE){free(updated);return FALSE;}
 n=strlen(updated);ok=WriteFile(f,updated,n,&got,NULL)&&got==n&&FlushFileBuffers(f);
 CloseHandle(f);free(updated);
 if(ok)ok=ReplaceFile(p,tmp,bak,0,NULL,NULL);
 if(!ok)DeleteFile(tmp);
 return ok;
}
static BOOL startupChange(BOOL remove){
 Path p,self;WCHAR args[1500];
 if(!scriptPath(p))return remove;
 if(patch(remove))return TRUE;
 if(IsUserAnAdmin())return FALSE;
 GetModuleFileName(NULL,self,1024);
 swprintf(args,1500,L"%ls \"%ls\" \"-\"",remove?L"unhook":L"hook",root);
 wcscat(args,pt?L" pt-BR":L" en-US");
 SHELLEXECUTEINFO sh={.cbSize=sizeof(sh),.hwnd=w,.lpVerb=L"runas",.lpFile=self,.lpParameters=args,.fMask=SEE_MASK_NOCLOSEPROCESS,.nShow=SW_NORMAL};
 if(!ShellExecuteEx(&sh))return FALSE;
 DWORD code=1;WaitForSingleObject(sh.hProcess,INFINITE);GetExitCodeProcess(sh.hProcess,&code);CloseHandle(sh.hProcess);return code==0;
}
