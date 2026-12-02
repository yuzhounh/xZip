# xZip customization and build notes

[xZip 0.5](https://github.com/yuzhounh/xZip/releases/tag/v0.5) keeps the native Win32 file manager, archive operation windows, and traditional Explorer menu. The source and resources for these components live under [src](../src/README.md).

The installation and portable distribution use the pinned [NanaZip 7.0.1882.0 runtime](https://github.com/M2Team/NanaZip/releases/tag/7.0.1882.0), including its 7-Zip 26.05 engine, command-line executable, and SFX modules. See [License.md](../License.md) for the licenses and upstream notices. The [v0.4 source](https://github.com/yuzhounh/xZip/tree/v0.4) preserves the previous layout.

## Build for Windows x64

Use Visual Studio 2022 Build Tools with the v143 C++ toolset, Windows SDK, PowerShell, and Inno Setup 6. Run the following commands from the repository root.

    .\scripts\prepare-runtime.ps1 -Download
    .\scripts\build-custom.ps1 -ShellIdentityMode None

The first command fetches the pinned runtime. For an existing copy of the official archive, pass its path to -ArchivePath. The second command builds the three Win32 projects in xZip.slnx and produces the installer and portable archive in dist. The installed Windows 11 menu is available under Show more options.
