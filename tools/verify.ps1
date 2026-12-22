param([switch]$Extended,[switch]$Movie,[switch]$Measure,[switch]$KeepBuild)
$ErrorActionPreference = 'Stop'
. "$PSScriptRoot\vs.ps1"
$reports=Join-Path $root 'qa\reports'
$null=New-Item -ItemType Directory -Force -Path $reports
if(-not $KeepBuild -or -not (Test-Path -LiteralPath out\Lightcone.exe)){
    & "$PSScriptRoot\build.ps1" -Verify -RebuildShaders
    Copy-Item -LiteralPath qa\app-check.txt -Destination (Join-Path $reports 'window.txt')
}
. "$PSScriptRoot\shaders.ps1"
function Test-LightconeBinary([string]$name,[string[]]$options=@()){
    $file=Join-Path $root "out\$name.exe"
    Invoke-LightconeTool cl.exe ($cc+@("/Foout\$name.obj","/Fe$file","tests\$name.cpp"))
    $result=& $file @options
    $code=$LASTEXITCODE
    [IO.File]::WriteAllLines((Join-Path $reports "$name.txt"),[string[]]$result,[Text.UTF8Encoding]::new($false))
    Write-Output ($result | Select-Object -Last 2)
    if ($code -ne 0) {Write-Output $result;throw "Failed $name with code $code"}
}
foreach($program in 'gr','shoot','hamilton','cross','time','ring','plate','fall','signal','audio','native'){
    Test-LightconeBinary $program
}
if($Extended){
    Test-LightconeBinary 'deep'
    $value=& python tests\deep.py
    $code=$LASTEXITCODE
    [IO.File]::WriteAllLines((Join-Path $reports 'independent.txt'),[string[]]$value,[Text.UTF8Encoding]::new($false))
    Write-Output ($value|Select-Object -Last 3)
    if($code -ne 0){throw "Install mpmath for tests/deep.py. Reference check failed."}
}
if($Extended -and $Movie){
    foreach($name in 'streams','sync'){
        $value=& python "tests\$name.py"
        $code=$LASTEXITCODE
        [IO.File]::WriteAllLines((Join-Path $reports "$name.txt"),[string[]]$value,[Text.UTF8Encoding]::new($false))
        Write-Output ($value|Select-Object -Last 3)
        if($code -ne 0){throw "Media validation failed. Check numpy, FFmpeg and system codecs."}
    }
}
if($Movie){
    Build-LightconeShader 'trefoil.hlsl' drawKnot
    Invoke-LightconeTool cl.exe ($cc+@('/Foout\trefoil.obj','/Feout\trefoil.exe','tools\trefoil.cpp'))
    $run=Get-Date -Format 'yyyyMMdd-HHmmss-fff'
    $clip="qa\trefoil-$run.mp4"
    Invoke-LightconeTool '.\out\trefoil.exe' @($clip)
    Test-LightconeBinary 'video' @($clip)
    Test-LightconeBinary 'encode' @("qa\test-1080-$run.mp4",'1','0')
    $value=& '.\out\encode.exe' "qa\test-2160-$run.mp4" '2' '1'
    $code=$LASTEXITCODE
    [IO.File]::WriteAllLines((Join-Path $reports 'encode4k.txt'),[string[]]$value,[Text.UTF8Encoding]::new($false))
    Write-Output $value
    if ($code -ne 0) {throw 'Native 4K encoding failed'}
}
if($Measure){Test-LightconeBinary 'perf' @('7')}
Write-Output 'VERIFY_OK'

