param([Parameter(Mandatory=$true)][string]$Cache,[string]$Pack=(Join-Path $PSScriptRoot 'pack'),[switch]$UpdateProfiles)
$ErrorActionPreference='Stop'
if (!(Test-Path -LiteralPath $Cache -PathType Container)) { throw 'Choose an existing PhoenixNavcache directory.' }
$backup = Join-Path $Cache ('before-training-' + (Get-Date -Format 'yyyyMMdd-HHmmss-fff'))
$added=0
$updated=0
foreach ($key in (Get-Content -LiteralPath (Join-Path $Pack 'keys.txt'))) {
    if ($key -cnotmatch '^bc2v2_(cq|sp)\d{1,3}_[0-9a-f]{8}$') { throw 'Invalid map key' }
    foreach ($ext in 'learn','predict') {
        $name="$key.$ext"
        $src=Join-Path (Join-Path $Pack 'navcache') $name
        $dst=Join-Path $Cache $name
        if (!(Test-Path -LiteralPath $dst)) {
            [IO.File]::Copy($src,$dst,$false)
            $added++
        } elseif ($UpdateProfiles -and $ext -eq 'predict' -and ((Get-FileHash -LiteralPath $src).Hash -ne (Get-FileHash -LiteralPath $dst).Hash)) {
            [IO.Directory]::CreateDirectory($backup) | Out-Null
            [IO.File]::Copy($dst,(Join-Path $backup $name),$false)
            [IO.File]::Copy($src,$dst,$true)
            $updated++
        }
    }
}
Write-Host "$added missing files added, $updated profiles updated. Existing .learn files preserved."
if ($updated) {Write-Host "Previous profiles saved in $backup"}
