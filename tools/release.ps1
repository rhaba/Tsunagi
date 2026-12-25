#Requires -Version 7
<#
Makes a Tsunagi release's files in build\dist, on GitHub (.github\workflows\release.yaml) and on a PC the same way:

  Tsunagi-<version>.zip    the player's folder, Tsunagi\ at its top: build-release.bat's package, with Tsunagi App,
                           FarplaneUI and the themed menus (third_party\farplane) in it
  TsunagiInstaller.exe     its installer (installer\vanacore.iss), always by this name: the App's update looks for it
  SHA256SUMS.txt           both files' SHA-256
  notes.md                 the release's text: CHANGELOG.md's section for the version

  pwsh tools\release.ps1             a trial: a version that isn't ready to release only gets a warning
  pwsh tools\release.ps1 -Release    stops unless version.hpp and CHANGELOG.md are ready (Test-Version)
  -NoInstaller                       without the installer (Inno Setup 6.6 or newer isn't there)

It uploads and publishes nothing. The files aren't signed: Tsunagi has no certificate (docs\reference.md, A release).
#>
param([switch]$Release, [switch]$NoInstaller)
$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot
$stage = Join-Path $root 'build\package\Tsunagi'
$dist = Join-Path $root 'build\dist'

# build-release.bat rebuilds build\Release from clean: never a copy somebody plays from
foreach ($own in 'servers', 'login', 'vanacore.ini') {
  if (Test-Path (Join-Path $root "build\Release\$own")) {
    throw "build\Release has a player's own $own in it, and a release rebuilds that folder. Use another checkout (git worktree add)."
  }
}

# ---- The version and its notes
$source = Get-Content (Join-Path $root 'src\shared\vanacore\version.hpp') -Raw
$version = [regex]::Match($source, 'kVersion\[\] = L"(\d+\.\d+\.\d+)"').Groups[1].Value
if (-not $version) { throw 'No kVersion of three numbers in src\shared\vanacore\version.hpp' }
$changelog = Get-Content (Join-Path $root 'CHANGELOG.md') -Raw
$base = [regex]::Match($changelog, 'based on VanaCore (\d+\.\d+\.\d+)').Groups[1].Value
if (-not $base) { throw "CHANGELOG.md's first lines don't say which VanaCore Tsunagi is based on" }
$notes = [regex]::Match($changelog, "(?ms)^## $([regex]::Escape($version))[ \t]*\r?\n(.*?)(?=^## |\z)").Groups[1].Value.Trim()
$problems = @(
  # (VanaCore's versions up to there are its own, with tags of their own in this repository)
  if ([version]$version -le [version]$base) { "version.hpp says $version, a VanaCore version: Tsunagi's must be above $base" }
  if (-not $notes) { "CHANGELOG.md has no section for $version" }
)
if ($problems -and $Release) { throw ($problems -join '; ') }
$problems | ForEach-Object { Write-Warning $_ }

# ---- FarplaneUI's and the menus' zips (third_party\farplane\README.md), before the build: a missing one stops here
$parts = Join-Path $root 'third_party\farplane'
$wanted = Get-Content (Join-Path $parts 'files.json') -Raw | ConvertFrom-Json
New-Item -ItemType Directory (Join-Path $parts 'bin') -Force | Out-Null
$zips = foreach ($file in $wanted.files) {
  $zip = Join-Path $parts "bin\$($file.name)"
  if (-not (Test-Path $zip)) {
    Invoke-WebRequest "https://github.com/rhaba/Tsunagi/releases/download/$($wanted.tag)/$($file.name)" -OutFile "$zip.part"
    Move-Item "$zip.part" $zip
  }
  if ((Get-FileHash $zip -Algorithm SHA256).Hash -ne $file.sha256) { throw "$zip isn't the file files.json names: delete it, or run pack_farplane.ps1" }
  $zip
}

# ---- Tsunagi, then its App into the package
# (without PowerShell 7's module path: the Windows PowerShell the batch file runs would load 7's modules, and fail)
$modules = $env:PSModulePath
$env:PSModulePath = $null
try { & cmd /c (Join-Path $root 'build-release.bat') } finally { $env:PSModulePath = $modules }
if ($LASTEXITCODE) { throw 'build-release.bat failed' }
$vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
$msbuild = & $vswhere -latest -prerelease -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -find 'MSBuild\**\Bin\MSBuild.exe' |
  Select-Object -First 1
& $msbuild (Join-Path $root 'app\VanaCoreApp.sln') -t:Rebuild -p:Configuration=Release -p:Platform=x86 -m -v:minimal -nologo
if ($LASTEXITCODE) { throw "Tsunagi App's build failed" }
Copy-Item (Join-Path $root 'app\build\Release\TsunagiApp.exe'), (Join-Path $root 'app\build\Release\TsunagiApp.dll') $stage

$zips | ForEach-Object { Expand-Archive $_ $stage -Force }
# The C++ runtime FarplaneUI needs, beside it: a player may not have the 32-bit one
$vs = & $vswhere -latest -prerelease -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
$crt = Get-ChildItem "$vs\VC\Redist\MSVC\1*\x86\Microsoft.VC*.CRT" -Directory | Select-Object -Last 1
Copy-Item "$crt\msvcp140.dll", "$crt\vcruntime140.dll" "$stage\plugins\vanacore"
Add-Content "$stage\scripts\boot.txt" "`r`n# FarplaneUI (/fpui) and the game's menus in its themes (/cmenu)`r`n/plugin load FarplaneUI`r`n/addon load chadcoremenu vanacore" -Encoding utf8NoBOM

# ---- What must be in it, and what must never be
foreach ($file in 'Tsunagi.exe', 'VanaCore.Core.dll', 'LuaCore.dll', 'TsunagiApp.exe', 'TsunagiApp.dll', 'dlss\VanaCore.Dlss.exe',
    'scripts\boot.txt', 'vanacore.example.ini', 'LICENSE.txt', 'LICENSING.md', 'THIRD_PARTY_NOTICES.md',
    'plugins\vanacore\FarplaneUI.dll', 'resources\farplaneui\fonts\OFL-Inter.txt', 'licenses\FarplaneUI\LICENSE',
    'addons\vanacore\chadcoremenu\chadcoremenu.lua', 'addons\vanacore\chadcoremenu\LICENSE',
    'addons\ashita\beastvoice\beastvoice.lua', 'addons\ashita\beastvoice\LICENSE') {
  if (-not (Test-Path (Join-Path $stage $file))) { throw "The package has no $file" }
}
# DLSS 5 (NVIDIA's, not out yet), a player's settings and logins, and the addons with no licence to pass them on (the auction house, ZoneMusic)
$never = 'nvngx_dlssnr.dll', 'vanacore.ini', 'server.ini', 'trust.ini', 'auctionhouse-vanacore', 'zonemusic', 'ZMHelper.dll'
$found = @(Get-ChildItem $stage -Recurse -Force | Where-Object Name -in $never)
if ($found) { throw "The package has what must never be released: $($found.FullName -join ', ')" }

# ---- The files
if (Test-Path $dist) { Remove-Item $dist -Recurse -Force }
New-Item -ItemType Directory $dist | Out-Null
Compress-Archive -Path $stage -DestinationPath (Join-Path $dist "Tsunagi-$version.zip")
if (-not $NoInstaller) {
  $iscc = Join-Path ${env:ProgramFiles(x86)} 'Inno Setup 6\ISCC.exe'
  if (-not (Test-Path $iscc)) { throw 'Inno Setup 6 is missing (jrsoftware.org): install it, or use -NoInstaller' }
  & $iscc /Q "/DVersion=$version" "/DSource=$stage" "/O$dist" (Join-Path $root 'installer\vanacore.iss')
  if ($LASTEXITCODE) { throw 'Inno Setup failed' }
}
Get-ChildItem $dist -File | ForEach-Object { "$((Get-FileHash $_ -Algorithm SHA256).Hash.ToLower())  $($_.Name)" } |
  Set-Content (Join-Path $dist 'SHA256SUMS.txt')
"$notes`n`nTsunagi is based on [VanaCore](https://github.com/CatsAndBoats/VanaCore) $base." | Set-Content (Join-Path $dist 'notes.md')
"Tsunagi ${version}:"
Get-ChildItem $dist | ForEach-Object { "  $($_.Name)  $([math]::Round($_.Length / 1MB, 1)) MB" }
