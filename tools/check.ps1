param([string]$Target='gr',[string[]]$Params=@())
. "$PSScriptRoot\vs.ps1"
if($Target -notin @('gr','shoot','hamilton','ring','deep')){. "$PSScriptRoot\shaders.ps1"}
if(-not (Test-Path -LiteralPath 'qa')){$null=New-Item qa -ItemType Directory}
Invoke-LightconeTool cl.exe ($cc+@("/Foout\$Target.obj","/Feout\$Target.exe","tests\$Target.cpp"))
Invoke-LightconeTool ".\out\$Target.exe" $Params
