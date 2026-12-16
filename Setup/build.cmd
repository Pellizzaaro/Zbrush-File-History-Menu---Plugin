zig rc /fo Setup/setup.res Setup/setup.rc || exit /b 1
zig cc -target x86_64-windows-gnu -Os -Wall -municode -Wl,--subsystem,windows Setup/setup.c Setup/setup.res -o ZFileManager-Setup.exe -luser32 -lshell32 -lcomdlg32 -ladvapi32 -ldwmapi -lgdi32 -lversion -luuid -lole32 -lcomctl32 -luxtheme -s || exit /b 1
zig rc /fo Setup/uninstall.res Setup/uninstall.rc || exit /b 1
zig cc -DUNINSTALL_ONLY -target x86_64-windows-gnu -Os -Wall -municode -Wl,--subsystem,windows Setup/setup.c Setup/uninstall.res -o ZFileManager-Uninstall.exe -luser32 -lshell32 -lcomdlg32 -ladvapi32 -ldwmapi -lgdi32 -lversion -luuid -lole32 -lcomctl32 -luxtheme -s || exit /b 1
