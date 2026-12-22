# Regenerate the original vector mark stored in the Windows executable.
$ErrorActionPreference='Stop'
Set-Location -LiteralPath (Split-Path -Parent $PSScriptRoot)
Add-Type -AssemblyName System.Drawing
function New-LightconeBadge([int]$n) {
    $big = [Drawing.Bitmap]::new(1024,1024)
    $g=[Drawing.Graphics]::FromImage($big)
    $g.SmoothingMode='AntiAlias'
    $g.ScaleTransform(4,4)
    $shape=[Drawing.Drawing2D.GraphicsPath]::new()
    $shape.AddArc(5,5,106,106,180,90)
    $shape.AddArc(145,5,106,106,270,90)
    $shape.AddArc(145,145,106,106,0,90)
    $shape.AddArc(5,145,106,106,90,90)
    $shape.CloseFigure()
    $tile=[Drawing.Drawing2D.LinearGradientBrush]::new([Drawing.Rectangle]::new(5,5,246,246),[Drawing.Color]::FromArgb(36,52,74),[Drawing.Color]::FromArgb(3,6,11),75)
    $g.FillPath($tile,$shape)
    $rim=[Drawing.Pen]::new([Drawing.Color]::FromArgb(95,155,176,202),2.5)
    $g.DrawPath($rim,$shape)
    $g.TranslateTransform(128,128)
    $g.RotateTransform(-24)
    $sw=if($n -le 24){14.0}else{9.5}
    function Paint-LightconeArc([Drawing.Color]$color,[float]$width,[float]$rx,[float]$ry,[float]$a,[float]$b){
        $p=[Drawing.Pen]::new($color,$width)
        $p.StartCap='Round';$p.EndCap='Round'
        $g.DrawArc($p,-$rx,-$ry,2*$rx,2*$ry,$a,$b)
        $p.Dispose()
    }
    $gold=[Drawing.Color]::FromArgb(255,194,107)
    $cream=[Drawing.Color]::FromArgb(255,243,217)
    $pale=[Drawing.Color]::FromArgb(177,222,242)
    $g.FillEllipse([Drawing.Brushes]::Black,-73,-73,146,146)
    Paint-LightconeArc ([Drawing.Color]::FromArgb(31,251,168,106)) 34 72 72 183 158
    Paint-LightconeArc ([Drawing.Color]::FromArgb(37,255,197,128)) 23 72 72 192 152
    Paint-LightconeArc $cream $sw 72 72 172 183
    Paint-LightconeArc $pale ($sw*.75) 72 72 33 112
    Paint-LightconeArc ([Drawing.Color]::FromArgb(39,247,164,97)) 23 111 28 -40 266
    Paint-LightconeArc $gold ($sw*1.16) 111 28 -40 266
    Paint-LightconeArc $cream ($sw*.45) 111 28 -34 149
    $point=[Drawing.SolidBrush]::new($gold)
    $g.FillEllipse($point,-12,-12,24,24)
    $g.FillEllipse($point,-85,-27,16,16)
    if($n -ge 64){$g.FillEllipse([Drawing.Brushes]::White,-6,-6,12,12)}
    $g.Dispose()
    $small=[Drawing.Bitmap]::new($n,$n)
    $s=[Drawing.Graphics]::FromImage($small)
    $s.InterpolationMode='HighQualityBicubic'
    $s.PixelOffsetMode='HighQuality'
    $s.DrawImage($big,[Drawing.Rectangle]::new(0,0,$n,$n))
    $s.Dispose()
    $bytes=[IO.MemoryStream]::new()
    $small.Save($bytes,[Drawing.Imaging.ImageFormat]::Png)
    $buf=$bytes.ToArray()
    foreach($obj in @($big,$small,$tile,$shape,$rim,$point,$bytes)){$obj.Dispose()}
    return ,$buf
}
$sizes=16,20,24,32,40,48,64,96,128,256
$data=@{}
foreach($n in $sizes){$data[$n]=New-LightconeBadge $n}
$file=[IO.BinaryWriter]::new([IO.MemoryStream]::new())
$file.Write([uint16]0)
$file.Write([uint16]1)
$file.Write([uint16]$sizes.Count)
$offset=6+16*$sizes.Count
foreach($n in $sizes){
    $file.Write([byte]($n%256))
    $file.Write([byte]($n%256))
    $file.Write([uint16]0)
    $file.Write([uint16]1)
    $file.Write([uint16]32)
    $file.Write([int]$data[$n].Length)
    $file.Write([int]$offset)
    $offset+=$data[$n].Length
}
foreach($n in $sizes){$file.Write([byte[]]$data[$n])}
$file.Flush()
[IO.File]::WriteAllBytes((Join-Path $PWD 'data\lightcone.ico'),$file.BaseStream.ToArray())
if(Test-Path -LiteralPath qa){[IO.File]::WriteAllBytes((Join-Path $PWD 'qa\icon.png'),$data[256])}
$file.Dispose()

