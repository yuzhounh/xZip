<p align="center">
  <img src="src/Assets/OriginalAssets/NanaZip/Standard/Standard_128.png" width="112" alt="xZip logo">
</p>

<h1 align="center">xZip</h1>

<p align="center">简体中文 · <a href="README.en.md">English</a></p>

<p align="center"><strong>轻量的 Windows 压缩与解压工具，支持批量操作和资源管理器右键菜单。</strong></p>

<p align="center">
  <a href="https://github.com/yuzhounh/xZip/releases/latest"><img src="https://img.shields.io/github/v/release/yuzhounh/xZip?style=flat&amp;color=0969da&amp;label=Release" alt="Latest stable release"></a>
  <img src="https://img.shields.io/badge/Platform-Windows%20x64-0078d4?style=flat" alt="Platform: Windows x64">
  <img src="https://img.shields.io/badge/C%2B%2B-Win32-00599c?style=flat&amp;logo=cplusplus&amp;logoColor=white" alt="C++: Win32">
  <a href="License.md"><img src="https://img.shields.io/badge/License-Notices-f59e0b?style=flat" alt="License and upstream notices"></a>
</p>

<p align="center">
  <a href="https://github.com/yuzhounh/xZip/releases/latest">下载发布版</a> · <a href="#快速开始">快速开始</a> · <a href="Documents/Customization.md">构建说明</a> · <a href="License.md">许可与上游声明</a>
</p>

xZip 基于 [NanaZip](https://github.com/M2Team/NanaZip) 和 [7-Zip](https://www.7-zip.org/)，提供原生 Win32 文件管理器和压缩操作窗口。支持创建 ZIP、7z，打开和解压其他受支持的归档格式。

<p align="center">
  <img src="Documents/xZip-File-Manager.png" width="800" alt="xZip 主界面，显示菜单、工具栏和示例文件列表">
</p>

0.6 加强了分卷完整性检查、覆盖和编辑回写保护，改进了批量操作和大目录刷新。详见 [0.6 发布说明](https://github.com/yuzhounh/xZip/releases/tag/v0.6)。

## 功能特点

- **批量压缩与解压**。可将选中的项目分别压缩，或将多个压缩包分别解到独立文件夹。短操作减少进度窗口的反复弹出。
- **清晰的进度窗口**。显示耗时、速度和文件数量，出错时展开可复制的明细。
- **分卷与合并**。写入中的分卷带有 `.partial` 后缀，完整写入并关闭后才改成正式卷名。
- **中英文切换**。文件管理器、操作窗口和右键菜单共用语言设置，支持简体中文、English 和跟随系统。

## 快速开始

1. 从 [发布页](https://github.com/yuzhounh/xZip/releases/latest) 下载 Windows x64 安装包（`.exe`）或便携包（`.zip`）。
2. 运行安装包，或解开便携包后运行 `xZip.exe`。
3. 在 Windows 11 中，安装版的 xZip 右键菜单位于资源管理器的「显示更多选项」。

## 从源码构建

使用 Visual Studio 2022 Build Tools 的 v143 C++ 工具集、Windows SDK、PowerShell 和 Inno Setup 6。在仓库根目录运行以下命令。

```powershell
.\scripts\prepare-runtime.ps1 -Download
.\scripts\build-custom.ps1 -ShellIdentityMode None
```

构建产物位于 `dist/`。更多信息见[构建说明](Documents/Customization.md)。

## 上游与许可

xZip 的原创定制部分采用 [MIT 许可](LICENSE-XZIP.txt)。NanaZip、7-Zip 和第三方组件沿用各自许可。

当前版本基于 NanaZip 7.0.1882.0 和 7-Zip 26.05。各组件的许可证及版权声明见 [License.md](License.md)。
