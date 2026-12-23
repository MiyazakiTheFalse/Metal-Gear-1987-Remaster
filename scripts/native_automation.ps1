[CmdletBinding()]
param([Parameter(Mandatory=$true)][string]$UnrealRoot)
$ErrorActionPreference = 'Stop'
$Repo = (Resolve-Path (Join-Path $PSScriptRoot '..')).Path
$Project = Join-Path $Repo 'unreal\MGRemaster\MGRemaster.uproject'
$UAT = Join-Path $UnrealRoot 'Engine\Build\BatchFiles\RunUAT.bat'
if (!(Test-Path -LiteralPath $UAT)) { throw "Missing AutomationTool: $UAT" }
# Epic UE5.9 Gauntlet EditorAutomation; run after build and content preparation.
& $UAT RunUnreal -test=UE.EditorAutomation -runtest=MGRemaster.Startup.RequiredAssets "-project=$Project" -build=editor
if ($LASTEXITCODE -ne 0) { throw "Native automation failed: $LASTEXITCODE" }
