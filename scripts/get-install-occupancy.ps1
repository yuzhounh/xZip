# **************** NanaZip Modification Start ****************
param([Parameter(Mandatory)][string]$InstallRoot)
$prefix = [IO.Path]::GetFullPath($InstallRoot).TrimEnd('\') + '\'
$session = (Get-Process -Id $PID).SessionId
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
    if ($file) { '{0} (PID {1}) uses {2}' -f $process.ProcessName, $process.Id, $file }
}
# **************** NanaZip Modification End ****************
