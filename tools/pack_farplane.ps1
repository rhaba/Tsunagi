#Requires -Version 7
<#
Makes the two zips a Tsunagi release takes FarplaneUI and the themed menus from, in build\farplane, and writes their names
and SHA-256 into third_party\farplane\files.json:

  FarplaneUI-<version>-<commit>.zip       plugins\vanacore\FarplaneUI.dll, resources\farplaneui, licenses\FarplaneUI
  farplane-menus-<version>-<commit>.zip   addons\vanacore\chadcoremenu (its source is the addon itself)

  pwsh tools\pack_farplane.ps1 -FarplaneUI <checkout> -Menus <checkout> -Tag farplane-1

Both repositories are private, so a build on GitHub can't take them from there: the zips go by hand on a pre-release of
this repository tagged -Tag, where tools\release.ps1 downloads them (third_party\farplane\README.md). It uploads nothing.
#>
param(
  [Parameter(Mandatory)][string]$FarplaneUI,
  [Parameter(Mandatory)][string]$Menus,
  [Parameter(Mandatory)][ValidatePattern('^farplane-\d+$')][string]$Tag
)
$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot
$parts = Join-Path $root 'third_party\farplane'
$out = Join-Path $root 'build\farplane'
if (Test-Path $out) { Remove-Item $out -Recurse -Force }

# A checkout's commit; with changes that aren't in it, the zip wouldn't be what its name says
function Get-Commit([string]$repo) {
  if (git -C $repo status --porcelain) { throw "$repo has uncommitted changes" }
  git -C $repo rev-parse --short=7 HEAD
}

# What git has in $folder of $repo, into $to (never a file a test run left there)
function Export-Folder([string]$repo, [string]$folder, [string]$to) {
  $tar = Join-Path $out 'export.tar'
  git -C $repo archive --format=tar -o $tar HEAD $folder
  if ($LASTEXITCODE) { throw "git archive failed in $repo" }
  New-Item -ItemType Directory $to -Force | Out-Null
  & "$env:SystemRoot\System32\tar.exe" -xf $tar -C $to --strip-components=1
  if ($LASTEXITCODE) { throw "Couldn't unpack $folder" }
  Remove-Item $tar
}

function Get-Version([string]$file, [string]$pattern) {
  $found = [regex]::Match((Get-Content $file -Raw), $pattern).Groups[1].Value
  if (-not $found) { throw "No version in $file" }
  $found
}

New-Item -ItemType Directory $out | Out-Null

# ---- FarplaneUI: built and tested by its own check, so the DLL is its commit's
$commit = Get-Commit $FarplaneUI
Push-Location $FarplaneUI
try { & pwsh -NoProfile -File tools\check.ps1 | Select-Object -Last 1 } finally { Pop-Location }
if ($LASTEXITCODE) { throw "FarplaneUI's check failed" }
$ui = Join-Path $out 'ui'
Export-Folder $FarplaneUI assets (Join-Path $ui 'resources\farplaneui')
New-Item -ItemType Directory (Join-Path $ui 'plugins\vanacore'), (Join-Path $ui 'licenses\FarplaneUI') | Out-Null
Copy-Item (Join-Path $FarplaneUI 'bin\FarplaneUI.dll') (Join-Path $ui 'plugins\vanacore')
Copy-Item (Join-Path $parts 'licenses\*') (Join-Path $ui 'licenses\FarplaneUI')
$uiZip = "FarplaneUI-$(Get-Version (Join-Path $FarplaneUI 'src\version.hpp') 'kPluginVersion = ([\d.]+)')-$commit.zip"
Compress-Archive -Path "$ui\*" -DestinationPath (Join-Path $out $uiZip)

# ---- The menus
$commit = Get-Commit $Menus
$menu = Join-Path $out 'menus'
Export-Folder $Menus chadcoremenu (Join-Path $menu 'addons\vanacore\chadcoremenu')
foreach ($file in 'LICENSE', 'CHANGES.md', 'README.md') {
  if (-not (Test-Path "$menu\addons\vanacore\chadcoremenu\$file")) { throw "The menus have no $file (the GPL needs it)" }
}
$menuZip = "farplane-menus-$(Get-Version "$menu\addons\vanacore\chadcoremenu\chadcoremenu.lua" "addon\.version\s*=\s*'([\d.]+)'")-$commit.zip"
Compress-Archive -Path "$menu\*" -DestinationPath (Join-Path $out $menuZip)
Remove-Item $ui, $menu -Recurse -Force

[ordered]@{
  tag = $Tag
  files = @($uiZip, $menuZip | ForEach-Object {
      [ordered]@{ name = $_; sha256 = (Get-FileHash (Join-Path $out $_) -Algorithm SHA256).Hash.ToLower() } })
} | ConvertTo-Json -Depth 3 | Set-Content (Join-Path $parts 'files.json')
Get-ChildItem $out | ForEach-Object { "$($_.Name)  $([math]::Round($_.Length / 1MB, 1)) MB" }
