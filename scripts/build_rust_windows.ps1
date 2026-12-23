# Single Windows x64 Rust build path for editor testing and packaging.
[CmdletBinding()]
param([switch]$RunTests)
$ErrorActionPreference = 'Stop'
$Repo = (Resolve-Path (Join-Path $PSScriptRoot '..')).Path
$Manifest = Join-Path $Repo 'rust\Cargo.toml'
$Target = 'x86_64-pc-windows-msvc'
$TargetDir = Join-Path $Repo 'rust\target'
if (!(Get-Command cargo -ErrorAction SilentlyContinue)) { throw 'Install the Rust MSVC toolchain (cargo).' }
if ($RunTests) {
    & cargo test --manifest-path $Manifest --target $Target --target-dir $TargetDir
    if ($LASTEXITCODE -ne 0) { throw 'Rust Windows x64 tests failed' }
}
& cargo rustc --release --lib --manifest-path $Manifest --target $Target --target-dir $TargetDir -- --print=native-static-libs
if ($LASTEXITCODE -ne 0) { throw 'Rust Windows x64 library build failed. Check the MSVC toolchain and Windows SDK.' }
$Lib = Join-Path $TargetDir "$Target\release\mg_legacy_core.lib"
if (!(Test-Path -LiteralPath $Lib -PathType Leaf) -or (Get-Item -LiteralPath $Lib).Length -le 0) {
    throw "Rust native library missing: $Lib"
}
Write-Host "Rust x64 library: $Lib"
