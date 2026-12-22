$ErrorActionPreference = 'Stop'
$ProgressPreference = 'SilentlyContinue'
$root = (Resolve-Path -LiteralPath (Split-Path -Parent $PSScriptRoot)).Path
Set-Location -LiteralPath $root
if (-not (Get-Command cl.exe -ErrorAction SilentlyContinue)) {
    $locator = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
    $vs = & $locator -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
    if (-not $vs) { throw 'Microsoft C++ build tools are required.' }
    Import-Module (Join-Path $vs 'Common7\Tools\Microsoft.VisualStudio.DevShell.dll')
    Enter-VsDevShell -VsInstallPath $vs -SkipAutomaticLocation -DevCmdArguments '-arch=x64 -host_arch=x64 -no_logo' | Out-Null
}
if (-not (Test-Path -LiteralPath out)) { $null=New-Item out -ItemType Directory }
$cc = @('/nologo','/std:c++20','/O2','/MT','/EHsc','/permissive-','/W4','/utf-8','/DUNICODE','/D_UNICODE','/DNOMINMAX','/DWIN32_LEAN_AND_MEAN','/DNDEBUG','/Isrc','/Iout')
function Invoke-LightconeTool([string]$exe,[string[]]$cmdargs) {
    & $exe @cmdargs
    if ($LASTEXITCODE -ne 0) {throw "$exe returned $LASTEXITCODE"}
}
