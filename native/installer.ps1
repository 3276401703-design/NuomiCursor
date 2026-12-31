$ErrorActionPreference='Stop'
Set-Location $PSScriptRoot
& .\package.cmd
if($LASTEXITCODE){throw 'Could not build Nuomi.exe'}
$tools=New-Item -ItemType Directory -Force -Path 'build/installer'
$archive=Join-Path $tools.FullName 'nsis.zip'
$nsis=Join-Path $tools.FullName 'nsis'
$bootstrap=Join-Path $tools.FullName 'MicrosoftEdgeWebview2Setup.exe'
if(!(Test-Path $archive)){
 Invoke-WebRequest -UseBasicParsing 'https://api.nuget.org/v3-flatcontainer/nsis-tool/3.13.0/nsis-tool.3.13.0.nupkg' -OutFile $archive
}
$sha=[Security.Cryptography.SHA256]::Create()
try{$hash=[BitConverter]::ToString($sha.ComputeHash([IO.File]::ReadAllBytes($archive))).Replace('-','')}finally{$sha.Dispose()}
if($hash -ne '11B9880836E6D25389A63D2D3F547FD8638C094E5BED4B7AE436E252F8511E3C'){throw 'Unexpected NSIS package'}
Expand-Archive -LiteralPath $archive -DestinationPath $nsis -Force
if(!(Test-Path $bootstrap)){
 Invoke-WebRequest -UseBasicParsing 'https://go.microsoft.com/fwlink/p/?LinkId=2124703' -OutFile $bootstrap
}
$signature=Get-AuthenticodeSignature $bootstrap
if($signature.Status -ne 'Valid' -or $signature.SignerCertificate.Subject -notmatch '^CN=Microsoft Corporation,'){throw 'Invalid WebView2 bootstrapper signature'}
& "$nsis\tools\makensis.exe" /INPUTCHARSET UTF8 /V2 installer.nsi
if($LASTEXITCODE){throw 'Could not build Nuomi-Setup-x64.exe'}
