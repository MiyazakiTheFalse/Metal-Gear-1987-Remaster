param([Parameter(Mandatory=$true)][string]$UnrealRoot)
$ErrorActionPreference = 'Stop'
$UAT = Join-Path $UnrealRoot 'Engine\Build\BatchFiles\RunUAT.bat'
& $UAT Turnkey -command=VerifySdk -platform=Win64 -unattended
if ($LASTEXITCODE -ne 0) { throw "Turnkey SDK verification failed: $LASTEXITCODE" }
