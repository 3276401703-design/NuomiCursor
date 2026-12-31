$ErrorActionPreference = 'Stop'
Set-Location $PSScriptRoot
if((Test-Path ./build/native/include/WebView2.h) -and (Test-Path ./build/native/x64/WebView2LoaderStatic.lib)){exit 0}
$zip = Join-Path $env:TEMP ("NuomiSdk-"+[guid]::NewGuid().ToString('N')+'.zip')
try{
 $version='1.0.3537.50'
 Invoke-WebRequest -UseBasicParsing -Uri "https://api.nuget.org/v3-flatcontainer/microsoft.web.webview2/$version/microsoft.web.webview2.$version.nupkg" -OutFile $zip
 $sha=[Security.Cryptography.SHA256]::Create()
 try{$actual=[BitConverter]::ToString($sha.ComputeHash([IO.File]::ReadAllBytes($zip))).Replace('-','')}finally{$sha.Dispose()}
 if($actual -ne '5EA526BBD728ADDA0DA4D31219267E96460494A427E4894C4E09D9F320F4B9AA'){throw 'Unexpected WebView2 SDK archive'}
 Add-Type -AssemblyName System.IO.Compression.FileSystem
 $archive=[IO.Compression.ZipFile]::OpenRead($zip)
 try{
  foreach($name in @('build/native/include/WebView2.h','build/native/include/WebView2EnvironmentOptions.h','build/native/x64/WebView2LoaderStatic.lib')){
   $file=Join-Path $PSScriptRoot $name
   [void][IO.Directory]::CreateDirectory([IO.Path]::GetDirectoryName($file))
   [IO.Compression.ZipFileExtensions]::ExtractToFile($archive.GetEntry($name),$file,$true)
  }
 }finally{$archive.Dispose()}
}finally{if(Test-Path -LiteralPath $zip){Remove-Item -LiteralPath $zip}}
