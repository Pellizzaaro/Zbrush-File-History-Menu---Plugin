# FILE HISTORY v1.0 | Windows x64  
  
Made for ZBrush 2026. Older versions may be incompatible.  
The installer, uninstaller and DLL are unsigned.  
  
With Zig 0.13.0 on PATH, run `build.cmd` to build.
  
Close ZBrush before installing. Choose ONE method.  
  
## INSTALLER  
  
1. Run FileHistory-Setup.exe and select English if you prefer.  
  
2. Choose the destination for your version.  
  
   ZBrush 2026 or later  
   Click Asset Directory and select the folder containing ZStartup.  
   Alternatively, click Browse, select C:\Program Files\Maxon ZBrush [Year]  
   (the folder containing ZBrush.exe), and check "Use ZBrush folder (all users)".  
  
   ZBrush 2025 or earlier  
   Check "Use ZBrush folder (all users)". If Windows asks for permission,  
   allow the installation.  
  
3. Click Install or update. Keep the installer open.  
   Wait a few seconds for the installer to prompt you to close ZBrush.  
   Close ZBrush, then restart it once installation is complete.  
  
## MANUAL INSTALLATION  
  
1. In ZBrush, go to ZScript > Load and open Setup\FileHistory.txt.  
   Close ZBrush.  
  
2. Copy FileHistory.zsc (generated in the same folder as FileHistory.txt)  
   and the FileHistoryData folder to ONE of these locations.  
  
   ZBrush 2026.1 or later  
   ZBrush Assets\ZStartup\ZPlugs64  
  
   ZBrush 2026.0 or earlier  
   C:\Program Files\Maxon ZBrush [Year]\ZStartup\ZPlugs64  
  
   If the installation uses ZData instead of ZStartup, the shared path is  
   C:\Program Files\Maxon ZBrush [Year]\ZData\ZPlugs64  
  
3. Restart ZBrush.  
  
## OPEN MANUALLY  
ZPlugin > File History > Recent Projects  
  
## UNINSTALL  
Close ZBrush. Run FileHistory-Uninstall.exe, select the same  
installation and destination, then click Uninstall. Alternatively, delete  
only FileHistory.zsc and the FileHistoryData folder from that location.
