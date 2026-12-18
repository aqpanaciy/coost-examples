# coost examples

Small C++ examples for learning [coost](https://github.com/idealvin/coost) and trying its APIs in isolation. Each example will be a runnable program with a clear purpose and an expected result.

## Development environment

- **Build system** — xmake.
- **Primary toolchain** — MinGW-w64 with GCC on Windows.
- **Language standard** — C++17.

## Build and run

Place the coost source checkout at `../coost`, alongside this repository. xmake builds `libco` from that checkout. If you already have the sibling checkout, use it directly. To reproduce the tested setup from the `coost-examples` directory, obtain the sibling checkout as follows.

```powershell
git clone https://github.com/aqpanaciy/coost.git ../coost
git -C ../coost checkout --detach 9f4986a02ba8987e5a87117dc546d11937416b9e
```

With xmake and the intended MinGW-w64 `g++` on `PATH`, run the following PowerShell commands from this repository. The first command finds the SDK root so xmake can use distributions that it does not detect automatically.

```powershell
$mingw = Split-Path -Parent (Split-Path -Parent (Get-Command g++).Source)
xmake f -p mingw -a x86_64 -m release "--mingw=$mingw"
xmake build hello_coost
xmake run hello_coost
```

## Examples

| Target | Demonstrates | Expected result |
| --- | --- | --- |
| `hello_coost` | Including `co/all.h`, linking `libco`, and calling `co::println` | Prints `Hello, coost!` and exits with status zero |
| `flags_config` | Typed flags, aliases, positional arguments, config files, and output from two threads | Shows the effective settings and each positional argument |
| `strings_and_numbers` | Search, replacement, splitting, self-append, binary strings, and numeric conversion | Prints the search results, converted values, and detected parse error |
| `json_roundtrip` | Reading, validating, editing, and serializing JSON | Prints the updated object and verifies its fields after parsing it again |
| `logging` | Log levels, file and console output, and reporting an OS error | Writes `logging.log` and reports the system error if the requested file cannot be opened |
| `crash_report` | `runtime_assert`, `log::check`, and stack traces | The PowerShell launcher verifies both child failures and their `.fatal` reports |

The [API coverage index](API-COVERAGE.md) maps public headers to runnable examples and identifies gaps in the catalog.

### CLI and configuration

```powershell
xmake build flags_config
xmake run flags_config
xmake run flags_config examples/data/flags.conf -n=12 --workers input.txt
xmake run flags_config --help
xmake run flags_config -v
xmake run flags_config --mkconf
xmake run flags_config --count=invalid
```

The default count is `3`. The sample config sets it to `8`, and `-n=12` overrides it while retaining `label=from-config`. coost also returns the config filename in the positional argument list. The worker lines can appear in either order. The generator writes `flags_config.conf` next to the executable when launched by xmake. On this coost revision, an invalid flag value prints a diagnostic and exits with status zero before the application prints its settings.

### Strings and JSON

```powershell
xmake build strings_and_numbers
xmake run strings_and_numbers
xmake build json_roundtrip
xmake run json_roundtrip
xmake run json_roundtrip examples/data/job.json
```

The strings example checks both self-append overloads, embedded null bytes, and numeric parsing. The JSON example defaults to `examples/data/job.json`, sets `enabled` to `true`, and adds an array at `metadata.tags`. To try error handling, pass a file containing malformed JSON, an object without `name`, or an object whose `name` or `retries` has the wrong type. Each case prints a diagnostic and exits with status 2.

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

## Documentation

Source comments and in-repository documentation are written in English. Project plans, research, and design notes are kept in Notion in the developer's language. See [AGENTS.md](AGENTS.md) for repository conventions.
