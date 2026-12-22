param([string]$Destination='qa\wallpapers',[switch]$Proof)
. "$PSScriptRoot\vs.ps1"
. "$PSScriptRoot\shaders.ps1"
$null=New-Item -ItemType Directory -Force -Path 'qa'
Invoke-LightconeTool cl.exe ($cc+@('/Foout\stills.obj','/Feout\stills.exe','tools\stills.cpp'))
if($Proof){Invoke-LightconeTool '.\out\stills.exe' @()}
else{Invoke-LightconeTool '.\out\stills.exe' @($Destination)}
