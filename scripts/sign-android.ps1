<#
 Signs a release APK built by build-android.ps1 -BuildType Release.

 The signing key stays outside the repository, in
 %USERPROFILE%\.droidbattles-signing\keystore.properties (storeFile, storePassword,
 keyAlias, keyPassword). Keep a backup of that folder: updates of an installed app
 only work when they are signed with the same key.

   powershell -File scripts\sign-android.ps1 [-Input <unsigned.apk>] [-Output <signed.apk>]
#>
param(
    [string] $Input,
    [string] $Output,
    [string] $SdkRoot = $(if ($env:ANDROID_SDK_ROOT) { $env:ANDROID_SDK_ROOT } else { Join-Path $env:LOCALAPPDATA 'Android\Sdk' }),
    [string] $SigningDir = (Join-Path $env:USERPROFILE '.droidbattles-signing')
)
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot

if (-not $Input) {
    $Input = Get-ChildItem (Join-Path $root 'build') -Recurse -Filter '*release-unsigned.apk' |
        Sort-Object LastWriteTime -Descending | Select-Object -First 1 -ExpandProperty FullName
}
if (-not $Input -or -not (Test-Path $Input)) { throw 'No unsigned release APK found; run build-android.ps1 -BuildType Release first.' }
if (-not $Output) { $Output = Join-Path (Split-Path $Input) 'droidbattles-release.apk' }

$props = @{}
Get-Content (Join-Path $SigningDir 'keystore.properties') | ForEach-Object {
    if ($_ -match '^\s*([^=]+)=(.*)$') { $props[$matches[1].Trim()] = $matches[2] }
}

$tools = Get-ChildItem (Join-Path $SdkRoot 'build-tools') | Sort-Object Name -Descending | Select-Object -First 1
$zipalign = Join-Path $tools.FullName 'zipalign.exe'
$apksigner = Join-Path $tools.FullName 'apksigner.bat'

$aligned = Join-Path (Split-Path $Output) 'aligned.apk'
& $zipalign -f -p 4 $Input $aligned
if ($LASTEXITCODE) { throw 'zipalign failed' }
& $apksigner sign --ks $props.storeFile --ks-key-alias $props.keyAlias `
    --ks-pass "pass:$($props.storePassword)" --key-pass "pass:$($props.keyPassword)" --out $Output $aligned
if ($LASTEXITCODE) { throw 'apksigner failed' }
Remove-Item $aligned, "$Output.idsig" -ErrorAction SilentlyContinue
& $apksigner verify --verbose $Output
Write-Host "Signed APK: $Output"
