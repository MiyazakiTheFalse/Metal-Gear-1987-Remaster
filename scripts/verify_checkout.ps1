[CmdletBinding()]
param()
$ErrorActionPreference = 'Stop'
$Repo = (Resolve-Path (Join-Path $PSScriptRoot '..')).Path
if (!(Get-Command git -ErrorAction SilentlyContinue)) { throw 'Git is required for checkout verification.' }
& git -C $Repo rev-parse --verify HEAD
if ($LASTEXITCODE -ne 0) { throw 'Use a complete Git checkout.' }
$Tracked = & git -C $Repo ls-files
if ($LASTEXITCODE -ne 0) { throw 'Cannot enumerate tracked files.' }
foreach ($Path in $Tracked) {
 if (!(Test-Path -LiteralPath (Join-Path $Repo $Path))) { throw "Missing tracked file: $Path" }
}
$Attributes = Join-Path $Repo '.gitattributes'
if ((Test-Path $Attributes) -and (Select-String -Path $Attributes -Pattern 'filter=lfs' -Quiet)) {
 & git -C $Repo lfs pull
 if ($LASTEXITCODE -ne 0) { throw 'Git LFS pull failed.' }
 & git -C $Repo lfs fsck
 if ($LASTEXITCODE -ne 0) { throw 'Git LFS integrity check failed.' }
}
& python (Join-Path $Repo 'tools\content_catalog.py') --require-complete
if ($LASTEXITCODE -ne 0) { throw 'Content dependency plan failed.' }
