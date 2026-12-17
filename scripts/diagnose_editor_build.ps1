# Capture a revision-specific native build and its earliest actionable diagnostic.
[CmdletBinding()]
param([Parameter(Mandatory=$true)][string]$UnrealRoot, [switch]$SkipRustBuild, [string]$ExpectedRevision = '')
$ErrorActionPreference = 'Stop'
$Repo = (Resolve-Path (Join-Path $PSScriptRoot '..')).Path
$Project = Join-Path $Repo 'unreal\MGRemaster\MGRemaster.uproject'
$Build = Join-Path $UnrealRoot 'Engine\Build\BatchFiles\Build.bat'
$Version = Join-Path $UnrealRoot 'Engine\Build\Build.version'
$Logs = Join-Path $Repo 'unreal\MGRemaster\Saved\Logs'
New-Item -ItemType Directory -Force -Path $Logs | Out-Null
$Stem = 'EditorBuild-' + (Get-Date -Format 'yyyyMMdd-HHmmss-fff')
$Log = Join-Path $Logs ($Stem + '.txt')
$Report = Join-Path $Logs ($Stem + '.json')
$UbtCopy = Join-Path $Logs ($Stem + '-UBT.txt')
$Meta = @("Project: $Project", "Engine: $UnrealRoot")
$Revision = ''
$TreeState = 'unknown'
if ((Get-Command git -ErrorAction SilentlyContinue) -and (Test-Path (Join-Path $Repo '.git'))) {
    $Revision = (& git -C $Repo rev-parse HEAD)
    if ($LASTEXITCODE -ne 0) { $Revision = '' }
    $Changes = @(& git -C $Repo status --porcelain --untracked-files=normal)
    if ($LASTEXITCODE -eq 0) { $TreeState = if ($Changes.Count -eq 0) { 'clean' } else { 'dirty' } }
    $Meta += "Revision: $Revision"
    $Meta += "Working tree status: $TreeState"
    $Meta += $Changes | ForEach-Object { "Change: $_" }
}
if ($ExpectedRevision) { $Meta += "Expected revision: $ExpectedRevision" }
$Meta | Set-Content -LiteralPath $Log -Encoding UTF8
function Write-BuildLine {
    param([string]$Line)
    Add-Content -LiteralPath $Log -Value $Line -Encoding UTF8
    Write-Host $Line
}
$Result = 1
$Stage = 'preflight'
$BuildStarted = $null
try {
    Write-BuildLine "MG_STAGE: $Stage"
    if ($ExpectedRevision) {
        if ($ExpectedRevision -notmatch '^[0-9a-fA-F]{40} in @($Project,$Build,$Version)) {
        if (!(Test-Path -LiteralPath $File -PathType Leaf)) { throw "Missing: $File" }
    }
    if (!(Get-Command python -ErrorAction SilentlyContinue)) { throw 'Python is required for the diagnostic report.' }
    $EngineVersion = Get-Content -LiteralPath $Version -Raw | ConvertFrom-Json
    Write-BuildLine "Engine version: $($EngineVersion.MajorVersion).$($EngineVersion.MinorVersion).$($EngineVersion.PatchVersion)"
    if ($EngineVersion.MajorVersion -ne 5 -or $EngineVersion.MinorVersion -ne 9) {
        Write-BuildLine 'NOTE: This is not the primary repository-configured UE5.9 target; record this distinction.'
    }
    Write-BuildLine 'Checking engine-neutral native content prerequisites...'
    & python -m unittest discover -s (Join-Path $Repo 'tools') -p 'test_native_content_preflight.py' *>&1 | ForEach-Object { Write-BuildLine "$_" }
    if ($LASTEXITCODE -ne 0) { throw 'Native content input preflight failed. See test diagnostics above.' }
    $Stage = 'rust'
    Write-BuildLine "MG_STAGE: $Stage"
    if ($SkipRustBuild) {
        $RustLib = Join-Path $Repo 'rust\target\x86_64-pc-windows-msvc\release\mg_legacy_core.lib'
        if (!(Test-Path -LiteralPath $RustLib -PathType Leaf) -or (Get-Item -LiteralPath $RustLib).Length -le 0) {
            throw 'SkipRustBuild requires the explicit nonempty Windows x64 Rust library.'
        }
        Write-BuildLine 'Rust prebuild skipped by request; existing explicit library found.'
    } else {
        & (Join-Path $Repo 'scripts\build_rust_windows.ps1') *>&1 | ForEach-Object { Write-BuildLine "$_" }
    }
    $Stage = 'ubt'
    Write-BuildLine "MG_STAGE: $Stage"
    $BuildStarted = [DateTime]::UtcNow
    $OldPreference = $ErrorActionPreference
    try {
        $ErrorActionPreference = 'Continue'
        & $Build MGRemasterEditor Win64 Development "-Project=$Project" -WaitMutex -architecture=x64 2>&1 |
            ForEach-Object { Write-BuildLine "$_" }
        $Result = $LASTEXITCODE
        if ($null -eq $Result) { $Result = 1; throw 'Build.bat did not supply an exit code.' }
    } finally {
        $ErrorActionPreference = $OldPreference
    }
} catch {
    $Result = 1
    Write-BuildLine "MG_EXCEPTION: $_"
} finally {
    # Never attach a stale UBT log from a previous invocation.
    if ($null -ne $BuildStarted -and $env:LOCALAPPDATA) {
        $Ubt = Join-Path $env:LOCALAPPDATA 'UnrealBuildTool\Log.txt'
        try {
            if ((Test-Path -LiteralPath $Ubt -PathType Leaf) -and (Get-Item -LiteralPath $Ubt).LastWriteTimeUtc -ge $BuildStarted) {
                Copy-Item -LiteralPath $Ubt -Destination $UbtCopy
                Write-BuildLine "UBT log copied: $UbtCopy"
            }
        } catch {
            Write-BuildLine "NOTE: Could not copy UBT log: $_"
        }
    }
    Write-BuildLine "Exit code: $Result"
    if (Get-Command python -ErrorAction SilentlyContinue) {
        $Arguments = @((Join-Path $Repo 'tools\summarize_native_build.py'), $Log, '--output', $Report)
        if (Test-Path -LiteralPath $UbtCopy -PathType Leaf) { $Arguments += @('--ubt-log', $UbtCopy) }
        & python @Arguments
        if ($LASTEXITCODE -ne 0) { Write-Host 'Diagnostic report generation failed; retain the full text log.' }
    }
    Write-Host "Full build log: $Log"
    if (Test-Path -LiteralPath $Report) { Write-Host "Diagnostic report: $Report" }
    if ($Result -ne 0) { Write-Host 'Send the JSON report and full text log, plus the copied UBT log if present.' }
}
exit $Result
) { throw 'ExpectedRevision must be a full 40-character Git commit SHA.' }
        if ($Revision -ne $ExpectedRevision -or $TreeState -ne 'clean') {
            throw 'Revision mismatch or dirty/unknown working tree. Preserve local work; use a separate clean checkout for baseline evidence.'
        }
    }
    foreach ($File in @($Project,$Build,$Version)) {
        if (!(Test-Path -LiteralPath $File -PathType Leaf)) { throw "Missing: $File" }
    }
    if (!(Get-Command python -ErrorAction SilentlyContinue)) { throw 'Python is required for the diagnostic report.' }
    $EngineVersion = Get-Content -LiteralPath $Version -Raw | ConvertFrom-Json
    Write-BuildLine "Engine version: $($EngineVersion.MajorVersion).$($EngineVersion.MinorVersion).$($EngineVersion.PatchVersion)"
    if ($EngineVersion.MajorVersion -ne 5 -or $EngineVersion.MinorVersion -ne 9) {
        Write-BuildLine 'NOTE: This is not the primary repository-configured UE5.9 target; record this distinction.'
    }
    Write-BuildLine 'Checking engine-neutral native content prerequisites...'
    & python -m unittest discover -s (Join-Path $Repo 'tools') -p 'test_native_content_preflight.py' *>&1 | ForEach-Object { Write-BuildLine "$_" }
    if ($LASTEXITCODE -ne 0) { throw 'Native content input preflight failed. See test diagnostics above.' }
    $Stage = 'rust'
    Write-BuildLine "MG_STAGE: $Stage"
    if ($SkipRustBuild) {
        $RustLib = Join-Path $Repo 'rust\target\x86_64-pc-windows-msvc\release\mg_legacy_core.lib'
        if (!(Test-Path -LiteralPath $RustLib -PathType Leaf) -or (Get-Item -LiteralPath $RustLib).Length -le 0) {
            throw 'SkipRustBuild requires the explicit nonempty Windows x64 Rust library.'
        }
        Write-BuildLine 'Rust prebuild skipped by request; existing explicit library found.'
    } else {
        & (Join-Path $Repo 'scripts\build_rust_windows.ps1') *>&1 | ForEach-Object { Write-BuildLine "$_" }
    }
    $Stage = 'ubt'
    Write-BuildLine "MG_STAGE: $Stage"
    $BuildStarted = [DateTime]::UtcNow
    $OldPreference = $ErrorActionPreference
    try {
        $ErrorActionPreference = 'Continue'
        & $Build MGRemasterEditor Win64 Development "-Project=$Project" -WaitMutex -architecture=x64 2>&1 |
            ForEach-Object { Write-BuildLine "$_" }
        $Result = $LASTEXITCODE
        if ($null -eq $Result) { $Result = 1; throw 'Build.bat did not supply an exit code.' }
    } finally {
        $ErrorActionPreference = $OldPreference
    }
} catch {
    $Result = 1
    Write-BuildLine "MG_EXCEPTION: $_"
} finally {
    # Never attach a stale UBT log from a previous invocation.
    if ($null -ne $BuildStarted -and $env:LOCALAPPDATA) {
        $Ubt = Join-Path $env:LOCALAPPDATA 'UnrealBuildTool\Log.txt'
        try {
            if ((Test-Path -LiteralPath $Ubt -PathType Leaf) -and (Get-Item -LiteralPath $Ubt).LastWriteTimeUtc -ge $BuildStarted) {
                Copy-Item -LiteralPath $Ubt -Destination $UbtCopy
                Write-BuildLine "UBT log copied: $UbtCopy"
            }
        } catch {
            Write-BuildLine "NOTE: Could not copy UBT log: $_"
        }
    }
    Write-BuildLine "Exit code: $Result"
    if (Get-Command python -ErrorAction SilentlyContinue) {
        $Arguments = @((Join-Path $Repo 'tools\summarize_native_build.py'), $Log, '--output', $Report)
        if (Test-Path -LiteralPath $UbtCopy -PathType Leaf) { $Arguments += @('--ubt-log', $UbtCopy) }
        & python @Arguments
        if ($LASTEXITCODE -ne 0) { Write-Host 'Diagnostic report generation failed; retain the full text log.' }
    }
    Write-Host "Full build log: $Log"
    if (Test-Path -LiteralPath $Report) { Write-Host "Diagnostic report: $Report" }
    if ($Result -ne 0) { Write-Host 'Send the JSON report and full text log, plus the copied UBT log if present.' }
}
exit $Result
