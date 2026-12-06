param(
    [switch]$GenerateAssets,
    [switch]$Install,
    [string]$RuntimeDirectory,
    [string]$ValidationDirectory,
    [ValidateSet("Local", "None")]
    # **************** NanaZip Modification Start ****************
    [string]$ShellIdentityMode = "None",
    [version]$ValidationRuntimeVersion
    # **************** NanaZip Modification End ****************
)

# **************** NanaZip Modification Start ****************
$ErrorActionPreference = 'Stop'
$projectRoot = Split-Path -Parent $PSScriptRoot
Set-Location -LiteralPath $projectRoot
. (Join-Path $PSScriptRoot 'runtime-validation.ps1')
if ($ValidationDirectory -and ($Install -or $ShellIdentityMode -ne 'None')) {
    throw 'Validation builds use the existing traditional menu and are not installed.'
}
if ($ValidationRuntimeVersion -and (-not $ValidationDirectory -or -not $RuntimeDirectory)) {
    throw 'ValidationRuntimeVersion requires both ValidationDirectory and RuntimeDirectory.'
}

# Discover Visual Studio installation via vswhere, with existing fallback.
$vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
$vs = $null
if (Test-Path $vswhere) {
    $vs = & $vswhere -latest -products * -requires Microsoft.Component.MSBuild -property installationPath -nologo | Select-Object -First 1
}
if (-not $vs) {
    $vs = 'C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools'
}
$msbuild = Join-Path $vs 'MSBuild\Current\Bin\MSBuild.exe'
if (-not (Test-Path $msbuild)) { throw "MSBuild.exe not found at $msbuild" }

$lib = Get-ChildItem -LiteralPath (Join-Path $vs 'VC\Tools\MSVC') -Directory |
    Where-Object { Test-Path (Join-Path $_.FullName 'bin\Hostx64\x64\lib.exe') } |
    Sort-Object Name -Descending |
    Select-Object -First 1
if (-not $lib) { throw "No MSVC toolset with lib.exe under $vs\VC\Tools\MSVC" }
$lib = Join-Path $lib.FullName 'bin\Hostx64\x64\lib.exe'

# Locate Inno Setup Compiler
$isccPaths = @(
    (Join-Path $env:LOCALAPPDATA 'Programs\Inno Setup 6\ISCC.exe'),
    'C:\Program Files (x86)\Inno Setup 6\ISCC.exe',
    'C:\Program Files\Inno Setup 6\ISCC.exe'
)
$iscc = $isccPaths | Where-Object { Test-Path $_ } | Select-Object -First 1
if (-not $iscc) {
    $cmd = Get-Command iscc.exe -ErrorAction SilentlyContinue
    if ($cmd) { $iscc = $cmd.Source }
}
if (-not $iscc -and -not $ValidationDirectory) {
    throw 'Inno Setup compiler (ISCC.exe) is required but was not found.'
}

# Read Version from NanaZip.Project.Version.props
[xml]$versionProps = Get-Content -LiteralPath 'src\NanaZip.Project\NanaZip.Project.Version.props'
$version = $versionProps.Project.PropertyGroup.XZipVersion
if ($version -notmatch '^[0-9]+\.[0-9]+(\.[0-9]+)?$') {
    throw 'Set XZipVersion in NanaZip.Project.Version.props to major.minor or major.minor.patch.'
}

Write-Host "Building xZip version $version (Pure Win32 EXE) ..." -ForegroundColor Cyan

function Invoke-Checked([scriptblock]$command) {
    & $command
    if ($LASTEXITCODE -ne 0) { throw "Command failed with exit code $LASTEXITCODE" }
}

# Resolve the explicit runtime input; never choose an incomplete preparation by date.
if (-not $RuntimeDirectory) { $RuntimeDirectory = Join-Path $projectRoot 'Output\UpstreamPackage' }
if (-not (Test-Path -LiteralPath $RuntimeDirectory -PathType Container)) {
    throw 'Runtime directory missing. Run scripts\prepare-runtime.ps1 with -ArchivePath or -Download, or supply -RuntimeDirectory.'
}
$resolvedRuntimeDir = (Resolve-Path -LiteralPath $RuntimeDirectory).Path

