#requires -Version 7.2
# Called after xmake configuration, with the expanded scenario lists.
param([object[]]$Regular, [object[]]$Long)
$ErrorActionPreference = 'Stop'

function Assert-Names($Label, [string[]]$Expected, [string[]]$Actual) {
    $diff = Compare-Object @($Expected) @($Actual) -CaseSensitive
    if ($diff) {
        $items = $diff | ForEach-Object { "$($_.SideIndicator) $($_.InputObject)" }
        throw "$Label mismatch (<= missing, => extra): $($items -join ', ')"
    }
}

$targets = @(Get-ChildItem examples/*.cc -File | Select-Object -ExpandProperty BaseName)
$headers = @(Get-ChildItem ../coost/include/co/*.h -File | Select-Object -ExpandProperty Name)
$listing = xmake show -l targets
if ($LASTEXITCODE) { throw 'Cannot list xmake targets' }
$names = (($listing -join ' ') -replace '\x1b\[[0-9;]*m', '').Trim() -split '\s+'
Assert-Names 'xmake' ($targets + @('libco', 'gen', 'generate_messages')) $names

$readme = Get-Content README.md -Raw
$api = Get-Content API-COVERAGE.md -Raw
$rows = [regex]::Matches($readme, '(?m)^\| \[`(\w+)`\]\(examples/(\w+)\.cc\) \|')
$catalog = foreach ($row in $rows) {
    if ($row.Groups[1].Value -cne $row.Groups[2].Value) { throw "Wrong source: $row" }
    $row.Groups[1].Value
}
Assert-Names 'README table' $targets $catalog

$index = [regex]::Matches($api, '(?m)^\| `(\w+\.h)` \|.*')
Assert-Names 'Header index' $headers ($index | ForEach-Object { $_.Groups[1].Value })
$mapped = foreach ($row in $index) {
    $links = [regex]::Matches($row.Value, '\[([^\]]+)\]\(README\.md#[^)]+\)')
    if (!$links.Count) { throw "No example for $($row.Groups[1].Value)" }
    foreach ($link in $links) { $link.Groups[1].Value -split ', | and ' }
}
Assert-Names 'API examples' $targets ($mapped | Sort-Object -Unique -CaseSensitive)

# Resolve links against the rendered Markdown so code samples are ignored.
$pages = @{}
foreach ($file in 'README.md', 'API-COVERAGE.md', 'CONTRIBUTING.md', 'AGENTS.md') {
    $pages[$file] = (ConvertFrom-Markdown -Path $file).Html
}
$count = 0
foreach ($file in $pages.Keys) {
    foreach ($link in [regex]::Matches($pages[$file], 'href="(?!https?://)([^"]+)"')) {
        $path, $anchor = $link.Groups[1].Value -split '#', 2
        if (!$path) { $path = $file }
        if (!(Test-Path -LiteralPath $path) -or
            ($anchor -and (!$pages[$path] -or !$pages[$path].Contains('id="' + $anchor + '"')))) {
            throw "Broken link in $file - $link"
        }
        ++$count
    }
}

foreach ($group in 'regular', 'long') {
    $cases = if ($group -eq 'regular') { $Regular } else { $Long }
    if (!$cases) { throw "Empty group: $group" }
    $ids = @($cases | ForEach-Object { "$($_.target)-$($_.case)" })
    Assert-Names "$group scenario IDs" ($ids | Sort-Object -Unique) $ids
    $covered = @($cases.target | Sort-Object -Unique -CaseSensitive)
    if ($group -eq 'regular') { Assert-Names 'Regular scenarios' $targets $covered }
    foreach ($name in $covered) {
        if ($name -cnotin $targets) { throw "Unknown $group target: $name" }
    }
}

foreach ($phrase in "$($targets.Count) runnable C++17 examples", "Build all $($targets.Count) examples",
         "regular group of $($Regular.Count) scenarios across all $($targets.Count) targets",
         "Long scenarios: $($Long.Count).") {
    if (!$readme.Contains($phrase)) { throw "Stale README count, expected '$phrase'" }
}
if (!$api.Contains("maps the $($headers.Count) public headers")) { throw 'Stale header count' }
Write-Host "Catalog: $($targets.Count) targets, $($headers.Count) headers, $count local links, regular $($Regular.Count), long $($Long.Count)"
