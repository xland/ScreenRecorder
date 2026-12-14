param([string] $ExePath)

$exe = $ExePath
if ([string]::IsNullOrEmpty($exe)) {
    $exe = Join-Path $PSScriptRoot '..\assets\ScreenRecorder.exe'
}
if (-not (Test-Path -LiteralPath $exe -PathType Leaf)) {
    throw "ScreenRecorder.exe not found: $exe"
}

# GUI mode: no arguments means the user picks the region, format and output interactively.
Start-Process -FilePath $exe
exit 0
