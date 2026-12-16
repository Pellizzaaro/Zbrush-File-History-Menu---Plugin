ZFileManager for ZBrush v1.2 | Windows x64

Made for ZBrush 2026. Older versions may be incompatible.
The installer, uninstaller and DLL are unsigned.

Close ZBrush before installing. Choose ONE method.

INSTALLER

1. Run Installer\ZFileManager-Setup.exe and select English if you prefer.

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

MANUAL INSTALLATION

1. In ZBrush, go to ZScript > Load and open Manual\ZFileManager.txt.
   Close ZBrush.

2. Copy ZFileManager.zsc (generated in the same folder as ZFileManager.txt)
   and the ZFileManagerData folder to ONE of these locations.

   ZBrush 2026.1 or later
   ZBrush Assets\ZStartup\ZPlugs64

   ZBrush 2026.0 or earlier
   C:\Program Files\Maxon ZBrush [Year]\ZStartup\ZPlugs64

   If the installation uses ZData instead of ZStartup, the shared path is
   C:\Program Files\Maxon ZBrush [Year]\ZData\ZPlugs64

3. Restart ZBrush.

OPEN MANUALLY
ZPlugin > ZFileManager > Recent Projects

UNINSTALL
Close ZBrush. Run Installer\ZFileManager-Uninstall.exe, select the same
installation and destination, then click Uninstall. Alternatively, delete
only ZFileManager.zsc and the ZFileManagerData folder from that location.

UPGRADING AND RESETTING

Use the installer in the same plugin location as File History. It replaces
the previous plugin and keeps your collections, history and settings by
default. Manual upgrades require removing the old FileHistory.zsc from the
plugin folder before loading ZFileManager. The plugin automatically migrates
the current user's RecentShelfZB registry key to Software\ZFileManager.

Choose a clean installation to reset the current user's plugin data after
installation succeeds. The startup checkbox sets the new startup preference.
The separate uninstaller keeps your data unless you choose to remove it.

In Settings, reset the interface, clear recent history, or reset all plugin
data. A new profile starts tracking recent files from that point onward.
These actions do not modify ZTL or ZPR files or Windows Recent Items.
