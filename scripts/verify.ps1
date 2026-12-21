#requires -Version 7.2
[CmdletBinding()]
param(
    [Parameter(Mandatory)][ValidateSet('mingw', 'msvc')][string]$Toolchain,
    [ValidateSet('regular', 'long')][string]$Group = 'regular',
    [switch]$CatalogOnly
)

$ErrorActionPreference = 'Stop'
if (!$IsWindows) { throw 'Verification requires Windows x64.' }
$Toolchain = $Toolchain.ToLowerInvariant()
$Group = $Group.ToLowerInvariant()
$root = (Resolve-Path "$PSScriptRoot/..").Path
$build = Join-Path $root "build/verify/$Toolchain"
$reports = Join-Path $build ("reports/$Group/" + [guid]::NewGuid().ToString('N'))
$results = [Collections.Generic.List[object]]::new()

function Invoke-BuildStep($Name, [string[]]$Arguments) {
    $log = "$reports/$Name.log"
    & xmake @Arguments *> $log
    if ($LASTEXITCODE) {
        Get-Content $log -Tail 15 | Out-Host
        throw "xmake $Name failed. See $log"
    }
}

function Assert-PortFree([Net.IPEndPoint]$Endpoint, [bool]$Udp) {
    # Probe only the local endpoint used by this example.
    $type, $protocol = if ($Udp) { 'Dgram', 'Udp' } else { 'Stream', 'Tcp' }
    $socket = [Net.Sockets.Socket]::new($Endpoint.AddressFamily, $type, $protocol)
    try {
        $socket.ExclusiveAddressUse = $true
        $socket.Bind($Endpoint)
    } finally {
        $socket.Dispose()
    }
}

# coost can read its own output even when it contains illegal raw controls.
# Check the JSON syntax, decoded bytes and the exact spelling of the escapes.
function Assert-JsonString([string]$Text, [string]$Field, [string]$Expected, [string]$Encoded) {
    $doc = [System.Text.Json.JsonDocument]::Parse($Text, [System.Text.Json.JsonDocumentOptions]::new())
    try {
        $job = $doc.RootElement
        if ($job.ValueKind -eq 'Array') {
            if ($job.GetArrayLength() -ne 1) { throw 'Expected one CSV row' }
            $job = $job[0]
        }
        $value = $job.GetProperty($Field)
        if (!$Expected.Equals($value.GetString(), [StringComparison]::Ordinal)) {
            throw "Unexpected decoded value in $Field"
        }
        if (!$Encoded.Equals($value.GetRawText(), [StringComparison]::Ordinal)) {
            throw "Unexpected JSON escapes in $Field"
        }
    } finally {
        $doc.Dispose()
    }
}

