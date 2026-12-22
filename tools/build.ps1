param([switch]$Verify,[switch]$RebuildShaders)
. "$PSScriptRoot\vs.ps1"
if ($RebuildShaders) {$forceCompile=$true}
. "$PSScriptRoot\shaders.ps1"
$ico=Test-Path -LiteralPath 'data\lightcone.ico'
$rcargs=@('/nologo','/fo','out\lightcone.res')
if($ico) {$rcargs+=@('/d','LC_ICON')}
Invoke-LightconeTool 'rc.exe' ($rcargs+@('src\lightcone.rc'))
$dest=Join-Path $root 'out\Lightcone.exe'
Invoke-LightconeTool 'cl.exe' ($cc+@('/Foout\main.obj',"/Fe$dest",'src\main.cpp','out\lightcone.res','/link','/DELAYLOAD:mfplat.dll','/DELAYLOAD:mfreadwrite.dll','/SUBSYSTEM:WINDOWS','/OPT:REF','/OPT:ICF','/INCREMENTAL:NO','/DYNAMICBASE','/HIGHENTROPYVA','/NXCOMPAT'))
Get-Item -LiteralPath $dest | Select-Object FullName,Length
if ($Verify) {
    $report=Join-Path $root 'qa\app-check.txt'
    if(-not (Test-Path -LiteralPath 'qa')) {$null=New-Item qa -ItemType Directory}
    $test=Start-Process -WindowStyle Hidden -FilePath $dest -ArgumentList @('--selftest',('"{0}"' -f $report)) -Wait -PassThru
    if(Test-Path -LiteralPath $report) {Get-Content -LiteralPath $report -Encoding UTF8}
    if ($test.ExitCode -ne 0 -or -not (Select-String -Pattern 'LIGHTCONE_OK' -LiteralPath $report -Quiet)) {throw 'Self-test failed'}
}