Write-Host "Using runtime directory: $resolvedRuntimeDir" -ForegroundColor Cyan

$expectedRuntimeVersion = if ($ValidationRuntimeVersion) {
    $ValidationRuntimeVersion
} else {
    $versionProps.Project.PropertyGroup.NanaZipUpstreamVersion
}
Assert-XZipRuntime -Directory $resolvedRuntimeDir -ExpectedVersion $expectedRuntimeVersion

# Signing requirements are checked before any compilation or output creation.
if ($ShellIdentityMode -eq "Local") {
$sdkBin = Join-Path ${env:ProgramFiles(x86)} 'Windows Kits\10\bin'
$makeappx = Get-ChildItem -LiteralPath $sdkBin -Directory -ErrorAction SilentlyContinue |
    Where-Object { Test-Path (Join-Path $_.FullName 'x64\makeappx.exe') } |
    Sort-Object { [version]$_.Name } -Descending |
    Select-Object -First 1
if (-not $makeappx) { throw "makeappx.exe (Windows SDK) not found under $sdkBin" }
$makeappx = Join-Path $makeappx.FullName 'x64\makeappx.exe'
$signtool = Join-Path (Split-Path -Parent $makeappx) 'signtool.exe'
if (-not (Test-Path -LiteralPath $signtool)) { throw "signtool.exe not found: $signtool" }

$manifestTemplate = Get-Content -LiteralPath 'installer\SparsePackage\AppxManifest.xml' -Raw -Encoding UTF8
[xml]$sparseManifest = $manifestTemplate
$publisher = $sparseManifest.Package.Identity.Publisher
$signingCertificate = Get-ChildItem Cert:\CurrentUser\My |
    Where-Object {
        $_.Subject -ceq $publisher -and $_.HasPrivateKey -and
        $_.NotBefore -le (Get-Date) -and $_.NotAfter -gt (Get-Date) -and
        ($_.EnhancedKeyUsageList.ObjectId -contains '1.3.6.1.5.5.7.3.3')
    } | Sort-Object NotAfter -Descending | Select-Object -First 1
if (-not $signingCertificate) { throw "Existing code-signing certificate missing for $publisher. No certificate or trust setting was created." }
}

# Unique new stage under dist/Builds (space-based directory names)
$stageName = "Build $(Get-Date -Format 'yyyyMMdd HHmmss') $([guid]::NewGuid().ToString('N'))"
$buildRoot = if ($ValidationDirectory) { $ValidationDirectory } else { Join-Path $projectRoot 'dist\Builds' }
$stageDir = Join-Path $buildRoot $stageName
New-Item -ItemType Directory -Path $stageDir -Force | Out-Null

$buildOutput = Join-Path $projectRoot 'Output\Binaries\Release\x64'
New-Item -ItemType Directory -Path $buildOutput -Force | Out-Null

# Generate import libraries from .def files using the discovered lib.exe
foreach ($name in @('K7Base', 'K7User')) {
    $defFile = Join-Path (Join-Path 'src' $name) "$name.def"
    if (-not (Test-Path $defFile)) { throw "Definition file not found: $defFile" }
    Invoke-Checked { & $lib /nologo /machine:x64 "/def:$defFile" "/name:$name.dll" "/out:$buildOutput\$name.lib" }
}

$common = @('-p:Configuration=Release', '-p:Platform=x64', '-p:PlatformToolset=v143',
    '-p:PlatformToolsetVersion=143', '-p:NanaZipBuildPreviewRelease=false',
    '-p:NanaZipUsePrebuiltRuntime=true', '-p:ForceImportAfterCppTargets=',
    '-p:CL_MPCount=1', '-m:1', '-nodeReuse:false',
    '-nologo', '-verbosity:minimal')

if ($GenerateAssets) {
    Invoke-Checked { dotnet run --project src/NanaZip.ProjectAssetsGenerator/NanaZip.ProjectAssetsGenerator.csproj -- --custom }
}

