# Compila app e plugin e, con -Installer, crea anche l'installer.
#   powershell -ExecutionPolicy Bypass -File scripts\build.ps1 -Installer
param(
    [string]$Version,                 # predefinita: contenuto del file VERSION
    [string]$BuildDir,                # predefinita: .\build
    [string]$JuceDir,                 # copia locale di JUCE 8.0.4 (altrimenti viene scaricata)
    [string]$ThirdPartyDir,           # dove tenere l'SDK WebView2 (predefinita: third_party nella radice; utile se il percorso del progetto e' molto lungo)
    [switch]$Installer
)
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
if (-not $Version)  { $Version = (Get-Content (Join-Path $root 'VERSION') -TotalCount 1).Trim() }
if (-not $BuildDir) { $BuildDir = Join-Path $root 'build' }

if (-not $ThirdPartyDir) { $ThirdPartyDir = Join-Path $root 'third_party' }
& (Join-Path $PSScriptRoot 'get-webview2.ps1') -Dir $ThirdPartyDir
if ($LASTEXITCODE) { throw 'SDK WebView2 non disponibile' }

# CMake: quello nel PATH, altrimenti quello fornito con Visual Studio
$cmake = (Get-Command cmake -ErrorAction SilentlyContinue).Source
if (-not $cmake) {
    $vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
    if (Test-Path $vswhere) {
        $cmake = & $vswhere -latest -products * -find 'Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe' | Select-Object -First 1
    }
}
if (-not $cmake) { throw 'CMake non trovato: installa Visual Studio con il carico di lavoro C++.' }

$configure = @('-S', $root, '-B', $BuildDir, '-A', 'x64', "-DAD_VERSION=$Version", "-DJUCE_WEBVIEW2_PACKAGE_LOCATION=$ThirdPartyDir")
if ($JuceDir) { $configure += "-DFETCHCONTENT_SOURCE_DIR_JUCE=$JuceDir" }
& $cmake @configure
if ($LASTEXITCODE) { throw 'Configurazione CMake non riuscita' }

& $cmake --build $BuildDir --config Release --target ADApp ADPlugin_VST3 ADCaptureTest --parallel
if ($LASTEXITCODE) { throw 'Compilazione non riuscita' }

# Test della cattura audio: se fallisce non si distribuisce nulla
& (Join-Path $BuildDir 'ADCaptureTest_artefacts\Release\ADCaptureTest.exe')
if ($LASTEXITCODE) { throw 'Test della cattura non superato' }

# Cartella con i soli file da distribuire
$stage = Join-Path $BuildDir 'stage'
if (Test-Path $stage) { Remove-Item $stage -Recurse -Force }
New-Item -ItemType Directory -Force (Join-Path $stage 'app'), (Join-Path $stage 'vst3') | Out-Null
Copy-Item (Join-Path $BuildDir 'ADApp_artefacts\Release\Audio Diagnostica.exe') (Join-Path $stage 'app')
Copy-Item (Join-Path $BuildDir 'ADPlugin_artefacts\Release\VST3\Audio Diagnostica.vst3') (Join-Path $stage 'vst3') -Recurse
Write-Host "File pronti in $stage"

if ($Installer) {
    $iscc = @("$env:LOCALAPPDATA\Programs\Inno Setup 6\ISCC.exe", "${env:ProgramFiles(x86)}\Inno Setup 6\ISCC.exe", "$env:ProgramFiles\Inno Setup 6\ISCC.exe") | Where-Object { Test-Path $_ } | Select-Object -First 1
    if (-not $iscc) { $iscc = (Get-Command iscc -ErrorAction SilentlyContinue).Source }
    if (-not $iscc) { throw 'Inno Setup 6 non trovato: winget install JRSoftware.InnoSetup' }
    $out = Join-Path $BuildDir 'installer'
    & $iscc "/DAppVersion=$Version" "/DStageDir=$stage" "/O$out" (Join-Path $root 'installer\AudioDiagnostica.iss')
    if ($LASTEXITCODE) { throw 'Creazione dell''installer non riuscita' }
    Write-Host "Installer: $(Join-Path $out 'AudioDiagnostica-Setup.exe')"
}
