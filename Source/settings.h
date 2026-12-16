static void translateMain(HWND w){
 SendDlgItemMessageW(w,64,EM_SETCUEBANNER,FALSE,(LPARAM)TR(L"Search collections",L"Buscar coleções"));
 SetDlgItemTextW(w,33,TR(L"+ New collection",L"+ Nova coleção"));
 SetDlgItemTextW(w,66,TR(L"Close",L"Fechar"));
 SetDlgItemTextW(w,34,TR(L"Rename",L"Renomear"));
 SetDlgItemTextW(w,35,TR(L"Delete",L"Excluir"));
 SetDlgItemTextW(w,36,TR(L"Add files...",L"Adicionar..."));
 SetDlgItemTextW(w,61,TR(L"Open imported folder or selected file location",L"Abrir pasta importada ou local do arquivo selecionado"));
 SetDlgItemTextW(w,59,TR(L"Update",L"Atualizar"));
 SetDlgItemTextW(w,13,TR(L"Show at startup",L"Exibir ao iniciar"));
 SetDlgItemTextW(w,10,TR(L"Open file...",L"Abrir arquivo..."));
 SetDlgItemTextW(w,67,TR(L"Sort files",L"Ordenar arquivos"));
 SetDlgItemTextW(w,17,TR(L"Icons",L"Ícones"));
 SetDlgItemTextW(w,18,TR(L"Details",L"Detalhes"));
 SetDlgItemTextW(w,90,TR(L"Toggle theme",L"Alternar tema"));
 SetDlgItemTextW(w,49,SETTINGS_TITLE);
 SetDlgItemTextW(w,IDOK,TR(L"Open",L"Abrir"));
 SetDlgItemTextW(w,14,TR(L"Remove",L"Remover"));
 SetDlgItemTextW(w,IDCANCEL,TR(L"Close",L"Fechar"));
}
static INT_PTR CALLBACK settingsProc(HWND w,UINT msg,WPARAM wp,LPARAM lp){
 INT_PTR themedResult=themed(w,msg,wp,lp,instance);
 if(themedResult)return themedResult;
 if(msg==WM_INITDIALOG){
  SetWindowTextW(w,SETTINGS_TITLE);
  SetDlgItemTextW(w,50,TR(L"Interface language",L"Idioma da interface"));
  SetDlgItemTextW(w,52,L"Português (Brasil)");
  SetDlgItemTextW(w,IDCANCEL,TR(L"Cancel",L"Cancelar"));
  SetDlgItemTextW(w,70,TR(L"Reset interface preferences",L"Redefinir preferências da interface"));
  SetDlgItemTextW(w,71,TR(L"Clear recent history",L"Limpar histórico recente"));
  SetDlgItemTextW(w,72,TR(L"Reset all plugin data",L"Redefinir todos os dados do plugin"));
  int active=portuguese?52:51;
  SetPropW(GetDlgItem(w,active),L"SelectedView",(HANDLE)1);
  SetFocus(GetDlgItem(w,active));
  return FALSE;
 }
 if(msg==WM_CLOSE||(msg==WM_COMMAND&&LOWORD(wp)==IDCANCEL)){EndDialog(w,0);return TRUE;}
 if(msg==WM_COMMAND&&LOWORD(wp)>=RESET_UI&&LOWORD(wp)<=RESET_DATA){
  int action=LOWORD(wp);
  LPCWSTR ask=action==RESET_UI?
   TR(L"Reset language, theme, layout, view and date filter? Collections and history will be kept.",L"Redefinir idioma, tema, layout, visualização e filtro de data? As coleções e o histórico serão mantidos."):
   action==CLEAR_RECENT?TR(L"Clear recent history? Collections will be kept.",L"Limpar o histórico recente? As coleções serão mantidas."):
   TR(L"Reset all ZFileManager settings and remove all collections and history for this Windows user? This cannot be undone.",L"Redefinir todas as configurações do ZFileManager e remover todas as coleções e o histórico deste usuário do Windows? Esta ação é irreversível.");
  if(MessageBox(w,ask,SETTINGS_TITLE,MB_YESNO|MB_DEFBUTTON2)!=IDYES)return TRUE;
  if(!userAction(action)){
   MessageBox(w,TR(L"Reset could not be completed. Reopen ZFileManager and check your settings.",L"Não foi possível concluir a redefinição. Reabra o ZFileManager e confira as configurações."),SETTINGS_TITLE,MB_OK);
   EndDialog(w,99);
  }else EndDialog(w,action);
  return TRUE;
 }
 if(msg==WM_COMMAND&&(LOWORD(wp)==51||LOWORD(wp)==52)){
  EndDialog(w,LOWORD(wp));
  return TRUE;
 }
 return FALSE;
}
static void showSettings(HWND w){
 if(datePopup)DestroyWindow(datePopup);
 INT_PTR choice=DialogBoxParam(instance,MAKEINTRESOURCE(106),w,settingsProc,0);
 if(choice==CLEAR_RECENT){
  recentVisible=recentCount=0;
  memset(recent,0,sizeof(recent));
  if(currentProject<0){count=0;refresh(w,0);}
  else selectProject(w,currentProject);
  return;
 }
 if(choice==RESET_DATA||choice==RESET_UI||choice==99){EndDialog(w,99);return;}
 if(choice!=51&&choice!=52)return;
 BOOL next=choice==52;
 if(next==portuguese)return;
 savePref(L"InterfaceLanguage",next);
 portuguese=next;
 translateMain(w);
 sidebar(w);
 dateLabel(w);
 updateViewLabels(w,FALSE);
 details(w);
 InvalidateRect(GetDlgItem(w,30),NULL,FALSE);
 InvalidateRect(GetDlgItem(w,16),NULL,FALSE);
}
