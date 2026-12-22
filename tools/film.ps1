param([int]$Width=2560,[int]$Fps=60,[int]$Samples=6,[string]$Destination='qa\film\Lightcone.mp4',[switch]$Proof)
. "$PSScriptRoot\vs.ps1"
. "$PSScriptRoot\shaders.ps1"
$null=New-Item -ItemType Directory -Force -Path 'qa\film'
Build-LightconeShader 'trefoil.hlsl' drawKnot
Invoke-LightconeTool cl.exe ($cc+@('/Foout\trefoil.obj','/Feout\trefoil.exe','tools\trefoil.cpp'))
if(-not (Test-Path -LiteralPath qa\film\Trefoil.mp4)){
    Invoke-LightconeTool '.\out\trefoil.exe' @('qa\film\Trefoil.mp4')
}
Invoke-LightconeTool cl.exe ($cc+@('/Foout\director.obj','/Feout\director.exe','tools\director.cpp'))
if($Proof){
    Invoke-LightconeTool '.\out\director.exe' @('proof','864','60','4')
}else{
    Invoke-LightconeTool python @('tools\score.py')
    Invoke-LightconeTool python @('tools\cinema.py',$Destination,'--w',"$Width",'--fps',"$Fps",'--spp',"$Samples")
    Invoke-LightconeTool python @('tests\reel.py',$Destination,"$Fps")
}

