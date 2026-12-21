# Public API coverage

This index maps the 35 public headers under `include/co` at the [pinned coost revision](scripts/coost.rev) to runnable examples. Follow an example link for the commands and expected behavior. The [example catalog](README.md#examples) links to the C++ sources.

The index covers top-level `include/co/*.h` files at the revision in `scripts/coost.rev`. A row identifies a runnable example for that header. It does not imply coverage of every declaration, overload or platform branch. Verification targets Windows x64 Release with MinGW-w64 and MSVC. Results may differ on other revisions or platforms.

See [selected operations](#selected-operations) for individual checks, limits and comparisons with independent tests.

| Header | Scenario | Examples |
| --- | --- | --- |
| `align.h` | Round sizes and addresses up and down to an alignment boundary | [memory_and_containers](README.md#system-and-low-level-utilities) |
| `all.h` | Compile and link a program using the umbrella header | [hello_coost](README.md#build-and-run) |
| `assert.h` | Observe a failed runtime assertion in a child process | [crash_report](README.md#logging-and-crash-diagnostics) |
| `atomic.h` | Count from multiple threads and update a value with compare-and-swap | [threads_and_atomics](README.md#threads-and-scheduled-jobs), [coroutines_scale](README.md#coroutine-load) |
| `base64.h` | Round-trip binary data through Base64 | [encoding_and_hashes](README.md#system-and-low-level-utilities), [hash_streaming](README.md#system-and-low-level-utilities) |
| `benchmark.h` | Compare string construction and character counting with separate baselines | [benchmark_example](README.md#string-benchmark) |
| `byte_order.h` | Convert integers between host and network byte order | [socket_tcp, binary_protocol](README.md#loopback-sockets), [encoding_and_hashes](README.md#system-and-low-level-utilities) |
| `clist.h` | Insert and remove elements in an intrusive list | [memory_and_containers](README.md#system-and-low-level-utilities) |
| `closure.h` | Bind arguments and show reusable and one-shot callbacks | [coroutines_basic](README.md#coroutines) |
| `co.h` | Launch and synchronize coroutines, reuse resources, and handle timers and I/O events | [coroutines_basic, coroutines_sync, coroutines_advanced](README.md#coroutines), [worker_pool, resource_pool, coroutine_timeout, coroutines_sleep](README.md#queues-resources-and-deadlines), [coroutines_scale](README.md#coroutine-load), [unitest_async](README.md#test-coroutine-results) |
| `def.h` | Identify platform and architecture and use coost integer aliases | [system_info](README.md#system-and-low-level-utilities) |
| `defer.h` | Clean up resources on scope exit | [files_and_paths](README.md#system-and-low-level-utilities), [fs_deep_dive](README.md#system-and-low-level-utilities), [checksum_manifest](README.md#generate-and-check-a-manifest) |
| `dtoa.h` | Format floating-point values | [strings_and_numbers](README.md#strings-and-json) |
| `error.h` | Retrieve an error code and print its message | [logging](README.md#logging-and-crash-diagnostics) |
| `flag.h` | Parse typed flags, inspect callbacks and help, and override a configuration file | [flags_config](README.md#cli-and-configuration), [cli_skeleton](README.md#start-a-command-line-utility) |
| `fs.h` | Create, inspect, move, and remove temporary files and directories | [files_and_paths](README.md#system-and-low-level-utilities), [fs_deep_dive](README.md#system-and-low-level-utilities), [config_reload](README.md#cli-and-configuration), [checksum_manifest](README.md#generate-and-check-a-manifest), [csv_to_json, json_validate](README.md#convert-and-validate-jobs), [cli_skeleton](README.md#start-a-command-line-utility) |
| `json.h` | Parse, construct, update, and serialize nested JSON | [json_roundtrip](README.md#strings-and-json), [json_service](README.md#json-service), [json_struct](README.md#rpc-and-generated-data-types), [json_inspect](README.md#strings-and-json), [config_reload](README.md#cli-and-configuration), [checksum_manifest](README.md#generate-and-check-a-manifest), [csv_to_json, json_validate](README.md#convert-and-validate-jobs) |
| `log.h` | Configure log levels and output, then capture a crash report | [logging and crash_report](README.md#logging-and-crash-diagnostics), [log_sink](README.md#logging-and-crash-diagnostics), [cli_skeleton](README.md#start-a-command-line-utility) |
| `md5.h` | Compare an MD5 digest against a known test vector | [encoding_and_hashes](README.md#system-and-low-level-utilities), [hash_streaming](README.md#system-and-low-level-utilities), [checksum_manifest](README.md#generate-and-check-a-manifest) |
| `mem.h` | Allocate aligned memory and manage object lifetime with coost pointers | [memory_and_containers](README.md#system-and-low-level-utilities) |
| `murmur_hash.h` | Hash known inputs and compare against expected values | [encoding_and_hashes](README.md#system-and-low-level-utilities) |
| `os.h` | Inspect process information, executable paths, and environment variables | [system_info](README.md#system-and-low-level-utilities) |
| `path.h` | Join, normalize, and inspect paths | [files_and_paths](README.md#system-and-low-level-utilities), [fs_deep_dive](README.md#system-and-low-level-utilities), [checksum_manifest](README.md#generate-and-check-a-manifest) |
| `print.h` | Print with `co::println`, including from two threads | [hello_coost](README.md#build-and-run), [flags_config](README.md#cli-and-configuration) |
| `rand.h` | Generate bounded values and strings, and replay seeded sequences | [random_values](README.md#system-and-low-level-utilities) |
| `rpc.h` | Register a service and exchange JSON requests and responses | [rpc_manual, rpc_generated, rpc_multi_service, rpc_timeout](README.md#rpc-and-generated-data-types), [metrics_service](README.md#metrics-service) |
| `sha256.h` | Compare a SHA-256 digest against a known test vector | [encoding_and_hashes](README.md#system-and-low-level-utilities), [hash_streaming](README.md#system-and-low-level-utilities), [checksum_manifest](README.md#generate-and-check-a-manifest) |
| `sock.h` | Exchange loopback messages over low-level TCP and UDP sockets | [socket_tcp, udp_echo, binary_protocol, retry_backoff](README.md#loopback-sockets) |
| `stl.h` | Count list items with a hash map and look up frequencies in sorted key order | [memory_and_containers](README.md#system-and-low-level-utilities) |
| `string.h` | Modify strings, search substrings, and convert numbers | [strings_and_numbers](README.md#strings-and-json), [text_parsing](README.md#strings-and-json), [csv_to_json, json_validate](README.md#convert-and-validate-jobs) |
| `tasked.h` | Run one-shot and recurring tasks and stop their scheduler | [timers_and_jobs](README.md#threads-and-scheduled-jobs), [config_reload](README.md#cli-and-configuration) |
| `tcp.h` | Run a coroutine-based TCP client and echo server | [tcp_echo, tcp_lifecycle, retry_backoff](README.md#loopback-sockets) |
| `thread.h` | Coordinate OS threads with a synchronization event | [threads_and_atomics](README.md#threads-and-scheduled-jobs) |
| `time.h` | Measure elapsed time and format calendar time | [coroutines_sleep](README.md#queues-resources-and-deadlines), [timers_and_jobs](README.md#threads-and-scheduled-jobs), [system_info](README.md#system-and-low-level-utilities) |
| `unitest.h` | Select test groups and observe a failed expectation in the exit status | [unitest_example](README.md#unit-tests), [unitest_async](README.md#test-coroutine-results) |

The [rpc_generated and json_struct examples](README.md#rpc-and-generated-data-types) use `gen` to turn a coost `.proto` file into a service interface and a JSON data type.

The [JSON service](README.md#json-service) combines `flag.h`, `co.h`, `json.h`, `log.h` and `rpc.h` in one loopback exchange. The [metrics service](README.md#metrics-service) also uses `fs.h` to persist snapshots and `co::event` to coordinate publication and shutdown across RPC clients.

## Selected operations

The [catalog check](scripts/check-catalog.ps1) checks header names and example links. It does not infer operation coverage from includes. The tables below describe a subset of operations checked by [verify.ps1](scripts/verify.ps1). Use the target and case names to find the corresponding records in `summary.json`.

- **Contract** checks behavior documented by the public API or the standard container type.
- **Observed** checks behavior of [coost da8f57a](https://github.com/aqpanaciy/coost/tree/da8f57aaa8426134710830d42407de62d3b5773f). Recheck it when changing the pin.
- **Example** checks a rule chosen by this application.

### [flags_config](examples/flags_config.cc)

| Operation | Runner case | Checked result and limit | Status |
| --- | --- | --- | --- |
| `flag::run_before_parse`, `flag::run_after_parse` | `lifecycle-cli` | Callbacks see 3 before parsing and 12 afterwards. The trace checks their order on a successful parse. | Contract |
| `flag::set_config_path`, `flag::parse` | `lifecycle-default` | With only the subcommand name in the parser's argument list, the count stays 3 despite the configured path. | Observed |
| File and CLI precedence | `lifecycle-config`, `lifecycle-cli` | With a positional argument the file sets 8. The alias `-n=12` overrides the count while retaining the file's label. | Observed |
| `flag::hide`, `flag::unhide` | `help-hidden`, `help-restored` | Only ordinary help lists `workers`. Both help screens list `count`. Visibility alone does not validate values. | Contract |
| `flag::set_program_version` | `version` | Standalone `--version` prints `flags_config 1.0`. | Observed |
| Invalid numeric input | `lifecycle-invalid` | Parser emits a diagnostic and exits with 0 before the after callback. | Observed |
| Unsigned `--count` | `uint32-max`, `uint32-overflow` | Accept 4294967295. For 18446744069414584321 require a range diagnostic and no settings line even though the parser exits with 0. | Observed |
| Positive count rule | `lifecycle-zero` | Zero parses successfully, then the subcommand rejects it with exit code 2. | Example |

### [strings_and_numbers](examples/strings_and_numbers.cc)

| Operation | Runner case | Checked result and limit | Status |
| --- | --- | --- | --- |
| `find`, `ifind`, `contains` | `empty-pattern` | An empty pattern matches only at positions below the string size. Compare C strings, coost strings and standard strings before and after reserving or clearing storage. | Observed |
| `stou32`, `stou64` | `stou32`, `stou64` | Check the value and error code at decimal and hexadecimal boundaries, including leading whitespace, signs and K/k scaling. Reject an excessive magnitude with `ERANGE` before narrowing or scaling. | Observed |

### [random_values](examples/random_values.cc)

| Operation | Runner case | Checked result and limit | Status |
| --- | --- | --- | --- |
| `co::rand()`, `co::rand(seed)` | `default`, `seeded` | Values lie strictly between 0 and 2,147,483,647. Start the seeded overload inside the same interval. | Contract |
| `co::rand(seed)`, `co::rand64(seed)` | `seeded` | Each pair of independent states advances identically for 1,000 calls. The 64-bit sample starting at 0 exercises both high-bit values. This checks replay within one build, without promising a fixed sequence across versions. | Observed |

### [memory_and_containers](examples/memory_and_containers.cc)

| Operation | Runner case | Checked result and limit | Status |
| --- | --- | --- | --- |
| `co::list`, `co::set`, `co::hash_map` | `stl` | Four list entries yield three sorted keys with counts 1, 1, 2. Hash iteration order is irrelevant. | Contract |
| `std::vector` with `co::stl_allocator` | `stl` | Three elements are constructed after reserving capacity. One is destroyed by `pop_back` and two at scope exit. | Contract |
| `co::make_unique`, `co::make_shared` | `default` | The shared object survives the first release. Three objects are destroyed across manual, unique and shared ownership. No custom deleter is assumed. | Example |

### [text_parsing](examples/text_parsing.cc)

| Operation | Runner case | Checked result and limit | Status |
| --- | --- | --- | --- |
| `trim`, `match`, `remove_prefix`, `remove_suffix`, `co::split` | `default`, `pattern`, `empty` | Match the wrapper before removing it. Two splits preserve the comma in the label. This record requires three nonempty fields. | Example |
| `co::stoi`, `co::stob` | `zero`, `number`, `boolean` | Check the error flag for each conversion. Zero and false are valid, while invalid fields produce distinct diagnostics and exit 2. | Example |
| `escape`, `unescape`, `co::ptoh` | `default` | Restore a newline, quotes and a backslash. Check a 0x prefix and hexadecimal digits without assuming an address. | Observed |

### [json_inspect](examples/json_inspect.cc) and [json_roundtrip](examples/json_roundtrip.cc)

| Operation | Runner case | Checked result and limit | Status |
| --- | --- | --- | --- |
| `json_inspect` — `string_size`, `operator==`, `operator!=` | `embedded-zero` | Compare all three bytes of `A\u0000B` with explicit-length strings. Reject a prefix and a changed suffix. | Example |
| `json_roundtrip` — `str`, `parse` | `zero`, `controls` | Check exact escapes for NUL, U+0001, U+001F, newline and tab. Independently parse the output and compare the decoded name using ordinal equality. | Observed |
| Iteration, `get`, `str`, `pretty`, `parse_from` | `default`, `malformed` | Compare typed fields and ordered IDs after both round-trips. An incomplete object produces exit 2. Object key order is irrelevant. | Example |
| `dbg` | `default` | A 512-byte ASCII string is complete. At 513 bytes the preview contains 32 bytes and three dots. The exact preview format is revision-specific. | Observed |
| `remove`, `erase` | `default` | At index 1, replacing with the last element yields [1,4,3], while shifting yields [1,3,4]. | Observed |

### [fs_deep_dive](examples/fs_deep_dive.cc)

| Operation | Runner case | Checked result and limit | Status |
| --- | --- | --- | --- |
| `fs::file::open`, `seek`, `read`, `write` | `default` | Truncate (w), append (a), read (r), overwrite in place (m), then read and write (+). Check a slice and the full six bytes after reopening. | Contract |
| `fs::dir` iterator and `all()` | `default` | Sort two independent listings and compare both with the expected two names. Enumeration order is unspecified. | Example |
| `fs::mv`, `path::split`, `dir`, `ext`, `fs::rm` | `default`, `missing` | Check the renamed path and confirm the old name is gone. Recursive cleanup runs on success and on the deliberate open error. | Example |

### [log_sink](examples/log_sink.cc) and [logging](examples/logging.cc)

| Operation | Runner case | Checked result and limit | Status |
| --- | --- | --- | --- |
| `log::set_write_cb`, `log::close` | `default`, `local` in log_sink | Copy buffers by length and find all three markers once, in order, after close. With local output enabled the file matches the captured bytes. No callback count is assumed. | Contract |
| `max_log_file_size`, `max_log_file_num` | `rotation` in logging | Confirm the first rename. After four separate oversized flushes, the list names archives 3 and 4. Only these files and the list remain. The callback follows the local write on this revision. | Observed |

### [hash_streaming](examples/hash_streaming.cc)

| Operation | Runner case | Checked result and limit | Status |
| --- | --- | --- | --- |
| MD5 and SHA-256 init, update, final | `default` | Compare 16 and 32 raw bytes with one-shot digests, then compare hex with fixed vectors. Finalize empty contexts and exercise six chunk sizes on bytes 0 through 255. | Contract |
| `base64_encode`, `base64_decode` | `default` | Round-trip both inputs and compare the encoded binary SHA-256 digest with a fixed string. | Contract |

### [config_reload](examples/config_reload.cc)

| Operation | Runner case | Checked result and limit | Status |
| --- | --- | --- | --- |
| `fs::file`, `json::any::parse_from` | `default` | Read at most 1 KiB plus one overflow byte. Compare contents on each poll. Reject stale versions, wrong types, invalid worker counts and malformed JSON without changing either active field. | Example |
| `co::tasked::run_every`, `stop` | `default` | Check active versions 1, 1, 2, 2, 2, 2, 2, 3. Stop from the main thread before deleting the file. The example serializes edits and polls. | Example |

### Coroutine coordination

| Operation | Runner case | Checked result and limit | Status |
| --- | --- | --- | --- |
| [worker_pool](examples/worker_pool.cc) — `co::mutex`, `co::event`, `co::wait_group` | `sched-1`, `sched-2` | Producers wait at capacity. Four consumers drain 1,000 distinct IDs exactly once in each run, whether the queue closes empty or with work pending. Queue size and shutdown policy belong to the example. | Example |
| [resource_pool](examples/resource_pool.cc) — `co::pool`, `co::pool_guard` | `sched-1`, `sched-2` | A cache with capacity one and a destroy callback accepts two simultaneous checkouts. Verify scheduler ownership, reuse, release of excess returns and destruction of cached items at scope exit. | Observed |
| [coroutine_timeout](examples/coroutine_timeout.cc) — timed `co::event::wait` | `sched-1`, `sched-2` | The early wait succeeds. The late wait returns false before the worker is released. Both workers publish 42 and complete. | Example |
| [coroutines_sleep](examples/coroutines_sleep.cc) — `co::sleep`, `time::sleep` | `default` | A peer runs during coroutine sleep and after thread sleep on one Windows scheduler. Compare event order only. | Observed |

### Asynchronous tests and load

| Operation | Runner case | Checked result and limit | Status |
| --- | --- | --- | --- |
| [unitest_async](examples/unitest_async.cc) — `go`, `co::wait_group`, `EXPECT_EQ` | `default`, `failure` | Only the test context checks the four result slots and total. The deliberate `wrong_total` mismatch reports 30 vs 31 and exits with 1. | Example |
| [coroutines_scale](examples/coroutines_scale.cc) — `co::atomic_inc`, `co::event` | `default`, `scale-20000` | Both counters must equal the batch size (256 regular, 20,000 long). Release all workers together. The 15-second deadline is an application choice. | Example |
| [coroutines_scale](examples/coroutines_scale.cc) — count validation | `zero`, `oversized` | Reject 0 and 20,001 with exit 2 before scheduling work. | Example |
| [benchmark_example](examples/benchmark_example.cc) — `BM_sub_group_begin`, `BM_use` | `default` | Verify equal strings and match counts before timing. Require both pairs of rows without comparing speeds. | Example |

### Loopback lifecycle and protocols

The runner adds `-1` and `-2` to the case names below. Both passes check that the port can be bound before and after the process runs.

| Operation | Runner case prefix | Checked result and limit | Status |
| --- | --- | --- | --- |
| [tcp_lifecycle](examples/tcp_lifecycle.cc) — `tcp_server::stop`, `conn_num`, `tcp_client::recv` | `lifecycle` | After three acknowledgements a new connection fails. Release handlers, read EOF, observe zero connections and repeat with a new server on the same port. No platform-specific refusal code is required. | Observed |
| [retry_backoff](examples/retry_backoff.cc) — `tcp_client::connect`, `co::event`, `co::sleep` | `retry` | Startup follows a failed attempt. Verify the acknowledgement on attempt two and stop after three failures when offline. Delays and limits are application choices. | Example |
| [udp_echo](examples/udp_echo.cc) — `udp_socket`, `sendto`, `recvfrom` | `udp`, `udp6` | Verify address family, two payloads and an idle timeout on IPv4 and IPv6 loopback. | Observed |
| [binary_protocol](examples/binary_protocol.cc) — `hton16`, `hton32`, `ntoh16`, `ntoh32`, `recvn`, `recv` | `frames` | Compare the valid header with fixed wire bytes. Read a binary body in chunks and distinguish unsupported version, type, premature EOF and length above 1 KiB. | Example |
| [rpc_multi_service](examples/rpc_multi_service.cc) — `add_service`, `call` | `services` | Three clients get matching service names and IDs, pong and an unknown-method error. Only six application calls reach the counter. | Example |
| [rpc_timeout](examples/rpc_timeout.cc) — `call`, `co::timeout`, `log::set_write_cb` | `timeout` | A receive timeout preserves the sentinel and logs an error. Verify recovery with the same client before and after the delayed handler finishes. The drain check depends on the pinned TCP log format. | Observed |
| [metrics_service](examples/metrics_service.cc) — `rpc_server::stop`, `co::event`, `log::close` | `idle`, `active` | Reject new submissions on an open connection and finish an admitted request before the final snapshot. Check the saved counts and log after an invalid limit update. The admission policy belongs to the example. | Example |

### Console utilities

| Operation | Runner case | Checked result and limit | Status |
| --- | --- | --- | --- |
| [checksum_manifest](examples/checksum_manifest.cc) — `fs::dir`, `fs::file`, MD5 and SHA-256 updates | `default`, `changed`, `missing` | Sort three relative paths, compare the binary file with one-shot digests, reread JSON and rescan without the manifest. A same-length edit or missing file returns 2. Remove the private tree in all cases. | Example |
| [csv_to_json](examples/csv_to_json.cc) — JSON string output | `controls`, `zero` | Verify that byte 0x01 becomes `\u0001` in the saved file and parses back correctly. Reject NUL in CSV input with exit 2. | Example |
| [csv_to_json](examples/csv_to_json.cc) — `split`, `trim`, `stoi`, `stob`, `json::array` | `default`, `semicolon`, `quoted`, `number`, `empty` | Preserve an empty last field, check typed output after reading it back and report the input line for bad data. The four-column dialect has no quoting or escaping. | Example |
| CSV file output | `write-error`, `existing` | A missing output directory causes exit 1. An existing output path is rejected with exit 2. | Example |
| [json_validate](examples/json_validate.cc) — `parse_from`, `has_member`, `get`, type checks | `default`, `converted`, `violations`, `syntax` | Accept one job or a nonempty array. Check three ordered diagnostics for a missing name, invalid range and wrong type. Report malformed JSON separately. | Example |
| [cli_skeleton](examples/cli_skeleton.cc) — `flag::parse`, `log::info`, `log::close` | `config`, `missing` | Check the configured input and line count in the console and log. An unavailable input file returns 2 after flag parsing. | Example |
| Built-in commands and generated configuration | `help`, `version`, `generate`, `generated` | Verify help, version and the file written next to a private executable copy. Read its settings back in a separate process. The parser exits early for built-in commands. | Observed |

### Independent checks in coost-docs

Compared with the [API inventory at 56c9973](https://github.com/aqpanaciy/coost-docs/blob/56c9973/coverage/api.csv) using coost `c64b156`. The JSON, substring search and unsigned conversion regression cases above use the current pin. These tests run separately from the example suite.

- [CLI tests](https://github.com/aqpanaciy/coost-docs/blob/56c9973/tests/system/application.cc) cover defaults, a configured path and an alias override. A [child process](https://github.com/aqpanaciy/coost-docs/blob/56c9973/tests/system/process.cc) checks invalid input. The example adds callback traces, help visibility and application validation.
- [Random tests](https://github.com/aqpanaciy/coost-docs/blob/56c9973/tests/system/vectors.cc) compare seeded outputs with an independent calculation and fixed values. The example compares two live states per generator.
- [Container tests](https://github.com/aqpanaciy/coost-docs/blob/56c9973/tests/containers/containers.cc) compare deque and map operations with standard containers. [Ownership tests](https://github.com/aqpanaciy/coost-docs/blob/56c9973/tests/memory/memory.cc) check destruction on release. The `stl` case adds sorted lookups and vector element lifetimes.
