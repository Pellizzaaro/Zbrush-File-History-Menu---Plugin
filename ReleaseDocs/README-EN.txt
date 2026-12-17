ZFileManager for ZBrush v1.2 | Windows x64

The installer, uninstaller and DLL are unsigned.

Close ZBrush before installing. Choose ONE method.

INSTALLER

1. Run Installer\ZFileManager-Setup.exe and select English if you prefer.

2. Choose your ZBrush installation using Browse, or select a detected
   installation (the folder containing ZBrush.exe).

   We recommend the Asset Directory for ZBrush 2026 or newer.
   If it is not detected, open Preferences > Asset Directory > Open Directory
   in ZBrush, then select that folder in Setup. To install in Program Files,
   select Use ZBrush folder (all users).

3. Click Install or update. Keep the installer open.
   Wait a few seconds for the installer to prompt you to close ZBrush.
   Close ZBrush, then restart it once installation is complete.

MANUAL INSTALLATION

1. In ZBrush, go to ZScript > Load and open Manual\ZFileManager.txt.
   Close ZBrush.

2. Copy ZFileManager.zsc (generated in the same folder as ZFileManager.txt)
   and the ZFileManagerData folder to ONE of these locations.

   Recommended for ZBrush 2026 or newer
   ZBrush Assets\ZStartup\ZPlugs64

   Shared installation (all users)
   C:\Program Files\Maxon ZBrush [Year]\ZStartup\ZPlugs64

   Depending on the installation layout, the shared path may be
   ZData\ZPlugs64 or ZData\ZStartup\ZPlugs64 within the installation.

3. Restart ZBrush.

OPEN MANUALLY
ZPlugin > ZFileManager > Recent Projects

UNINSTALL
Close ZBrush. Run Installer\ZFileManager-Uninstall.exe, select the same
installation and destination, then click Uninstall. Alternatively, delete
only ZFileManager.zsc and the ZFileManagerData folder from that location.

UPGRADING AND RESETTING

Use the installer in the same plugin location as ZFileManager. It replaces
the previous plugin and keeps your collections, history and settings by
default. Manual upgrades require removing the old ZFileManager.zsc from the
plugin folder before loading ZFileManager. The plugin automatically migrates
the current user's RecentShelfZB registry key to Software\ZFileManager.

Choose a clean installation to reset the current user's plugin data after
installation succeeds. The startup checkbox sets the new startup preference.
The separate uninstaller keeps your data unless you choose to remove it.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
