$ErrorActionPreference = 'Stop'
$pin = (Get-Content -LiteralPath "$PSScriptRoot/coost.rev" -Raw).Trim()
if ($pin -cnotmatch '^[0-9a-f]{40}$') {
    throw 'Expected a full lowercase Git commit ID in scripts/coost.rev.'
}

$coost = Join-Path $PSScriptRoot '../../coost'
if (!(Test-Path -LiteralPath "$coost/.git")) {
    throw 'Expected a coost checkout at ../coost. See Build and run in README.md.'
}
$head = git -C $coost rev-parse --verify HEAD
if ($LASTEXITCODE -ne 0 -or $head -ne $pin) {
    throw "Expected coost $pin at ../coost, found $head. See Build and run in README.md."
}
$changes = git -C $coost status --porcelain --untracked-files=normal
if ($LASTEXITCODE -ne 0 -or $changes) {
    throw 'Cannot confirm a clean ../coost checkout. Use a fresh workspace for verification.'
}
Write-Output "Verified clean coost checkout at $pin"
