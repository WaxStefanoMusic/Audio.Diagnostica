# Scarica l'SDK WebView2 di Microsoft da NuGet nella cartella third_party.
# JUCE lo cerca li' tramite JUCE_WEBVIEW2_PACKAGE_LOCATION (vedi CMakeLists.txt).
param([string]$Version = '1.0.1901.177', [string]$Dir)
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
if (-not $Dir) { $Dir = Join-Path $root 'third_party' }
$dest = Join-Path $Dir "Microsoft.Web.WebView2.$Version"
if (Test-Path (Join-Path $dest 'build\native\include\WebView2.h')) { Write-Host "SDK WebView2 $Version gia' presente"; exit 0 }
New-Item -ItemType Directory -Force (Split-Path -Parent $dest) | Out-Null
$zip = Join-Path ([IO.Path]::GetTempPath()) "Microsoft.Web.WebView2.$Version.zip"
Write-Host "Scarico l'SDK WebView2 $Version da nuget.org..."
[Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12
Invoke-WebRequest -UseBasicParsing "https://www.nuget.org/api/v2/package/Microsoft.Web.WebView2/$Version" -OutFile $zip
Expand-Archive -Path $zip -DestinationPath $dest -Force
Remove-Item $zip -Force
if (-not (Test-Path (Join-Path $dest 'build\native\include\WebView2.h'))) { throw "Pacchetto WebView2 non valido" }
Write-Host "SDK WebView2 pronto in $dest"
