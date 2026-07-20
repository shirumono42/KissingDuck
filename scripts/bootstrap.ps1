[CmdletBinding()]
param()

$ErrorActionPreference = 'Stop'
$projectRoot = Split-Path -Parent $PSScriptRoot
$iPlugRoot = Join-Path $projectRoot 'external\iPlug2'
$sdkRoot = Join-Path $iPlugRoot 'Dependencies\IPlug\VST3_SDK'
$sdkTag = 'v3.8.0_build_66'
$sdkCommit = '9fad9770f2ae8542ab1a548a68c1ad1ac690abe0'

if (-not (Test-Path (Join-Path $iPlugRoot 'iPlug2.cmake'))) {
  throw 'iPlug2がありません。git submodule update --init --recursive を実行してください。'
}

$sdkInterface = Join-Path $sdkRoot 'pluginterfaces\vst\ivstaudioprocessor.h'
if (Test-Path $sdkInterface) {
  Write-Host 'VST3 SDKは準備済みです。既存ディレクトリは変更しません。'
  exit 0
}

$placeholder = Join-Path $sdkRoot 'README.md'
if (Test-Path $placeholder) {
  Remove-Item -LiteralPath $placeholder
}

if (Test-Path $sdkRoot) {
  $remaining = Get-ChildItem -LiteralPath $sdkRoot -Force
  if ($remaining.Count -ne 0) {
    throw "VST3 SDKディレクトリが空ではありません。安全のため停止します: $sdkRoot"
  }
  Remove-Item -LiteralPath $sdkRoot
}

Write-Host "MIT版VST3 SDK $sdkTag を取得します。"
git clone --branch $sdkTag --single-branch --depth 1 `
  https://github.com/steinbergmedia/vst3sdk.git $sdkRoot
if ($LASTEXITCODE -ne 0) { throw 'VST3 SDKのcloneに失敗しました。' }

git -C $sdkRoot submodule update --init --depth 1 pluginterfaces base public.sdk cmake
if ($LASTEXITCODE -ne 0) { throw 'VST3 SDK submoduleの取得に失敗しました。' }

$actualCommit = (git -C $sdkRoot rev-parse HEAD).Trim()
if ($actualCommit -ne $sdkCommit) {
  throw "VST3 SDKのrevisionが一致しません。期待値=$sdkCommit 実際=$actualCommit"
}

$licensePath = Join-Path $sdkRoot 'LICENSE.txt'
if (-not (Test-Path $licensePath)) {
  throw 'VST3 SDKのLICENSE.txtがありません。'
}
$licenseText = Get-Content -Raw -LiteralPath $licensePath
if ($licenseText -notmatch 'MIT License') {
  throw 'VST3 SDKがMIT Licenseであることを確認できません。'
}

# iPlug2 tracks a placeholder README at this path while ignoring the downloaded
# SDK contents. Restore that one tracked file so the iPlug2 submodule stays clean.
git -C $iPlugRoot checkout -- Dependencies/IPlug/VST3_SDK/README.md
if ($LASTEXITCODE -ne 0) { throw 'iPlug2のVST3 SDK placeholder復元に失敗しました。' }

Write-Host "VST3 SDKを検証しました: $actualCommit (MIT License)"
