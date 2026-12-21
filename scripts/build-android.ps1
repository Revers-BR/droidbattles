<#
.SYNOPSIS
  Builds DroidBattles for Android on Windows (Qt 5.12 + NDK r19c + Gradle).

.DESCRIPTION
  Steps: check SDK/NDK/JDK -> install Qt (aqtinstall, only qtbase) if missing
         -> qmake -> make -> make install -> androiddeployqt (APK)
         -> optionally adb install / launch.

.EXAMPLE
  .\scripts\build-android.ps1                 # debug APK, arm64-v8a
  .\scripts\build-android.ps1 -Install -Run   # build, install on the connected device and start it
  .\scripts\build-android.ps1 -Clean          # wipe the build folder first
#>
[CmdletBinding()]
param(
    [ValidateSet('Debug', 'Release')] [string] $BuildType = 'Debug',
    [ValidateSet('arm64-v8a', 'armeabi-v7a', 'x86')] [string] $Abi = 'arm64-v8a',
    [string] $QtVersion = '5.12.12',
    [string] $QtRoot = 'C:\Qt',
    [string] $AndroidPlatform = 'android-28',
    [string] $NdkVersion = '19.2.5345600',   # Qt 5.12 only supports NDK r19-r21
    [switch] $Clean,
    [switch] $Install,
    [switch] $Run
)

$ErrorActionPreference = 'Stop'
$PackageName = 'org.droidbattles.android'
$Activity = 'org.qtproject.qt5.android.bindings.QtActivity'

function Step($msg) { Write-Host "`n==> $msg" -ForegroundColor Cyan }
function Fail($msg) { Write-Host "ERROR: $msg" -ForegroundColor Red; exit 1 }
function Run-Native {
    # Runs a native command and stops the script if it fails
    param([string] $Exe, [string[]] $Arguments)
    & $Exe @Arguments
    if ($LASTEXITCODE -ne 0) { Fail "'$([IO.Path]::GetFileName($Exe))' failed with exit code $LASTEXITCODE" }
}

$Root = Split-Path $PSScriptRoot -Parent
$ToolsDir = Join-Path $Root '.build-tools'
$QtArch = @{ 'arm64-v8a' = 'android_arm64_v8a'; 'armeabi-v7a' = 'android_armv7'; 'x86' = 'android_x86' }[$Abi]

# ---------------------------------------------------------------- Android SDK
Step 'Android SDK'
$Sdk = @($env:ANDROID_SDK_ROOT, $env:ANDROID_HOME, "$env:LOCALAPPDATA\Android\Sdk") |
    Where-Object { $_ -and (Test-Path $_) } | Select-Object -First 1
if (-not $Sdk) { Fail 'Android SDK not found. Set ANDROID_SDK_ROOT.' }
Write-Host "SDK: $Sdk"