# Compile Pure Win32 projects
$projects = @(
    'src/NanaZip.UI.Classic/NanaZip.vcxproj',
    'src/NanaZip.Universal/NanaZip.Universal.Windows.vcxproj',
    'src/NanaZip.UI.Modern/NanaZip.ShellExtension.vcxproj'
)

foreach ($project in $projects) {
    $name = [IO.Path]::GetFileNameWithoutExtension($project)
    Write-Host "Compiling $name ..." -ForegroundColor Yellow
    Invoke-Checked { & $msbuild $project -restore @common -fileLogger "-fileLoggerParameters:LogFile=$stageDir\build-$name-final.log;Verbosity=normal" }
}

# Missing main NanaZip.exe must throw.
$mainExe = Join-Path $buildOutput 'NanaZip.exe'
if (-not (Test-Path $mainExe)) { throw "Main executable was not produced: $mainExe" }

# Assemble distribution directory (this-build shell/UniversalWindows outputs)
$distDir = Join-Path $stageDir "xZip-v$version-win-x64"
New-Item -ItemType Directory -Path $distDir -Force | Out-Null

Write-Host "Staging distribution files to $distDir ..." -ForegroundColor Cyan

# Explicit required runtime file whitelist
$requiredFiles = @(
    'K7Base.dll',
    'K7User.dll',
    'License.md',
    'NanaZip.Codecs.dll',
    'NanaZip.Core.Console.sfx',
    'NanaZip.Core.dll',
    'NanaZip.Core.Windows.sfx',
    'NanaZip.ShellExtension.dll',
    'NanaZip.Universal.Console.exe',
    'NanaZip.Universal.Windows.exe',
    'NanaZip.ZS.Codecs.dll'
)

foreach ($file in $requiredFiles) {
    # Local build outputs take precedence for shell/UniversalWindows components.
    $localBuilt = @('NanaZip.exe', 'NanaZip.ShellExtension.dll', 'NanaZip.Universal.Windows.exe')
    $sources = if ($file -in $localBuilt) {
        @($buildOutput)
    } else {
        # Runtime engines always come from the pinned official input.
        @($resolvedRuntimeDir)
    }

    $found = $false
    foreach ($dir in $sources) {
        $p = Join-Path $dir $file
        if (Test-Path $p) {
            Copy-Item -LiteralPath $p -Destination $distDir -Force
            $found = $true
            break
        }
    }

    # Root License.md exception only.
    if (-not $found -and $file -eq 'License.md') {
        $rootLicense = Join-Path $projectRoot 'License.md'
        if (Test-Path $rootLicense) {
            Copy-Item -LiteralPath $rootLicense -Destination $distDir -Force
            $found = $true
        }
    }

    if (-not $found) { throw "Required distribution file not found: $file" }
}

# Distribute xZip's original-code license alongside the upstream License.md.
Copy-Item -LiteralPath (Join-Path $projectRoot 'LICENSE-XZIP.txt') -Destination $distDir -Force

# Copy primary executable NanaZip.exe as xZip.exe
Copy-Item -LiteralPath $mainExe -Destination (Join-Path $distDir 'xZip.exe') -Force
if ($ValidationDirectory) {
    Write-Host ('Validation app: ' + (Resolve-Path -LiteralPath $distDir).Path) -ForegroundColor Green
    return
}

# External images are not runtime inputs. The three identity images are packed below.

