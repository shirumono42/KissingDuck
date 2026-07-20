[CmdletBinding()]
param(
  [string]$Configuration = 'Release',
  [string]$Version = '0.1.0'
)

$ErrorActionPreference = 'Stop'
$projectRoot = Split-Path -Parent $PSScriptRoot
$buildRoot = Join-Path $projectRoot 'build'
$packageRoot = Join-Path $buildRoot 'package'
$bundleSource = Join-Path $buildRoot 'out\KissingDuck.vst3'
$packageName = "KissingDuck-$Version-win64"
$stagingRoot = Join-Path $packageRoot $packageName
$archivePath = Join-Path $packageRoot "$packageName.zip"

if (-not (Test-Path -LiteralPath $bundleSource)) {
  throw "VST3 bundleがありません。先に${Configuration}ビルドを実行してください: $bundleSource"
}

$resolvedPackageRoot = [System.IO.Path]::GetFullPath($packageRoot)
$resolvedBuildRoot = [System.IO.Path]::GetFullPath($buildRoot)
if (-not $resolvedPackageRoot.StartsWith($resolvedBuildRoot, [System.StringComparison]::OrdinalIgnoreCase)) {
  throw "配布先がbuildディレクトリ外です。安全のため停止します: $resolvedPackageRoot"
}

New-Item -ItemType Directory -Force -Path $packageRoot | Out-Null
if (Test-Path -LiteralPath $stagingRoot) {
  Remove-Item -LiteralPath $stagingRoot -Recurse -Force
}
if (Test-Path -LiteralPath $archivePath) {
  Remove-Item -LiteralPath $archivePath -Force
}

New-Item -ItemType Directory -Path $stagingRoot | Out-Null
Copy-Item -LiteralPath $bundleSource -Destination $stagingRoot -Recurse
Get-ChildItem -LiteralPath (Join-Path $stagingRoot 'KissingDuck.vst3') -Recurse -Filter '*.pdb' |
  Remove-Item -Force
Copy-Item -LiteralPath (Join-Path $projectRoot 'LICENSE') -Destination $stagingRoot
Copy-Item -LiteralPath (Join-Path $projectRoot 'THIRD_PARTY_NOTICES.md') -Destination $stagingRoot
Copy-Item -LiteralPath (Join-Path $projectRoot 'README.md') -Destination $stagingRoot
Copy-Item -LiteralPath (Join-Path $projectRoot 'README.ja.md') -Destination $stagingRoot
Copy-Item -LiteralPath (Join-Path $projectRoot 'licenses') -Destination $stagingRoot -Recurse

Compress-Archive -LiteralPath $stagingRoot -DestinationPath $archivePath -CompressionLevel Optimal
$hash = (Get-FileHash -LiteralPath $archivePath -Algorithm SHA256).Hash.ToLowerInvariant()
Set-Content -LiteralPath "$archivePath.sha256" -Value "$hash  $packageName.zip" -Encoding ascii

Write-Host "配布ZIPを作成しました: $archivePath"
Write-Host "SHA256: $hash"
Write-Host 'StandaloneはASIO再配布条件の追加監査が完了するまで配布物へ含めません。'
