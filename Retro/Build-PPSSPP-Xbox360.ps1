# Windows build preflight — PPSSPP Xbox 360 integrated preview
# Requires the user's legitimately installed compatible Xbox 360 XDK and C++ build tools.
param([Parameter(Mandatory=$true)][string]$SourceRoot)
$ErrorActionPreference = 'Stop'
$root = (Resolve-Path -LiteralPath $SourceRoot).Path
$sln = Join-Path $root 'Xbox\PPSSPP.sln'
if (-not (Test-Path -LiteralPath $sln)) { throw "Full Xbox source solution missing: $sln" }
if (-not $env:XEDK -or -not (Test-Path -LiteralPath $env:XEDK)) {
    throw 'XEDK is not configured. Install a compatible authorized Xbox 360 development kit and run from its developer command prompt.'
}
$ms = Get-Command MSBuild.exe -ErrorAction SilentlyContinue
if (-not $ms) { throw 'MSBuild unavailable in the developer command prompt.' }
if (-not $env:VCTargetsPath) { Write-Warning 'VCTargetsPath is not set; MSBuild must resolve the Xbox 360 platform targets.' }
$log = Join-Path $root 'Tarasheh-Build.log'
& $ms.Source $sln '/t:Build' '/p:Configuration=Release' '/p:Platform=Xbox 360' '/nologo' '/v:minimal' "/flp:logfile=$log;verbosity=normal" /fl
if ($LASTEXITCODE -ne 0) { throw "Build failed ($LASTEXITCODE). See $log. Existing USB executable has not been changed." }
Get-ChildItem -LiteralPath $root -Recurse -Filter '*.xex' -File | Select-Object FullName,Length,LastWriteTime
Write-Host 'Build finished. Review output and test the new executable separately before replacing any working version.'