function Invoke-Example {
    param(
        [string]$Target, [string[]]$Expect, [string[]]$Arguments = @(),
        [string]$Case = 'default', [int]$ExitCode = 0, [int]$Port = 0,
        [string]$Reject, [string]$LogFile,
        [string]$OutputFile, [string[]]$FileExpect
    )
    $id = "$Target-$Case"
    $record = [ordered]@{
        target = $Target
        case = $Case
        arguments = $Arguments
        expectedExit = $ExitCode
        exitCode = $null
        status = 'fail'
        reason = ''
    }
    if ($listing) {
        $registrations.Add($record)
        return
    }
    $process = [Diagnostics.Process]::new()
    $watch = [Diagnostics.Stopwatch]::StartNew()
    try {
        $exe = "$bin/$Target.exe"
        if ($Target -eq 'cli_skeleton' -and $Case -eq 'generate') {
            # --mkconf writes beside the executable. Leave the developer's config alone.
            Copy-Item -LiteralPath $exe -Destination $work
            $exe = "$work/cli_skeleton.exe"
        }
        $timeout = 30
        $info = $process.StartInfo
        $info.WorkingDirectory = $work
        $info.FileName = $exe
        if ($Target -eq 'crash_report') {
            # The launcher checks the failing child's exit code, diagnostic and stack frames.
            $timeout = 40
            $info.FileName = "$PSHOME/pwsh.exe"
            $Arguments = @('-NoProfile', '-File', "$root/examples/run-crash-report.ps1",
                '-Executable', $exe, '-Scenarios', $Case, '-ReportRoot', $reports)
        }
        foreach ($arg in $Arguments) { $info.ArgumentList.Add($arg) }
        $info.UseShellExecute = $false
        $info.CreateNoWindow = $true
        $info.RedirectStandardOutput = $true
        $info.RedirectStandardError = $true
        if ($Port) {
            $address = if ($Arguments -contains '--ipv6') { [Net.IPAddress]::IPv6Loopback } else { [Net.IPAddress]::Loopback }
            $endpoint = [Net.IPEndPoint]::new($address, $Port)
            Assert-PortFree $endpoint ($Target -eq 'udp_echo')
        }
        [void]$process.Start()
        $stdout = $process.StandardOutput.ReadToEndAsync()
        $stderr = $process.StandardError.ReadToEndAsync()
        $finished = $process.WaitForExit($timeout * 1000)
        if (!$finished) {
            $process.Kill($true)
            if (!$process.WaitForExit(5000)) { throw 'Could not stop the process tree' }
        }
        $record.exitCode = $process.ExitCode
        $output = $stdout.GetAwaiter().GetResult() + [Environment]::NewLine + $stderr.GetAwaiter().GetResult()
        Set-Content -LiteralPath "$reports/$id.log" -Value $output
        if (!$finished) { throw "Timed out after $timeout seconds" }
        if ($Port) { Assert-PortFree $endpoint ($Target -eq 'udp_echo') }
        if ($record.exitCode -ne $ExitCode) { throw "Expected exit $ExitCode, got $($record.exitCode)" }
        $output = $output -replace '\x1b\[[0-9;]*m', ''
        if ($OutputFile) {
            $saved = Get-Content -LiteralPath "$work/$OutputFile" -Raw
            foreach ($part in $FileExpect) {
                if (!$saved.Contains($part)) { throw "Missing content in ${OutputFile}: $part" }
            }
        }
        if ($Target -eq 'json_roundtrip' -and $Case -in 'controls', 'zero') {
            $line = ($output.TrimStart() -split '\r?\n', 2)[0]
            if ($Case -eq 'zero') {
                Assert-JsonString $line name "A`0B" '"A\u0000B"'
            } else {
                Assert-JsonString $line name "A`u{1}B`u{1f}`n`t" '"A\u0001B\u001f\n\t"'
            }
        }
        if ($Target -eq 'csv_to_json' -and $Case -eq 'controls') {
            Assert-JsonString $saved note "A`u{1}B" '"A\u0001B"'
        }
        if ($Target -eq 'metrics_service') {
            $log = Get-Content -LiteralPath "$work/build/metrics-$Case/metrics_service.log" -Raw
            if (!$log.Contains('Invalid limit, keeping 21') -or
                !$log.Contains('Metrics snapshot {"accepted":2,"rejected":2,"sum":22,"limit":21,"final":false}') -or
                !$log.Contains("Metrics snapshot $saved")) { throw 'Incomplete metrics log' }
        }
        $texts = @($output.Replace("`r`n", "`n"))
        if ($LogFile) { $texts += Get-Content "$work/$LogFile" -Raw }
        foreach ($value in $texts) {
            foreach ($part in $Expect) {
                if (!$value.Contains($part)) { throw "Missing output in console or log: $part" }
            }
            if ($Reject -and $value.Contains($Reject)) { throw "Unexpected output: $Reject" }
        }
        if ($Case -eq 'symlink' -and $output -cmatch '(?m)^SKIP symlink, Windows error (1314|50)\r?$') {
            $record.status = 'skip'
            $record.reason = $Matches[0].Trim()
        } else {
            if ($Case -eq 'symlink' -and !$output.Contains('symlink read verified')) {
                throw 'No confirmation of a successful link read'
            }
            $record.status = 'pass'
        }
    } catch {
        $record.reason = $_.Exception.Message
    } finally {
        $process.Dispose()
        $record.durationMs = $watch.ElapsedMilliseconds
        $results.Add([pscustomobject]$record)
        Write-Host "$($record.status) $id $($record.reason)"
    }
}

function Invoke-LongSuite {
    Invoke-Example coroutines_scale 'coroutines=20000 started=20000 completed=20000' -Case scale-20000 -Arguments '--count=20000'
}