# Identity-only package; all executable code remains Win32.
if ($ShellIdentityMode -eq "Local") {
$sparseRoot = Join-Path $stageDir 'SparsePackage'
$sparseAssets = Join-Path $sparseRoot 'Assets'
New-Item -ItemType Directory -Path $sparseAssets -Force | Out-Null
$packageVersion = (($version.Split('.') + @('0', '0', '0', '0'))[0..3]) -join '.'
[IO.File]::WriteAllText((Join-Path $sparseRoot 'AppxManifest.xml'),
    $manifestTemplate.Replace('__VERSION__', $packageVersion), [Text.UTF8Encoding]::new($false))
foreach ($pair in @(
        @('StoreLogo.scale-100.png', 'StoreLogo.png'),
        @('Square150x150Logo.scale-100.png', 'Square150x150Logo.png'),
        @('Square44x44Logo.scale-100.png', 'Square44x44Logo.png'))) {
    $src = Join-Path 'src\Assets\PackageAssets' $pair[0]
    if (-not (Test-Path -LiteralPath $src)) { throw "Sparse package asset missing: $src" }
    Copy-Item -LiteralPath $src -Destination (Join-Path $sparseAssets $pair[1]) -Force
}
$sparseMsix = Join-Path $distDir 'xZip.ShellExtension.msix'
Invoke-Checked { & $makeappx pack /o /nv /d $sparseRoot /p $sparseMsix }
Invoke-Checked { & $signtool sign /fd SHA256 /sha1 $signingCertificate.Thumbprint /s My $sparseMsix }

}

# Portable and Setup output at existing dist stable filenames.
$portableZip = "dist\xZip-v$version-win-x64-Portable.zip"
Write-Host "Creating Portable archive: $portableZip ..." -ForegroundColor Cyan
Compress-Archive -Path "$distDir\*" -DestinationPath $portableZip -Force

# Compile Inno Setup installer; PublishDirectory points to this unique stage via /D defines.
$installerExe = "dist\xZip-v$version-win-x64-Setup.exe"
$publishDirectoryDefine = "PublishDirectory=$distDir"
$versionDefine = "MyAppVersion=$version"
Write-Host "Compiling installer using Inno Setup ($iscc) ..." -ForegroundColor Cyan
Invoke-Checked { & $iscc /Qp "installer\xZip.iss" "/D$publishDirectoryDefine" "/D$versionDefine" "/DEnableShellIdentity=$([int]($ShellIdentityMode -eq 'Local'))" }
Write-Host "Setup installer created: $installerExe" -ForegroundColor Green

# Install only this build success using Start-Process -PassThru -Wait ExitCode.
if ($Install) {
    if (-not (Test-Path $installerExe)) {
        throw "Installer executable not found: $installerExe"
    }

    $installRoot = Join-Path $env:LOCALAPPDATA 'Programs\xZip'
    $occupied = @(& (Join-Path $PSScriptRoot 'get-install-occupancy.ps1') -InstallRoot $installRoot)
    if ($occupied) {
        throw ("xZip installation is busy. Installer: {0}. {1}" -f $installerExe, ($occupied -join [Environment]::NewLine))
    }
    Write-Host "Installing xZip via Setup.exe ..." -ForegroundColor Cyan
    $installLog = Join-Path $stageDir 'install.log'
    $installArguments = '/VERYSILENT /SUPPRESSMSGBOXES /NORESTART /NORESTARTAPPLICATIONS /RESTARTEXITCODE=3010 /TASKS=desktopicon /LOG="{0}"' -f $installLog
    $process = Start-Process -FilePath $installerExe `
        -ArgumentList $installArguments `
        -WindowStyle Hidden -PassThru -Wait
    if ($process.ExitCode -eq 3010) {
        Write-Warning "Installation needs a system restart; it was not restarted. Log: $installLog"
    } elseif ($process.ExitCode -ne 0) {
        throw "Installer failed (exit $($process.ExitCode)). Log: $installLog"
    } else {
        Write-Host 'Installation completed successfully.' -ForegroundColor Green
    }
    if ($ShellIdentityMode -eq "Local" -and [Environment]::OSVersion.Version.Build -ge 22000) {
        $installedIdentity = Get-AppxPackage -Name 'xZip.ShellExtension' -ErrorAction Stop |
            Where-Object { $_.Publisher -ceq $publisher -and $_.Status -eq 'Ok' }
        if (-not $installedIdentity) {
            throw "Application installed, but Windows 11 shell identity registration failed. Log: $installLog"
        }
        Write-Host 'Windows 11 shell identity registered successfully.' -ForegroundColor Green
    }
}

Write-Host "All build and packaging tasks completed successfully." -ForegroundColor Green
# **************** NanaZip Modification End ****************
