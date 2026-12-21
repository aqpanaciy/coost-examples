# coost-examples

[![Verify examples](https://github.com/aqpanaciy/coost-examples/actions/workflows/verify.yml/badge.svg?branch=main)](https://github.com/aqpanaciy/coost-examples/actions/workflows/verify.yml)
[![License: MIT](https://img.shields.io/badge/license-MIT-blue.svg)](LICENSE)

Learn [coost](https://github.com/idealvin/coost) with 47 runnable C++17 examples. Build them with xmake on Windows using MinGW-w64 or MSVC.

- [Run your first example](#build-and-run) or [verify all examples](#verify-all-examples).
- [Browse the examples](#examples) or [find an example by public header](API-COVERAGE.md).
- [Try the JSON service](#json-service) to see configuration, logging and RPC work together.

For a Russian-language guide and API reference, visit [coost-docs](https://github.com/aqpanaciy/coost-docs). The [latest book release](https://github.com/aqpanaciy/coost-docs/releases/latest) includes a printable PDF and an offline HTML edition.

## Development environment

Tested on Windows x64 in Release mode with C++17, MinGW-w64 GCC 16.2.0, xmake 3.1.2, PowerShell 7.7.0 and Git for Windows 2.56.1. Put `git`, `xmake` and the intended MinGW-w64 `g++` on `PATH`.

The network examples use loopback. For the regular suite, keep TCP ports 24601, 24603–24611, 24613, 24614 and 24616 and UDP ports 24602 and 24612 free. The IPv6 cases require `::1`. When running individual examples, select another free port with `--port`. The optional [symbolic link check](#system-and-low-level-utilities) requires permission to create links and reports a skip if Windows denies it.

## Build and run

xmake builds `libco` and the code generator from a sibling checkout at `../coost`. The [pinned revision](scripts/coost.rev) of [aqpanaciy/coost](https://github.com/aqpanaciy/coost), a fork of [idealvin/coost](https://github.com/idealvin/coost), includes the IPv6 server shutdown fix needed by the TCP echo example and regression tests for that fix. It also includes the [JSON string comparison and escaping fix](https://github.com/aqpanaciy/coost/commit/0ee31c1245c2f50e2688f0f623693f71553ce4d3), [empty substring search fix](https://github.com/aqpanaciy/coost/commit/ad332dd9e4c3bb874ee186a33f73a6b70d953aa0) and [unsigned overflow checks](https://github.com/aqpanaciy/coost/commit/dd7760f52268083d7bc876d22e754902f8e3460f).

Start in the root of a fresh copy of `coost-examples` in PowerShell. If `../coost` already exists, skip the clone and checkout commands and run the verification script below. If verification fails, use a fresh workspace to preserve your existing checkout.

```powershell
$pin = (Get-Content -LiteralPath scripts/coost.rev -Raw).Trim()
git clone https://github.com/aqpanaciy/coost.git ../coost
if ($LASTEXITCODE -ne 0) { throw 'Could not clone coost' }
git -C ../coost checkout --detach $pin
```

Verify that the sibling checkout is clean and matches the pin. Then locate the MinGW-w64 SDK from `g++`, configure xmake and run the first example. Stop if any command fails.

```powershell
.\scripts\check-coost.ps1
$mingw = Split-Path -Parent (Split-Path -Parent (Get-Command g++).Source)
xmake f -p mingw -a x86_64 -m release "--mingw=$mingw"
xmake build hello_coost
xmake run hello_coost
```

Expect `Hello, coost!`. Build all 47 examples and run both consumers of the generated header with the following commands.

```powershell
xmake build
xmake run rpc_generated
xmake run json_struct
```

The build creates `build/generated/messages.h` from [messages.proto](examples/data/messages.proto). The RPC client should receive `Hello, Ada #7`, and the JSON round-trip should preserve both fields.

## Verify all examples

Use PowerShell 7.2 or newer on Windows x64. Start with the pinned sibling checkout described in [Build and run](#build-and-run). For MinGW-w64, put the intended `g++` on `PATH`. For MSVC, install Visual Studio or Build Tools with the x64 C++ tools and Windows SDK. The MSVC run was tested with compiler version 19.52.37032.

Run either command from the repository root. Run them sequentially if you use both compilers because the network checks reuse the same loopback ports.

```powershell
pwsh -NoProfile -File scripts/verify.ps1 -Toolchain mingw
pwsh -NoProfile -File scripts/verify.ps1 -Toolchain msvc
```

To check the catalog without compiling or running examples, use the following command.

```powershell
pwsh -NoProfile -File scripts/verify.ps1 -Toolchain mingw -CatalogOnly
```

[The catalog check](scripts/check-catalog.ps1) runs after xmake configuration for both groups. It compares xmake targets with source names, the README table, [header index](API-COVERAGE.md) and registered scenarios. It checks local links, heading anchors and documented counts. The full run also compares the reported scenario IDs against the selected group.

Each full invocation checks the coost revision and working tree, configures an isolated xmake build under `build/verify/<toolchain>/` and runs the regular group of 126 scenarios across all 47 targets. Explicitly passing `-Group regular` has the same effect. The runner compares output and exit codes, including the invalid flag, intentional unit test failure and both crash reports. Each process has a 30-second limit. Each crash launcher gets 40 seconds to check its child and report. Network scenarios run twice, with a check that each port can be bound before and after each run.

Long scenarios: 1. Run this group separately to build only [coroutines_scale](#coroutine-load) and its dependencies and check 20,000 coroutines. The default GitHub Actions jobs run the regular group.

```powershell
pwsh -NoProfile -File scripts/verify.ps1 -Toolchain mingw -Group long
pwsh -NoProfile -File scripts/verify.ps1 -Toolchain msvc -Group long
```

The script prints the run directory under `build/verify/<toolchain>/reports/<group>/<run-id>/`. Inspect `summary.json` for the compiler, revision, group, target count, scenario results and failure reasons. The `selected` count includes `pass`, `skip` and `fail`. A group with no scenarios fails verification. The same directory contains build logs, console output and crash reports. Only `files_and_paths-symlink` may skip, for Windows error 1314 (missing privilege) or 50 (unsupported operation). Any unexpected failure returns a nonzero exit code.

### GitHub Actions

The [Verify examples workflow](.github/workflows/verify.yml) runs the regular group on pushes and pull requests. In **Actions → Verify examples → Run workflow**, select `regular` (default) or `long` to run that group on both compilers. Each compiler gets a separate Windows Server 2025 runner and a 30-minute timeout. Both jobs check out the revision from `scripts/coost.rev` and run the same verification script with xmake 3.1.2. The MinGW-w64 job uses w64devkit 2.11.0. The MSVC job uses the compiler installed on the runner.

Open the workflow run in **Actions** and look under **Artifacts** for `coost-examples-mingw-<group>` and `coost-examples-msvc-<group>`. Each job uploads available reports even when verification fails. Check `failure.json` for the error and any completed cases if the script stops early. A failed build can leave logs without a complete `summary.json`. If setup fails before any reports exist, check the job log.

## Examples

Select a target name to open its source. The sections below the table show how to run each example.

| Target | Demonstrates | Expected result |
| --- | --- | --- |
| [`hello_coost`](examples/hello_coost.cc) | Including `co/all.h`, linking `libco`, and calling `co::println` | Prints `Hello, coost!` and exits with status zero |
| [`flags_config`](examples/flags_config.cc) | Typed flags, aliases, parse callbacks, config files and worker threads | Shows effective settings, arguments and the order of configuration overrides |
| [`config_reload`](examples/config_reload.cc) | Poll a JSON file and validate updates | Keeps the last working settings through invalid edits and applies a correction |
| [`cli_skeleton`](examples/cli_skeleton.cc) | Combine flags, configuration, file input and logging | Reports the input line count on the console and in a log |
| [`checksum_manifest`](examples/checksum_manifest.cc) | Walk a temporary tree and stream two digests per file | Writes a sorted JSON manifest and detects changed or missing files |
| [`csv_to_json`](examples/csv_to_json.cc) | Convert a small unquoted job table into typed JSON | Reopens the output and checks the row count and serialized values |
| [`json_validate`](examples/json_validate.cc) | Validate a job or an array of jobs | Lists violations in schema order with a path for each field |
| [`strings_and_numbers`](examples/strings_and_numbers.cc) | Search, replacement, splitting, self-append, binary strings, and numeric conversion | Prints the search results, converted values, and detected parse error |
| [`text_parsing`](examples/text_parsing.cc) | Trim and validate a record, split fields, escape text and format a pointer | Preserves commas in the label and reports invalid fields |
| [`json_roundtrip`](examples/json_roundtrip.cc) | Reading, validating, editing, and serializing JSON | Prints the updated object and verifies its fields after parsing it again |
| [`json_inspect`](examples/json_inspect.cc) | Walk a typed object, inspect debug output and delete array elements | Checks two serializations and shows how deletion affects order |
| [`logging`](examples/logging.cc) | Log levels, file and console output, and reporting an OS error | Writes `logging.log` and reports the system error if the requested file cannot be opened |
| [`log_sink`](examples/log_sink.cc) | Capture buffered records with optional local logging | Checks three ordered markers after shutdown and compares the local copy when enabled |
| [`crash_report`](examples/crash_report.cc) | `runtime_assert`, `log::check`, and stack traces | The PowerShell launcher verifies both child failures and their `.fatal` reports |
| [`coroutines_basic`](examples/coroutines_basic.cc) | Arguments, callbacks, sleep, scheduler IDs, and a wait group | Three squares sum to 28 over two passes |
| [`coroutines_sync`](examples/coroutines_sync.cc) | A mutex, an auto-reset event, and a resource pool | Counts 400 increments, observes a signal and a timeout, and reuses a pooled value |
| [`coroutines_advanced`](examples/coroutines_advanced.cc) | Manual suspension and resumption, stack detection, timers, and socket I/O | Confirms the explicit wake-up and both timeouts |
| [`worker_pool`](examples/worker_pool.cc) | Two producers, a bounded queue and four consumers | Processes each of 1,000 IDs once for each shutdown policy |
| [`resource_pool`](examples/resource_pool.cc) | Return resources with guards and reuse them on the same scheduler | Checks cache capacity and counts all releases |
| [`coroutine_timeout`](examples/coroutine_timeout.cc) | Share a result across a timed wait | Verifies that a late worker still finishes after the wait expires |
| [`coroutines_sleep`](examples/coroutines_sleep.cc) | Compare coroutine and thread sleep on one scheduler | Checks when a peer runs relative to the sleeper |
| [`coroutines_scale`](examples/coroutines_scale.cc) | Start a configurable batch of coroutines and release them together | Checks both counters against the requested count within a shared deadline |
| [`threads_and_atomics`](examples/threads_and_atomics.cc) | Thread IDs, a manual-reset event, atomic increments, and compare-and-swap | Four joined workers process 4,000 items and elect one winner |
| [`timers_and_jobs`](examples/timers_and_jobs.cc) | Elapsed time, formatted local time, and scheduled callbacks | Verifies one-shot and periodic jobs or both calendar callbacks |
| [`socket_tcp`](examples/socket_tcp.cc) | TCP framing with a network-order length | Reassembles 14 bytes, checks an idle timeout and observes EOF |
| [`tcp_echo`](examples/tcp_echo.cc) | Concurrent TCP clients and an echo server | Three clients verify three replies each on IPv4 or IPv6 |
| [`tcp_lifecycle`](examples/tcp_lifecycle.cc) | Stop a listener while three clients remain connected | Checks rejection, EOF, connection count and restart on the same port |
| [`retry_backoff`](examples/retry_backoff.cc) | Retry a connection with a bounded exponential backoff | Connects on attempt two and exhausts three attempts offline |
| [`binary_protocol`](examples/binary_protocol.cc) | Parse a versioned TCP frame with a bounded payload | Checks partial reads, unsupported headers, truncated data and oversized frames |
| [`udp_echo`](examples/udp_echo.cc) | IPv4 and IPv6 datagrams, sender addresses and timeouts | Checks two binary-safe echoes and a missing reply |
| [`rpc_manual`](examples/rpc_manual.cc) | Registering a service and handling failed calls | Verifies a reply, an unknown method and an offline server |
| [`rpc_multi_service`](examples/rpc_multi_service.cc) | Register two services and dispatch calls from three clients | Counts six service calls and verifies ping and unknown method responses |
| [`rpc_timeout`](examples/rpc_timeout.cc) | Delay a handler past the receive deadline | Checks the unchanged response, reconnect and isolation of the late reply |
| [`rpc_generated`](examples/rpc_generated.cc) | Implementing a generated service interface | Receives `Hello, Ada #7` from the local service |
| [`json_struct`](examples/json_struct.cc) | Generated JSON conversions | Preserves the name and number through a C++ structure |
| [`files_and_paths`](examples/files_and_paths.cc) | Temporary files, paths and deferred cleanup | Verifies a binary read and removes the temporary directory |
| [`fs_deep_dive`](examples/fs_deep_dive.cc) | File modes, seeking, directory enumeration and path components | Checks the saved bytes and removes the tree even on a failed read |
| [`system_info`](examples/system_info.cc) | Process details, environment, signals and shell commands | Restores an environment variable, handles SIGTERM and prints a marker |
| [`memory_and_containers`](examples/memory_and_containers.cc) | Allocation, ownership, intrusive lists and STL containers | Checks alignment, preserved bytes, frequency counts and object lifetimes |
| [`encoding_and_hashes`](examples/encoding_and_hashes.cc) | Base64, hashes and network byte order | Checks known values and malformed padding |
| [`hash_streaming`](examples/hash_streaming.cc) | Incremental MD5 and SHA-256 with six chunk sizes | Compares raw bytes and hex with one-shot digests and known vectors, then checks Base64 |
| [`random_values`](examples/random_values.cc) | Bounded numbers, character generation and explicit seeds | Checks 1,000 rolls and two character sets or replays two seeded sequences |
| [`unitest_example`](examples/unitest_example.cc) | Test groups, named cases and expectations | Passes by default and returns 1 for the intentional failure |
| [`unitest_async`](examples/unitest_async.cc) | Wait for coroutine results before making assertions | Checks four squares and their sum, with an optional named failure |
| [`benchmark_example`](examples/benchmark_example.cc) | String construction and character counting | Reports two comparisons with separate baselines |
| [`json_service`](examples/json_service.cc) | Configuration, CLI flags, JSON, logging, coroutines and RPC | Checks a greeting and a validation error, then stops |
| [`metrics_service`](examples/metrics_service.cc) | RPC validation, periodic JSON snapshots and graceful shutdown | Verifies idle shutdown or drains an active request with `--active` |

For developer tools, see [unit tests](#unit-tests), the [string benchmark](#string-benchmark) and [code generation](#rpc-and-generated-data-types).

### CLI and configuration

```powershell
xmake build flags_config
xmake run flags_config
xmake run flags_config examples/data/flags.conf -n=12 --workers input.txt
xmake run flags_config --help
xmake run flags_config -v
xmake run flags_config --mkconf
xmake run flags_config --count=invalid
xmake run flags_config --count=4294967295
xmake run flags_config --count=18446744069414584321
```

The largest 32-bit unsigned count prints `count=4294967295`. The last argument used to wrap to 1. Expect `out of range: 18446744069414584321` and no `label=` line. The parser exits with status 0 in both cases, so the runner also checks the output.

The default count is `3`. The sample config sets it to `8`, and `-n=12` overrides it while retaining `label=from-config`. coost also returns the config filename in the positional argument list. The worker lines can appear in either order. The generator writes `flags_config.conf` next to the executable when launched by xmake. On this coost revision, an invalid flag value prints a diagnostic and exits with status zero before the application prints its settings.

#### Follow the parse callbacks

Use `lifecycle` as the first argument to run the callback example. The before callback records the default count and sets the path to [flags.conf](examples/data/flags.conf). The after callback prints both counts. On the pinned revision, the parser skips the file if the subcommand has no arguments. The positional argument `input.txt` triggers parsing without opening that file.

| Command | Expected result |
| --- | --- |
| `xmake run flags_config lifecycle` | `before=3 after=3` |
| `xmake run flags_config lifecycle input.txt` | `before=3 after=8` from the configuration file |
| `xmake run flags_config lifecycle -n=12` | `before=3 after=12` with `label=from-config` |
| `xmake run flags_config lifecycle --help` | Shows `count` and hides `workers`. Ordinary `--help` restores `workers`. |
| `xmake run flags_config --version` | `flags_config 1.0`, also available with `-v` |
| `xmake run flags_config lifecycle --count=invalid` | Parser prints `invalid value: invalid` and exits with 0 before the after callback. |
| `xmake run flags_config lifecycle --count=0` | Parsing succeeds with `before=3 after=0`. The application prints `count must be positive` and exits with 2. |

These are executable exit codes. To inspect one directly in the default MinGW-w64 build, run `.\build\mingw\x86_64\release\flags_config.exe lifecycle --count=0` and check `$LASTEXITCODE`.

#### Reload a small configuration file

```powershell
xmake build config_reload
xmake run config_reload
```

The example writes its own JSON file under `build/reload-…` and polls it once per second with `co::tasked`. For this small file (up to 1 KiB), comparing bytes catches same-size edits even if the filesystem reports the same modification time. The example stages each edit between polls.

| Input | Active version | Workers |
| --- | --- | --- |
| Initial file, then an unchanged poll | 1 | 2 |
| Valid update | 2 | 4 |
| Older version, string worker count, zero workers, then incomplete JSON | 2 throughout | 4 throughout |
| Corrected update | 3 | 6 |

Only a newer integer version with an integer worker count from 1 to 8 replaces the active settings. Expect `applied version=3 workers=6` followed by `scheduler stopped, cleanup=true`. No manual edits are needed.

### Console utilities

Run these commands from the repository root. The [shared file helpers](examples/utility_io.h) accept text inputs up to 1 MiB without embedded zero bytes. Use UTF-8 without a byte order mark. The checksum example reads its binary fixture separately.

| Executable status | Meaning |
| --- | --- |
| 0 | The utility completed successfully. |
| 1 | An internal check, read, output write or cleanup failed. |
| 2 | The application rejected input, found a manifest mismatch or refused an existing output path. |

These codes apply after flag parsing. On the [pinned revision](scripts/coost.rev), the coost parser can print an error and exit with 0 before application code runs. Help, version and config generation also exit inside the parser. Check the expected diagnostic or generated file as well as the process status. For intentional failures, run the executable directly to inspect its status with `$LASTEXITCODE`.

#### Generate and check a manifest

```powershell
xmake build checksum_manifest
xmake run checksum_manifest
xmake run checksum_manifest --scenario=changed
xmake run checksum_manifest --scenario=missing
```

Each invocation creates its own tree under `build/`. The JSON array lists an empty `a.txt`, a 130-byte `data/payload.bin` with an embedded zero, and `z.txt` in relative path order. MD5 and SHA-256 consume the same 64-byte chunks. The example prints the manifest, reads it back and scans again, excluding `manifest.json` itself.

Expect `files=3 manifest_verified=true`. The two negative cases modify the last byte without changing the file size or delete the file. They report `Changed: data/payload.bin` or `Missing: data/payload.bin` and exit with 2. All three runs should print `cleanup=true`. Only the generated tree is modified.

#### Convert and validate jobs

```powershell
xmake build csv_to_json
xmake build json_validate
xmake run csv_to_json
$jobs = "build/jobs-$([guid]::NewGuid().ToString('N')).json"
xmake run csv_to_json "--output=$jobs"
xmake run json_validate "--input=$jobs"
xmake run csv_to_json --input=examples/data/jobs-semicolon.csv "--separator=;"
xmake run json_validate
xmake run json_validate --input=examples/data/invalid-job.json
xmake run csv_to_json --input=examples/data/quoted.csv
```

The converter reads [jobs.csv](examples/data/jobs.csv) by default and prints `rows=3 roundtrip=true` with the output path. Without `--output` it chooses a new file under `build/`. For a custom path, create the parent directory first and choose an unused filename.

- Use the exact header `name,retries,enabled,note` or the [semicolon equivalent](examples/data/jobs-semicolon.csv). Each subsequent line must have four fields. LF and CRLF are accepted. Spaces and tabs around each field are trimmed.
- Only the final note may be empty. Retries use decimal digits from 0 to 10 without leading zeros. The enabled field accepts `true`, `false`, `1` or `0`. The output contains JSON numbers and booleans.
- Blank records, double quotes, embedded delimiters and multiline fields are unsupported. The [quoted sample](examples/data/quoted.csv) fails on line 3 before output is written. Line numbers include the header.

The CSV reader rejects a literal NUL byte with exit code 2. A note containing byte `0x01` is valid input. The output must encode it as `\u0001`. The verification script reads the file with the strict `System.Text.Json` parser in PowerShell and compares the decoded note with the original bytes.

The validator reads [job.json](examples/data/job.json) by default or accepts a nonempty array such as the converted table. Expect `jobs=1 errors=0` or `jobs=3 errors=0`. Every job needs a nonempty string `name`, an integer `retries` from 0 through 10 and a boolean `enabled`. The optional `note` must be a string. Extra keys are ignored. Array paths start at `$[0]`.

The [invalid job](examples/data/invalid-job.json) exits with 2 and reports all three problems in this order.

```text
$.name: required
$.retries: expected 0..10
$.enabled: expected boolean
jobs=1 errors=3
```

#### Start a command-line utility

```powershell
xmake build cli_skeleton
xmake run cli_skeleton --help
xmake run cli_skeleton --version
xmake run cli_skeleton examples/data/cli.conf
xmake run cli_skeleton examples/data/cli.conf --label=override
xmake run cli_skeleton --mkconf
```

The version is `cli_skeleton 1.0`. The [sample configuration](examples/data/cli.conf) produces `label=from-file input=examples/data/jobs.csv lines=4` on the console and in `build/cli-logs/cli_skeleton.log`. Override the label or use `--input` (alias `-i`) for another file. The logger is closed on return from the application.

`--mkconf` writes `cli_skeleton.conf` beside the executable and can replace an existing config there. The automated check runs a copy in its own report directory, checks the generated settings and loads them again. See [flags_config](#cli-and-configuration) for parser callbacks and precedence.

### Strings and JSON

```powershell
xmake build strings_and_numbers
xmake run strings_and_numbers
xmake run strings_and_numbers --empty-pattern
xmake run strings_and_numbers --stou32
xmake run strings_and_numbers --stou64
xmake build json_roundtrip
xmake run json_roundtrip
xmake run json_roundtrip examples/data/job.json
xmake run json_roundtrip examples/data/job-controls.json
```

With `--empty-pattern`, an empty string prints `contains=false` before and after `reserve(16)` and after `clear()`. On `abc`, the empty pattern matches at positions 0 and 1. Both `find` and `ifind` return `npos` at `size()` because coost requires the start to be inside the string. The `literal`, `co` and `std` fields show whether each overload passed the checks.

The `--stou32` and `--stou64` modes print each input, value and error code. Expect `boundaries verified=true`. The suffix K or k multiplies the magnitude by 1024. For example, `4194303K` fits in 32 bits and `4194304k` returns 0 with `ERANGE`. A leading minus applies unsigned negation when the magnitude fits. For instance, `-1` converts to the maximum unsigned value. A failed check exits with 1.

The strings example checks both self-append overloads, embedded null bytes, and numeric parsing. The JSON example defaults to `examples/data/job.json`, sets `enabled` to `true`, and adds an array at `metadata.tags`. To try error handling, pass a file containing malformed JSON, an object without `name`, or an object whose `name` or `retries` has the wrong type. Each case prints a diagnostic and exits with status 2.

The [control character fixture](examples/data/job-controls.json) stores the name `A\u0000B`. Expect the same escape in the printed JSON and `JSON round-trip verified`. The runner also checks `\u0001`, `\u001f`, newline and tab. Parsing the output with `System.Text.Json` catches raw control characters even if coost reads back its own output successfully.

#### Parsing a record

```powershell
xmake build text_parsing
xmake run text_parsing
xmake run text_parsing " job[0,false,demo] "
xmake run text_parsing "job[1,,demo]"
```

The default record prints `count=42 enabled=true label=alpha,beta`. The parser trims the whole record, matches `job[?*]` and splits at most twice. The second run shows why a zero or false result alone cannot signal a conversion error. Successful runs also check an escape round-trip and a hexadecimal pointer format without logging an address.

The last command intentionally exits the example with status 2 and prints `Invalid record: expected three nonempty fields`. A mismatched wrapper, invalid integer or invalid boolean gives the same status with `expected job[...]`, `bad count` or `bad boolean` after the prefix.

#### Inspecting JSON

```powershell
xmake build json_inspect
xmake run json_inspect
xmake run json_inspect --embedded-zero
xmake run json_inspect --invalid
```

With `--embedded-zero`, expect `full match=true prefix match=false suffix differs=true`. The three bytes of `A\u0000B` match both `co::string` and `std::string` constructed with an explicit length. Neither `A` nor `A\u0000C` is equal to that value.

The example visits each member and checks the name, boolean flag and ordered IDs after parsing both compact and pretty output. A 512-byte ASCII value occupies 514 bytes with quotes in `dbg()`. At 513 bytes the pinned revision shows only the first 32 characters and three dots. Use `str()` for the complete data. Deleting index 1 from independent copies of `[1,2,3,4]` prints `remove=[1,4,3] erase=[1,3,4]`. The last command feeds an incomplete object to the parser, prints `Invalid JSON: incomplete object` and exits the example with status 2.

### Logging and crash diagnostics

```powershell
xmake build logging
xmake run logging --min_log_level=1 --log_dir=build/logging-demo
xmake run logging --min_log_level=1 --log_dir=build/logging-demo --input=build/does-not-exist.txt
xmake build crash_report
.\examples\run-crash-report.ps1
```

The logging example mirrors messages to the console and flushes the file before exit. Level `1` filters out debug messages. The second call exercises the file-open error and exits with status 2 if the input is missing. Inspect `build/logging-demo/logging.log` for the recorded messages.

The Windows PowerShell launcher runs each intentional failure in a child process with a timeout. It prints the paths to the separate reports under `build/crash-report-…` and succeeds only if both children fail and record their diagnostic and stack frames. Use `-Executable` to point it at a different build configuration.

#### Capture and rotate logs

```powershell
xmake build log_sink
xmake run log_sink
xmake run log_sink --local
xmake build logging
xmake run logging --log_rotation
```

Each run prints its own directory under `build/`. The sink copies the exact byte count supplied to the callback. A buffer may hold several records. After `log::close()`, expect `markers=3 local=false` with an empty directory or `markers=3 local=true` with an identical copy in `log_sink.log`.

Run `--log_rotation` on its own. Each of four messages has a 512-byte payload, enough to cross the 256-byte threshold in a single flush. The example verifies the first archive before proceeding. After shutdown, expect `rotation verified: archives=2 batches=3,4`. Inspect `logging.log.list` and the two named archives in the printed directory. Each write triggers rotation, so no active `logging.log` remains.

### Coroutines

```powershell
xmake build coroutines_basic
xmake run coroutines_basic
xmake build coroutines_sync
xmake run coroutines_sync
xmake build coroutines_advanced
xmake run coroutines_advanced
```

`coroutines_basic` starts three jobs and passes one of them as a `co::once_closure`. Each job writes a separate result slot. Once the wait group completes, a reusable `co::closure` sums those slots twice. Scheduler IDs and completion order may vary.

`coroutines_sync` signals an auto-reset event at the last increment. The first wait consumes that signal, so the second wait times out. Two consecutive guards in the same coroutine demonstrate reuse within a scheduler's pool. Try `xmake run coroutines_sync --co_sched_num=1` to run with a single scheduler.

`coroutines_advanced` uses one scheduler so the helper can resume the suspended coroutine only after it yields. It then waits for a 30 ms timer and a 50 ms UDP read on an idle loopback socket. The OS assigns the port. The main thread waits up to five seconds for completion.

#### Queues, resources and deadlines

```powershell
xmake build worker_pool
xmake build resource_pool
xmake build coroutine_timeout
foreach ($n in 1, 2) {
    xmake run worker_pool --co_sched_num=$n
    xmake run resource_pool --co_sched_num=$n
    xmake run coroutine_timeout --co_sched_num=$n
}
xmake build coroutines_sleep
xmake run coroutines_sleep
```

The verification script checks the reported scheduler count. Use a machine with at least two logical processors for the two-scheduler runs. coost may distribute work unevenly.

- `worker_pool` holds consumers back until an eight-slot queue fills. Two producers submit even and odd IDs. Each consumer takes a job before any can take a second one. The first run closes an empty queue after processing. The second closes it while inserting the last ID, then drains the outstanding work. Both lines must show `full=true consumers=4 unique=1000 remaining=0`.
- `resource_pool` gives each of eight borrowers two simultaneous guards. With a destroy callback and capacity one, the first returned resource stays cached on its scheduler and the second is released. Each borrower checks the serial number on the next checkout. Expect `reused=8`, one idle item per scheduler that ran a borrower, then equal creation and destruction totals. The application chooses how many resources to hold at once. A global checkout limit would require separate admission control.
- `coroutine_timeout` lets the early worker publish 42 before the deadline. The late worker waits until the caller has timed out and dropped its reference. Expect `early ready=true observed=42` and `late ready=false observed=0`, both with `worker_result=42`. The worker retains shared ownership, and the main thread waits for both coroutines.
- `coroutines_sleep` selects one scheduler. During `co::sleep` the peer can run, giving `start peer end`. On Windows, `time::sleep` blocks that scheduler thread, giving `start end peer`. Elapsed milliseconds are illustrative. Requesting multiple schedulers for this comparison exits with status 2.

#### Coroutine load

```powershell
xmake build coroutines_scale
xmake run coroutines_scale
xmake run coroutines_scale --count=20000
```

The default batch contains 256 coroutines. Each increments an atomic start counter and waits on a shared manual-reset event. After all have started, the main thread releases the batch and waits for the last completion. Both waits share a 15-second budget starting before submission. A missed deadline prints the phase and returns 1. Counts outside 1 through 20,000 return 2.

The long run should print `coroutines=20000 started=20000 completed=20000`. Scheduler count and elapsed time vary. The check measures completion of the batch and imposes no throughput target.

### Threads and scheduled jobs

```powershell
xmake build threads_and_atomics
xmake run threads_and_atomics
xmake build timers_and_jobs
xmake run timers_and_jobs
xmake run timers_and_jobs --calendar
```

`threads_and_atomics` first checks that an unsignaled event times out. A manual-reset event then releases all workers, including late arrivals. Exactly one worker changes the initial value with `atomic_cas`. The winning worker ID can vary.

By default, `timers_and_jobs` waits for one `run_in` callback and at least two `run_every` ticks. With `--calendar`, it schedules `run_at` and `run_daily` for the local time three seconds ahead and stops after the first invocation of each. Both modes use an eight-second deadline and report elapsed milliseconds using a monotonic timer.

### Loopback sockets

Each network target starts both endpoints in one process, verifies the exchange, then closes the clients and stops the server automatically. Run from the repository root. Choose a free port with `--port` if a default is in use. The examples use one scheduler to order server startup before client calls. A 15-second deadline bounds each exchange, including shutdown.

```powershell
xmake build socket_tcp
xmake run socket_tcp
xmake build tcp_echo
xmake run tcp_echo
xmake run tcp_echo --ipv6 --port=24613
xmake build udp_echo
xmake run udp_echo
xmake run udp_echo --ipv6 --port=24612
xmake build tcp_lifecycle
xmake run tcp_lifecycle
xmake build retry_backoff
xmake run retry_backoff
xmake build binary_protocol
xmake run binary_protocol
```

- `socket_tcp` (TCP 24601) queues a connection on the listener, accepts it, then sends a 32-bit length followed by a payload. Three-byte reads force the receiver to assemble the frame. After a 50 ms idle read, closing the client produces EOF on the server.
- `tcp_echo` (TCP 24603) uses `127.0.0.1` by default and `::1` with `--ipv6`. A failed client connection gets one retry. Check for `verified=true` in each mode. Both modes use native `stop()` after the clients disconnect. The [pinned revision](scripts/coost.rev) includes the IPv6 fix from `435e166` and its regression tests.
- `udp_echo` (UDP 24602 on IPv4 or 24612 in the IPv6 command above) queues two datagrams of 3 and 9 bytes, including an embedded zero in the second. It echoes each packet to its sender and checks that a third read times out.
- `tcp_lifecycle` (TCP 24607) waits for three one-byte acknowledgements. Stopping the listener rejects another connection but keeps the three handlers alive. An application event releases them. Expect `EOF=3 active=0`, then `EOF=1 active=0` and `same port restart=true` after a fresh server binds the same port.
- `retry_backoff` (TCP 24609) schedules a listener only after the first connection fails. A signal confirms readiness before retrying. The client checks the two-byte acknowledgement, then repeats against an offline endpoint. Look for `connected on attempt=2 offline attempts=3`. Backoff grows from 25 to 50 ms between attempts. Windows may take several seconds to report each failed connection.
- `binary_protocol` (TCP 24610) sends an eight-byte header in network order. Version and type occupy 16 bits each, followed by a 32-bit payload length. The receiver reads at most two payload bytes at a time and reconstructs five bytes including a zero. It rejects an unknown version, an unknown type, EOF after two bytes and a declared 1,025-byte body. The 1,024-byte limit is checked before allocating the body. Expect `partial reads, version, type, EOF and size limit verified=true`.

### RPC and generated data types

```powershell
xmake build rpc_manual
xmake run rpc_manual
xmake build rpc_multi_service
xmake run rpc_multi_service
xmake build rpc_timeout
xmake run rpc_timeout
xmake build rpc_generated
xmake run rpc_generated
xmake build json_struct
xmake run json_struct
```

`rpc_manual` (TCP 24604) registers `Echo.repeat` by hand. A successful call returns `hello`. An unknown method returns `api not found`. The last call deliberately targets the stopped server. In this coost revision, a failed connection leaves the response value unchanged. The example checks a sentinel and the library logs the connection error under `build/network-logs`.

`rpc_multi_service` (TCP 24608) registers `Orders.read` and `Inventory.lookup`. Three clients check their own IDs in both replies. Each also sends an explicit `ping` through `call` to check `pong` and requests a missing method. Only the two registered methods increment the shared atomic counter. Expect `clients=3 service calls=6 pong and unknown method verified=true`.

`rpc_timeout` (TCP 24611) holds a handler on an event past the 250 ms receive timeout. On the pinned revision the response still contains `"unchanged"`. The same client gets `pong` while the first handler is blocked, then gets another `pong` after releasing it. The late result never replaces either reply. Look for `late_finished=true` and `receive error logged=true` and inspect `build/network-logs/rpc_timeout.log` for `rpc recv error: Timed out`.

A timeout ends the client wait. The handler may continue even after the listener stops. Keep the server alive while connection callbacks finish. This example relies on the pinned revision's default logging and a single scheduler. Because `rpc_server` exposes no connection count, it checks the TCP log until a fresh probe is the only connection and its close is recorded. This diagnostic technique is specific to the example.

`rpc_generated` (TCP 24605) implements the generated `Greeter` interface and calls `Greeter.greet` with a regular `co::rpc_client`. The standalone `json_struct` example uses the same generated `Greeting` type for a JSON round-trip without opening a socket.

xmake builds coost's `gen` from the sibling checkout and generates `build/generated/messages.h` from [messages.proto](examples/data/messages.proto) before compiling either consumer. Edit the schema to change the interface. To force regeneration, run the following command.

```powershell
xmake build -r generate_messages
```

### System and low-level utilities

```powershell
xmake build files_and_paths
xmake run files_and_paths
xmake run files_and_paths --symlink
xmake build fs_deep_dive
xmake run fs_deep_dive
xmake build system_info
xmake run system_info
xmake build memory_and_containers
xmake run memory_and_containers
xmake run memory_and_containers --stl
xmake build encoding_and_hashes
xmake run encoding_and_hashes
xmake build hash_streaming
xmake run hash_streaming
xmake build random_values
xmake run random_values
xmake run random_values --seeded
xmake run fs_deep_dive --missing
```

- `files_and_paths` normalizes a path, writes three bytes including a zero, renames the file and prints its size and modification time. Look for `cleanup=true` after the deferred cleanup. The optional `--symlink` mode reads through a symbolic link. On Windows, missing privileges (1314) or unsupported links (50) produce an explicit `SKIP` and a successful exit. Only `symlink read verified` confirms the link worked.
- `fs_deep_dive` truncates, appends, modifies and reads a file in a private temporary directory. Look for `partial=bXY`, `entries=drafts,saved.txt` and `saved.txt=abXYe!`. The optional `--missing` run tries the old path after renaming, prints `Cannot open drafts/note.txt` and exits with status 2. Both runs must print `cleanup=true`.
- `system_info` prints local time, process details and paths. It changes `COOST_EXAMPLE_STAGE` within the example process, restores its value, handles a self-raised SIGTERM and restores the previous handler. Look for `coost-local-command` from the fixed shell command. On Windows, `os::system` does not report the command's exit code.
- `memory_and_containers` grows a 64-byte-aligned allocation from 128 to 512 bytes and verifies the original bytes. It counts three destructors across manual, unique and shared ownership, checks a deque and map, and removes caller-owned nodes from a list. The final line, `static object destroyed`, appears during process teardown.
- `memory_and_containers --stl` counts the list values 3, 1, 3, 2 in a hash map. A sorted set determines the lookup order. A vector using `co::stl_allocator` destroys one element on removal and two on scope exit. Expect `list=4 keys=3 counts=1,1,2 destroyed=3`.
- `encoding_and_hashes` round-trips four bytes as `AP8QQQ==`. In the tested revision, decoding either `AA=A` or empty input returns an empty string. The example checks MD5, SHA-256 and the word-size-specific MurmurHash of `abc`, then verifies the network bytes of `0x12345678`.
- `hash_streaming` feeds the empty input and the byte sequence 0 through 255 to both digest APIs. Look for `verified bytes=0` and `verified bytes=256` with chunk sizes 1, 7, 63, 64, 65 and 256. The last line encodes the 32 raw SHA-256 bytes as `QK/y6dLYki5Hr9RkjmlnSXFYeF+9Hahw5xECZr+USIA=`.
- `random_values` maps the range of `co::rand()` to die rolls from 1 to 6. It verifies all 17 characters written by `randchars` and a 32-character lowercase hexadecimal string generated with `randstr("0-9a-f", 32)`. The printed samples vary.
- `random_values --seeded` starts two independent 32-bit states at 1 and two 64-bit states at 0. Each pair must produce matching values and matching updated states for 1,000 steps. Expect `rand and rand64 replayed 1000 steps, state advanced`. See [operation coverage](API-COVERAGE.md#selected-operations) for the different ranges.

### Unit tests

```powershell
xmake build unitest_example
xmake run unitest_example
xmake run unitest_example --paths
```

By default, `co::run_unitests()` runs both the `paths` and `strings` groups. Each `DEF_test` registers a flag with the group's name. With `--paths`, only the normalization and extension cases run. Both commands should print `All tests passed!`.

Run the intentional failure separately. Invoke the executable directly to inspect its exit code in PowerShell.

```powershell
.\build\mingw\x86_64\release\unitest_example.exe --paths --demo_failure
$LASTEXITCODE
```

The `wrong_extension` case deliberately expects `.txt` for `job.json`. The report shows the source line and the two values. The executable returns the result of `co::run_unitests()`, which is 1 for this single failed expectation.

#### Test coroutine results

```powershell
xmake build unitest_async
xmake run unitest_async
.\build\mingw\x86_64\release\unitest_async.exe --demo_failure
$LASTEXITCODE
```

Four coroutines write separate result slots. The test waits for all four before calling `EXPECT_EQ` in the test context. The normal run checks 1, 4, 9 and 16 in input order and prints `All tests passed!`. The last invocation intentionally expects 31 instead of 30 in `wrong_total`. Look for `failed: 30 vs 31` and exit code 1.

### String benchmark

```powershell
xmake build benchmark_example
xmake run benchmark_example
xmake run benchmark_example --string_build --parts=128
```

`--string_build` selects the benchmark group. Each iteration constructs a new string from `--parts` copies of `abcd` (default 32, range 1 to 1024). Both variants must produce the same bytes before timing starts. The second variant reserves the full size before appending.

The second comparison counts occurrences of `b` in one prebuilt string. A byte scan and repeated calls to `find` must each report exactly one match per part before any measurement starts. Expect `verified matches=32` with default arguments.

Compare `append` with `reserve_then_append`, then `scan_bytes` with `find_each`. The `BM_sub_group_begin` marker resets the baseline for the second pair. The columns show average nanoseconds per iteration (`ns/iter`), estimated iterations per second (`iters/s`) and baseline time divided by the current time (`speedup`). A ratio above 1 means the second variant in that pair ran faster in this run. There is no performance threshold.

### JSON service

After [configuring MinGW-w64](#build-and-run), run from the project root.

```powershell
xmake build json_service
xmake run json_service
xmake run json_service examples/data/service.conf --port=24616 --also_log2console
```

The first run uses `Hello` and port 24606. The second loads [service.conf](examples/data/service.conf) and overrides its port on the command line. Choose another free port if needed. The service listens on `127.0.0.1` and logs under `build/network-logs`.

A client coroutine calls `Welcome.greet` twice on the same connection. The configured run should print these lines alongside the logs.

```text
loopback port=24616
accepted={"message":"Welcome, Ada"}
rejected={"error":"name must be a nonempty string"}
service stopped, verified=true
```

The second request supplies a number as the name. The handler returns a JSON error and logs a warning. The client closes its connection, the server stops and the program flushes the logs. The exchange uses the same 15-second deadline as the [loopback examples](#loopback-sockets).

### Metrics service

Run the server, clients and snapshot publisher together on TCP 24614. Both commands stop automatically.

```powershell
xmake build metrics_service
xmake run metrics_service examples/data/metrics.conf
xmake run metrics_service examples/data/metrics.conf --active
```

[metrics.conf](examples/data/metrics.conf) sets the port, initial sample limit (20), publication interval (40 ms) and log directory. Override settings with flags such as `--port=24615`. The initial limit must be 1..999 and the interval 10..500 ms.

A control client raises the limit to 21 through `Metrics.configure`, then tries 0 and checks that 21 still applies. Two concurrent clients submit 1, 21, a string and 22 to `Metrics.submit`. Only integers from 0 through the current limit count toward the sum. The example reads a periodic snapshot after both clients finish. It checks the following results with the supplied configuration.

| Snapshot | Accepted | Rejected | Sum |
| --- | ---: | ---: | ---: |
| Periodic or idle shutdown | 2 | 2 | 22 |
| Shutdown with `--active` | 3 | 2 | 23 |

With `--active`, another client submits 1. The handler signals entry and waits for permission to finish. Both modes close admission and stop the listener. An existing connection must receive `stopping` for a new submission, which does not count as a validation error. The active client must still receive its reply. The service then stops the publisher, writes and reads back the final snapshot, and closes the log.

Look for `metrics service verified=true`, `"final":true` in `build/metrics.json` and snapshot records in `build/network-logs/metrics_service.log`. Each publication overwrites the same file. Run one instance per working directory. This example uses a single scheduler and reads after a completed write. It does not provide atomic file replacement for external readers. Shutdown handshakes have two-second timeouts within the 15-second loopback deadline.

## Contributing

See [CONTRIBUTING.md](CONTRIBUTING.md) to add an example, update the API index and test the expected behavior. See [AGENTS.md](AGENTS.md) for repository conventions.

## License

The original examples, sample data, build and verification scripts, and documentation in this repository are available under the [MIT License](LICENSE).

You may use, modify, and redistribute these materials, including in commercial projects. Include the copyright and permission notices from `LICENSE` in all copies or substantial portions. The software is provided without warranty.

The build uses a separate checkout of coost. Before distributing binaries that include coost, review [coost's license and third-party notices](https://github.com/aqpanaciy/coost/blob/dd7760f52268083d7bc876d22e754902f8e3460f/LICENSE.md) for the components you distribute.
