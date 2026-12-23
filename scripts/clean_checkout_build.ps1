param([Parameter(Mandatory=$true)][string]$UnrealRoot,[Parameter(Mandatory=$true)][string]$Destination)
$ErrorActionPreference = 'Stop'
$Repo = (Resolve-Path (Join-Path $PSScriptRoot '..')).Path
if (Test-Path -LiteralPath $Destination) { throw 'Choose a new destination for the clean checkout.' }
$Revision = & git -C $Repo rev-parse HEAD
if ($LASTEXITCODE -ne 0) { throw 'Cannot resolve revision.' }
& git clone --no-local $Repo $Destination
if ($LASTEXITCODE -ne 0) { throw 'Clone failed.' }
& git -C $Destination checkout --detach $Revision
if ($LASTEXITCODE -ne 0) { throw 'Checkout failed.' }
& (Join-Path $Destination 'scripts\open_unreal.ps1') -UnrealRoot $UnrealRoot -Package
