#ifndef TR
#define TR(en,br) (en)
#endif
/* Use the system Common Item Dialog in both the installer and plugin. */
static BOOL filePicker(HWND parent,WCHAR *output,int mode){
 HRESULT init=CoInitializeEx(NULL,COINIT_APARTMENTTHREADED);
 IFileOpenDialog *dlg=NULL;BOOL ok=FALSE;
 if(SUCCEEDED(CoCreateInstance(&CLSID_FileOpenDialog,NULL,CLSCTX_INPROC_SERVER,&IID_IFileOpenDialog,(void**)&dlg))){
 FILEOPENDIALOGOPTIONS opts=0;
 IFileOpenDialog_GetOptions(dlg,&opts);
 opts|=FOS_FORCEFILESYSTEM|FOS_PATHMUSTEXIST|FOS_NOCHANGEDIR;
 if(mode>=2)opts|=FOS_PICKFOLDERS;
 else{
 COMDLG_FILTERSPEC f={mode?TR(L"ZBrush application",L"Aplicativo ZBrush"):L"ZBrush projects and tools",mode?L"ZBrush.exe":L"*.zpr;*.ztl"};
 IFileOpenDialog_SetFileTypes(dlg,1,&f);opts|=FOS_FILEMUSTEXIST;
 }
 IFileOpenDialog_SetOptions(dlg,opts);
 IFileOpenDialog_SetTitle(dlg,mode==3?TR(L"Select the folder containing ZBrush.exe",L"Selecione a pasta que contém ZBrush.exe"):mode==2?TR(L"Select your ZBrush asset folder, ZStartup or ZPlugs64",L"Selecione o diretório de assets do ZBrush, ZStartup ou ZPlugs64"):mode?TR(L"Select ZBrush.exe",L"Selecione ZBrush.exe"):L"Open a project or tool");
 if(SUCCEEDED(IFileOpenDialog_Show(dlg,parent))){
 IShellItem *item=NULL;
 if(SUCCEEDED(IFileOpenDialog_GetResult(dlg,&item))){
 PWSTR path=NULL;
 if(SUCCEEDED(IShellItem_GetDisplayName(item,SIGDN_FILESYSPATH,&path))){
 if(wcslen(path)<MAX_PATH){wcscpy(output,path);ok=TRUE;}
 else MessageBox(parent,TR(L"Choose a shorter path.",L"Escolha um caminho mais curto."),L"File History",MB_ICONWARNING);
 CoTaskMemFree(path);
 }
 IShellItem_Release(item);
 }}
 IFileOpenDialog_Release(dlg);
 }
 if(SUCCEEDED(init))CoUninitialize();
 return ok;
}