function Invoke-Suite {
    Invoke-Example hello_coost 'Hello, coost!'
    Invoke-Example flags_config 'label=default count=3 workers=false'
    Invoke-Example flags_config @('label=from-config count=12 workers=true', 'arg[1]=input.txt',
        'worker 1 ready', 'worker 2 ready') -Case config -Arguments @(
        'examples/data/flags.conf', '-n=12', '--workers', 'input.txt')
    # This coost revision reports malformed flag values but exits successfully.
    Invoke-Example flags_config 'invalid value: invalid' -Case invalid -Arguments '--count=invalid' -Reject 'label='
    Invoke-Example flags_config 'label=default count=4294967295 workers=false' -Case uint32-max -Arguments '--count=4294967295'
    Invoke-Example flags_config 'out of range: 18446744069414584321' -Case uint32-overflow -Arguments '--count=18446744069414584321' -Reject 'label='
    Invoke-Example flags_config -Case lifecycle-default -Arguments 'lifecycle' -Expect @(
        'before=3 after=3', 'label=default count=3 workers=false')
    Invoke-Example flags_config -Case lifecycle-config -Arguments @('lifecycle', 'input.txt') -Expect @(
        'before=3 after=8', 'label=from-config count=8 workers=false', 'arg[0]=input.txt')
    Invoke-Example flags_config -Case lifecycle-cli -Arguments @('lifecycle', '-n=12') -Expect @(
        'before=3 after=12', 'label=from-config count=12 workers=false')
    Invoke-Example flags_config '-count,n' -Case help-hidden -Arguments @('lifecycle', '--help') -Reject '-workers'
    Invoke-Example flags_config @('-count,n', '-workers') -Case help-restored -Arguments '--help'
    Invoke-Example flags_config 'flags_config 1.0' -Case version -Arguments '--version'
    Invoke-Example flags_config 'invalid value: invalid' -Case lifecycle-invalid -Reject 'after=' -Arguments @(
        'lifecycle', '--count=invalid')
    Invoke-Example flags_config -Case lifecycle-zero -Arguments @('lifecycle', '--count=0') -ExitCode 2 -Reject 'label=' -Expect @(
        'before=3 after=0', 'count must be positive')
    Invoke-Example text_parsing @('count=42 enabled=true label=alpha,beta', 'escape round-trip and pointer format verified')
    Invoke-Example text_parsing 'count=0 enabled=false label=demo' -Case zero -Arguments ' job[0,false,demo] '
    Invoke-Example text_parsing 'Invalid record: expected job[...]' -Case pattern -Arguments 'task[1,true,x]' -ExitCode 2
    Invoke-Example text_parsing 'Invalid record: expected three nonempty fields' -Case empty -Arguments 'job[1,,x]' -ExitCode 2
    Invoke-Example text_parsing 'Invalid record: bad count' -Case number -Arguments 'job[oops,true,x]' -ExitCode 2
    Invoke-Example text_parsing 'Invalid record: bad boolean' -Case boolean -Arguments 'job[1,maybe,x]' -ExitCode 2
    Invoke-Example json_inspect @('compact and pretty verified', 'dbg(512) bytes=514',
        'dbg(513)="xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx..."', 'remove=[1,4,3] erase=[1,3,4]')
    Invoke-Example json_inspect 'full match=true prefix match=false suffix differs=true' -Case embedded-zero -Arguments '--embedded-zero'
    Invoke-Example json_inspect 'Invalid JSON: incomplete object' -Case malformed -Arguments '--invalid' -ExitCode 2
    Invoke-Example fs_deep_dive @('partial=bXY', 'entries=drafts,saved.txt', 'saved.txt=abXYe!', 'cleanup=true')
    Invoke-Example fs_deep_dive @('Cannot open drafts/note.txt', 'cleanup=true') -Case missing -Arguments '--missing' -ExitCode 2

    Invoke-Example strings_and_numbers @('self-append: abcbc / abcbc', 'binary size=5', 'invalid input detected')
    Invoke-Example strings_and_numbers @('default contains=false', 'reserved contains=false',
        'abc contains=true', 'cleared contains=false') -Case empty-pattern -Arguments '--empty-pattern'
    Invoke-Example strings_and_numbers '--stou32 boundaries verified=true' -Case stou32 -Arguments '--stou32'
    Invoke-Example strings_and_numbers '--stou64 boundaries verified=true' -Case stou64 -Arguments '--stou64'
    Invoke-Example json_roundtrip @('"enabled":true', 'JSON round-trip verified')
    if (!$listing) { Set-Content "$work/invalid.json" '{' }
    Invoke-Example json_roundtrip 'Invalid JSON:' -Case invalid -Arguments 'invalid.json' -ExitCode 2
    if (!$listing) {
        Set-Content "$work/controls.json" '{"name":"A\u0001B\u001f\n\t","retries":2}'
        Set-Content "$work/control.csv" @('name,retries,enabled,note', "sample,1,true,A`u{1}B")
        Set-Content "$work/zero.csv" @('name,retries,enabled,note', "sample,1,true,A`0B")
    }
    Invoke-Example json_roundtrip 'JSON round-trip verified' -Case zero -Arguments 'examples/data/job-controls.json'
    Invoke-Example json_roundtrip 'JSON round-trip verified' -Case controls -Arguments 'controls.json'
    Invoke-Example csv_to_json 'rows=1 roundtrip=true' -Case controls -Arguments @(
        '--input=control.csv', '--output=control.json') -OutputFile control.json
    Invoke-Example csv_to_json 'Unexpected zero byte' -Case zero -Arguments '--input=zero.csv' -ExitCode 2
    Invoke-Example checksum_manifest @('files=3 manifest_verified=true', 'cleanup=true')
    Invoke-Example checksum_manifest @('Changed: data/payload.bin', 'cleanup=true') -Case changed -Arguments '--scenario=changed' -ExitCode 2
    Invoke-Example checksum_manifest @('Missing: data/payload.bin', 'cleanup=true') -Case missing -Arguments '--scenario=missing' -ExitCode 2

    Invoke-Example csv_to_json 'rows=3 roundtrip=true' -Arguments '--output=jobs.json' -OutputFile jobs.json -FileExpect @(
        '{"name":"alpha","retries":2,"enabled":true,"note":"first job"}',
        '{"name":"beta","retries":0,"enabled":false,"note":""}',
        '{"name":"gamma","retries":10,"enabled":true,"note":"ready"}')
    Invoke-Example csv_to_json 'rows=1 roundtrip=true' -Case semicolon -Arguments @(
        '--input=examples/data/jobs-semicolon.csv', '--separator=;', '--output=other.json') -OutputFile other.json -FileExpect '"enabled":false,"note":"one,two"'
    Invoke-Example csv_to_json 'Line 3: quoted fields are unsupported' -Case quoted -ExitCode 2 -Arguments '--input=examples/data/quoted.csv'
    if (!$listing) { Set-Content "$work/bad.csv" @('name,retries,enabled,note', 'sample,abc,true,') }
    Invoke-Example csv_to_json 'Line 2: expected retries 0..10' -Case number -ExitCode 2 -Arguments '--input=bad.csv'
    if (!$listing) { Set-Content "$work/bad.csv" @('name,retries,enabled,note', 'sample,3,,') }
    Invoke-Example csv_to_json 'Line 2: invalid enabled flag' -Case empty -ExitCode 2 -Arguments '--input=bad.csv'
    Invoke-Example csv_to_json 'Cannot write file:' -Case write-error -ExitCode 1 -Arguments '--output=no-directory/jobs.json'
    Invoke-Example csv_to_json 'Output already exists:' -Case existing -ExitCode 2 -Arguments '--output=jobs.json'

    Invoke-Example json_validate 'jobs=1 errors=0'
    Invoke-Example json_validate 'jobs=3 errors=0' -Case converted -Arguments '--input=jobs.json'
    $errors = @('$.name: required', '$.retries: expected 0..10', '$.enabled: expected boolean', 'jobs=1 errors=3')
    Invoke-Example json_validate ($errors -join "`n") -Case violations -ExitCode 2 -Arguments '--input=examples/data/invalid-job.json'
    Invoke-Example json_validate '$: invalid JSON' -Case syntax -ExitCode 2 -Arguments '--input=invalid.json'

    Invoke-Example cli_skeleton 'label=from-file input=examples/data/jobs.csv lines=4' -Case config -Arguments @(
        'examples/data/cli.conf', '--log_dir=cli') -LogFile 'cli/cli_skeleton.log'
    Invoke-Example cli_skeleton @('-input,i', '-label', '-mkconf') -Case help -Arguments '--help'
    Invoke-Example cli_skeleton 'cli_skeleton 1.0' -Case version -Arguments '--version'
    Invoke-Example cli_skeleton -Case generate -Arguments '--mkconf' -OutputFile cli_skeleton.conf -FileExpect @(
        'input = examples/data/job.json', 'label = sample')
    Invoke-Example cli_skeleton 'label=sample input=examples/data/job.json lines=5' -Case generated -Arguments 'cli_skeleton.conf'
    Invoke-Example cli_skeleton 'Cannot open input:' -Case missing -Arguments '--input=missing.txt' -ExitCode 2

    Invoke-Example logging @('Logging example started', 'Sample warning') -Reject 'Debug message' -Arguments @(
        '--min_log_level=1', '--log_dir=normal') -LogFile 'normal/logging.log'
    Invoke-Example logging 'Cannot open missing.txt' -Case missing -ExitCode 2 -Arguments @(
        '--input=missing.txt', '--log_dir=missing') -LogFile 'missing/logging.log'
    Invoke-Example logging 'rotation verified: archives=2 batches=3,4' -Case rotation -Arguments '--log_rotation'
    Invoke-Example log_sink 'markers=3 local=false'
    Invoke-Example log_sink 'markers=3 local=true' -Case local -Arguments '--local'
    Invoke-Example hash_streaming @('verified bytes=0 chunk sizes=1,7,63,64,65,256',
        'verified bytes=256 chunk sizes=1,7,63,64,65,256', 'SHA-256 Base64=QK/y6dLYki5Hr9RkjmlnSXFYeF+9Hahw5xECZr+USIA=')
    Invoke-Example config_reload @('applied version=1 workers=2', 'unchanged version=1 workers=2',
        'applied version=2 workers=4', 'invalid settings version=2 workers=4',
        'invalid types version=2 workers=4', 'invalid JSON version=2 workers=4',
        'applied version=3 workers=6', 'scheduler stopped, cleanup=true')
    foreach ($scenario in 'assert', 'check') {
        Invoke-Example crash_report @("$scenario exited with code", 'crash_report.fatal') -Case $scenario
    }

    Invoke-Example coroutines_basic 'Sum of squares over two passes: 28'
    Invoke-Example coroutines_sync 'count=400 signaled=true timed_out=true reused=true'
    Invoke-Example coroutines_advanced @('on_stack=true', 'resumed=true timer_timeout=true io_timeout=true')
    foreach ($n in 1, 2) {
        $mode = @{ Case = "sched-$n"; Arguments = @("--co_sched_num=$n") }
        Invoke-Example worker_pool @("schedulers=$n", 'close=empty full=true consumers=4 unique=1000 remaining=0',
            'close=nonempty full=true consumers=4 unique=1000 remaining=0') @mode
        Invoke-Example resource_pool @("schedulers=$n reused=8", 'created=', 'destroyed=') @mode
        Invoke-Example coroutine_timeout @("schedulers=$n", 'early ready=true observed=42 worker_result=42',
            'late ready=false observed=0 worker_result=42') @mode
    }
    Invoke-Example coroutines_sleep @('co::sleep start peer end', 'time::sleep start end peer')
    Invoke-Example coroutines_scale 'coroutines=256 started=256 completed=256'
    Invoke-Example coroutines_scale 'Use --count=1..20000' -Case zero -Arguments '--count=0' -ExitCode 2
    Invoke-Example coroutines_scale 'Use --count=1..20000' -Case oversized -Arguments '--count=20001' -ExitCode 2
    Invoke-Example threads_and_atomics @('processed=4000', 'winners=1')
    Invoke-Example timers_and_jobs @('run_in #1', 'run_every #2', 'completed=true')
    Invoke-Example timers_and_jobs @('run_at #1', 'run_daily #1', 'completed=true') -Case calendar -Arguments '--calendar'

    Invoke-Example json_struct 'round-trip={"name":"Ada","number":7}'
    Invoke-Example files_and_paths @('binary read verified', 'cleanup=true')
    Invoke-Example files_and_paths 'cleanup=true' -Case symlink -Arguments '--symlink'
    Invoke-Example system_info @('Windows 64-bit', 'environment restored, SIGTERM handled', 'coost-local-command')
    Invoke-Example memory_and_containers @('3 objects destroyed', 'static object destroyed')
    Invoke-Example memory_and_containers 'list=4 keys=3 counts=1,1,2 destroyed=3' -Case stl -Arguments '--stl'
    Invoke-Example encoding_and_hashes @('Base64=AP8QQQ==', 'hash vectors and network bytes verified')
    Invoke-Example random_values @('1000 rolls in [1,6]', 'hex=')
    Invoke-Example random_values 'rand and rand64 replayed 1000 steps, state advanced' -Case seeded -Arguments '--seeded'
    Invoke-Example unitest_example @('begin test: paths', 'begin test: strings', 'All tests passed!')
    Invoke-Example unitest_example @('wrong_extension', 'failed: .json vs .txt', '1 case from 1 test failed') -Case failure -Arguments @('--paths', '--demo_failure') -ExitCode 1
    Invoke-Example unitest_async @('begin test: async_results', 'squares_in_input_order', 'All tests passed!')
    Invoke-Example unitest_async @('wrong_total', 'failed: 30 vs 31', '1 case from 1 test failed') -Case failure -Arguments '--demo_failure' -ExitCode 1
    Invoke-Example benchmark_example @('verified matches=32', '|  append', 'reserve_then_append', 'scan_bytes', 'find_each')

    # Reuse the same ports on the second pass to catch shutdown problems.
    foreach ($round in 1, 2) {
        Invoke-Example socket_tcp @('bytes=14', 'idle timeout=true peer EOF=true') -Port 24601 -Case "tcp-$round"
        Invoke-Example udp_echo @('bytes=3', 'bytes=9', 'two echoes verified, idle timeout=true') -Port 24602 -Case "udp-$round"
        Invoke-Example udp_echo @('UDP loopback=::1', 'bytes=3', 'bytes=9', 'two echoes verified, idle timeout=true') -Port 24612 -Case "udp6-$round" -Arguments @('--ipv6', '--port=24612')
        Invoke-Example tcp_lifecycle @('accepted=3 new connection rejected=true', 'EOF=3 active=0',
            'EOF=1 active=0', 'same port restart=true') -Port 24607 -Case "lifecycle-$round"
        Invoke-Example retry_backoff @('retry after 25 ms', 'retry after 50 ms',
            'connected on attempt=2 offline attempts=3') -Port 24609 -Case "retry-$round"
        Invoke-Example binary_protocol 'partial reads, version, type, EOF and size limit verified=true' -Port 24610 -Case "frames-$round"
        Invoke-Example rpc_multi_service 'clients=3 service calls=6 pong and unknown method verified=true' -Port 24608 -Case "services-$round"
        Invoke-Example rpc_timeout @('timeout=true entered=true reply="unchanged"', 'reconnected={"res":"pong"}',
            'late_finished=true final={"res":"pong"}', 'receive error logged=true') -Port 24611 -Case "timeout-$round"
        Invoke-Example tcp_echo '127.0.0.1 clients=3 requests_per_client=3 verified=true' -Port 24603 -Case "ipv4-$round"
        Invoke-Example tcp_echo '::1 clients=3 requests_per_client=3 verified=true' -Port 24613 -Case "ipv6-$round" -Arguments @('--ipv6', '--port=24613')
        Invoke-Example rpc_manual @('"reply":"hello"', 'api not found', 'after shutdown="unchanged"') -Port 24604 -Case "rpc-$round"
        foreach ($mode in 'idle', 'active') {
            $params = @('examples/data/metrics.conf', "--log_dir=build/metrics-$mode-$round")
            $active = $mode -eq 'active'
            if ($active) { $params += '--active' }
            $state = $active.ToString().ToLowerInvariant()
            $snapshot = if ($active) {
                '{"accepted":3,"rejected":2,"sum":23,"limit":21,"final":true}'
            } else {
                '{"accepted":2,"rejected":2,"sum":22,"limit":21,"final":true}'
            }
            Invoke-Example metrics_service @('invalid update preserved limit=true', 'periodic snapshot verified=true',
                "entered=$state refused=true delivered=$state final snapshot verified=true", 'metrics service verified=true') `
                -Case "$mode-$round" -Port 24614 -Arguments $params -OutputFile 'build/metrics.json' -FileExpect $snapshot
        }
        Invoke-Example rpc_generated 'Hello, Ada #7' -Port 24605 -Case "rpc-$round"
        Invoke-Example json_service @('loopback port=24606', 'Hello, Ada', 'name must be a nonempty string',
            'service stopped, verified=true') -Port 24606 -Case "service-$round"
        Invoke-Example json_service @('loopback port=24616', 'Welcome, Ada', 'name must be a nonempty string',
            'service stopped, verified=true') -Port 24616 -Case "config-$round" -Arguments @('examples/data/service.conf', '--port=24616')
    }
}

$previousConfig = $env:XMAKE_CONFIGDIR
Push-Location $root
try {
    New-Item -ItemType Directory -Path $reports -Force | Out-Null
    Write-Host "Reports: $reports"
    & "$PSScriptRoot/check-coost.ps1"
    $env:XMAKE_CONFIGDIR = $build
    $options = @('f', '-m', 'release', '-o', "build/verify/$Toolchain")
    if ($Toolchain -eq 'mingw') {
        $gcc = (Get-Command g++ -CommandType Application | Select-Object -First 1).Source
        $sdk = Split-Path (Split-Path $gcc)
        $options += @('-p', 'mingw', '-a', 'x86_64', "--mingw=$sdk")
        $bin = "$build/mingw/x86_64/release"
        $compiler = "MinGW-w64 GCC $(& $gcc -dumpfullversion)"
    } else {
        $options += @('-p', 'windows', '-a', 'x64')
        $bin = "$build/windows/x64/release"
    }
    Invoke-BuildStep configure $options
    if ($Toolchain -eq 'msvc') {
        $details = (xmake show -t hello_coost) -replace '\x1b\[[0-9;]*m', ''
        $cl = ($details -match 'compiler \(cxx\):') -replace '^.*\(cxx\):\s*', ''
        $compiler = "MSVC $((Get-Item -LiteralPath $cl).VersionInfo.FileVersion)"
    }
    Write-Host "$compiler Windows x64 Release"
    # Expand the same loops and arguments used during execution.
    $listing = $true
    $registrations = [Collections.Generic.List[object]]::new()
    Invoke-Suite
    $regularCases = $registrations.ToArray()
    $registrations.Clear()
    Invoke-LongSuite
    $longCases = $registrations.ToArray()
    $listing = $false
    & "$PSScriptRoot/check-catalog.ps1" -Regular $regularCases -Long $longCases
    if ($CatalogOnly) { return }
    $work = "$reports/work"
    New-Item -ItemType Directory -Path "$work/examples" -Force | Out-Null
    Copy-Item examples/data "$work/examples" -Recurse

    if ($Group -eq 'long') {
        $planned = $longCases
        $loadTargets = @($planned.target | Sort-Object -Unique)
        Invoke-BuildStep build (@('build', '-j', '6') + $loadTargets)
        Invoke-LongSuite
    } else {
        $planned = $regularCases
        Invoke-BuildStep build @('build', '-j', '6')
        if (!(Test-Path "$build/generated/messages.h")) { throw 'Missing generated header' }
        Invoke-Suite
    }
    $covered = @($results | Select-Object -ExpandProperty target | Sort-Object -Unique)
    $summary = [ordered]@{
        toolchain = $Toolchain
        compiler = $compiler
        configuration = 'Windows x64 Release'
        xmake = (xmake --version | Select-Object -First 1) -replace '\x1b\[[0-9;]*m', ''
        coost = (Get-Content scripts/coost.rev -Raw).Trim()
        group = $Group
        selected = $results.Count
        targets = $covered.Count
        pass = @($results.Where({ $_.status -eq 'pass' })).Count
        skip = @($results.Where({ $_.status -eq 'skip' })).Count
        fail = @($results.Where({ $_.status -eq 'fail' })).Count
        results = $results
    }
    $summary | ConvertTo-Json -Depth 5 | Set-Content "$reports/summary.json"
    Write-Host "Group $Group, targets $($summary.targets), selected $($summary.selected), passed $($summary.pass), skipped $($summary.skip), failed $($summary.fail)"
    $expected = @($planned | ForEach-Object { "$($_.target)-$($_.case)" })
    $actual = @($results | ForEach-Object { "$($_.target)-$($_.case)" })
    if ($summary.selected -ne $planned.Count -or (Compare-Object $expected $actual -CaseSensitive)) {
        throw 'Reported scenarios differ from the catalog'
    }
    if ($summary.fail) { throw "Example verification failed. See $reports/summary.json" }
} catch {
    if (Test-Path -LiteralPath $reports) {
        [ordered]@{
            toolchain = $Toolchain
            group = $Group
            error = $_.Exception.Message
            completed = $results
        } | ConvertTo-Json -Depth 5 | Set-Content "$reports/failure.json"
    }
    throw
} finally {
    $env:XMAKE_CONFIGDIR = $previousConfig
    Pop-Location
}
