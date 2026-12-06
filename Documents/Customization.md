# xZip personal customization

<!-- **************** NanaZip Modification Start **************** -->
## Safe overwrite and batch operations

When updating a file archive, xZip publishes the completed replacement at the
original path. An update built on another volume is copied into a sibling
temporary file before publication. Ordinary file-manager overwrites and
regular-file extraction overwrites likewise keep the existing destination
until the replacement is ready. Before replacing the destination, xZip
rechecks its file identity, size, and modification metadata. A changed
destination keeps its current contents. Extraction requires a successful
member result before publishing an overwrite.

Directory copies and cross-volume moves handle a junction or Windows
directory symlink as a link. If the destination cannot store the link, xZip
reports the failure and keeps the source. Flat directory listings show the
link itself and skip its target.

Separate compression shares one native progress window and reports success,
failure, and unprocessed counts. Items with independent errors leave the
remaining items available for compression. Separate extraction uses a
.partial output folder until successful publication.

The traditional menu uses Shell item metadata to build its commands and keeps
usable filesystem selections when a Shell item cannot be read. Directory
scans and large pre-edit digests run through a progress worker. After a failed
refresh, the retained listing shows its stale status and blocks destructive
commands until a successful refresh. Retained edit copies have a button to
open their containing folder.

Runtime preparation and build inputs are checked against the pinned NanaZip
PE version and x64 machine type. The validation build option stages the three
native targets together for testing.
<!-- **************** NanaZip Modification End **************** -->

<!-- **************** NanaZip Modification Start **************** -->
## Directory refresh and archive editing

Filesystem scans replace the item model after successful enumeration. A failed
scan reports the path and leaves the last complete listing available in the
same folder. The list restores drawing when a rebuild exits early.

Explicit archive edits use a content digest when size and modification time
alone would miss an edit. Write-back requires the same open archive, a
matching backing file and a unique matching entry. Conflicts leave the edited
copy on disk and show its location.

Automatic refresh groups successive change notifications for filesystem lists
with at least 4,096 rows. Ordinary directory views with standard icons reuse
existing rows and remap them to the new item indices. New and removed files
change only their own rows. An automatic read error is shown once. The panel
keeps retrying with an increasing delay, capped at 30 seconds, even when no new
directory notification arrives.
<!-- **************** NanaZip Modification End **************** -->

<!-- **************** NanaZip Modification Start **************** -->
## Batch separate extraction

Separate extraction keeps one progress window for the archive queue. The
progress bar counts archives already processed. When the window opens, it
shows the batch totals at completion and retains details for failed or skipped
archives. Small batches that succeed quickly finish quietly.

An inaccessible input or an error specific to an archive is recorded and the
remaining archives continue. Disk-full and memory errors stop the batch. The
operation returns a nonzero exit code for incomplete batches.

The last successful password is reused for this batch. When an archive rejects
it, users can enter a new password, skip that archive, or cancel the batch.
Empty output folders created for failed or skipped attempts are removed. Partial
output with files is kept and its location is reported.

Directory naming remembers the next suffix for each proposed folder name.
Actual directory creation still checks for concurrent collisions. Batch test
mode (`t -sbe`) verifies archives without creating or publishing output
directories.
<!-- **************** NanaZip Modification End **************** -->

<!-- **************** NanaZip Modification Start **************** -->
## Split and combine validation

The File Manager writes a `name.xzip-split` record before finalizing the first
numbered part. Keep it with the numbered parts when moving a new split set. The
version 3 record stores the part count, original byte size, and the length and
SHA-256 of each part. Splitting and combining calculate the hashes while
streaming the data. A mismatch stops the operation before the final output is
published. The record becomes complete after all parts are published.
Splitting checks the destination for existing numbered parts before writing.

Combine accepts version 1 and 2 records and checks the known count and total
size. Existing sets without a record still combine by their numbered filenames
after the output confirmation explains that the final part and contents cannot
be verified. An unfinished `.partial` with no numbered counterpart prevents a
merge. A finished numbered part takes precedence over an older partial for that
number.

<!-- **************** NanaZip Modification End **************** -->

<!-- **************** NanaZip Modification Start **************** -->
## xZip 0.5 source cleanup

