# FILE HISTORY v1.0 | Windows x64  
  
Desenvolvido para o ZBrush 2026. Versões anteriores podem ser incompatíveis.  
O instalador, o desinstalador e a DLL não têm assinatura digital.  
  
Com o Zig 0.13.0 no PATH, execute `build.cmd` para compilar.
  
Feche o ZBrush antes de instalar. Escolha UM método.  
  
## INSTALADOR  
  
1. Execute FileHistory-Setup.exe e, caso deseje, selecione Português (Brasil).  
  
2. Escolha o destino de acordo com a sua versão.  
  
   ZBrush 2026 ou posterior  
   Clique em Diretório de assets e selecione a pasta que contém ZStartup.  
   Outra opção é clicar em Procurar, selecionar C:\Program Files\Maxon ZBrush [Ano]  
   (onde está o arquivo ZBrush.exe) e marcar "Usar pasta do ZBrush (todos os usuários)".  
  
   ZBrush 2025 ou anterior  
   Marque "Usar pasta do ZBrush (todos os usuários)". Se o Windows solicitar  
   permissão, autorize a instalação.  
  
3. Clique em Instalar ou atualizar. Mantenha o instalador aberto.  
   Aguarde alguns segundos até que o instalador solicite o fechamento do ZBrush.  
   Feche o ZBrush e reinicie-o após a instalação.  
  
## INSTALAÇÃO MANUAL  
  
1. No ZBrush, acesse ZScript > Load e abra Setup\FileHistory.txt.  
   Feche o ZBrush.  
  
2. Copie FileHistory.zsc (gerado na mesma pasta de FileHistory.txt)  
   e a pasta FileHistoryData para UM dos locais abaixo.  
  
   ZBrush 2026.1 ou posterior  
   ZBrush Assets\ZStartup\ZPlugs64  
  
   ZBrush 2026.0 ou anterior  
   C:\Program Files\Maxon ZBrush [Ano]\ZStartup\ZPlugs64  
  
   Se a instalação usar ZData em vez de ZStartup, o caminho compartilhado é  
   C:\Program Files\Maxon ZBrush [Ano]\ZData\ZPlugs64  
  
3. Reinicie o ZBrush.  
  
## ABRIR MANUALMENTE  
ZPlugin > File History > Recent Projects  
  
## DESINSTALAÇÃO  
Feche o ZBrush. Execute FileHistory-Uninstall.exe, selecione a mesma  
instalação e o mesmo destino e clique em Desinstalar. Se preferir, exclua  
apenas FileHistory.zsc e a pasta FileHistoryData desse local.
