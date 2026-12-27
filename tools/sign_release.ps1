#Requires -Version 7
<#
Signs a draft release so that players' Tsunagi App installs it by itself (app\README.md, Tsunagi's version).

  pwsh tools\sign_release.ps1 -Version 1.0.2             signs draft v1.0.2: TsunagiUpdate.txt is added to it
  pwsh tools\sign_release.ps1 -Version 1.0.2 -Folder X   signs the files in folder X (build\dist) instead, on this PC only
  pwsh tools\sign_release.ps1 -NewKey                    makes the key (once), and prints its public half

TsunagiUpdate.txt names the installer's version, size and SHA-256, and ends with their signature: ECDSA, P-256, over the
lines above it. The App has the public half of the key (app\shared\update_check.cpp) and installs nothing else.

The private half stays on the releaser's PC, never in the repository or on GitHub, and needs a backup: without it players
have to install the next version by hand. $env:TSUNAGI_SIGNING_KEY names another place for it.
#>
[CmdletBinding(DefaultParameterSetName = 'Sign')]
param(
  [Parameter(Mandatory, ParameterSetName = 'Sign')][ValidatePattern('^\d+\.\d+\.\d+$')][string]$Version,
  [Parameter(ParameterSetName = 'Sign')][string]$Folder,
  [Parameter(Mandatory, ParameterSetName = 'New')][switch]$NewKey,
  [string]$Key = $env:TSUNAGI_SIGNING_KEY
)
$ErrorActionPreference = 'Stop'
if (-not $Key) { $Key = Join-Path $HOME 'Tsunagi Signing Key\private-key.pem' }
$repo = 'rhaba/Tsunagi'
$setup = 'TsunagiInstaller.exe'
$manifest = 'TsunagiUpdate.txt'

function Get-PublicHex($ecdsa) {
  $q = $ecdsa.ExportParameters($false).Q
  [Convert]::ToHexString([byte[]]($q.X + $q.Y)).ToLower()
}

if ($NewKey) {
  if (Test-Path $Key) { throw "$Key is there already: a new key would lock every installed Tsunagi out of updates" }
  $dir = Split-Path $Key
  New-Item -ItemType Directory $dir -Force | Out-Null
  # only this Windows user can open the folder
  & icacls $dir /inheritance:r /grant:r "$([Security.Principal.WindowsIdentity]::GetCurrent().Name):(OI)(CI)F" /Q | Out-Null
  if ($LASTEXITCODE) { throw "Couldn't protect $dir" }
  $ecdsa = [Security.Cryptography.ECDsa]::Create([Security.Cryptography.ECCurve+NamedCurves]::nistP256)
  Set-Content $Key $ecdsa.ExportPkcs8PrivateKeyPem() -Encoding ascii
  "Key made: $Key"
  "Public half, for app\shared\update_check.cpp: $(Get-PublicHex $ecdsa)"
  return
}

if (-not (Test-Path $Key)) { throw "No signing key at $Key" }
$ecdsa = [Security.Cryptography.ECDsa]::Create()
$ecdsa.ImportFromPem((Get-Content $Key -Raw))
$public = Get-PublicHex $ecdsa
$source = (Get-Content (Join-Path $PSScriptRoot '..\app\shared\update_check.cpp') -Raw) -replace '"\s+"', ''
if (-not $source.Contains($public)) { throw "The App doesn't have this key's public half (app\shared\update_check.cpp): players couldn't install what it signs" }

$draft = -not $Folder
if ($draft) {
  $state = gh release view "v$Version" --repo $repo --json isDraft --jq .isDraft
  if ($LASTEXITCODE -or $state -ne 'true') { throw "v$Version isn't a draft release" }
  $Folder = Join-Path ([IO.Path]::GetTempPath()) "tsunagi-sign-$([guid]::NewGuid().ToString('N'))"
  New-Item -ItemType Directory $Folder | Out-Null
}
try {
  if ($draft) {
    gh release download "v$Version" --repo $repo --dir $Folder --pattern $setup --pattern SHA256SUMS.txt
    if ($LASTEXITCODE) { throw "Couldn't download v$Version's files" }
  }
  $exe = Join-Path $Folder $setup
  $hash = (Get-FileHash $exe -Algorithm SHA256).Hash.ToLower()
  if ((Get-Content (Join-Path $Folder 'SHA256SUMS.txt')) -notcontains "$hash  $setup") { throw "$setup isn't the file SHA256SUMS.txt names" }
  # (an installer signed under another version's number would be offered to players as that version, again and again)
  $says = (Get-Item $exe).VersionInfo.ProductVersion.Trim()
  if ($says -ne $Version) { throw "$setup is version $says, not $Version" }

  $text = "Tsunagi update`nversion $Version`nfile $setup`nsize $((Get-Item $exe).Length)`nsha256 $hash`n"
  $signature = $ecdsa.SignData([Text.Encoding]::ASCII.GetBytes($text), [Security.Cryptography.HashAlgorithmName]::SHA256)
  $out = Join-Path $Folder $manifest
  [IO.File]::WriteAllText($out, "${text}signature $([Convert]::ToHexString($signature).ToLower())`n", [Text.Encoding]::ASCII)
  if ($draft) {
    gh release upload "v$Version" $out --repo $repo --clobber
    if ($LASTEXITCODE) { throw "Couldn't add $manifest to v$Version" }
    "v$Version signed: $manifest is on the draft"
  } else {
    "Signed: $out"
  }
} finally {
  if ($draft) { Remove-Item $Folder -Recurse -Force }
}
