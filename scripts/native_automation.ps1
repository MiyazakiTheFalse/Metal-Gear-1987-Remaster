[CmdletBinding()]
param([Parameter(Mandatory=$true)][string]$UnrealRoot)
$ErrorActionPreference = 'Stop'
$Repo = (Resolve-Path (Join-Path $PSScriptRoot '..')).Path
$Project = Join-Path $Repo 'unreal\MGRemaster\MGRemaster.uproject'
$Editor = Join-Path $UnrealRoot 'Engine\Binaries\Win64\UnrealEditor-Cmd.exe'
$Logs = Join-Path (Split-Path $Project) 'Saved\Logs'
New-Item -ItemType Directory -Force -Path $Logs | Out-Null
$Log = Join-Path $Logs ("NativeAutomation-" + (Get-Date -Format 'yyyyMMdd-HHmmss') + ".log")
if (!(Test-Path -LiteralPath $Editor)) { throw "Missing editor: $Editor" }
if (!(Test-Path -LiteralPath $Project)) { throw "Missing project: $Project" }
$Args = @(('"' + $Project + '"'), '-unattended', '-nullrhi', '-nosound', '-nop4', '-stdout', '-FullStdOutLogOutput', ('-abslog="' + $Log + '"'), '-ExecCmds="Automation RunTests MGRemaster.Startup.RequiredAssets"', '-TestExit="Automation Test Queue Empty"')
$Process = Start-Process -FilePath $Editor -ArgumentList $Args -PassThru
if (!$Process.WaitForExit(300000)) { $Process.Kill(); throw "Native automation timed out: $Log" }
if ($Process.ExitCode -ne 0 -or !(Test-Path -LiteralPath $Log)) { throw "Native automation failed: $Log" }
if (!(Select-String -LiteralPath $Log -Pattern 'Test Completed.*Result=\{Success\}.*Name=\{RequiredAssets\}' -Quiet)) { throw "RequiredAssets test success not confirmed: $Log" }
if (Select-String -LiteralPath $Log -Pattern 'Test Completed.*Result=\{Fail(ed)?\}|Fatal error:|Assertion failed:' -Quiet) { throw "Native automation reported failure: $Log" }
Write-Host "Native RequiredAssets automation passed: $Log"
