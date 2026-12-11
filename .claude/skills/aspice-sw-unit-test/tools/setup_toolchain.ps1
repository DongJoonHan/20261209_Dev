<#
.SYNOPSIS
  Downloads the pinned LLVM toolchain (llvm-mingw) and the Unity test framework
  into this skill's tools folder. Safe to run again: finished parts are skipped.

.DESCRIPTION
  - llvm-mingw: clang + lld + MinGW-w64 runtime + llvm-profdata/llvm-cov.
    Needs no Visual Studio. LLVM 18+ is required for MC/DC (-fcoverage-mcdc).
  - Unity: C unit test framework (MIT), only src/ files are kept.
  Every download is verified against a pinned SHA-256 before it is unpacked.

.EXAMPLE
  powershell -ExecutionPolicy Bypass -File .claude\skills\aspice-sw-unit-test\tools\setup_toolchain.ps1
#>
$ErrorActionPreference = 'Stop'
$ProgressPreference = 'SilentlyContinue'   # Invoke-WebRequest is very slow with the progress bar

$ToolsDir = $PSScriptRoot
$Downloads = Join-Path $ToolsDir 'downloads'

# ---- Pinned versions (change all three fields together) -------------------
$Llvm = @{
    Version = '20261202'
    Url     = 'https://github.com/mstorsjo/llvm-mingw/releases/download/20261202/llvm-mingw-20261202-ucrt-x86_64.zip'
    Sha256  = '89853ceeae5863c9e69b13576d0da910b586aff5b250a3a4c2951cd71b497158'
}
$Unity = @{
    Version = 'v2.7.0'
    Url     = 'https://github.com/ThrowTheSwitch/Unity/archive/refs/tags/v2.7.0.zip'
    Sha256  = 'aa43b05ecbd31655d723a8cd9163655775cae979e9e8a9321da240d5f0cf3275'
}
# ---------------------------------------------------------------------------

function Get-VerifiedFile([string]$Url, [string]$Sha256, [string]$Dest) {
    if (-not (Test-Path $Dest)) {
        Write-Host "Downloading $Url"
        Invoke-WebRequest -Uri $Url -OutFile "$Dest.part" -UseBasicParsing
        Move-Item "$Dest.part" $Dest
    }
    $actual = (Get-FileHash $Dest -Algorithm SHA256).Hash.ToLower()
    if ($actual -ne $Sha256.ToLower()) {
        Remove-Item $Dest -Force
        throw "SHA-256 mismatch for $Url`n expected $Sha256`n actual   $actual"
    }
}

New-Item -ItemType Directory -Force $Downloads | Out-Null

# ---- LLVM ----
$LlvmDir = Join-Path $ToolsDir 'llvm'
$Stamp = Join-Path $LlvmDir '.version'
if ((Test-Path $Stamp) -and ((Get-Content $Stamp -Raw).Trim() -eq $Llvm.Version)) {
    Write-Host "LLVM $($Llvm.Version) already installed"
} else {
    $zip = Join-Path $Downloads ([IO.Path]::GetFileName($Llvm.Url))
    Get-VerifiedFile $Llvm.Url $Llvm.Sha256 $zip
    Write-Host 'Extracting LLVM...'
    if (Test-Path $LlvmDir) { Remove-Item $LlvmDir -Recurse -Force }
    $tmp = Join-Path $Downloads 'llvm-extract'
    if (Test-Path $tmp) { Remove-Item $tmp -Recurse -Force }
    New-Item -ItemType Directory $tmp | Out-Null
    & tar.exe -xf $zip -C $tmp
    if ($LASTEXITCODE -ne 0) { throw 'tar failed to extract LLVM' }
    $inner = Get-ChildItem $tmp -Directory | Select-Object -First 1
    Move-Item $inner.FullName $LlvmDir
    Remove-Item $tmp -Recurse -Force
    Set-Content -Path $Stamp -Value $Llvm.Version -Encoding ascii
}

# ---- Unity ----
$UnityDir = Join-Path $ToolsDir 'unity'
$UStamp = Join-Path $UnityDir '.version'
if ((Test-Path $UStamp) -and ((Get-Content $UStamp -Raw).Trim() -eq $Unity.Version)) {
    Write-Host "Unity $($Unity.Version) already installed"
} else {
    $zip = Join-Path $Downloads "unity-$($Unity.Version).zip"
    Get-VerifiedFile $Unity.Url $Unity.Sha256 $zip
    if (Test-Path $UnityDir) { Remove-Item $UnityDir -Recurse -Force }
    $tmp = Join-Path $Downloads 'unity-extract'
    if (Test-Path $tmp) { Remove-Item $tmp -Recurse -Force }
    New-Item -ItemType Directory $tmp | Out-Null
    & tar.exe -xf $zip -C $tmp
    if ($LASTEXITCODE -ne 0) { throw 'tar failed to extract Unity' }
    $inner = Get-ChildItem $tmp -Directory | Select-Object -First 1
    New-Item -ItemType Directory $UnityDir | Out-Null
    Copy-Item (Join-Path $inner.FullName 'src\*') $UnityDir
    Copy-Item (Join-Path $inner.FullName 'LICENSE.txt') $UnityDir
    Remove-Item $tmp -Recurse -Force
    Set-Content -Path $UStamp -Value $Unity.Version -Encoding ascii
}

$clang = Join-Path $LlvmDir 'bin\clang.exe'
& $clang --version | Select-Object -First 1
Write-Host "Toolchain ready: $LlvmDir"
Write-Host "Unity ready:     $UnityDir"
