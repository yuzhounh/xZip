# xZip source layout

- NanaZip.UI.Classic contains the xZip file manager.
- NanaZip.Universal contains the Win32 archive operation dialogs.
- NanaZip.UI.Modern contains the traditional Explorer ShellExtension.
- K7Base, K7User, NanaZip.Modern and NanaZip.Project contain shared definitions, compatibility code and build settings.
- Assets and NanaZip.ProjectAssetsGenerator contain application resources and the optional generator.

The standard Windows x64 build uses the pinned NanaZip runtime, which includes the 7-Zip engine. See the [build notes](../Documents/Customization.md) and [upstream notices](../License.md).
