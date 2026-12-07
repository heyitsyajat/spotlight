# Writes bin\versao.txt on every build (build.cmd): line 1 the latest published version, line 2 the
# commit compiled, line 3 the date. Without gh or the network it keeps the version already in the file.
$ErrorActionPreference = 'SilentlyContinue'
$root = Split-Path $PSScriptRoot -Parent
$f = Join-Path $root 'bin\versao.txt'
$tag = ''
if (Get-Command gh) {
    $tags = @(gh release list -R heyitsyajat/spotlight --limit 100 --json tagName --jq '.[].tagName' 2>$null)
    $tag = @($tags | Where-Object { $_ -match '^v?\d+\.\d+\.\d+$' } | Select-Object -First 1)
}
if (-not $tag -and (Test-Path $f)) { $tag = (@(Get-Content $f))[0].Trim() }
if (-not $tag) { $tag = 'v1.0.0' }
$sha = (git -C $root rev-parse HEAD 2>$null)
if ($sha) { $sha = $sha.Trim() } else { $sha = '' }
Set-Content -Encoding utf8 $f @($tag, $sha, (Get-Date -Format 'yyyy-MM-dd HH:mm'))
