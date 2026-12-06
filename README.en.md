<p align="center">
  <img src="src/Assets/OriginalAssets/NanaZip/Standard/Standard_128.png" width="112" alt="xZip logo">
</p>

<h1 align="center">xZip</h1>

<p align="center"><a href="ReadMe.md">简体中文</a> · English</p>

<p align="center"><strong>A lightweight Windows archive utility with batch operations and an Explorer context menu.</strong></p>

<p align="center">
  <a href="https://github.com/yuzhounh/xZip/releases/latest"><img src="https://img.shields.io/github/v/release/yuzhounh/xZip?style=flat&amp;color=0969da&amp;label=Release" alt="Latest stable release"></a>
  <img src="https://img.shields.io/badge/Platform-Windows%20x64-0078d4?style=flat" alt="Platform: Windows x64">
  <img src="https://img.shields.io/badge/C%2B%2B-Win32-00599c?style=flat&amp;logo=cplusplus&amp;logoColor=white" alt="C++: Win32">
  <a href="License.md"><img src="https://img.shields.io/badge/License-Notices-f59e0b?style=flat" alt="License and upstream notices"></a>
</p>

<p align="center">
  <a href="https://github.com/yuzhounh/xZip/releases/latest">Download</a> · <a href="#quick-start">Quick start</a> · <a href="Documents/Customization.md">Build instructions</a> · <a href="License.md">License and credits</a>
</p>

xZip builds on [NanaZip](https://github.com/M2Team/NanaZip) and [7-Zip](https://www.7-zip.org/) and provides a native Win32 file manager and archive operation dialogs. Create ZIP and 7z archives, or open and extract other supported archive formats.

<p align="center">
  <img src="Documents/xZip-File-Manager.png" width="800" alt="xZip main window showing the menus, toolbar, and sample file list">
</p>

Version 0.6 improves split-volume checks, protects existing data during overwrites and edits, and improves batch operations and large-folder refresh. See the [0.6 release notes](https://github.com/yuzhounh/xZip/releases/tag/v0.6).

## Features

- **Batch operations.** Compress selected items into separate archives, or extract multiple archives into separate folders. Short operations avoid repeatedly opening progress windows.
- **Compact progress dialogs.** See elapsed time, speed, and file count. Copy details from the error panel when an operation fails.
- **Split and combine.** Incomplete volumes use a `.partial` suffix. xZip assigns the final filename after a volume is fully written and closed.
- **English and Simplified Chinese.** The file manager, operation dialogs, and Explorer menu share the same language setting and can follow the system default.

## Quick start

1. Download the Windows x64 installer (`.exe`) or portable archive (`.zip`) from the [latest release](https://github.com/yuzhounh/xZip/releases/latest).
2. Run the installer, or extract the portable archive and launch `xZip.exe`.
3. On Windows 11, find the installed xZip Explorer menu under **Show more options**.

## Build from source

Use Visual Studio 2022 Build Tools with the v143 C++ toolset, the Windows SDK, PowerShell, and Inno Setup 6. Run the commands below from the repository root.

```powershell
.\scripts\prepare-runtime.ps1 -Download
.\scripts\build-custom.ps1 -ShellIdentityMode None
```

Build outputs are written to `dist/`. See the [build instructions](Documents/Customization.md) for details.

## Upstream and licensing

The original xZip customizations are licensed under the [MIT License](LICENSE-XZIP.txt). NanaZip, 7-Zip, and third-party components retain their respective licenses.

This version is based on NanaZip 7.0.1882.0 and 7-Zip 26.05. See [License.md](License.md) for the component licenses and copyright notices.
