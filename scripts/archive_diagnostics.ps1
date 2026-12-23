$ErrorActionPreference = 'Stop'
$Repo = (Resolve-Path (Join-Path $PSScriptRoot '..')).Path
$Saved = Join-Path $Repo 'unreal\MGRemaster\Saved'
$Temp = Join-Path ([IO.Path]::GetTempPath()) ([guid]::NewGuid().ToString())
New-Item -ItemType Directory -Path $Temp | Out-Null
try {
 foreach ($Name in @('Logs','Crashes')) {
  $Source = Join-Path $Saved $Name
  if (Test-Path $Source) { Copy-Item -LiteralPath $Source -Destination $Temp -Recurse }
 }
 $UBT = Join-Path $env:LOCALAPPDATA 'UnrealBuildTool\Log.txt'
 if (Test-Path $UBT) { Copy-Item $UBT (Join-Path $Temp 'UBT.log') }
 & git -C $Repo rev-parse HEAD | Set-Content (Join-Path $Temp 'revision.txt')
 $Out = Join-Path $Repo 'dist'
 New-Item -ItemType Directory -Force -Path $Out | Out-Null
 $Zip = Join-Path $Out ("Diagnostics-" + (Get-Date -Format 'yyyyMMdd-HHmmss') + ".zip")
 Compress-Archive -Path (Join-Path $Temp '*') -DestinationPath $Zip
 Write-Host "Diagnostics: $Zip (review for personal paths before sharing)"
} finally { Remove-Item -LiteralPath $Temp -Recurse -Force }
