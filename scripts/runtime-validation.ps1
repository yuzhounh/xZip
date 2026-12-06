# **************** NanaZip Modification Start ****************
$xZipRuntimeFiles = @(
    'K7Base.dll',
    'K7User.dll',
    'NanaZip.Codecs.dll',
    'NanaZip.Core.Console.sfx',
    'NanaZip.Core.dll',
    'NanaZip.Core.Windows.sfx',
    'NanaZip.Universal.Console.exe',
    'NanaZip.ZS.Codecs.dll'
)

function Assert-XZipRuntime([string]$Directory, [version]$ExpectedVersion) {
    foreach ($name in $xZipRuntimeFiles) {
        $path = Join-Path $Directory $name
        if (-not (Test-Path -LiteralPath $path -PathType Leaf)) {
            throw "Required xZip runtime file is missing: $path"
        }
        $versionInfo = [Diagnostics.FileVersionInfo]::GetVersionInfo($path)
        $actual = [version]::new($versionInfo.ProductMajorPart, $versionInfo.ProductMinorPart,
            $versionInfo.ProductBuildPart, $versionInfo.ProductPrivatePart)
        if ($actual -ne $ExpectedVersion) {
            throw "xZip runtime version mismatch for $name. Expected $ExpectedVersion, found $actual."
        }

        $stream = [IO.File]::OpenRead($path)
        try {
            $reader = [IO.BinaryReader]::new($stream)
            if ($stream.Length -lt 64 -or $reader.ReadUInt16() -ne 0x5a4d) {
                throw "xZip runtime file is missing a PE header: $path"
            }
            $stream.Position = 60
            $offset = $reader.ReadInt32()
            if ($offset -lt 64 -or $offset -gt $stream.Length - 6) {
                throw "Invalid PE header offset in xZip runtime file: $path"
            }
            $stream.Position = $offset
            if ($reader.ReadUInt32() -ne 0x4550 -or $reader.ReadUInt16() -ne 0x8664) {
                throw "xZip requires an x64 runtime file: $path"
            }
        } finally {
            $stream.Dispose()
        }
    }
}
# **************** NanaZip Modification End ****************
