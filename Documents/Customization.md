# xZip customization and build notes

xZip is a Windows archive utility based on [NanaZip 7.0.1882.0](https://github.com/M2Team/NanaZip/releases/tag/7.0.1882.0) and its 7-Zip 26.05 core. The main window, operation dialogs and traditional Explorer menu use Win32. See [License.md](../License.md) for licensing and upstream notices.

## xZip 0.4

- Compact compression and extraction windows show details when errors occur.
- Batch operations use a shared progress delay to avoid opening a window for every short operation.
- Splitting writes each volume with a .partial suffix and renames it after it closes successfully.
- The application and Explorer menu share the English and Simplified Chinese language preference.
- The product version is defined by XZipVersion in NanaZip.Project/NanaZip.Project.Version.props.

## Build for Windows x64

Use Visual Studio 2022 Build Tools with the v143 C++ toolset, the Windows SDK, PowerShell and Inno Setup 6. From the repository root, run:

    .\scripts\prepare-runtime.ps1 -Download
    .\scripts\build-custom.ps1 -ShellIdentityMode None

The first command fetches the pinned NanaZip runtime. Use -ArchivePath with the corresponding upstream ZIP for an offline input. The second command creates the Inno Setup installer and portable archive in dist. By default xZip registers the traditional Windows 11 menu under Show more options.
