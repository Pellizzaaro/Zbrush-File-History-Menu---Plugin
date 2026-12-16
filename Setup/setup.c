#define COBJMACROS
#define UNICODE
#define _UNICODE
#include <windows.h>
#include <shlobj.h>
static BOOL pt;
#define TR(en,br) (pt?(br):(en))
#undef MessageBox
#define MessageBox(h,m,t,f) MessageBoxExW(h,m,t,f,pt?0x0416:0x0409)
#define SETUP_UI
#include "../Source/theme.h"
#include "../Picker.h"
#include <dwmapi.h>
#include <commdlg.h>
#include <tlhelp32.h>
#include <wchar.h>
#include <stdio.h>
#include <stdlib.h>
#ifdef UNINSTALL_ONLY
#define title TR(L"Uninstall ZFileManager",L"Desinstalar o ZFileManager")
#else
#define title TR(L"ZFileManager Setup",L"Instalação do ZFileManager")
#endif
typedef WCHAR Path[1024];
static Path root,source,compiled,stage,folder;
static int waiting,ticks,stable;
static DWORD last,automatic;
static BOOL cleanInstall;
static HWND w;
static BOOL file(LPCWSTR p){DWORD a=GetFileAttributes(p);return a!=INVALID_FILE_ATTRIBUTES&&!(a&FILE_ATTRIBUTE_DIRECTORY);}
static BOOL dir(LPCWSTR p){DWORD a=GetFileAttributes(p);return a!=INVALID_FILE_ATTRIBUTES&&(a&FILE_ATTRIBUTE_DIRECTORY);}
static void say(LPCWSTR s){MessageBox(w,s,title,MB_OK|MB_ICONINFORMATION);}
static BOOL fail(LPCWSTR s){
 WCHAR msg[2400],why[512]={0};DWORD n=GetLastError();
 FormatMessage(FORMAT_MESSAGE_FROM_SYSTEM|FORMAT_MESSAGE_IGNORE_INSERTS,NULL,n,0,why,512,NULL);
 swprintf(msg,2400,L"%ls\n%ls\n%ls",s,folder,why);MessageBox(w,msg,title,MB_ICONERROR);return FALSE;
}
static BOOL resource(int id,LPCWSTR dest){
 HRSRC r=FindResource(NULL,MAKEINTRESOURCE(id),RT_RCDATA);
 if(!r)return FALSE;
 void *p=LockResource(LoadResource(NULL,r));DWORD size=SizeofResource(NULL,r),written=0;
 HANDLE h=CreateFile(dest,GENERIC_WRITE,0,NULL,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,NULL);
 if(h==INVALID_HANDLE_VALUE)return FALSE;
 BOOL ok=WriteFile(h,p,size,&written,NULL)&&written==size;
 CloseHandle(h);if(!ok)DeleteFile(dest);return ok;
}
static BOOL running(void){
 HANDLE snap=CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS,0);
 if(snap==INVALID_HANDLE_VALUE)return FALSE;
 PROCESSENTRY32 e={.dwSize=sizeof(e)};BOOL found=FALSE;
 if(Process32First(snap,&e))do{if(!_wcsicmp(e.szExeFile,L"ZBrush.exe")){found=TRUE;break;}}while(Process32Next(snap,&e));
 CloseHandle(snap);return found;
}
static void add(LPCWSTR path){
 Path exe;if(wcslen(path)>=190)return;
 swprintf(exe,1024,L"%ls\\ZBrush.exe",path);if(!file(exe))return;
 LRESULT i=SendDlgItemMessage(w,10,CB_FINDSTRINGEXACT,-1,(LPARAM)path);
 if(i==CB_ERR)i=SendDlgItemMessage(w,10,CB_ADDSTRING,0,(LPARAM)path);
 SendDlgItemMessage(w,10,CB_SETCURSEL,i,0);
}
static void scan(LPCWSTR parent){
 Path pattern,p;swprintf(pattern,1024,L"%ls\\*ZBrush*",parent);
 WIN32_FIND_DATA d;HANDLE h=FindFirstFile(pattern,&d);
 if(h==INVALID_HANDLE_VALUE)return;
 do{if(d.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY){
 swprintf(p,1024,L"%ls\\%ls",parent,d.cFileName);add(p);
 }}while(FindNextFile(h,&d));FindClose(h);
}
#include "layout.h"
static BOOL shared;
static Path chosenAsset;
static BOOL subdir(LPCWSTR part){
 Path p;swprintf(p,1024,L"%ls\\%ls",root,part);return dir(p);
}
static int layout(void){
 return sharedLayout(subdir(L"ZStartup\\ZPlugs64"),subdir(L"ZData\\ZPlugs64"),subdir(L"ZStartup"),subdir(L"ZData"));
}
static void selectRoot(void){
 *chosenAsset=0;*root=0;
 int i=SendDlgItemMessage(w,10,CB_GETCURSEL,0,0);
 if(i<0)return;
 SendDlgItemMessage(w,10,CB_GETLBTEXT,i,(LPARAM)root);
 Path exe;swprintf(exe,1024,L"%ls\\ZBrush.exe",root);
 DWORD dummy=0,n=GetFileVersionInfoSize(exe,&dummy);
 int year=0,minor=-1;
 if(n){
  void *info=malloc(n);VS_FIXEDFILEINFO *v=NULL;UINT len=0;
  if(info&&GetFileVersionInfo(exe,0,n,info)&&VerQueryValue(info,L"\\",(void**)&v,&len)&&len>=sizeof(*v)){
   year=HIWORD(v->dwFileVersionMS);minor=LOWORD(v->dwFileVersionMS);
  }
  free(info);
 }
 if(year<2018||year>2099){
  const WCHAR *leaf=wcsrchr(root,L'\\');leaf=leaf?leaf+1:root;
  for(const WCHAR *c=leaf;*c;c++)if(*c==L'2'&&c[1]==L'0'){year=_wtoi(c);minor=-1;break;}
 }
 CheckDlgButton(w,24,defaultShared(year,minor,subdir(L"ZStartup"),subdir(L"ZData"))?BST_CHECKED:BST_UNCHECKED);
}
static BOOL programTarget(WCHAR *destination){
 int kind=layout();if(!kind)return FALSE;
 swprintf(destination,1024,L"%ls\\%ls\\ZPlugs64",root,kind==1?L"ZStartup":L"ZData");
 return TRUE;
}
static BOOL browseTarget(void){
 Path p;if(!filePicker(w,p,2))return FALSE;
 WCHAR *name=wcsrchr(p,L'\\');if(!name)return FALSE;
 if(!_wcsicmp(name+1,L"ZPlugs64"))wcscpy(folder,p);
 else if(!_wcsicmp(name+1,L"ZStartup"))swprintf(folder,1024,L"%ls\\ZPlugs64",p);
 else{
 wcscat(p,L"\\ZStartup");
 if(!dir(p)){say(TR(L"The selected directory has no ZStartup folder. Setup cancelled without installing.",L"A pasta selecionada não contém a pasta ZStartup. A instalação foi cancelada."));return FALSE;}
 swprintf(folder,1024,L"%ls\\ZPlugs64",p);
 }
 return TRUE;
}
static BOOL target(void){
 if(shared){
  if(programTarget(folder))return TRUE;
  say(TR(L"Choose a ZBrush installation containing ZStartup or ZData.",L"Escolha uma instalação do ZBrush com ZStartup ou ZData."));return FALSE;
 }
 if(*chosenAsset){wcscpy(folder,chosenAsset);return TRUE;}
 Path app,pattern,p;int any=0;
 if(FAILED(SHGetFolderPath(NULL,CSIDL_APPDATA,NULL,0,app)))return FALSE;
 swprintf(pattern,1024,L"%ls\\Maxon\\ZBrush*",app);
 WIN32_FIND_DATA d;HANDLE h=FindFirstFile(pattern,&d);
 if(h!=INVALID_HANDLE_VALUE){
 do{swprintf(p,1024,L"%ls\\Maxon\\%ls\\ZStartup",app,d.cFileName);if(dir(p))any++;}while(FindNextFile(h,&d));
 FindClose(h);}
 h=FindFirstFile(pattern,&d);
 if(h!=INVALID_HANDLE_VALUE){
 do{swprintf(p,1024,L"%ls\\Maxon\\%ls\\ZStartup",app,d.cFileName);if(!dir(p))continue;
 swprintf(folder,1024,L"%ls\\Maxon\\%ls\\ZStartup\\ZPlugs64",app,d.cFileName);
 if(any==1){FindClose(h);return TRUE;}
 swprintf(p,1024,TR(L"Use this ZBrush profile?\n\n%ls\n\nChoose No for the next profile.",L"Usar este perfil do ZBrush?\n\n%ls\n\nEscolha Não para ver o próximo perfil."),folder);
 int ans=MessageBox(w,p,title,MB_YESNOCANCEL);
 if(ans!=IDNO){FindClose(h);return ans==IDYES;}
 }while(FindNextFile(h,&d));FindClose(h);}
 *folder=0;return browseTarget();
}
static BOOL verifyDll(LPCWSTR path){
 HRSRC res=FindResource(NULL,MAKEINTRESOURCE(202),RT_RCDATA);
 DWORD n=SizeofResource(NULL,res),got=0;
 const void *expected=LockResource(LoadResource(NULL,res));
 if(!n||!expected)return FALSE;
 HANDLE f=CreateFile(path,GENERIC_READ,FILE_SHARE_READ,NULL,OPEN_EXISTING,0,NULL);
 if(f==INVALID_HANDLE_VALUE)return FALSE;
 LARGE_INTEGER size;
 BYTE *bytes=malloc(n);
 BOOL good=bytes&&GetFileSizeEx(f,&size)&&size.QuadPart==n&&ReadFile(f,bytes,n,&got,NULL)&&got==n&&!memcmp(bytes,expected,n);
 free(bytes);CloseHandle(f);return good;
}
static BOOL bridge(LPCWSTR dirpath){
 Path z;swprintf(z,1024,L"%ls\\ZFileManager.zsc",dirpath);
 WIN32_FILE_ATTRIBUTE_DATA f;
 return GetFileAttributesEx(z,GetFileExInfoStandard,&f)&&!(f.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY)&&f.nFileSizeLow>0;
}
#include "startup.h"
static void success(void){
 if(!userAction(cleanInstall?RESET_DATA:0)){
  say(TR(L"Plugin installed, but the settings update failed. Check your Windows permissions.",L"Plugin instalado, mas houve falha ao atualizar as configurações. Verifique as permissões do Windows."));
  return;
 }
 Path exe;swprintf(exe,1024,L"%ls\\ZBrush.exe",root);
 RegSetKeyValue(HKEY_CURRENT_USER,PREFKEY,L"ZBrushPath",REG_SZ,exe,(wcslen(exe)+1)*sizeof(WCHAR));

 if(RegSetKeyValue(HKEY_CURRENT_USER,PREFKEY,L"Startup",REG_DWORD,&automatic,sizeof automatic)!=ERROR_SUCCESS){
 say(TR(L"ZFileManager installed, but the startup preference could not be saved.",L"ZFileManager instalado, mas não foi possível salvar a preferência de inicialização."));return;}
 if(!startupChange(TRUE))say(TR(L"An older startup block may still be present. Check DefaultZScript.txt.",L"Pode haver um bloco antigo de inicialização. Verifique DefaultZScript.txt."));
 WCHAR msg[1500];
 swprintf(msg,1500,TR(L"ZFileManager v1.2 installed and verified.\n\n%ls\\ZFileManagerData\\ZFileManager.dll\n\nStart ZBrush. Open ZPlugin > ZFileManager > Recent Projects.",L"ZFileManager v1.2 instalado e verificado.\n\n%ls\\ZFileManagerData\\ZFileManager.dll\n\nAbra o ZBrush e acesse ZPlugin > ZFileManager > Recent Projects."),folder);
 say(msg);
}
static BOOL suspended;
static int operation;
static BOOL loader(int action){
 Path active[3],held[3];
 for(int k=0;k<3;k++){
 swprintf(active[k],1024,L"%ls\\%ls.zsc",folder,k==2?L"FileHistory":k==1?L"RecentShelf":L"ZFileManager");
 swprintf(held[k],1024,L"%ls.disabled",active[k]);
 if(action==1&&file(held[k])){say(TR(L"A disabled backup already exists. Move the .disabled backup out of the plugin folder first.",L"Já existe um backup desativado. Mova o backup .disabled para fora da pasta de plugins antes de continuar."));return FALSE;}
 }
 BOOL moved[3]={0};
 for(int k=0;k<3;k++){
 if(action==1&&file(active[k])){
 if(!MoveFile(active[k],held[k])){
 for(int j=0;j<k;j++)if(moved[j])MoveFile(held[j],active[j]);
 return fail(TR(L"Failed to temporarily disable the previous plugin.",L"Não foi possível desativar temporariamente o plugin anterior."));}
 moved[k]=TRUE;
 }else if(action==2&&file(held[k])){
 if(!MoveFile(held[k],active[k]))return fail(TR(L"Restore failed. The previous script is saved with a .disabled suffix.",L"Falha na restauração. O script anterior está salvo com o sufixo .disabled."));
 }else if(action==3&&file(held[k])){
 if(!DeleteFile(held[k]))say(TR(L"An inactive .disabled backup remains in the plugin folder.",L"Uma cópia de segurança .disabled permanece na pasta de plugins."));
 }}
 return TRUE;
}
static BOOL apply(BOOL remove){
 Path data,dll,zsc,znew,dnew,backup;
 if(wcslen(folder)>210){say(TR(L"The destination path is too long.",L"O caminho de destino é muito longo."));return FALSE;}
 swprintf(data,1024,L"%ls\\ZFileManagerData",folder);
 swprintf(dll,1024,L"%ls\\ZFileManager.dll",data);
 swprintf(zsc,1024,L"%ls\\ZFileManager.zsc",folder);
 swprintf(znew,1024,L"%ls.%lu.tmp",zsc,GetCurrentProcessId());
 swprintf(dnew,1024,L"%ls.%lu.tmp",dll,GetCurrentProcessId());
 swprintf(backup,1024,L"%ls.%lu.bak",dll,GetCurrentProcessId());
 if(dir(data)&&(GetFileAttributes(data)&FILE_ATTRIBUTE_REPARSE_POINT)){say(TR(L"Cannot install into a redirected plugin data folder.",L"Não é possível instalar em uma pasta de dados redirecionada."));return FALSE;}
 if(remove){
 if(!file(zsc)&&!file(dll)){say(TR(L"ZFileManager was not found in this location.",L"O ZFileManager não foi encontrado neste local."));return FALSE;}
 if((file(dll)&&!DeleteFile(dll))||(file(zsc)&&!DeleteFile(zsc)))return fail(TR(L"Could not finish uninstalling. Check file permissions and retry.",L"Não foi possível concluir a desinstalação. Verifique as permissões e tente novamente."));
 RemoveDirectory(data);return TRUE;
 }
 if(!dir(data)){int err=SHCreateDirectoryEx(w,data,NULL);if(err&&!dir(data)){SetLastError(err);return fail(TR(L"Cannot create the plugin folder.",L"Não foi possível criar a pasta do plugin."));}}
 BOOL reuse=FALSE;
 if(!*compiled)return FALSE;
 if(!reuse&&!CopyFile(compiled,znew,TRUE))return fail(TR(L"Could not stage the compiled plugin.",L"Não foi possível preparar o plugin compilado."));
 if(!resource(202,dnew)){if(!reuse)DeleteFile(znew);return fail(TR(L"Could not extract ZFileManager.dll.",L"Não foi possível extrair ZFileManager.dll."));}
 if(!verifyDll(dnew)){DeleteFile(dnew);if(!reuse)DeleteFile(znew);say(TR(L"Staged DLL did not pass verification.",L"A DLL não passou na verificação."));return FALSE;}
 BOOL old=file(dll);
 if(old&&!MoveFile(dll,backup))goto problem;
 if(!MoveFile(dnew,dll)){if(old)MoveFile(backup,dll);goto problem;}
 if(!verifyDll(dll)||(!reuse&&!MoveFileEx(znew,zsc,MOVEFILE_REPLACE_EXISTING))){
 DeleteFile(dll);if(old)MoveFile(backup,dll);goto problem;}
 Path oldScript,oldData,oldDll;
 swprintf(oldScript,1024,L"%ls\\FileHistory.zsc.disabled",folder);
 if(file(oldScript)){
  swprintf(oldData,1024,L"%ls\\FileHistoryData",folder);
  swprintf(oldDll,1024,L"%ls\\FileHistory.dll",oldData);
  if(dir(oldData)&&!(GetFileAttributes(oldData)&FILE_ATTRIBUTE_REPARSE_POINT)&&file(oldDll)){
   if(DeleteFile(oldDll))RemoveDirectory(oldData);
   else say(TR(L"The previous FileHistory.dll remains inactive.",L"A versão anterior de FileHistory.dll permanece inativa."));
  }
 }
 loader(3);
 if(old&&!DeleteFile(backup))say(TR(L"An inactive .bak file remains in ZFileManagerData. The replacement is installed.",L"A nova versão foi instalada. Uma cópia .bak permanece em ZFileManagerData."));
 return TRUE;
problem:{
 DWORD err=GetLastError();if(!reuse)DeleteFile(znew);DeleteFile(dnew);SetLastError(err);return fail(TR(L"Could not replace the plugin. Check file permissions and retry.",L"Não foi possível substituir o plugin. Verifique as permissões e tente novamente."));}
}
static BOOL install(BOOL remove){
 if(!*folder&&!target())return FALSE;
 if(!shared||IsUserAnAdmin())return operation?loader(operation):apply(remove);
 Path self;WCHAR args[2048];GetModuleFileName(NULL,self,1024);
 swprintf(args,2048,L"%ls \"%ls\" \"%ls\"",operation==1?L"pause":operation==2?L"restore":remove?L"remove":L"install",root,*compiled?compiled:L"-");
 wcscat(args,pt?L" pt-BR":L" en-US");
 SHELLEXECUTEINFO sh={.cbSize=sizeof(sh),.hwnd=w,.lpVerb=L"runas",.lpFile=self,.lpParameters=args,.fMask=SEE_MASK_NOCLOSEPROCESS,.nShow=SW_NORMAL};
 if(!ShellExecuteEx(&sh))return fail(TR(L"Windows did not grant access to the ZBrush installation.",L"O Windows não permitiu o acesso à instalação do ZBrush."));
 DWORD code=1;WaitForSingleObject(sh.hProcess,INFINITE);GetExitCodeProcess(sh.hProcess,&code);CloseHandle(sh.hProcess);return code==0;
}
static void restore(void){
 if(!suspended)return;
 operation=2;suspended=!install(FALSE);operation=0;
}
static void cleanup(void){
 restore();
 if(*stage){DeleteFile(source);DeleteFile(compiled);RemoveDirectory(stage);*stage=0;}
}
static void start(void){
 cleanInstall=IsDlgButtonChecked(w,27)==BST_CHECKED;
 if(cleanInstall&&MessageBox(w,TR(L"Clean installation will remove all settings, collections and history for this Windows user. Continue?",L"A instalação limpa removerá todas as configurações, coleções e o histórico deste usuário do Windows. Continuar?"),title,MB_YESNO|MB_DEFBUTTON2)!=IDYES)return;
 automatic=IsDlgButtonChecked(w,23)==BST_CHECKED;
 Path tmp,exe,args;
 DWORD tempLength=GetTempPath(MAX_PATH,tmp);
 if(!tempLength||tempLength>180){say(TR(L"Cannot use the temporary directory.",L"Não foi possível usar a pasta temporária."));return;}
 swprintf(stage,1024,L"%lsZFileManager-%lu-%lu",tmp,GetCurrentProcessId(),GetTickCount());
 if(!CreateDirectory(stage,NULL)){*stage=0;fail(TR(L"Cannot create a temporary folder.",L"Não foi possível criar uma pasta temporária."));return;}
 swprintf(source,1024,L"%ls\\ZFileManager.txt",stage);
 swprintf(compiled,1024,L"%ls\\ZFileManager.zsc",stage);
 if(!resource(201,source)){fail(TR(L"Cannot extract ZScript.",L"Não foi possível extrair o ZScript."));cleanup();return;}
 swprintf(exe,1024,L"%ls\\ZBrush.exe",root);
 swprintf(args,1024,L"\"%ls\"",source);
 Path backup;swprintf(backup,1024,L"%ls\\ZFileManager.zsc.disabled",folder);
 Path prev,held;
 swprintf(prev,1024,L"%ls\\RecentShelf.zsc",folder);
 swprintf(held,1024,L"%ls.disabled",prev);
 Path legacy,legacyHeld;
 swprintf(legacy,1024,L"%ls\\FileHistory.zsc",folder);
 swprintf(legacyHeld,1024,L"%ls.disabled",legacy);
 if(file(backup)||file(held)||file(legacyHeld)){
  say(TR(L"A disabled plugin backup exists. Restore or move the .disabled file before updating.",L"Existe um backup desativado. Restaure ou mova o arquivo .disabled antes de atualizar."));
  cleanup();return;
 }
 if(bridge(folder)||file(prev)||file(legacy)){
  operation=1;suspended=install(FALSE);operation=0;
  if(!suspended){cleanup();return;}
 }
 if((INT_PTR)ShellExecute(w,L"open",exe,args,root,SW_SHOWNORMAL)<=32){fail(TR(L"Could not start ZBrush.",L"Não foi possível iniciar o ZBrush."));cleanup();return;}
 ShowWindow(GetDlgItem(w,24),SW_HIDE);ShowWindow(GetDlgItem(w,25),SW_HIDE);
 ShowWindow(GetDlgItem(w,23),SW_HIDE);
 ShowWindow(GetDlgItem(w,26),SW_HIDE);ShowWindow(GetDlgItem(w,27),SW_HIDE);
 RECT status={12,82,340,152};MapDialogRect(w,&status);
 MoveWindow(GetDlgItem(w,12),status.left,status.top,status.right-status.left,status.bottom-status.top,TRUE);
 EnableWindow(GetDlgItem(w,21),FALSE);
 waiting=1;ticks=stable=last=0;
 SetWindowPos(w,HWND_TOPMOST,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE|SWP_NOACTIVATE);
 for(int i=10;i<=13;i++)if(i!=12)EnableWindow(GetDlgItem(w,i),FALSE);
 EnableWindow(GetDlgItem(w,IDOK),FALSE);
 SetDlgItemText(w,12,TR(L"Waiting for ZBrush to compile the plugin. Complete any sign-in or startup prompts. Keep this window open.",L"Aguardando o ZBrush compilar o plugin. Conclua o login e as etapas de inicialização. Mantenha esta janela aberta."));
 SetTimer(w,1,500,NULL);
}
static void refreshStatus(void){
 if(waiting)return;
 BOOL active=running();
 LPCWSTR message;
 if(!SendDlgItemMessage(w,10,CB_GETCOUNT,0,0))
  message=active?TR(L"Close ZBrush. Use Browse to select the ZBrush folder.",L"Feche o ZBrush. Clique em Procurar para selecionar a pasta do ZBrush."):
                 TR(L"Use Browse to select the ZBrush folder.",L"Clique em Procurar para selecionar a pasta do ZBrush.");
#ifdef UNINSTALL_ONLY
 else message=active?TR(L"Close ZBrush first. Only ZFileManager will be removed.",L"Feche o ZBrush. Apenas o ZFileManager será removido."):
                     TR(L"Only ZFileManager will be removed.",L"Apenas o ZFileManager será removido.");
#else
 else message=active?TR(L"Close ZBrush.",L"Feche o ZBrush."):L"";
#endif
 Path preview;WCHAR previous[256]={0};GetDlgItemText(w,12,previous,256);
 if(!active&&SendDlgItemMessage(w,10,CB_GETCURSEL,0,0)!=CB_ERR){
  if(IsDlgButtonChecked(w,24)==BST_CHECKED&&programTarget(preview))message=preview;
  else if(*chosenAsset)message=chosenAsset;
 }
 if(wcscmp(previous,message))SetDlgItemText(w,12,message);
}
static void translateUI(void){
 SetDlgItemText(w,26,TR(L"Keep existing settings, collections and history",L"Manter configurações, coleções e histórico"));
 SetDlgItemText(w,27,TR(L"Perform a clean installation",L"Fazer uma instalação limpa"));
 SetDlgItemText(w,28,TR(L"Remove all settings, collections and history",L"Remover todas as configurações, coleções e histórico"));
 SetDlgItemText(w,24,TR(L"Use ZBrush folder (all users)",L"Usar pasta do ZBrush (todos os usuários)"));
 SetDlgItemText(w,25,TR(L"Asset Directory...",L"Diretório de assets..."));
 SetDlgItemText(w,20,TR(L"Language",L"Idioma"));
 SetDlgItemText(w,22,TR(L"Choose your ZBrush installation",L"Selecione a instalação do ZBrush"));
 SetDlgItemText(w,11,TR(L"Browse...",L"Procurar..."));
 SetDlgItemText(w,13,TR(L"Uninstall",L"Desinstalar"));
 SetDlgItemText(w,IDCANCEL,TR(L"Cancel",L"Cancelar"));
#ifdef UNINSTALL_ONLY
 SetWindowText(w,TR(L"Uninstall ZFileManager v1.2",L"Desinstalar o ZFileManager v1.2"));
#else
 SetWindowText(w,TR(L"ZFileManager | Setup v1.2",L"ZFileManager | Instalação v1.2"));
 SetDlgItemText(w,IDOK,TR(L"Install or update",L"Instalar ou atualizar"));
 SetDlgItemText(w,23,TR(L"Open ZFileManager when ZBrush starts",L"Abrir o ZFileManager ao iniciar o ZBrush"));
#endif
 refreshStatus();
}
static INT_PTR CALLBACK ui(HWND h,UINT m,WPARAM a,LPARAM b){
 w=h;
 INT_PTR themeResult=themed(h,m,a,b,GetModuleHandle(NULL));if(themeResult)return themeResult;
 if(m==WM_INITDIALOG){
#ifndef UNINSTALL_ONLY
 CheckDlgButton(h,26,BST_CHECKED);
 CheckDlgButton(h,23,pref(L"Startup",1)?BST_CHECKED:BST_UNCHECKED);
#endif
 SendDlgItemMessage(w,21,CB_ADDSTRING,0,(LPARAM)L"English");
 SendDlgItemMessage(w,21,CB_ADDSTRING,0,(LPARAM)L"Português (Brasil)");
 SendDlgItemMessage(w,21,CB_SETCURSEL,pt?1:0,0);
 DWORD corner=2;DwmSetWindowAttribute(h,33,&corner,sizeof corner);
 Path pf,p;
 if(SUCCEEDED(SHGetFolderPath(NULL,CSIDL_PROGRAM_FILES,NULL,0,pf))){
 scan(pf);swprintf(p,1024,L"%ls\\Pixologic",pf);scan(p);
 swprintf(p,1024,L"%ls\\Maxon",pf);scan(p);}
 selectRoot();translateUI();SetTimer(h,2,750,NULL);
 return TRUE;}
 if(m==WM_CLOSE){EndDialog(h,0);return TRUE;}
 if(m==WM_TIMER&&a==2){refreshStatus();return TRUE;}
 if(m==WM_TIMER&&a==1&&(waiting==1||waiting==2)){
 WIN32_FILE_ATTRIBUTE_DATA f;
 if(GetFileAttributesEx(compiled,GetFileExInfoStandard,&f)&&f.nFileSizeLow>0){
 if(last==f.nFileSizeLow)stable++;else stable=0;
 last=f.nFileSizeLow;
 if(stable>=2){
 if(waiting==1)SetWindowPos(w,HWND_NOTOPMOST,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE|SWP_NOACTIVATE);
 waiting=3;KillTimer(w,1);
 Path existing;
 if(!*folder&&!target()){EndDialog(h,0);return TRUE;}
 swprintf(existing,1024,L"%ls\\ZFileManagerData\\ZFileManager.dll",folder);
 if(running()){
 SetDlgItemText(w,12,TR(L"Compilation complete. Close ZBrush now. Setup will finish installing ZFileManager v1.2 automatically.",L"Compilação concluída. Feche o ZBrush agora. A instalação do ZFileManager v1.2 será concluída automaticamente."));waiting=2;SetTimer(w,1,500,NULL);return TRUE;}
 waiting=3;
 SetDlgItemText(w,12,TR(L"Installing ZFileManager...",L"Instalando o ZFileManager..."));
 if(install(FALSE)){suspended=FALSE;success();}
 EndDialog(h,0);return TRUE;
 }}
 if(++ticks==120){
 Path msg;swprintf(msg,1024,TR(L"If ZBrush has finished starting, choose ZScript > Load and open this file. Setup will continue automatically.\n%ls",L"Se o ZBrush já abriu, use ZScript > Load para abrir o arquivo abaixo. A instalação continuará automaticamente.\n%ls"),source);
 SetDlgItemText(w,12,msg);swprintf(msg,1024,L"/select,\"%ls\"",source);
 Path explorer;GetWindowsDirectory(explorer,MAX_PATH);wcscat(explorer,L"\\explorer.exe");ShellExecute(w,NULL,explorer,msg,NULL,SW_SHOWNORMAL);}
 return TRUE;}
 if(m!=WM_COMMAND)return FALSE;
 int id=LOWORD(a);
 if(id==IDCANCEL){EndDialog(h,0);return TRUE;}
 if(waiting)return FALSE;
 if(id==21&&HIWORD(a)==CBN_SELCHANGE){
 pt=SendDlgItemMessage(w,21,CB_GETCURSEL,0,0)==1;
 translateUI();return TRUE;}
 if(id==10&&HIWORD(a)==CBN_SELCHANGE){selectRoot();refreshStatus();return TRUE;}
 if(id==26||id==27){
  CheckDlgButton(w,26,id==26?BST_CHECKED:BST_UNCHECKED);
  CheckDlgButton(w,27,id==27?BST_CHECKED:BST_UNCHECKED);
  return TRUE;
 }
 if(id==24){refreshStatus();return TRUE;}
 if(id==25){
  if(browseTarget()){
   wcscpy(chosenAsset,folder);CheckDlgButton(w,24,BST_UNCHECKED);refreshStatus();
  }
  return TRUE;
 }
 if(id==11){
  Path path={0},exe;if(filePicker(w,path,3)){
   swprintf(exe,1024,L"%ls\\ZBrush.exe",path);
   if(!file(exe)||wcslen(path)>=190){say(TR(L"Choose the installation folder containing ZBrush.exe (under 190 characters).",L"Escolha a pasta que contém ZBrush.exe (menos de 190 caracteres)."));return TRUE;}
   add(path);selectRoot();refreshStatus();
  }
  return TRUE;}
#ifdef UNINSTALL_ONLY
 if(id!=13)return FALSE;
#else
 if(id!=IDOK&&id!=13)return FALSE;
#endif
 int i=SendDlgItemMessage(w,10,CB_GETCURSEL,0,0);
 if(i<0){say(TR(L"Select the ZBrush folder using Browse.",L"Clique em Procurar e selecione a pasta do ZBrush."));return TRUE;}
 SendDlgItemMessage(w,10,CB_GETLBTEXT,i,(LPARAM)root);
 if(running()){say(TR(L"Save your work and close ZBrush first.",L"Salve seu trabalho e feche o ZBrush antes de continuar."));return TRUE;}
 shared=IsDlgButtonChecked(w,24)==BST_CHECKED;
 *folder=0;if(id==13){
 if(!target())return TRUE;
 BOOL purge=IsDlgButtonChecked(w,28)==BST_CHECKED;
#ifndef UNINSTALL_ONLY
 int answer=MessageBox(w,TR(L"Also remove all settings, collections and history for this Windows user? Choose No to keep them.",L"Remover também todas as configurações, coleções e o histórico deste usuário do Windows? Escolha Não para mantê-los."),title,MB_YESNOCANCEL|MB_DEFBUTTON2);
 if(answer!=IDYES&&answer!=IDNO)return TRUE;
 purge=answer==IDYES;
#endif
 WCHAR question[1500];
 swprintf(question,1500,TR(L"Uninstall ZFileManager from this folder?\n\n%ls\n\n%ls",L"Desinstalar o ZFileManager desta pasta?\n\n%ls\n\n%ls"),folder,
  purge?TR(L"All settings, collections and history for this Windows user will be removed.",L"Todas as configurações, coleções e o histórico deste usuário serão removidos."):
  TR(L"Settings, collections and history will be kept.",L"Configurações, coleções e histórico serão mantidos."));
 if(MessageBox(w,question,title,MB_YESNO|MB_DEFBUTTON2)==IDYES&&install(TRUE)){
 if(purge&&!userAction(PURGE_DATA))say(TR(L"Could not remove all user settings.",L"Não foi possível remover todas as configurações do usuário."));
 if(startupChange(TRUE))say(TR(L"ZFileManager removed.",L"ZFileManager removido."));else say(TR(L"Plugin removed. Check DefaultZScript.txt for a remaining File History block.",L"Plugin removido. Verifique se ainda há um bloco do File History em DefaultZScript.txt."));EndDialog(h,0);}}
 else{
 *compiled=0;
 if(!target())return TRUE;
 start();
 }
 return TRUE;
}
int WINAPI wWinMain(HINSTANCE inst,HINSTANCE prev,LPWSTR cmd,int show){
 module=inst;
 int n;LPWSTR *v=CommandLineToArgvW(GetCommandLineW(),&n);
 pt=PRIMARYLANGID(GetUserDefaultUILanguage())==LANG_PORTUGUESE;
 if(n==5){pt=!wcscmp(v[4],L"pt-BR");n=4;}
 if(n==4&&IsUserAnAdmin()&&wcslen(v[2])<190&&wcslen(v[3])<MAX_PATH){
#ifdef UNINSTALL_ONLY
 if(wcscmp(v[1],L"remove")&&wcscmp(v[1],L"unhook"))return 1;
#endif
 if(!wcscmp(v[1],L"unhook")){
 wcscpy(root,v[2]);Path p,exe;swprintf(exe,1024,L"%ls\\ZBrush.exe",root);
 if(!file(exe)||!scriptPath(p)||running())return 1;
 return patch(!wcscmp(v[1],L"unhook"))?0:1;
 }
 BOOL remove=!wcscmp(v[1],L"remove");
 operation=!wcscmp(v[1],L"pause")?1:!wcscmp(v[1],L"restore")?2:0;
 if(!operation&&!remove&&wcscmp(v[1],L"install"))return 1;
 wcscpy(root,v[2]);if(wcscmp(v[3],L"-"))wcscpy(compiled,v[3]);
 Path exe;swprintf(exe,1024,L"%ls\\ZBrush.exe",root);
 if(!file(exe)||!programTarget(folder))return 1;
 WCHAR msg[1500];swprintf(msg,1500,TR(L"%ls ZFileManager %ls this shared ZBrush location?\n\n%ls",L"%ls o ZFileManager %ls pasta compartilhada do ZBrush?\n\n%ls"),operation==1?TR(L"Temporarily disable",L"Desativar temporariamente"):operation==2?TR(L"Restore",L"Restaurar"):remove?TR(L"Remove",L"Remover"):TR(L"Install",L"Instalar"),remove?TR(L"from",L"desta"):TR(L"in",L"nesta"),folder);
 if(MessageBox(NULL,msg,title,MB_YESNO)!=IDYES)return 1;
 return (operation?loader(operation):apply(remove))?0:1;
 }
 OleInitialize(NULL);INT_PTR r=DialogBox(inst,MAKEINTRESOURCE(101),NULL,ui);w=NULL;cleanup();OleUninitialize();return r==-1;
}
