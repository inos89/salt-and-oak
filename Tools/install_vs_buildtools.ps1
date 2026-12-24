#Requires -Version 5.1
<#
.SYNOPSIS
  Installs Visual Studio 2022 Build Tools (latest 17.14.x servicing) with the
  C++ workload + Windows 11 SDK 26100, as required to compile UE 5.9 projects.
  UE 5.9 minimum: VS2022 >= 17.14, MSVC >= 14.38, Windows SDK >= 10.0.22621.
.NOTES
  - Downloads the official bootstrapper https://aka.ms/vs/17/release/vs_BuildTools.exe
  - Verifies the Authenticode signature is Microsoft before running it.
  - Shows a passive (visible) installer UI; Windows UAC will ask for elevation - click Yes.
  - Exit codes: 0 = installed, 3010 = installed, reboot required (not forced).
#>
$ErrorActionPreference = 'Stop'

$dir = Join-Path $env:LOCALAPPDATA 'Temp\opencode'
New-Item -ItemType Directory -Force -Path $dir | Out-Null
$exe = Join-Path $dir 'vs_BuildTools.exe'
$url = 'https://aka.ms/vs/17/release/vs_BuildTools.exe'

if (-not (Test-Path $exe)) {
    Write-Host "Downloading $url ..."
    & curl.exe -L --fail --output $exe $url
    if ($LASTEXITCODE -ne 0) { throw "curl failed with exit code $LASTEXITCODE" }
}

$size = (Get-Item $exe).Length
Write-Host "Bootstrapper: $exe ($size bytes)"
if ($size -lt 1MB) { throw "Bootstrapper suspiciously small ($size bytes), aborting." }

$sig = Get-AuthenticodeSignature $exe
Write-Host "Signature status: $($sig.Status), signer: $($sig.SignerCertificate.Subject)"
if ($sig.Status -ne 'Valid' -or $sig.SignerCertificate.Subject -notmatch 'Microsoft') {
    throw "Bootstrapper signature is not a valid Microsoft signature, aborting."
}

$vsArgs = @(
    '--passive',
    '--wait',
    '--norestart',
    '--nocache',
    '--add', 'Microsoft.VisualStudio.Workload.VCTools;includeRecommended',
    '--add', 'Microsoft.VisualStudio.Component.VC.Tools.x86.x64',
    '--add', 'Microsoft.VisualStudio.Component.Windows11SDK.26100'
)

Write-Host "Starting VS2022 Build Tools install (C++ workload + Windows SDK 26100)..."
Write-Host "If a UAC prompt appears, click Yes. This can take 10-30 minutes."
$p = Start-Process -FilePath $exe -ArgumentList $vsArgs -Wait -PassThru
Write-Host "Installer exit code: $($p.ExitCode)"
if ($p.ExitCode -eq 0 -or $p.ExitCode -eq 3010) {
    Write-Host "VS Build Tools installed successfully (3010 = reboot recommended, not required)."
    exit 0
}
throw "VS installer failed with exit code $($p.ExitCode). See %TEMP%\dd_vs_*.log"
