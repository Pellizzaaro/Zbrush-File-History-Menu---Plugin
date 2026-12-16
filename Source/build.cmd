zig rc /fo ui.res Source/ui.rc || exit /b 1
zig cc -target x86_64-windows-gnu -Wall -O2 -shared Source/shelf.c ui.res -o ZFileManagerData/ZFileManager.dll -lshell32 -lole32 -luuid -lcomdlg32 -luser32 -lgdi32 -ladvapi32 -ldwmapi -lcomctl32 -luxtheme -s || exit /b 1