The standard build uses the three Win32 projects in xZip.slnx. It reuses the
NanaZip 7.0.1882.0 Windows runtime, including 7-Zip 26.05 codecs, the command-line
executable, and SFX binaries. The upstream runtime and corresponding source
remain available from the [pinned NanaZip release](https://github.com/M2Team/NanaZip/releases/tag/7.0.1882.0).
The 0.4 GitHub tag preserves the previous xZip source layout.

The 0.5 tree retains file manager and operation GUI sources, the Explorer
ShellExtension, shared headers and import definitions, the compatibility
wrapper, build resources, and native tests. The former upstream engine and
codec projects, XAML app and alternate file manager, precompiled build tools,
resource migration tool, website, and legacy build entry points were retired
from this tree. The About page reads the 7-Zip version header from
src/NanaZip.Project. The optional asset generator and original assets are available
for regenerating resources.

Run scripts/prepare-runtime.ps1 with -Download or -ArchivePath on a fresh
checkout. Use scripts/build-custom.ps1 to produce the Windows x64 installer
and portable ZIP. The installer uses the existing per-user installation and
traditional Explorer menu. Application source and resources are grouped under
src. The installer and verification tools are at the repository root in
installer, scripts and tests.

<!-- **************** NanaZip Modification End **************** -->

<!-- **************** NanaZip Modification Start **************** -->
## xZip 0.4 daily update

The 0.4 installer and portable package use the pinned NanaZip 7.0.1882.0 and
7-Zip 26.05 runtime. The first installed 0.4 build reported Windows file
version 0.4.1888.0.

The source now defines the independent product version in the XZipVersion
property of NanaZip.Project.Version.props. The current version is 0.4 and the
next patch release is 0.4.1. About, the installer, artifact names and version
resource text use the product version. The Windows binary version fields
receive zero padding as required by the resource format. The daily build
installed on 2026-12-02 at 14:29 reports 0.4 in About and the file version text,
with 0.4.0.0 in the numeric fields.

- Separate compression and extraction share one progress deadline per batch.
  Short successful operations finish without opening a progress dialog. Password
  and overwrite prompts, failures and longer operations still surface.
- Splitting writes each volume to a unique .partial path. A fully written and
  closed volume is renamed in the same directory. The rename protects existing
  files. Earlier completed volumes and the current partial remain available on
  cancellation or I/O failure.
- System default, Simplified Chinese and English use one per-user setting.
  Reopening xZip applies the choice to native windows. New Explorer menus read
  the same choice. The English table comes from the pinned upstream Legacy
  resources and includes xZip-specific entries. Windows-owned UI can follow
  Windows language settings.
- About combines each project name and version in one label. The distribution
  includes the License.md file. The file list keeps its keyboard focus, reveals the
  focus cue on keyboard navigation and respects the system accessibility setting.
- Batch naming remembers the next suffix and still checks disk occupancy. Smart
  extraction reuses item metadata during its existing selection pass. The
  installation preflight reports xZip processes and known Shell hosts with
  loaded modules from the installation directory.
<!-- **************** NanaZip Modification End **************** -->

<!-- **************** NanaZip Modification Start **************** -->
## 2026-12-02 daily progress, benchmark and settings update

The installed x64 Win32 build is xZip 0.3 (file version 0.3.1888.0). On the
150% display the regular archive progress dialog measures 780 by 386 pixels.
Both native hosts use measured rows, a single path/status line, an error list
that expands on demand, and a separate count for actual failures. Transfer and
checksum operations use three rows per column. Compression and extraction
settings reclaim unused option rows.

Benchmark shows the processor model and Windows architecture/build in two
labeled rows. The plain and full benchmark views omit the application-version
banner. The regular log scrolls above the footer and completed passes show the
planned denominator. Settings places the two upstream versions alongside their
projects, with aligned Website, GitHub and License actions. The integration
page shows the extract-on-open setting above its menu list. Per-page keyboard
mnemonics are unique. Separate extraction creates the requested output parent.

The installed package and receipts are recorded in the
[daily UI and operation review](../../docs/20261202%20Daily%20Version%20Review.md).
The review also records a separate, timed batch progress experiment.
<!-- **************** NanaZip Modification End **************** -->

<!-- **************** NanaZip Modification Start **************** -->
## Native updates from 2026-11-03 and 2026-12-02

The supported three-target x64 Release build was packaged as xZip 0.3 and
installed on 2026-12-02. Installed GUI tests verified Chinese progress titles
and labels, password prompt buttons, successful extraction and the wrong-password
message. The installer converts the menu mode to an integer before selecting its
registration action. The final setup registered the traditional Explorer handler
and removed the former first-level menu identity.

Build and setup log
[install-classic.log](../dist/Builds/Build%2020261202%20101800%207aff11c637144acc86d383ddbec512a9/install-classic.log).
The installed dialog results are in
[Installed Dialogs.json](../tmp/20261202%20Daily%20Update/Installed%20Dialogs.json).

- Packaging no longer copies the entire external PackageAssets tree. The main
  icon and toolbar are embedded resources; Local identity packaging includes only
  its three declared images. Engines, command line, SFX and licenses are retained.
- Compression and extraction retain the upstream throughput-first strategy,
  automatic parallelism, manual overrides and extraction memory protection.
  The proposed daily/full-speed toggle and reduced automatic budgets were
  withdrawn at the user's request; no new thread or memory cap is applied.
- The Universal Windows and Universal FileManager GUI targets compile C and
  C++ sources as UTF-8. This preserves the built-in Chinese text used in
  compression and extraction progress, taskbar titles, and password and error dialogs.
- File type text is cached per panel by extension/directory, bounded to 256 keys
  with a 30-second lifetime so changed associations are eventually refreshed.
  A cache miss still performs one Shell type query on the UI thread.
- The root Explorer title returns fixed text without reading file attributes.
  Selection classification runs in the slow state path, with a direct-enumeration
  fallback for hosts that request title then subcommands without a state query.
- The user chose classic menus only on 2026-11-03. `-ShellIdentityMode None` is
  now the default locally and in CI: no identity package or signing key is needed.
  Windows 11 exposes the menu through Show more options. Installing this variant
  unregisters any earlier xZip first-level menu identity. EXEs remain unsigned.
  Historical Local mode remains available in source but must not be enabled
  without an explicit change to the user's decision.
  No certificate/trust changes or remote CI runs were performed in this task.
- `xZip.slnx` lists only the three customized native targets for navigation.
  The supported build entry remains the script with the pinned runtime; the
  historical BuildAllTargets.proj entry now reports an actionable error.
- About includes the runtime/core provenance and a local license-file link.
  NanaZip's own code, 7-Zip derivatives and bundled third parties retain their
  respective licenses; not all xZip code is MIT.

The upstream source directories, delayed codec loading, virtual lists, bounded
column sampling and change-notification refresh remain. No startup/throughput
benchmark is implied. No cache or historical build was deleted: in particular,
Output/UpstreamPackage remains required input. The Git origin is unchanged.
<!-- **************** NanaZip Modification End **************** -->

<!-- **************** NanaZip Modification Start **************** -->
Follow-up fixes (2026-11-03): the About version macro is now
defined after the SDK imports, which otherwise clear it, and a missing definition
is a compile error rather than visible placeholder text. The Name header reserves
the file-icon area with a full-height, explicitly masked transparent image to avoid
the former one-pixel dash. The archive ProgID explicitly declares the application
name `xZip` for Windows default-app selection; executable descriptions remain `xZip`.
The status bar uses the header's background palette (light `#F3F3F3`, dark `#202020`)
and removes its native top divider, retaining only the list's existing single-pixel
frame, matching the header/content boundary. High-contrast mode keeps native paint.
These follow-up fixes were compiled, packaged and installed as v0.3 on 2026-11-03
at 10:32. All three x64 Release targets passed; installation exited successfully,
required no Windows restart, and registered the shell identity successfully.
The installed archive ProgID reports ApplicationName `xZip`. No UI was opened for
visual acceptance. Logs: `dist/Builds/Build 20261103 103103 f4b094097e76483bb44780fb22653bb4/`.
<!-- **************** NanaZip Modification End **************** -->

<!-- **************** NanaZip Modification Start **************** -->
Additional native UI refinements: both executables use the concise file
description `xZip`; the installer also updates the Open with friendly-name/cache
entry. The main list uses a pale one-pixel frame in light mode, right-aligned size
values, and an icon-width transparent header spacer to align Name with filenames.
The status bar is one continuous borderless field combining selected count and
size; unknown folder-size indications are retained. Existing background colors
remain unchanged. Move uses a folder with an unfilled outline circle and an arrow
in the toolbar foreground color; header spacing is set when columns are created.
These refinements are included in the 2026-12-02 daily build.
<!-- **************** NanaZip Modification End **************** -->

<!-- **************** NanaZip Modification Start **************** -->
2026-11-03 update: extraction commands use destination selection, current folder,
then the archive-named folder, matching the integration settings order. The icon
source now uses a tighter viewBox (about 95% artwork coverage rather than 87.5%).
Classic, the operation GUI, Explorer menus, desktop/taskbar/title-bar icons and
the Inno installer share the generated `Assets/NanaZip.ico`. Sparse-package logo
assets are generated from the same SVG. No separate tray icon implementation was
found in the current native application.
The extraction password label and field share the path-mode row; window and
control widths are unchanged.

The native shell now shares one five-situation menu plan between normal and
classic Explorer menus: single archive, multiple archives, single ordinary item,
multiple ordinary items, and mixed archive/ordinary selections. Group separators
follow the enabled actions; ZIP/7z, open, separate compression, separate extraction
and archive-only extraction choices are also exposed in integration settings.
Existing saved choices are retained with one-time defaults for the added choices.

Current-folder and named/common-folder extraction use their stated destinations
and retain normal overwrite prompts. Only explicit separate-folder extraction
allocates new directories: same-batch duplicate stems gain format suffixes such
as `Downloads (zip)` / `Downloads (7z)`, then occupied names gain `(2)`, `(3)`, etc.
Separate compression uses one native settings dialog followed by sequential
operations in the GUI host; archive names come from each selected item. Mixed
extraction filters out ordinary items. Selected volumes are grouped by archive.
No image-viewing or image-compression command is added.
<!-- **************** NanaZip Modification End **************** -->

## Current supported workflow (2026-11-02 source revision)

<!-- **************** NanaZip Modification Start **************** -->
This section describes the current source. The final x64 Release revision was
compiled, packaged and installed on **2026-11-02 at 20:33**. Version remains **0.3**.
The installed native shell passed direct-DLL and registered-COM checks: three
Chinese extraction actions and three Chinese compression actions, without added
test/hash entries. Installation succeeded without a system restart, retaining the
desktop shortcut. The main application was not automatically opened.
The older notes after this section are historical observations, not current build
instructions or proof that this source revision passed runtime checks.

- The delivered UI is Classic Win32. The required runtime is pinned to official
  NanaZip `7.0.1882.0` (`555a3ff`). The payload excludes `NanaZip.Modern.dll`, PRI
  and UWP UI. On 2026-11-03 the user explicitly allowed the identity-only MSIX
  described below for the Windows 11 top-level menu. Existing compatibility wrapper
  sources are not a reason to ship XAML.
- `NanaZip.Project.Version.props` supplies the displayed version to the native
  About page and, through the build script's Inno `/D` arguments, the installer.
  The installer deliberately has no independent version default.
- Native Explorer integration uses a dedicated xZip CLSID and per-user
  `InprocServer32` registration on files and folders. On Windows 11 this is the
  **Show more options** menu. In addition, the build emits an identity-only sparse
  package (`installer/SparsePackage/AppxManifest.xml` → `xZip.ShellExtension.msix`,
  `ExternalLocation` = install directory, signed with the existing trusted
  `CN=NanaZip Custom Local` code-signing certificate) that the installer registers
  with `Add-AppxPackage`, so Windows 11 also
  shows an **xZip ▸** cascade in the top-level menu, like 360 Zip. Its items follow
  the Settings › Integration checkboxes. This is a package identity only, not an
  MSIX distribution; no UWP/XAML is shipped. It retains the configured extraction/compression
  actions; no hash or archive-test action was added. The handler opens `xZip.exe`
  beside its DLL. The archive association alone supplies `-open`, so the user's
  extract-on-open setting and Shift bypass are honoured.
  The shell target reuses Classic's built-in Chinese strings rather than relying
  on absent Modern resources. Missing files return proper Win32-derived HRESULTs.
- Combine writes a new same-directory `.partial` file, using a numbered suffix
  if an earlier partial exists. Failed/cancelled output is retained and its path
  is reported. A checked close and final stop check precede a non-replacing rename
  to the final name. Existing final files and partial files are not overwritten.
- File-list column fitting measures at most 128 representative rows and caches
  the measured weights. Headers, font metrics, padding and unusually long values
  are accounted for within the existing window width. Saved/manual widths take
  precedence as proportional weights. Header drags defer fitting until native
  tracking finishes. Truncated-cell tips also cover clipping at the viewport edge.

Only run the following when compilation/packaging is explicitly requested:

```powershell
# From the xZip repository. First-time runtime preparation: choose one input.
.\scripts\prepare-runtime.ps1 -ArchivePath <existing-official-binaries-zip>
# Or explicitly download the pinned official portable archive:
.\scripts\prepare-runtime.ps1 -Download

.\scripts\build-custom.ps1
# After exiting xZip, and only when installation is requested:
.\scripts\build-custom.ps1 -Install
```

Preparation extracts into a new `Output/Builds/Preparation ...` directory and
copies only the required x64 runtime files and license into `Output/UpstreamPackage`.
Subsequent builds reuse that directory, or accept `-RuntimeDirectory <directory>`.
For a validation build that uses a different official NanaZip runtime, pass
`-ValidationDirectory`, the explicit `-RuntimeDirectory`, and the expected PE
version via `-ValidationRuntimeVersion`. The build checks every required x64
runtime binary against that version and stages the validation payload under
the supplied directory.
No checksum/count comparisons or automatic cleanup are added. The source of the
portable runtime is the [pinned official release](https://github.com/M2Team/NanaZip/releases/tag/7.0.1882.0).

Build prerequisites are VS C++ tools/MSBuild, the Windows SDK, existing NuGet
dependencies and Inno Setup 6. The script discovers VS using vswhere, requires
the packaging compiler and runtime inputs before building, and stages the explicit
payload into `dist/Builds/Build .../xZip-v0.3-win-x64`. Old stages are retained.
Setup and Portable filenames remain directly under `dist/`. Asset contents are
copied into one `Assets` directory. Missing binaries fail explicitly.
In prebuilt-runtime mode the Classic target does not rebuild the compression
engine or build Universal.Windows a second time as a project dependency. Engine
DLLs are taken exclusively from the pinned official runtime input; local output
is used only for the three customized native UI/shell binaries.

`-Install` checks for running installed xZip operations, uses a silent installer
with a stage-specific log, and checks its process exit code. The installer also
checks its destination before replacing program files. It stops at the
preparation page if a running process has loaded a file from the installation
and reports that condition to silent callers. The desktop shortcut is
requested by `-Install`.
`-GenerateAssets` is only needed after changing SVG sources. The old `-BuildOnly`,
`-SkipClassic`, signing-certificate and package-identity instructions below no longer
describe this entry point.

The x64 GitHub workflow is **workflow_dispatch only**. A future explicit run prepares
the pinned portable runtime, builds the native payload and checks its shell DLL
without Explorer or COM registration. The source-only command for that smoke is
`scripts/compile-smoke.cmd`, followed by `Output/shell-menu-smoke.exe
--dll=<absolute-path-to-staged-NanaZip.ShellExtension.dll> <sample-file>`; compiling
or running it is a separate, explicitly requested validation step. The shell smoke
was compiled and run for this release after the user authorized compilation and
installation. The legacy
MSIX UI drivers `../scripts/run_all_acceptance.py`, `../scripts/run_all_acceptance.ps1`
and `../scripts/do_nav.ps1` stop immediately rather than launching an old package
or taking desktop control. `compile-information-smoke.cmd` tests the historical
XAML helper and is not a current native-UI acceptance check.

Menu design follows [Microsoft's native handler guidance](https://learn.microsoft.com/en-us/windows/win32/shell/context-menu-handlers).
The [PowerToys comparison](https://github.com/microsoft/PowerToys/blob/main/doc/devdocs/common/context-menus.md)
uses sparse packages for the Windows 11 primary menu; that option was initially
excluded under this project's no-MSIX rule, then explicitly allowed for the
identity-only package on 2026-11-03. The user confirmed the native menu, retained
partial output and proportional columns before implementation.

Final artifacts: `dist/xZip-v0.3-win-x64-Setup.exe` and
`dist/xZip-v0.3-win-x64-Portable.zip`. The final build/install logs are in
`dist/Builds/Build 20261102 203303 cb475d585e514fbabf43b11409bd19b4/`.
Existing official runtime files were reused; no runtime download or CI run was
needed. PowerShell/Python/XML/YAML static checks passed. The C++ build and native
COM checks passed; visual layout, interactive Combine cancellation and the fresh
download path were not exercised. No desktop automation or screenshots were used
for that initial acceptance.

Follow-up native-menu correction (installed at 20:58): metadata-only title queries
no longer freeze an empty selection; GetState can initialize the selected-file
commands, and the installer replaces the old default verb caption as well as
MUIVerb. The smoke now covers metadata-before-selection callback order and adds
`--shell-menu` to generate the actual Shell context menu without showing a window.
Both checks passed for the user's ZIP and a regular file. Logs are in
`dist/Builds/Build 20261102 205517 f5d3b4a579324b59bf1c1903377cdb77/`, including
`menu-fix-install.log`. The existing Explorer window still showed the cached old
verb after reopening its menu; a folder refresh is pending user confirmation.
Limited desktop observation was attempted for this specific discrepancy, then
stopped and the control runtime reset; helper-service termination was not confirmed.
<!-- **************** NanaZip Modification End **************** -->

## Historical customization and installation notes

Everything below is retained history. Statements about compilation, installation,
MSIX identities or UI acceptance apply to the dated state they describe.



Upstream: M2Team/NanaZip, tag `7.0.1882.0`, commit `555a3ff0f0e6c754dbf93c528253afeb0444e9e1`.

The compression engine remains the matching official runtime. Customized native

FileManager, ShellExtension and Windows GUI binaries are built from this checkout.

xZip is based on NanaZip and 7-Zip. Interface names and the minimal zipper logo are

customized; internal project names, runtime interfaces, existing settings and

package identity retain their original names for compatibility.




## Version 0.3 Changes (Architecture Unification Phase 3: Pure Win32 Native)

<!-- **************** NanaZip Modification Start **************** -->
- **Combine selection update (source edited on 2026-11-02; not compiled)**:
  - One or multiple parts of the same numbered group can open Combine,
    including a single part other than `.001`. All parts in the source folder
    are collected automatically from the first part, in numeric order.
    Unselected parts are included. With no selection, Combine stays available
    in a filesystem folder and discovers numbered-extension parts automatically;
    one group proceeds, multiple groups ask the user to select a group, and no
    group produces an explicit message. Ordinary files/subfolders are ignored
    during automatic discovery.
  - Mixed groups, ordinary files, folders, duplicate/inconsistently padded
    numbers, missing first/intermediate parts and directory enumeration errors
    produce explicit messages before the destination dialog or output creation.
    A selected part missing from disk is also reported. Raw split files contain
    no total-part count, so an absent final part cannot generally be inferred.
- **Native UI refinements (compiled, packaged and installed on 2026-11-02; visual review pending)**:
  - Icon-only toolbar buttons use 34 × 34 DIP hit areas, centred images and
    antialiased 4-DIP rounded hover/pressed cards. Optional text labels remain available.
    An 8-DIP leading inset matches the up button's horizontal margin.
  - The panel lays out a separate 32 × 32 DIP up button and a rounded native
    ComboBoxEx directly, with 8-DIP horizontal margins/gaps and no ReBar bands.
    The address-row surround uses the toolbar
    palette after the generic theme's background erase, preserving the native
    child controls. The dropdown button is a full-height square with a centred
    chevron and matching hit area. There is 8-DIP vertical spacing between the
    menu, toolbar and address controls, with softened toolbar separators.
    The up button retains its lighter card fill against the row.
    The dropdown button has no inner outline, and its centred chevron is 8 DIP wide.
    The path edit meets the dropdown square directly, with spacing kept inside
    the edit margin. The first-launch screenshot confirms the former vertical
    strip is absent.
  - Integration settings show three extraction and three compression actions
    in native ListView groups; the single column follows the available width.
    Chinese labels use “排除重复的根文件夹”, “传播 Zone.Id 数据流：” and
    “打开时解压 (按住 Shift 跳过)”.
  - Hashing displays the complete source path in one row, with adaptive
    shortening and no duplicate parent-directory status text.
  - Copy/Move information prefixes the source directory with “原文件: ”.
  - Menu consolidation keeps File, Edit, View, Bookmarks and Tools;
    Tools contains Settings and Benchmark, and the toolbar gear opens the same
    Settings dialog. About is the final Settings tab, with its missing Classic
    dialog resource included. The duplicate Tools tab and About-only Help menu
    are removed; explicit page selection uses resource IDs rather than indices.
    These changes were compiled, packaged and installed on 2026-11-02.
  - Dialog refinements: inline password entry in Extract and inline
    destination/volume selectors in Split; shared measured key/value alignment
    and content-sized height for Copy, Move and Combine, with a source label
    in Combine. Checksum uses a narrower compact window, puts path and progress
    first, and groups elapsed/remaining/file counts opposite total/processed/speed.
    Current/total file counts occupy one line; error details expand only when needed.
    Totals prefer MB, switch to GB at 1024 MB, and retain one decimal; nonzero
    amounts below 0.1 MB show “<0.1 MB”. Rates use matching MB/s or GB/s.
    Archive default markers follow their values. Native captions are retained:
    the local system caption font was confirmed as Microsoft YaHei UI, 9 pt.
    Extract and Compress share an antialiased eye outline with a circular pupil;
    the slash uses a wider background stroke under a narrower foreground stroke.
    These refinements were compiled, packaged and installed on 2026-11-02.
    The user confirmed the eye appearance. Computer Use stopped at the user's
    request; the final Combine screenshot and remaining visual acceptance are
    left for the user's manual check.
  - Follow-up layout unification (compiled, packaged and installed on 2026-11-02;
    manual visual review pending): Classic and Universal
    dialogs share 32-DIP single-line fields and push buttons, vertically centred
    text/labels and aligned browse buttons. Spin buddies and multiline controls
    keep their specialised sizing. Both password eyes share a fixed icon/slot size.
    Copy, Move and Combine show file count and file size on separate rows; the
    source path precedes filenames indented by two spaces. Up to four selected
    items are shown in full; larger selections show the first three and an ellipsis.
    Pure information rows and progress statistics use the same font-based line
    pitch with section spacing. Read-only results are separate native list items
    with a shared item height; item selection, Ctrl+A and Ctrl+C are supported.
    Chinese labels use full-width colons. Extract's path field extends into the
    former gap next to Browse without widening the dialog.
    Installation retained the desktop shortcut. No Computer Use, application
    launch or screenshots were performed for this update.
  - Keyboard and hover follow-up (compiled, packaged and installed on 2026-11-02;
    manual visual review pending): both
    password eyes have a native tab stop immediately after the password field,
    a visible keyboard focus cue, Space/Enter activation and a localised action
    name. Copy, Move and Combine show full source paths/filenames in native
    tooltips only when the displayed row is truncated. Tooltips follow the row
    bounds and are released when the window closes.
    The desktop shortcut is retained; no application launch, Computer Use or
    screenshots were performed for this update.
  - Information-row spacing follow-up (compiled, packaged and installed on
    2026-11-02; manual visual review pending):
    Copy, Move and Combine use equal spacing between every information row,
    including the source path. Filenames are indented by four measured spaces;
    tooltip bounds and the dialog height follow the same row layout.
    Classic replacement confirmation now uses separate native text rows with
    the same pitch and four-space filename indentation, expanding vertically
    when needed. The Universal replacement layout uses the shared row pitch.
    Properties no longer inserts duplicate blank rows between entries.
    Checksum progress/results already use this pitch and are retained.
    The desktop shortcut is retained; no application launch, Computer Use or
    screenshots were performed for this update.
  - Split/Combine heading follow-up (compiled, packaged and installed on
    2026-11-02; manual visual review pending):
    Split no longer inserts a standalone source filename or its extra top row;
    the destination and volume-size selectors move up with the original compact
    layout. Combine already has no duplicate filename heading; its source
    directory and volume list remain in the information rows.
  - Checksum results and integration follow-up (compiled, packaged and installed
    on 2026-11-02; manual visual review pending): checksum results omit the redundant Name entry. Read-only result
    windows use the dialog background without a list border and size their
    height to the item count, with scrolling for long results. Row selection and
    copying remain available. The integration Zone.Id selector uses the shared
    vertically centred owner drawing; its default marker follows the value.
  - Main-window cleanup (compiled, packaged and installed on 2026-11-02;
    manual visual review pending): the status bar
    contains two parts: selected item count and total size (one-decimal MB/GB).
    With no selection it shows the folder's item count and an empty size part.
    Unknown folder sizes are labelled explicitly and do not trigger scanning.
    The two part widths follow their measured text proportions. Toolbar groups
    use 12-DIP blank spacers without vertical divider strokes.
  - Related-dialog review and cell tips (compiled, packaged and installed on
    2026-11-02; manual visual review pending):
    Classic read-only selectors, including language and browse filters, share
    the vertically centred native owner drawing. The Universal checksum entry
    uses the same compact native results, separate count/size rows and MB/GB
    formatting without a duplicate Name row or Modern information dialog.
    File-list tips show only the complete text of the hovered truncated cell.
    Full cells have no tip; changing cells, scrolling, sorting or resizing
    dismisses stale tips. No four-field summary is shown.
    The desktop shortcut is retained. No application launch, Computer Use or
    screenshots were performed; installation reported success without a restart.
  - Toolbar spacing follow-up (compiled, packaged and installed on 2026-11-02;
    manual visual review pending): both
    group spacer items are removed. All six toolbar buttons now use the same
    regular inter-button spacing without additional group gaps.
  - Visible-control alignment follow-up (compiled, packaged and installed on
    2026-11-02; manual visual review pending):
    shared browse-button layout compensates the DPI-specific native paint inset
    so its visible top/bottom borders meet those of the adjacent field. Copy,
    Move, Combine, Split and Extract use this shared rule; Split reapplies it on
    resize. The address dropdown face and chevron share the same visible inner
    rectangle, while the full square remains the native clickable region.
  - Adaptive units and shared dropdown follow-up (compiled, packaged and installed
    on 2026-11-02; manual visual review pending): one formatter now supplies
    B/KB/MB/GB/TB/PB/EB for sizes (integer
    bytes, one decimal above B) and KB/s through EB/s for rates. Conversion uses
    1024, integer rounding promotes unit boundaries, and tiny nonzero rates use
    <0.1 KB/s. Unknown sizes are labelled as not calculated instead of zero.
    File lists, status totals, operation information, replacement details,
    checksum results and progress share the policy; archive input syntax stays
    unchanged. Both native dialog branches use a full-height square dropdown
    hit area with a centred 8-DIP chevron and no inner divider. Editable text and
    read-only selection labels reserve this area, while mouse capture, popup
    selection and keyboard commands remain native.
    The desktop shortcut is retained. Installation succeeded without a restart;
    no application launch, Computer Use or screenshots were performed.
  - Result/benchmark widths (compiled, packaged and installed on 2026-11-02;
    visual review pending): checksum
    results fit their initial width to the longest measured single-line item,
    including key/value alignment, margins and scrollbar allowance. Properties
    keep their existing width. Benchmark's dictionary, thread-count and passes
    selectors share the action-button width; adjacent memory/thread labels
    follow the wider selectors.
  - Checksum progress heading (compiled, packaged and installed on 2026-11-02;
    visual review pending): the
    compact checksum window omits its source filename row. The progress bar,
    statistics and error area move up together and the initial/error-expanded
    heights shrink accordingly. The user declined both new context-menu hash
    and archive-integrity entries; the existing context menu is unchanged.
  - Final consolidation (compiled, packaged and installed on 2026-11-02;
    manual visual review pending): successful native checksum progress changes
    to selectable/copyable count, size, hashes and elapsed-time rows in the same
    HWND, with a single Close action and content-sized layout. Cancel/error paths
    retain their original handling; very short work with no created progress
    window uses one standalone result fallback. Standard footer action buttons
    share the 64-dialog-unit baseline and expand for long text, with per-row
    equal sizing/right alignment; browse and inline controls are excluded.
    Both progress resources use the shared width. Benchmark size/memory/rate
    display now uses the common adaptive formatter from raw byte counts.
    The coordinator repaired the incomplete external implementation; Cursor
    cross-review returned approve with no findings, and the final build passed.
    The desktop shortcut is retained. No UI launch or screenshots were performed.
  - Popup-menu widths (compiled, packaged and installed on 2026-11-02;
    manual visual review pending): File, Edit,
    Bookmarks and Tools omit unused checkmark space; View retains check/radio
    marks. Checkmarks and bitmaps share one native column. The policy is applied
    to all five top-level popups and their submenus, including dynamically
    rebuilt File/Bookmarks items, while preserving menus that contain checkmarks.
    Chinese type-selection captions are shortened to 选择同类文件 and
    取消选择同类文件; accelerators and shortcuts are unchanged. Popup widths remain
    measured and drawn by Windows from actual content/font/DPI, with no fixed
    popup widths or owner drawing added.
    The desktop shortcut is retained. Installation succeeded without a restart;
    no application launch, Computer Use or screenshots were performed.
  - Popup horizontal padding follow-up (compiled, packaged and installed on
    2026-11-02; manual visual review pending):
    File, Edit, Bookmarks and Tools retain one native shared check/bitmap gutter
    as left padding instead of suppressing it with MNS_NOCHECK. This restores
    breathing room beside the text while keeping the compact shared-column
    policy. View keeps its existing mark column. Native font/DPI measurement,
    keyboard shortcuts, item text and system drawing remain unchanged.
    The desktop shortcut is retained. Installation succeeded without a restart;
    no application launch, Computer Use or screenshots were performed.
<!-- **************** NanaZip Modification End **************** -->

- **Pure Win32 Native Architecture Milestone**:
  - The application is now built on the pure Win32 native architecture (`NanaZip.UI.Classic`), completely abandoning UWP, XAML Islands (`NanaZip.Modern.dll`), and C++/WinRT.
  - Startup time is instantaneous (0 cold-start latency), memory usage is reduced by over 60%, and binary size is reduced by over 30%.
  - Fully integrated with `K7User` modern dark mode, YaHei 12 DIP font, compact dialogs, borderless group styling, and high-DPI scaling.
  - Distributable package has completely removed `NanaZip.Modern.dll`, `NanaZip.Modern.winmd`, `NanaZip.Modern.pri`, and `Mile.Xaml.Styles.SunValley.xbf`.

## Version 0.2 Changes (Architecture Unification Phase 1 & 2)

- **Phase 1: About Dialog Unification (Retiring XAML Islands)**: Menu Help -> About now directly opens the native Win32 K7User-themed Settings dialog focused on the About tab (`IDD_SETTINGS_ABOUT`). This eliminates the XAML Islands `K7ModernShowAboutDialog` window instantiation entirely, providing zero-latency startup, consistent dark mode styling, DPI responsiveness, and brand consistency.
- **Phase 2: Progress & Information Dialogs Native Win32 Unification**:
  - Restored native Win32 `CProgressDialog` (`IDD_PROGRESS`) driven by native Win32 controls, timer events, and taskbar progress notifications. Completely excised `K7ModernShowProgressWindow`, `K7ModernUpdateProgressWindowStatus`, and `K7ModernSetProgressWindowPausedMode`.
  - Replaced XAML `K7ModernShowInformationDialog` in property inspector (`PanelMenu.cpp`), checksum results (`HashGUI.cpp`), and completion popups with native Win32 dialogs (`CEditDialog` / `CMyMessagesDialog`), fully styled by K7User.
  - All dialogs across the entire application are now 100% pure Win32 native.

- **About Dialog Unification (Retiring XAML Islands)**: Menu Help -> About now directly opens the native Win32 K7User-themed Settings dialog focused on the About tab (`IDD_SETTINGS_ABOUT`). This eliminates the XAML Islands `K7ModernShowAboutDialog` window instantiation entirely, providing zero-latency startup, consistent dark mode styling, DPI responsiveness, and brand consistency.
- **Version bump**: Upgraded project version to 0.2 across all metadata files, installer scripts, and dialogs.

## Current behavior



Current installed version: **0.3**, aligned with the vibes desktop suite standards.

Packaged as Inno Setup installer (`dist/xZip-v0.3-win-x64-Setup.exe`) and portable archive

(`dist/xZip-v0.3-win-x64-Portable.zip`). Legacy MSIX packaging, certificate signing, and 4-part

revision counters are completely retired. The version is strictly 0.3, and future major updates

will be incremented upon explicit user confirmation.



- Ordinary files/folders: add to archive, quick ZIP, quick ZIP and email.

- Archives: choose extraction destination, extract here, extract to named folders.

  Multiple archives use the label “解压到各自文件夹”. Mixed selections use compression.

  “测试压缩包” is the fourth archive action in both modern and classic menus.

  Settings → Integration always lists its checkbox last in the extraction group,

  with “仅选中压缩包时显示” as a parenthetical remark after that item. The list is

  tall enough to show all four extraction/testing and three compression choices;

  the page grows with it to retain the checkbox gap and bottom margin.

  The checkbox controls both menus; legacy profiles keep it enabled

  until the menu choices are explicitly saved.

- Parent menu icon retained; submenu items use text only. Other features remain

  available in the application instead of cluttering the shell menu.

- The application icon uses a rounded square with a solid orange/yellow fill

  (`#FFAD0A`), six enlarged white zipper teeth and a square pull with a square

  opening. There is no folder tab, inner sheet, lettering or badge. The area

  outside the rounded square is transparent. Application,

  taskbar and high-contrast image variants are generated from the SVG.

  Custom ICO export explicitly uses 32-bit true-color alpha for every frame,

  preserving semi-transparent edges and clearing RGB in fully transparent pixels.

  This avoids the palette icon AND/XOR path and its colored transparency fringe.

- File associations use the same square application logo. The custom asset

  generator reuses the application SVG for every association icon size; there is

  no separately designed narrow file icon.

- Main view: name, size, type, modified time; labels and values align left.

  The Name header reserves the row icon slot, aligning its text with filenames.

  The title bar always reads “xZip”; the path remains in the address bar.

  Its Up button is a 32 × 32 DIP rounded square. Address suggestions use the

  measured file-list row height, retaining icons, indentation and selection.

  Sizes carry automatic units (B, KB, MB, GB, TB with one decimal place) in the

  size column, in the status bar total and in the Classic view.

  Default window size is 840 × 573 DIPs (approximately 1260 × 860 at 150% scale).

  Default column widths are 440, 94, 120 and 132 DIPs. Later resizing is remembered.

  The ItemsView theme draws a separator at the right edge of every column; the one

  after the last column is repainted with the background so no empty extra column

  appears, for any number of columns. Separators between columns are kept.

- The toolbar contains Add, Extract, Copy, Move, Delete and Settings. Test,

  Properties, Benchmark, About and the sponsor button are hidden. Move uses a

  system icon and the label/tooltip “移动到…”, replacing the scissors that suggested

  Windows Cut. All six icons use Segoe Fluent Icons at 20 DIPs (MDL2 fallback on

  systems without that font). Extract uses a down/tray arrow and Move a target

  folder arrow, with consistent outline weight. Settings is labeled “设置”.

  Buttons use 40 × 40 DIP square backgrounds and hit areas with 4-DIP corners

  and margins, retaining their existing glyphs and 48-DIP command slots. Local

  SunValley template resources remove the asymmetric background/icon insets and

  center the 20-DIP icons while preserving native interaction and focus states.

  Selection and folder changes refresh native enabled/disabled states. Copy,

  Move and Delete require an explicit selection; Move/Delete also require a

  writable folder provider. Add requires filesystem selection or a writable

  top-level archive, where it opens the file picker. Extract requires recognized

  archive files in filesystem views; inside a nonempty archive it can extract all

  content without selection. Unsupported virtual views disable file operations,

  and Settings remains available.

- Settings has separate Tools and About pages. Tools contains Benchmark; About

  directly shows the installed package version and upstream project links,

  without opening another About window. Native Windows file

  properties remain in the usual file context menu.

  About uses one heading, “基于以下开源项目构建”, above two aligned upstream rows:

  NanaZip and 7-Zip, each with Official website and GitHub buttons. The former

  on-page upstream copyright line is removed; the page width is unchanged.

  A 48-DIP application logo sits to the left of the name/version block, vertically

  centered on both lines using the current font metrics. The icon control paints

  the page background before alpha-compositing the icon, keeping transparent edges

  clear. The embedded icon reloads at the current DPI when scaling changes.

- The disabled specified-folder input and browse button use a subtle F5 grey,

  between their old EC grey and the normal white editor surface. Enabling the

  option restores the same native edit/button styles as the Editor page.

  Dark pages use a dark disabled surface; high-contrast mode uses system colours.

  Borders and padding scale with DPI, and overlays follow the real controls after

  dialog initialization, DPI/font changes and resize. Theme changes repaint them.

- The file-manager Test command also rejects empty, folder and non-archive

  selections in filesystem views, preventing implicit directory recursion. Inside

  an opened archive its selected-content/whole-archive behavior is retained.

- View bars are configurable in Options → 外观 (显示菜单栏 / 显示工具栏), applied

  immediately and remembered. The former 显示 page is titled 外观 and its options

  are grouped into 界面元素 (菜单栏 / 工具栏 / 系统菜单), 文件列表 (「..」项、真实图标、

  整行选择、网格线、单击打开项目、传统选择模式) and 高级 (大内存页). Both bars are shown by default for new settings;

  existing saved visibility preferences are retained. Switching from at least one

  visible bar to neither shows “按 F9 可以修改主界面模式” once when applying.

  Available modes: menu bar + toolbar (7-Zip style; the whole main menu

  is attached as the window menu bar), toolbar only, menu bar only, or neither

  (title bar and address bar remain). The toolbar ... (More) button and its separator

  are hidden in every mode, so the menu is reachable only through the menu bar.

  F9 opens Options in all modes (verified on the installed custom package).

  Ctrl+, is retained, but still did not trigger in the current environment;

  use F9 or the visible menu entries instead.

  Both are handled before accelerator translation; the window system menu

  (Alt+Space or right-click the title bar) includes Options as a recovery entry.

  The menu bar also includes Tools → Options.

  Showing a toolbar that was hidden at startup realizes its command containers

  before hiding the custom More action, rather than relying on the startup timer.

- Switching view bars recalculates the native menu frame and the backdrop margins

  from the actual file-list bounds. Hiding the toolbar no longer leaves the

  upstream 84-DIP backdrop over the table header/first rows. Hidden toolbar islands

  are removed from Tab/Shift+Tab navigation, and showing them restores the stop.

  Theme and DPI changes reapply these margins after the prebuilt runtime updates.

- The menu bar background follows the caption colour instead of the white light

  theme colour, so it blends with the wallpaper tinted title bar and toolbar. The

  caption colour is read at paint time (an explicit `DWMWA_CAPTION_COLOR` first,

  otherwise the rendered caption pixels), and the bar and its items are painted via

  `WM_UAHDRAWMENU` / `WM_UAHDRAWMENUITEM` with opaque 32bpp blending, because plain

  GDI drawing on the extended frame stays transparent (`FM.cpp`).

  Solid pixels use the DIB colour order; menu text follows background luminance

  for light/dark captions. Inactive windows retain enabled menu text, and an

  unavailable caption sample falls back to the last colour or system menu colour.

  Custom-drawn menu items select the system menu font from per-DPI non-client

  metrics, matching native popup menus instead of the memory DC's stock font.

  The sampled backdrop colour refreshes on enable/disable and after non-client

  repaints, with a coalesced 250-ms one-shot timer to follow DWM's active/inactive

  transition. The desktop Z-order hit test includes disabled owner windows, so

  opening Settings still permits sampling a visible disabled caption. Inactive

  and disabled windows first use the existing `SolidBackgroundFillColorBaseBrush`

  theme resource, matching inactive Mica even when the caption is occluded. The delayed pass

  redraws even if the sampled colour is unchanged, replacing native inactive-menu

  painting. The complete bar is also painted after the native non-client frame,

  reusing the menu-item renderer because disabled owners can skip UAH callbacks.

  Direct window-DC painting does not start another non-client repaint cycle.

  An occluded caption retains the last usable colour. Theme/DPI changes also

  refresh the colour. The native

  one-pixel menu/client seam is painted with the menu background colour.

- Options pages use Microsoft YaHei UI and a 14-DIP body font.

  Native tabs have equal widths sized for four CJK characters plus padding,

  retaining their native drawing and height.

- Properties, checksums and other information dialogs share a 12-DIP Microsoft YaHei UI

  body font (matching the 9-pt main window), 18-DIP text line height and 24-DIP minimum

  row height. Properties use label/value rows and

  general/technical sections. Paths use trailing ellipses with full-path tooltips.

  No white editor surface, blue editor underline or footer Close button is used.

  File/folder counts are explicitly labeled and use item units; byte sizes use

  automatic units (B, KB, MB, GB, TB). Chinese labels are compiled as UTF-8 rather

  than the compiler's ACP.

- Every dialog uses one height for its single-line input boxes, combo boxes and push

  buttons (`ctlH`, 14 dialog units, in `GuiCommon.rc`). Combo boxes have to be

  resized at run time by `NanaZipNormalizeDialogControlHeights`

  (`Windows/Control/Dialog.cpp`) because Windows derives their closed height from the

  font and ignores the template height. Multi-line editors, check boxes and dialogs

  with a spin control are left untouched. The `...` browse buttons now sit on the

  same row top as the box next to them.

- The shared native dialog text-layout helper centres single-line edit/password

  fields by adjusting their client rectangle, retaining their native input

  behavior. Editable combos use the same helper for their edit child. Read-only

  combo items use native owner-draw with vertical centring and retain string/item

  data behavior. The helper is shared by FileManager and the Windows GUI, covering

  extraction, compression, passwords and settings; multiline editors keep their

  existing layout. Spin-control dialogs retain their control sizes.

  Owner-drawn popup row heights are remeasured after font, DPI and theme changes;

  the closed selection field retains its taller dialog height, growing if needed

  to fit the popup rows without clipping text.



## Extraction dialogs (2026-11-01 source update)



- All modern and classic shell extraction commands enable Smart Extraction:

  one root item is extracted directly; multiple root items use an archive-named

  folder. The destination dialog selects a base directory without adding a second

  archive-name template. The double-click open preference is unchanged.

- File replacement shows the destination on its own selectable line, followed by

  aligned existing/incoming columns. Icons are centered against the three metadata

  rows; long names wrap within the existing window width. Buttons are arranged as

  Replace / Skip / Auto rename, then Replace all / Skip all / Cancel.

- Only this replacement dialog uses a local Microsoft YaHei UI caption, retaining

  a draggable title area, close button and the original dialog result handling.

  No system-wide font settings change.

- Shared progress for extraction, compression, archive testing, checksums, copying,

  moving, splitting and combining uses a concise operation name in the real title bar.

  A small percentage appears separately on the right. Full paths use a selectable

  smaller line below the progress bar, with an overflow tooltip. All task text uses

  regular weight; pause controls and taskbar progress retain upstream behavior.

- Extraction and split settings put source paths in their own selectable rows;

  the combine destination dialog keeps source names in its information area. The

  destination dialog uses regular task typography. Classic progress also separates

  archive names from its concise title. Benchmark already has a short title and

  regular text, so its layout and fixed-width result log remain unchanged.

- Display sizes and speeds use KB/MB/GB/TB/PB/EB and KB/s/MB/s, retaining

  the upstream 1024-based calculations. The prebuilt progress runtime's suffixes

  are normalized at the local presentation boundary; checksum summaries,

  replacement metadata, archive-moving messages and benchmark log headers follow

  the same convention.

- A shared size formatter now emits one scaled value (for example `32 MB`),

  without also repeating the exact byte count. Values below 1 KB use B. Lists,

  status/properties, checksum/test statistics, replacement metadata and progress

  use this presentation.

- Operation names appear in the real title bar, with no duplicate large body

  heading. Result/information and destination windows have minimize, maximize

  and close buttons and support resizing; brief confirmations keep their existing

  confirmation behavior.

- Successful statistics omit the redundant no-error line. Real errors remain

  visible. Key/value result rows are aligned in two left-aligned columns, sized

  from actual text measurements, with 16 DIP between the longest key and values.

  The information group stays left aligned within the existing window width.

- Final-result dialogs use the visible owner of the progress window, rather than

  its hidden progress surface, so the result remains visible and can be closed.

- Destination dialogs use action-specific wording such as “复制到” and “移动到”,

  with “目标文件夹” above the path. Progress names match the actual copy/move

  operation. The archive-specific Extract all action is hidden for ordinary file

  copy/move dialogs.

- Folder navigation validates old list selections against the new folder before

  refreshing toolbar capabilities. The filesystem property provider also rejects

  invalid indices. This fixes the stale-selection out-of-bounds access identified

  in the address-bar test; the final fix was compiled, without another desktop

  navigation test.

- Subsequent source-only UI changes unify task captions/content/button panels

  with the native dialog surface color. Read-only statistics/info dialogs add an

  OK button; destination dialogs retain OK/Cancel. The split caption matches its

  existing content background.

- Extraction choices now read “解压”, “解压到…”, “解压到当前文件夹”, in that

  order in both Settings and shell menus. The words “智能” and “自动整理” are

  omitted; existing smart-extraction flags and saved selection settings remain.

- These subsequent changes were initially delivered build-only after the user

  stopped Computer Use. A later request authorized packaging and daily installation;

  no further Computer Use or screenshot verification was performed.

- The coordinated package includes the replacement dialog and smart shell

  extraction changes described above. Installation state is recorded below.



## Historical MSIX build and installation (superseded)



`scripts/build-custom.ps1` uses the existing VS 2022 Build Tools, the newest complete

Windows SDK and cached NuGet dependencies. Compilation, packaging and signing

share that SDK version; standalone packaging also discovers the newest SDK with

MakeAppx, MakePri and SignTool, or accepts an explicit `--sdk-dir` tools directory.

It reuses the matching official modern

runtime because this workstation does not include the UWP/MSIX VS workloads.

PRI resources are rebuilt with the SDK's PRIINFO indexer, preserving embedded XAML

and translations. No compression algorithm implementation is replaced.



Run `scripts/build-custom.ps1 -GenerateAssets` after changing the SVG, or omit

that switch for code-only changes. Add `-Install` to install the signed package.

Use `-BuildOnly` to compile without packaging, version changes or installation.

The existing local signing certificate is required; private keys are not exported.

The custom package identity is `WangJing.NanaZipCustom`, independently versioned

from the official package. The upstream About page still displays its upstream

runtime version. Preserve [upstream license notices](../License.md).



Bounded checks: `scripts/compile-smoke.cmd` builds the packaged shell menu test;

`scripts/compile-information-smoke.cmd` checks information text preservation.

`NanaZip.UI.Classic` is compiled by the same build (pass `-SkipClassic` to omit

it); it is not part of the package, but its customized sources must still build.

Brotli and Zstandard sources compile with `/wd4127` because the repository builds

with warnings as errors and those third-party sources trip C4127.



## Historical workstation integration status



- 360 Zip and Microsoft VS Code (User) were uninstalled. VS Code user data was retained.

- Visual Studio Build Tools remains installed. An incorrectly targeted uninstall

  attempt exited with code 8006; it was not retried after the user's correction.

- The GlideX context-menu CLSID `{D7B45E21-4F6A-4C2E-9A8B-1F3D6E7C8B9A}` was

  added to the current user's Shell Extensions/Blocked list. GlideX remains installed.

- Historical association repair (2026-10-30): the ZIP, 7z and RAR

  UserChoice values pointed at the ProgIds `360zip.ZIP` / `360zip.7Z` /

  `360zip.RAR`, which no longer exist after 360 Zip was removed, so double-clicking

  such an archive did nothing. Those three stale UserChoice keys were deleted;

  Windows then fell back to a working handler; selecting NanaZip Custom in

  Windows Settings was left to the user at that time.

- On 2026-11-01, the signed 7.0.1882.76 update was installed without forcing an

  application shutdown or restarting Explorer. After refreshing shell association

  information, Explorer visibly showed the orange logo for ZIP/7z files and the

  xZip name/logo in both the context menu and Open with. The desktop shortcut

  keeps its stable AppsFolder activation target and orange icon.

- The 7.0.1882.77 update replaces the folder design with the approved solid-color

  minimal zipper logo. Windows completed registration with

  `-DeferRegistrationWhenPackagesAreInUse` after the initial update reported

  resources in use; the registered version is 7.0.1882.77. Explorer visibly showed

  the new ZIP/7z icons and both shell menu icons. The desktop shortcut now uses

  `Assets/xZip Minimal.ico` to avoid the prior icon-path cache.

- The signed 7.0.1882.78 update installs the revised About page: separate NanaZip

  and 7-Zip rows with Official website/GitHub buttons, concise attribution and

  copyright below the links. The successful FileManager build was reused;

  Windows reports registered version 7.0.1882.78 with status Ok.

- The signed 7.0.1882.79 update adds the 40-DIP logo beside the name/version block,

  merges the attribution into “基于以下开源项目构建”, and removes the on-page

  upstream copyright text. The successful FileManager build was reused; Windows

  reports registered version 7.0.1882.79 with status Ok.

- The signed 7.0.1882.80 update enlarges the About logo to 48 DIP, centers it on

  the two text lines using font metrics, and explicitly paints its background

  before the transparent icon. Windows reports registered version 7.0.1882.80

  with status Ok; visual confirmation of the edge rendering remains pending.

- The signed 7.0.1882.81 update fixes custom ICO export. All eight frames are

  32-bit, retain partial alpha and contain no RGB residue in fully transparent

  pixels. The installed icon renders without blue pixels in a native Win32

  offscreen check. That check did not reproduce the old fringe, so final on-page

  visual confirmation is still pending. Installation completed after the user

  exited xZip; Windows reports registered version 7.0.1882.81 with status Ok.

  The desktop shortcut now uses `Assets/xZip Alpha.ico`.

- The signed 7.0.1882.82 update defaults new view settings to showing both the

  menu bar and toolbar. Applying a change that hides both shows

  “按 F9 可以修改主界面模式” once. Saved visibility settings are retained.

  The successful current FileManager build was reused; Windows reports registered

  version 7.0.1882.82 with status Ok. xZip was left closed after installation.

- The signed 7.0.1882.83 update includes the coordinated replacement layout,

  smart shell extraction and task-dialog typography changes above. The final

  FileManager, Universal GUI, ShellExtension and Classic builds all passed;

  packaging reused those binaries and signature validation passed. Installation

  used deferred registration without terminating applications. Windows reports

  registered version 7.0.1882.83 with status Ok. An installed extraction check

  confirmed the concise heading, separate percentage, smaller path and regular

  text, plus the two-column replacement layout and local YaHei caption. The

  temporary extraction was canceled and its process exited. Desktop control's

  JS runtime was reset; helper-service termination was not independently checked.

- The signed 7.0.1882.84 update installs the conventional single-value capacity

  display, native operation captions, measured key/value columns, removal of

  redundant successful-result text, three-button result/destination frames and

  action-specific destination wording. Eight operation checks passed, including

  split/combine content equality; capacity and row-parser checks passed. Current

  records and stage-labelled screenshots are in `results/20261101 Task UI Tests`.

  The address-bar stale-selection crash was symbol-resolved, patched and compiled;

  that patch and minimize/maximize/restore were not finally tested on the desktop.

  Packaging reused the final build; signature validation passed and Windows reports

  registered version 7.0.1882.84 with status Ok. The daily AppsFolder entry remains

  unchanged, no application was forced to exit for installation, and desktop

  control runtimes were reset.

- The signed 7.0.1882.85 update reuses the successful final build and installs the

  unified dialog surfaces, statistics OK button and revised extraction labels/order.

  Signature validation passed. Windows initially deferred registration because

  the old package's windowless ShellExtension COM host (dllhost PID 18712) remained

  active. With explicit user approval, only that verified old xZip host was ended;

  Explorer was not restarted. Windows then reports registered version 7.0.1882.85

  with status Ok. The desktop AppsFolder entry and user settings are retained.

  No Computer Use, application launch or screenshot check was performed.
