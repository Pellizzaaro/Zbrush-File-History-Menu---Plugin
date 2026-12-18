# ZFileManager for ZBrush

**v1.2 r54 · Windows x64 · Release candidate**  
[Português do Brasil](LEIA-ME.md)

GET IT ON GUMROAD
[pellizzaaro.gumroad.com/l/ZFileHistoryPlugin](https://pellizzaaro.gumroad.com/l/ZFileHistoryPlugin)

Browse recent ZTL and ZPR files, organize collections and import folders in ZBrush 2026. Removing a collection removes its references and leaves the original files intact.

## Build on Windows

Install Zig 0.13.0, add it to PATH and run the following from the repository root in Command Prompt.

```bat
zig version
build.cmd
```

The build produces `ZFileManagerData/ZFileManager.dll`, `ZFileManager-Setup.exe` and `ZFileManager-Uninstall.exe`. The installer invokes ZBrush to compile the ZScript. The binaries are unsigned.

## Repository

- [Source](Source) contains the native plugin, UI and preview code.
- [Setup](Setup) contains both installers and the [ZScript](Setup/ZFileManager.txt).
- [Picker.h](Picker.h) provides the shared Windows file picker.
- [Installation and upgrades](ReleaseDocs/README-EN.txt) describes the distribution ZIP. For manual installation from this repository, copy the built ZFileManagerData directory next to the ZScript before loading it in ZBrush.

## License

The (LICENSE) permits free redistribution only. Keep the license and copyright notice with all copies.

## Collection removal in r54

Manual removal includes all nested collections, even when collapsed or filtered.
ZFileManager checks linked folders on opening, on selection or refresh, and periodically while browsing.
Automatic cleanup only removes confirmed missing folder links on fixed local drives. A move or rename can also make a saved path disappear. Empty folders, network locations and removable drives are retained. The plugin never deletes the original folders or sculptures.

Run `python3 Tests/test_collections.py` on Linux with GCC for simulated folder and collection tests.
