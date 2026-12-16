#ifndef TR
#define TR(en,br) (en)
#endif
/* Use the system Common Item Dialog in both the installer and plugin. */
static int pickedCount;
static BOOL filePicker(HWND parent,WCHAR *output,int mode){
 HRESULT init=CoInitializeEx(NULL,COINIT_APARTMENTTHREADED);
 IFileOpenDialog *dlg=NULL;BOOL ok=FALSE;
 if(SUCCEEDED(CoCreateInstance(&CLSID_FileOpenDialog,NULL,CLSCTX_INPROC_SERVER,&IID_IFileOpenDialog,(void**)&dlg))){
 FILEOPENDIALOGOPTIONS opts=0;
 IFileOpenDialog_GetOptions(dlg,&opts);
 opts|=FOS_FORCEFILESYSTEM|FOS_PATHMUSTEXIST|FOS_NOCHANGEDIR;
 if(mode>=2)opts|=FOS_PICKFOLDERS;
 else{
 COMDLG_FILTERSPEC f={mode?TR(L"ZBrush application",L"Aplicativo ZBrush"):TR(L"ZBrush projects and tools",L"Projetos e ferramentas do ZBrush"),mode?L"ZBrush.exe":L"*.zpr;*.ztl"};
 IFileOpenDialog_SetFileTypes(dlg,1,&f);opts|=FOS_FILEMUSTEXIST;
 }
 if(mode==4)opts|=FOS_DONTADDTORECENT|FOS_ALLOWMULTISELECT;
 IFileOpenDialog_SetOptions(dlg,opts);
 if(mode==4){
  IFileOpenDialog_SetTitle(dlg,TR(L"Import folders — ZTL and ZPR",L"Importar pastas — ZTL e ZPR"));
  IFileOpenDialog_SetOkButtonLabel(dlg,TR(L"Select folders",L"Selecionar pastas"));
 }else IFileOpenDialog_SetTitle(dlg,mode==3?TR(L"Select the folder containing ZBrush.exe",L"Selecione a pasta que contém ZBrush.exe"):mode==2?TR(L"Select your ZBrush asset folder, ZStartup or ZPlugs64",L"Selecione o diretório de assets do ZBrush, ZStartup ou ZPlugs64"):mode?TR(L"Select ZBrush.exe",L"Selecione ZBrush.exe"):TR(L"Open a project or tool",L"Abrir um projeto ou ferramenta"));
 if(SUCCEEDED(IFileOpenDialog_Show(dlg,parent))){
 if(mode==4){
  IShellItemArray *items=NULL;
  DWORD n=0;
  if(SUCCEEDED(IFileOpenDialog_GetResults(dlg,&items))){
   ok=SUCCEEDED(IShellItemArray_GetCount(items,&n))&&n>0&&n<=128;
   for(DWORD i=0;ok&&i<n;i++){
    IShellItem *item=NULL;
    PWSTR path=NULL;
    ok=SUCCEEDED(IShellItemArray_GetItemAt(items,i,&item))&&
       SUCCEEDED(IShellItem_GetDisplayName(item,SIGDN_FILESYSPATH,&path))&&wcslen(path)<MAX_PATH;
    if(ok)wcscpy(output+i*MAX_PATH,path);
    CoTaskMemFree(path);
    if(item)IShellItem_Release(item);
   }
   IShellItemArray_Release(items);
  }
  if(ok)pickedCount=(int)n;
  else MessageBox(parent,TR(L"Choose up to 128 accessible folders with paths shorter than 260 characters.",L"Escolha até 128 pastas acessíveis com caminhos de menos de 260 caracteres."),L"ZFileManager",MB_ICONWARNING);
 }else{
 IShellItem *item=NULL;
 if(SUCCEEDED(IFileOpenDialog_GetResult(dlg,&item))){
 PWSTR path=NULL;
 if(SUCCEEDED(IShellItem_GetDisplayName(item,SIGDN_FILESYSPATH,&path))){
 if(wcslen(path)<MAX_PATH){wcscpy(output,path);ok=TRUE;}
 else MessageBox(parent,TR(L"Choose a shorter path.",L"Escolha um caminho mais curto."),L"ZFileManager",MB_ICONWARNING);
 CoTaskMemFree(path);
 }
 IShellItem_Release(item);
 }}}
 IFileOpenDialog_Release(dlg);
 }
 if(SUCCEEDED(init))CoUninitialize();
 return ok;
}
