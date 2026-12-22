$sdk = 'C:\Program Files (x86)\Windows Kits\10\bin'
$fxc = Get-ChildItem -Path "$sdk\*\x64\fxc.exe" -ErrorAction SilentlyContinue | Sort-Object FullName -Descending | Select-Object -First 1 -ExpandProperty FullName
if (-not $fxc) {$fxc='fxc.exe'}
$ErrorActionPreference = 'Stop'
function Build-LightconeShader ($path,$entry,$target='ps_5_0') {
    $out = "out\$entry.h"
    $list = @(Get-Item -LiteralPath "shaders\$path") + @(Get-ChildItem -Path 'shaders\*.hlsli')
    if (-not $forceCompile -and (Test-Path $out) -and (($list | Sort-Object LastWriteTime -Descending | Select-Object -First 1).LastWriteTime -lt (Get-Item $out).LastWriteTime)) {return}
    & $fxc /nologo /O3 /Ges /Qstrip_reflect /Qstrip_debug /T $target /E $entry /Vn "g_$entry" /Fh $out /Fc "out\$entry.asm" "shaders\$path"
    if ($LASTEXITCODE) { throw "Failed to compile $entry" }
}
Build-LightconeShader 'base.hlsli' VS 'vs_5_0'
Build-LightconeShader 'maps.hlsl' diskAtlas
Build-LightconeShader 'maps.hlsl' skyAtlas
Build-LightconeShader 'ray.hlsl' cast
Build-LightconeShader 'post.hlsl' present
Build-LightconeShader 'diagram.hlsl' lab
Build-LightconeShader 'film.hlsli' flatScreen
Build-LightconeShader 'microscope.hlsl' unravel
Build-LightconeShader 'maps.hlsl' pointAtlas
Build-LightconeShader 'fall.hlsl' plunge
