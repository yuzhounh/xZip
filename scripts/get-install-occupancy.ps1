# **************** NanaZip Modification Start ****************
param(
    [Parameter(Mandatory)][string]$InstallRoot,
    [switch]$CheckOnly
)
$prefix = [IO.Path]::GetFullPath($InstallRoot).TrimEnd('\') + '\'
$session = (Get-Process -Id $PID -ErrorAction Stop).SessionId
$occupied = $false
foreach ($process in Get-Process -Name xZip,NanaZip.Universal.Windows,NanaZip.Universal.Console,explorer,dllhost -ErrorAction SilentlyContinue) {
    if ($process.SessionId -ne $session) { continue }
    $file = $process.Path
    if (-not $file -or -not $file.StartsWith($prefix, [StringComparison]::OrdinalIgnoreCase)) {
        try {
            $file = ($process.Modules | Where-Object {
                $_.FileName.StartsWith($prefix, [StringComparison]::OrdinalIgnoreCase)
            } | Select-Object -First 1).FileName
        } catch [System.ComponentModel.Win32Exception] {
            $file = $null
        }
    }
    if ($file) {
        $occupied = $true
        if (!$CheckOnly) { '{0} (PID {1}) uses {2}' -f $process.ProcessName, $process.Id, $file }
    }
}
if ($CheckOnly) {
    if ($occupied) { exit 10 }
    exit 0
}
# **************** NanaZip Modification End ****************
