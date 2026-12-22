param([string]$Destination='release')
$ErrorActionPreference='Stop'
$base=(Resolve-Path -LiteralPath (Split-Path -Parent $PSScriptRoot)).Path
Push-Location -LiteralPath $base
try {
    Add-Type -AssemblyName System.IO.Compression.FileSystem
    $station=Join-Path $base ('qa\package-'+(Get-Date -Format 'yyyyMMdd-HHmmssfff'))
    $bin=Join-Path $station 'Lightcone'
    $src=Join-Path $station 'Lightcone-Source'
    if(-not (Test-Path -LiteralPath $Destination)){$null=New-Item -ItemType Directory -Path $Destination}
    $target=(Resolve-Path -LiteralPath $Destination).Path
    $windowsZip=Join-Path $target 'Lightcone-Windows-x64.zip'
    $sourceZip=Join-Path $target 'Lightcone-Source.zip'
    foreach($zip in @($windowsZip,$sourceZip)){
        if(Test-Path -LiteralPath $zip){throw "Already exists: $zip. Use -Destination to choose a new output folder."}
    }
    $null=New-Item -ItemType Directory -Path $bin,$src
    function Copy-LightconeFile([string]$item,[string]$folder,[string]$name){
        $path=Join-Path $folder $name
        $null=New-Item -ItemType Directory -Force -Path (Split-Path -Parent $path)
        if(-not (Test-Path -LiteralPath $item -PathType Leaf)){throw "File missing: $item"}
        Copy-Item -LiteralPath $item -Destination $path -ErrorAction Stop
    }
    Copy-LightconeFile 'out\Lightcone.exe' $bin 'Lightcone.exe'
    Copy-LightconeFile 'qa\film\Trefoil.mp4' $bin 'Trefoil.mp4'
    Copy-LightconeFile 'output\pdf\Lightcone-Guide.pdf' $bin '观测手册.pdf'
    foreach($root in @($bin,$src)){
        Copy-LightconeFile '开始体验.txt' $root '开始体验.txt'
        foreach($dir in @('docs','docs\results')){
            foreach($entry in Get-ChildItem -File -LiteralPath $dir){
                if($entry.Extension -in @('.md','.txt')){
                    Copy-LightconeFile $entry.FullName $root (Join-Path $dir $entry.Name)
                }
            }
        }
    }
    foreach($name in @('README.md','.gitignore','data\sky.lc','data\letter.pcm','data\lightcone.ico')){
        Copy-LightconeFile $name $src $name
    }
    foreach($dir in @('src','shaders','tools','tests')){
        foreach($entry in Get-ChildItem -File -LiteralPath $dir){
            if($entry.Extension -in @('.cpp','.hpp','.hlsl','.hlsli','.rc','.ps1','.py')){
                Copy-LightconeFile $entry.FullName $src (Join-Path $dir $entry.Name)
            }
        }
    }
    $level=[IO.Compression.CompressionLevel]::Optimal
    [IO.Compression.ZipFile]::CreateFromDirectory($bin,$windowsZip,$level,$true,[Text.Encoding]::UTF8)
    [IO.Compression.ZipFile]::CreateFromDirectory($src,$sourceZip,$level,$true,[Text.Encoding]::UTF8)
    foreach($zip in @($windowsZip,$sourceZip)){
        $z=[IO.Compression.ZipFile]::OpenRead($zip)
        try { Write-Output ("{0}  {1} files  {2} bytes" -f $zip,$z.Entries.Count,(Get-Item -LiteralPath $zip).Length) }
        finally { $z.Dispose() }
    }
    Write-Output "STAGED $station"
    Write-Output 'PACKAGE_OK'
} finally { Pop-Location }

