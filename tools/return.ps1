param([int]$Width=3840,[int]$Fps=60,[int]$Samples=8,[string]$Destination='qa\letter\Return-Signal.mp4',[switch]$Proof)
. "$PSScriptRoot\vs.ps1"
. "$PSScriptRoot\shaders.ps1"
$null=New-Item -ItemType Directory -Force -Path 'qa\letter'
Invoke-LightconeTool cl.exe ($cc+@('/Foout\signal.obj','/Feout\signal.exe','tests\signal.cpp'))
Invoke-LightconeTool '.\out\signal.exe' @()
Invoke-LightconeTool cl.exe ($cc+@('/Foout\return.obj','/Feout\return.exe','tools\return.cpp'))
if($Proof){
    Invoke-LightconeTool '.\out\return.exe' @('proof','960','60','4')
}else{
    Invoke-LightconeTool python @('tools\cinema.py',$Destination,'--letter','--w',"$Width",'--fps',"$Fps",'--spp',"$Samples")
    Invoke-LightconeTool python @('tests\reel.py',$Destination,"$Fps",'--letter')
    Invoke-LightconeTool python @('tests\sync.py',$Destination,'--letter')
}