# ------------------------------------------------------------------------ JDK
Step 'JDK'
$JavaHome = $env:JAVA_HOME
if (-not $JavaHome -or -not (Test-Path "$JavaHome\bin\java.exe")) {
    $java = Get-Command java -ErrorAction SilentlyContinue
    if (-not $java) { Fail 'JDK not found. Install JDK 11-17 or set JAVA_HOME.' }
    $JavaHome = Split-Path (Split-Path $java.Source -Parent) -Parent
}
# A trailing backslash would escape the closing quote when passed to native programs
$JavaHome = $JavaHome.TrimEnd('\')
Write-Host "JDK: $JavaHome"

$sdkmanager = "$Sdk\cmdline-tools\latest\bin\sdkmanager.bat"
function Install-SdkPackage($package) {
    if (-not (Test-Path $sdkmanager)) { Fail "Missing SDK package '$package' and sdkmanager not found." }
    Write-Host "Installing $package ..."
    $env:JAVA_HOME = $JavaHome
    Run-Native $sdkmanager @('--sdk_root=' + $Sdk, $package)
}

# ------------------------------------------------------------------------ NDK
Step "Android NDK $NdkVersion"
$Ndk = "$Sdk\ndk\$NdkVersion"
if (-not (Test-Path "$Ndk\prebuilt\windows-x86_64\bin\make.exe")) { Install-SdkPackage "ndk;$NdkVersion" }
if (-not (Test-Path "$Ndk\prebuilt\windows-x86_64\bin\make.exe")) { Fail "NDK $NdkVersion not usable at $Ndk" }
$Make = "$Ndk\prebuilt\windows-x86_64\bin\make.exe"
Write-Host "NDK: $Ndk"

if (-not (Test-Path "$Sdk\platforms\$AndroidPlatform")) { Install-SdkPackage "platforms;$AndroidPlatform" }

# ------------------------------------------------------------------------- Qt
Step "Qt $QtVersion ($QtArch)"
$QtDir = Join-Path $QtRoot "$QtVersion\$QtArch"
$Qmake = Join-Path $QtDir 'bin\qmake.exe'
if (-not (Test-Path $Qmake)) {
    $drive = Get-PSDrive -Name ($QtRoot.Substring(0, 1)) -ErrorAction SilentlyContinue
    if ($drive -and ($drive.Free / 1GB) -lt 1.2) {
        Fail ("Only {0:N1} GB free on {1}: - Qt needs about 1.2 GB. Free some space or pass -QtRoot on another drive." -f ($drive.Free / 1GB), $drive.Name)
    }
    $aqt = Join-Path $ToolsDir 'venv\Scripts\aqt.exe'
    if (-not (Test-Path $aqt)) {
        Write-Host 'Creating local Python env with aqtinstall (in .build-tools) ...'
        Run-Native 'python' @('-m', 'venv', (Join-Path $ToolsDir 'venv'))
        Run-Native (Join-Path $ToolsDir 'venv\Scripts\python.exe') @('-m', 'pip', 'install', '--quiet', 'aqtinstall')
    }
    Write-Host "Downloading Qt (qtbase only) into $QtRoot ..."
    Run-Native $aqt @('install-qt', 'windows', 'android', $QtVersion, $QtArch, '--archives', 'qtbase', '--outputdir', $QtRoot)
}
if (-not (Test-Path $Qmake)) { Fail "qmake not found at $Qmake" }
Write-Host "Qt: $QtDir"

# moc/rcc/uic/qmake in the Qt Android package are MinGW-64 programs, but the package
# doesn't ship the MinGW runtime DLLs they need (error 0xC0000135 otherwise).
$RuntimeDlls = 'libgcc_s_seh-1.dll', 'libstdc++-6.dll', 'libwinpthread-1.dll'
$missingDlls = $RuntimeDlls | Where-Object { -not (Test-Path (Join-Path $QtDir "bin\$_")) }
if ($missingDlls) {
    Step 'MinGW runtime DLLs for the Qt tools'
    $gitCmd = Get-Command git -ErrorAction SilentlyContinue
    $searchDirs = @('C:\msys64\mingw64\bin')
    if ($gitCmd) { $searchDirs += (Join-Path (Split-Path (Split-Path $gitCmd.Source -Parent) -Parent) 'mingw64\bin') }
    $searchDirs += 'C:\Program Files\Git\mingw64\bin'
    $dllDir = $searchDirs | Where-Object { $d = $_; (Test-Path $d) -and -not ($RuntimeDlls | Where-Object { -not (Test-Path (Join-Path $d $_)) }) } |
        Select-Object -First 1
    if (-not $dllDir) {
        Write-Host 'No local MinGW found, downloading one with aqtinstall ...'
        $aqt = Join-Path $ToolsDir 'venv\Scripts\aqt.exe'
        Run-Native $aqt @('install-tool', 'windows', 'desktop', 'tools_mingw', 'qt.tools.win64_mingw730', '--outputdir', $QtRoot)
        $dllDir = Get-ChildItem (Join-Path $QtRoot 'Tools') -Recurse -Filter 'libstdc++-6.dll' |
            Select-Object -First 1 | ForEach-Object { $_.DirectoryName }
    }
    if (-not $dllDir) { Fail 'Could not find the MinGW runtime DLLs (libgcc_s_seh-1, libstdc++-6, libwinpthread-1).' }
    Write-Host "Copying from $dllDir"
    foreach ($dll in $RuntimeDlls) { Copy-Item (Join-Path $dllDir $dll) (Join-Path $QtDir 'bin') -Force }
}

# aqtinstall bakes the Qt prefix into qmake with backslashes (C:\Qt\...). androiddeployqt copies it
# into gradle.properties, where "\" is an escape character, and Gradle ends up with "C:Qt5.12.12...".
# A qt.conf with forward slashes makes qmake report a usable prefix.
$qtConf = Join-Path $QtDir 'bin\qt.conf'
if (-not (Test-Path $qtConf)) {
    $prefix = $QtDir -replace '\\', '/'
    Set-Content -Path $qtConf -Value "[Paths]`r`nPrefix=$prefix" -Encoding ASCII
}

# ---------------------------------------------------------------- Environment
$env:ANDROID_SDK_ROOT = $Sdk
$env:ANDROID_HOME = $Sdk
$env:ANDROID_NDK_ROOT = $Ndk
$env:ANDROID_NDK_HOST = 'windows-x86_64'
$env:JAVA_HOME = $JavaHome
# qmake writes cmd.exe style Makefiles; a sh.exe in PATH (Git Bash, MSYS) would make GNU make pick it instead
$env:PATH = (($env:PATH -split ';') | Where-Object { $_ -and $_ -notmatch '\\usr\\bin\\?$' }) -join ';'

# ---------------------------------------------------------------------- Build
$type = $BuildType.ToLower()
$BuildDir = Join-Path $Root "build\win-$Abi-$type"
if ($Clean -and (Test-Path $BuildDir)) {
    Step 'Cleaning'
    Remove-Item -Recurse -Force $BuildDir
}
New-Item -ItemType Directory -Force $BuildDir | Out-Null
Push-Location $BuildDir
try {
    Step 'qmake'
    Run-Native $Qmake @((Join-Path $Root 'droidbattles.pro'), '-spec', 'android-clang', "CONFIG+=$type")

    Step 'make'
    Run-Native $Make @('-j', $env:NUMBER_OF_PROCESSORS)

    Step 'make install'
    $AndroidBuild = Join-Path $BuildDir 'android-build'
    if (Test-Path $AndroidBuild) { Remove-Item -Recurse -Force $AndroidBuild }
    Run-Native $Make @('install', "INSTALL_ROOT=$AndroidBuild")

    Step "androiddeployqt ($BuildType APK)"
    $settings = Get-ChildItem $BuildDir -Filter 'android-*-deployment-settings.json' | Select-Object -First 1
    if (-not $settings) { Fail 'deployment settings json not generated by qmake' }
    $deployArgs = @('--input', $settings.FullName, '--output', $AndroidBuild,
                    '--android-platform', $AndroidPlatform, '--jdk', $JavaHome, '--gradle')
    if ($BuildType -eq 'Release') { $deployArgs += '--release' }
    Run-Native (Join-Path $QtDir 'bin\androiddeployqt.exe') $deployArgs
}
finally {
    Pop-Location
}

$apk = Get-ChildItem (Join-Path $AndroidBuild 'build\outputs\apk') -Recurse -Filter '*.apk' -ErrorAction SilentlyContinue |
    Sort-Object LastWriteTime -Descending | Select-Object -First 1
if (-not $apk) { Fail 'Build finished but no APK was found.' }
Step 'APK ready'
Write-Host $apk.FullName -ForegroundColor Green
if ($BuildType -eq 'Release') { Write-Host 'Note: release APKs are unsigned; sign with apksigner before installing.' -ForegroundColor Yellow }

# -------------------------------------------------------------- Install / run
if ($Install -or $Run) {
    $adb = "$Sdk\platform-tools\adb.exe"
    if (-not (Test-Path $adb)) { Fail 'adb not found in platform-tools.' }
    Step 'Installing on device'
    Run-Native $adb @('install', '-r', $apk.FullName)
    if ($Run) {
        Step 'Starting'
        Run-Native $adb @('shell', 'am', 'start', '-n', "$PackageName/$Activity")
    }
}
