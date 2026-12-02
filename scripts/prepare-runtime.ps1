param(
    [Parameter(Mandatory = $false)]
    [string]$ArchivePath,
    [switch]$Download
)

# **************** NanaZip Modification Start ****************
$ErrorActionPreference = 'Stop'
$projectRoot = Split-Path -Parent $PSScriptRoot
Set-Location -LiteralPath $projectRoot

[xml]$versionProps = Get-Content -LiteralPath 'src\NanaZip.Project\NanaZip.Project.Version.props'
$upstreamVersion = $versionProps.Project.PropertyGroup.NanaZipUpstreamVersion
if (-not $upstreamVersion) { throw 'NanaZipUpstreamVersion is not defined in NanaZip.Project.Version.props' }

$downloadUrl = "https://github.com/M2Team/NanaZip/releases/download/$upstreamVersion/NanaZip_${upstreamVersion}_Binaries.zip"

$runtimeWhitelist = @(
    'K7Base.dll',
    'K7User.dll',
    'NanaZip.Codecs.dll',
    'NanaZip.Core.Console.sfx',
    'NanaZip.Core.dll',
    'NanaZip.Core.Windows.sfx',
    'NanaZip.Universal.Console.exe',
    'NanaZip.ZS.Codecs.dll'
)

if ($ArchivePath -and $Download) { throw 'Choose either -ArchivePath or -Download.' }
if (-not $ArchivePath -and -not $Download) { throw 'Supply -ArchivePath for an existing ZIP, or explicitly request -Download.' }
$stageName = "Preparation $(Get-Date -Format 'yyyyMMdd HHmmss') $([guid]::NewGuid().ToString('N'))"
$preparationRoot = Join-Path 'Output' 'Builds'
$stageDir = Join-Path $preparationRoot $stageName
$extractDir = Join-Path $stageDir 'Extracted'
$upstreamDir = Join-Path $projectRoot 'Output\UpstreamPackage'
New-Item -ItemType Directory -Path $extractDir -Force | Out-Null
New-Item -ItemType Directory -Path $upstreamDir -Force | Out-Null

$resolvedArchive = $null
if ($ArchivePath) {
    if (-not (Test-Path -LiteralPath $ArchivePath)) {
        throw "Specified archive not found: $ArchivePath"
    }
    $resolvedArchive = Resolve-Path -LiteralPath $ArchivePath | Select-Object -ExpandProperty Path
} elseif ($Download) {
    $archiveFile = Join-Path $stageDir "NanaZip_$upstreamVersion`_Binaries.zip"
    Write-Host "Downloading runtime binaries from $downloadUrl ..." -ForegroundColor Cyan
    Invoke-WebRequest -Uri $downloadUrl -OutFile $archiveFile -UseBasicParsing
    $resolvedArchive = $archiveFile
} else {
    throw @"
No runtime input provided.

Use one of:
  -ArchivePath <path>    Use a locally available NanaZip binaries zip.
  -Download              Download the pinned upstream binaries from GitHub.

Expected upstream version: $upstreamVersion
"@
}

Write-Host "Extracting runtime archive to $extractDir ..." -ForegroundColor Cyan
Expand-Archive -LiteralPath $resolvedArchive -DestinationPath $extractDir -Force

$x64Core = @(Get-ChildItem -LiteralPath $extractDir -Recurse -File -Filter 'NanaZip.Core.dll' |
    Where-Object { $_.DirectoryName -match '(?i)[\\/]x64([\\/]|$)' })
if ($x64Core.Count -ne 1) { throw 'Archive must contain exactly one x64 NanaZip runtime directory.' }
$x64Runtime = $x64Core[0].Directory

$missing = @()
foreach ($file in $runtimeWhitelist) {
    $src = Join-Path $x64Runtime.FullName $file
    if (-not (Test-Path -LiteralPath $src)) {
        $missing += $file
        continue
    }
}
if ($missing.Count -gt 0) {
    throw "Required runtime files missing from upstream x64 runtime: $($missing -join ', ')"
}

$licenseSource = Get-ChildItem -Path $extractDir -Recurse -File -Filter 'License.md' | Select-Object -First 1
if (-not $licenseSource) { throw 'Upstream license is missing from the runtime archive.' }
foreach ($file in $runtimeWhitelist) {
    Copy-Item -LiteralPath (Join-Path $x64Runtime.FullName $file) -Destination $upstreamDir -Force
}
Copy-Item -LiteralPath $licenseSource.FullName -Destination $upstreamDir -Force

Write-Host "Runtime preparation complete. Staged at:" -ForegroundColor Green
Write-Host $stageDir -ForegroundColor Green
Write-Host "Upstream runtime package directory:" -ForegroundColor Green
Write-Host $upstreamDir -ForegroundColor Green
# **************** NanaZip Modification End ****************
