param(
    [string]$Executable = "$PSScriptRoot/../build/mingw/x86_64/release/crash_report.exe",
    [ValidateSet('assert', 'check')][string[]]$Scenarios = @('assert', 'check'),
    [string]$ReportRoot = "$PSScriptRoot/../build"
)

$ErrorActionPreference = 'Stop'
$executablePath = (Resolve-Path -LiteralPath $Executable).Path
$runDir = Join-Path $ReportRoot ("crash-report-" + [guid]::NewGuid().ToString('N'))
$runDir = (New-Item -ItemType Directory -Path $runDir).FullName

foreach ($scenario in $Scenarios) {
    $stderr = Join-Path $runDir "$scenario.stderr.txt"
    $process = Start-Process -FilePath $executablePath -WorkingDirectory $runDir `
        -ArgumentList "--scenario=$scenario", "--log_dir=$scenario" `
        -RedirectStandardError $stderr -WindowStyle Hidden -PassThru

    try {
        if (!$process.WaitForExit(30000)) {
            $process.Kill()
            $process.WaitForExit()
            throw "$scenario timed out"
        }
        if ($process.ExitCode -eq 0) {
            throw "$scenario unexpectedly exited successfully"
        }

        $report = Join-Path $runDir "$scenario/crash_report.fatal"
        $diagnostic = if ($scenario -eq 'assert') { 'runtime_assert failed' } else { 'check failed!' }
        if (!(Select-String -LiteralPath $report -SimpleMatch $diagnostic -Quiet) -or
            !(Select-String -LiteralPath $report -Pattern '^[0-9A-Fa-f]+ \(' -Quiet)) {
            throw "$scenario did not write the expected diagnostic and stack frames to $report"
        }

        Write-Output "$scenario exited with code $($process.ExitCode). Crash report: $report"
    } finally {
        $process.Dispose()
    }
}
