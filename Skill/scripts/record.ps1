[CmdletBinding()]
param(
    [string] $Region,
    [int] $Duration = 0,
    [string] $Output,
    [ValidateSet('mp4', 'gif')] [string] $Format = 'mp4',
    [int] $Delay = 0,
    [switch] $Silent,
    [switch] $Speaker,
    [switch] $Mic,
    [switch] $Help,
    [string] $ExePath
)

$exe = $ExePath
if ([string]::IsNullOrEmpty($exe)) {
    $exe = Join-Path $PSScriptRoot '..\assets\ScreenRecorder.exe'
}
if (-not (Test-Path -LiteralPath $exe -PathType Leaf)) {
    throw "ScreenRecorder.exe not found: $exe"
}

if ($Help) {
    & $exe --help
    exit $LASTEXITCODE
}

if ([string]::IsNullOrEmpty($Region) -or $Duration -le 0 -or [string]::IsNullOrEmpty($Output)) {
    Write-Error '-Region, -Duration and -Output are required.'
    exit 1
}

$cliArgs = @(
    "--region=$Region"
    "--duration=$Duration"
    "--output=$Output"
    "--format=$Format"
)
if ($Delay -gt 0) { $cliArgs += "--delay=$Delay" }
if ($Silent) { $cliArgs += '--silent' }
if ($Speaker) { $cliArgs += '--speaker' }
if ($Mic) { $cliArgs += '--mic' }

& $exe @cliArgs
$code = $LASTEXITCODE

if ($code -eq 0 -and $Silent) {
    $full = [System.IO.Path]::GetFullPath($Output)
    if (-not (Test-Path -LiteralPath $full -PathType Leaf)) {
        Write-Error "Recording returned success but output is missing: $full"
        exit 4
    }
}
exit $code
