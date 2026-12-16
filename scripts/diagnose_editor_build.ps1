# Capture the first real compiler diagnostic without changing target settings or assets.
[CmdletBinding()]
param([Parameter(Mandatory=$true)][string]$UnrealRoot, [switch]$SkipRustBuild)
$ErrorActionPreference = 'Stop'
$Repo = (Resolve-Path (Join-Path $PSScriptRoot '..')).Path
$Project = Join-Path $Repo 'unreal\MGRemaster\MGRemaster.uproject'
$Build = Join-Path $UnrealRoot 'Engine\Build\BatchFiles\Build.bat'
$Version = Join-Path $UnrealRoot 'Engine\Build\Build.version'
foreach ($File in @($Project,$Build)) { if (!(Test-Path -LiteralPath $File)) { throw "Missing: $File" } }
$Logs = Join-Path $Repo 'unreal\MGRemaster\Saved\Logs'
New-Item -ItemType Directory -Force -Path $Logs | Out-Null
$Log = Join-Path $Logs ("EditorBuild-" + (Get-Date -Format 'yyyyMMdd-HHmmss') + ".txt")
$Meta = @("Project: $Project", "Engine: $UnrealRoot")
if (Test-Path -LiteralPath $Version) { $Meta += (Get-Content -LiteralPath $Version -Raw) }
if ((Get-Command git -ErrorAction SilentlyContinue) -and (Test-Path (Join-Path $Repo '.git'))) {
    $Meta += "Revision: $(& git -C $Repo rev-parse HEAD)"
    $Meta += "Working tree status: $(& git -C $Repo status --porcelain)"
}
$Meta | Set-Content -LiteralPath $Log -Encoding UTF8
if (!$SkipRustBuild) {
    try {
        & (Join-Path $Repo 'scripts\build_rust_windows.ps1') *>&1 | Tee-Object -FilePath $Log -Append
    } catch {
        "Rust prebuild failed: $_" | Add-Content -LiteralPath $Log
        Write-Host "Full build log: $Log"
        throw
    }
}
# Explicitly capture Unity/PCH issues in a second build only if needed; first use standard configuration.
# Native tools sometimes write warnings to stderr; preserve them and use actual exit code.
$OldPreference = $ErrorActionPreference
try {
    $ErrorActionPreference = 'Continue'
    & $Build MGRemasterEditor Win64 Development "-Project=$Project" -WaitMutex -architecture=x64 2>&1 |
        Tee-Object -FilePath $Log -Append
    $Result = $LASTEXITCODE
} finally {
    $ErrorActionPreference = $OldPreference
}
"Exit code: $Result" | Add-Content -LiteralPath $Log
Write-Host "Full build log: $Log"
if ($Result -ne 0) {
    $Diagnostics = Select-String -LiteralPath $Log -Pattern 'fatal error|error C\d+|error LNK\d+|error MSB\d+|error CS\d+|Error:|Unable to|Exception:' -Context 4,8 | Select-Object -First 5
    $Diagnostics | Out-Host
    Write-Host 'Send the full log or first diagnostic with its source location. Upgrade notices alone are not a root cause.'
}
exit $Result
