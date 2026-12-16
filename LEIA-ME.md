# ZFileManager para ZBrush

**v1.2 r47 · Windows x64 · Candidato a lançamento**

Plugin para consultar arquivos ZTL e ZPR recentes, organizar coleções e importar pastas no ZBrush 2026.

## Compilação no Windows

Instale o Zig 0.13.0 e adicione-o ao PATH. No Prompt de Comando, abra a raiz do repositório e execute os comandos abaixo.

```bat
zig version
build.cmd
```

A compilação gera a DLL em `ZFileManagerData/ZFileManager.dll`, o instalador `ZFileManager-Setup.exe` e o desinstalador `ZFileManager-Uninstall.exe`. O instalador usa o ZBrush para compilar o ZScript. Os binários não têm assinatura digital.

## Estrutura

- [Source](Source) contém o plugin, a interface e as prévias.
- [Setup](Setup) contém o instalador, o desinstalador e o [ZScript](Setup/ZFileManager.txt).
- [Picker.h](Picker.h) implementa a seleção de arquivos e pastas.
- [Guia de instalação](ReleaseDocs/LEIA-ME-PT-BR.txt) descreve o pacote de distribuição. Para instalar manualmente a partir do repositório, copie a pasta ZFileManagerData compilada para junto do ZScript antes de carregá-lo no ZBrush.

## Licença

A [licença original do File History](LICENSE) permite apenas a redistribuição gratuita. Mantenha a licença e o aviso de direitos autorais em todas as cópias.
