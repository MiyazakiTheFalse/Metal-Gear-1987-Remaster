[CmdletBinding()]
param([Parameter(Mandatory=$true)][string]$UnrealRoot)
$ErrorActionPreference = 'Stop'
$Repo = (Resolve-Path (Join-Path $PSScriptRoot '..')).Path
$Project = Join-Path $Repo 'unreal\MGRemaster\MGRemaster.uproject'
$UAT = Join-Path $UnrealRoot 'Engine\Build\BatchFiles\RunUAT.bat'
if (!(Test-Path -LiteralPath $UAT)) { throw "Missing AutomationTool: $UAT" }
# Run after successful native compilation and content preparation.
# Reference: https://dev.epicgames.com/documentation/en-us/unreal-engine/running-gauntlet-tests-in-unreal-engine
& $UAT RunUnreal "-project=$Project" -platform=Win64 -build=editor -test=UE.EditorBootTest
if ($LASTEXITCODE -ne 0) { throw "Gauntlet editor boot failed: $LASTEXITCODE" }
Write-Host 'Gauntlet editor boot completed; this is not campaign or visual certification.'
