# ZFileManager for ZBrush

**v1.2 r47 · Windows x64 · Release candidate**  
[Português do Brasil](LEIA-ME.md)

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

The [original File History license](LICENSE) permits free redistribution only. Keep the license and copyright notice with all copies.
