param([string]$PythonExe='python',[string]$FfmpegExe='',[switch]$Reuse)
. "$PSScriptRoot\vs.ps1"
$null=New-Item -ItemType Directory -Force -Path 'tmp\pdfs','output\pdf'
if(-not $Reuse){
    if(-not $FfmpegExe){
        $FfmpegExe=(Get-ChildItem 'qa\deps\imageio_ffmpeg\binaries\ffmpeg*.exe' -ErrorAction SilentlyContinue | Select-Object -First 1 -ExpandProperty FullName)
        if(-not $FfmpegExe){$FfmpegExe='ffmpeg.exe'}
    }
    . "$PSScriptRoot\shaders.ps1"
    if(-not (Test-Path qa\stills\01_Periastron.png)){& "$PSScriptRoot\stills.ps1" -Proof}
    if(-not (Test-Path qa\letter\view0382.png)){& "$PSScriptRoot\return.ps1" -Proof}
    if(-not (Test-Path qa\film\Trefoil.mp4)){
        $null=New-Item -ItemType Directory -Force -Path 'qa\film'
        Build-LightconeShader 'trefoil.hlsl' drawKnot
        Invoke-LightconeTool cl.exe ($cc+@('/Foout\trefoil.obj','/Feout\trefoil.exe','tools\trefoil.cpp'))
        Invoke-LightconeTool '.\out\trefoil.exe' @('qa\film\Trefoil.mp4')
    }
    Invoke-LightconeTool cl.exe ($cc+@('/DDESK_COMPLETE','/Foout\panels.obj','/Feout\panels.exe','tests\panels.cpp'))
    Invoke-LightconeTool '.\out\panels.exe' @()
    Invoke-LightconeTool cl.exe ($cc+@('/Foout\video.obj','/Feout\video.exe','tests\video.cpp'))
    Copy-Item -LiteralPath 'qa\film\Trefoil.mp4' -Destination 'tmp\pdfs\Studio-Knot.mp4'
    Invoke-LightconeTool '.\out\video.exe' @('tmp\pdfs\Studio-Knot.mp4')
    foreach($name in '01_Periastron','03_Retrograde','04_Recurrence','05_Echo','07_Sky','08_Crescent','06_Spectrum','02_Vortex'){
        $inputFile="qa\stills\$name.png"
        if(Test-Path "release\Wallpapers\$name.png"){$inputFile="release\Wallpapers\$name.png"}
        Invoke-LightconeTool $FfmpegExe @('-nostdin','-hide_banner','-loglevel','error','-i',$inputFile,'-vf','scale=1920:1080:flags=lanczos','-pix_fmt','yuvj444p','-q:v','2','-frames:v','1','-y',"tmp\pdfs\$name.jpg")
    }
    foreach($name in 'obs','pair','echo','lens','Studio-Knot-video','ring3','horizon','double','letter','replay','time','studio','controls','letter/view0382','letter/view0021','letter/view0276'){
        $short=Split-Path -Leaf $name
        Invoke-LightconeTool $FfmpegExe @('-nostdin','-hide_banner','-loglevel','error','-i',"qa\$name.png",'-pix_fmt','yuvj444p','-q:v','2','-frames:v','1','-y',"tmp\pdfs\$short.jpg")
    }
}
if(Test-Path 'tools\book.py'){Invoke-LightconeTool $PythonExe @('tools\book.py')}
