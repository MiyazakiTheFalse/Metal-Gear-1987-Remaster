[CmdletBinding()]
param([Parameter(Mandatory=$true)][string]$UnrealRoot)
$ErrorActionPreference = 'Stop'
$Repo = (Resolve-Path (Join-Path $PSScriptRoot '..')).Path
$Project = Join-Path $Repo 'unreal\MGRemaster\MGRemaster.uproject'
$Editor = Join-Path $UnrealRoot 'Engine\Binaries\Win64\UnrealEditor-Cmd.exe'
$Logs = Join-Path (Split-Path $Project) 'Saved\Logs'
New-Item -ItemType Directory -Force -Path $Logs | Out-Null
$Log = Join-Path $Logs ("HeadlessSmoke-" + (Get-Date -Format 'yyyyMMdd-HHmmss') + ".log")
if (!(Test-Path -LiteralPath $Editor)) { throw "Missing command-line editor: $Editor" }
$Args = @(('"' + $Project + '"'), '/Game/Maps/OuterHeavenTest', '-game', '-nullrhi', '-unattended', '-nosound', '-nop4', '-nosplash', '-stdout', '-FullStdOutLogOutput', ('-abslog="' + $Log + '"'), '-ExecCmds="quit"')
$Process = Start-Process -FilePath $Editor -ArgumentList $Args -PassThru
if (!$Process.WaitForExit(180000)) { $Process.Kill(); throw "Headless startup timed out: $Log" }
if ($Process.ExitCode -ne 0 -or !(Test-Path -LiteralPath $Log)) { throw "Headless startup failed: $Log" }
if (Select-String -LiteralPath $Log -Pattern 'Fatal error:|Assertion failed:|Failed to load package|LogLoad: Error:' -Quiet) { throw "Headless startup log contains errors: $Log" }
if (!(Select-String -LiteralPath $Log -Pattern 'Bringing World .*OuterHeavenTest.* up for play' -Quiet)) { throw "Test world startup not confirmed: $Log" }
Write-Host "Headless startup smoke passed: $Log. Gameplay and rendering are not certified."
