# Public API coverage

This index covers the public headers under `include/co` in the coost revision listed in the [README](README.md#build-and-run). The scenario column describes what a reader can learn or check. The status column indicates whether an example is available.

| Header | Scenario | Status |
| --- | --- | --- |
| `align.h` | Round sizes and addresses up and down to an alignment boundary | Pending |
| `all.h` | Compile and link a program using the umbrella header | [hello_coost](README.md#examples) |
| `assert.h` | Observe a failed runtime assertion in a child process | [crash_report](README.md#logging-and-crash-diagnostics) |
| `atomic.h` | Count from multiple threads and update a value with compare-and-swap | [threads_and_atomics](README.md#threads-and-scheduled-jobs) |
| `base64.h` | Round-trip binary data through Base64 | Pending |
| `benchmark.h` | Register, run, and read the output of a microbenchmark | Pending |
| `byte_order.h` | Convert integers between host and network byte order | [socket_tcp](README.md#loopback-sockets) |
| `clist.h` | Insert and remove elements in an intrusive list | Pending |
| `closure.h` | Bind arguments and show reusable and one-shot callbacks | [coroutines_basic](README.md#coroutines) |
| `co.h` | Launch and synchronize coroutines, reuse resources, and handle timers and I/O events | [coroutines_basic, coroutines_sync, coroutines_advanced](README.md#coroutines) |
| `def.h` | Identify platform and architecture and use coost integer aliases | Pending |
| `defer.h` | Clean up resources on scope exit | Pending |
| `dtoa.h` | Format floating-point values | [strings_and_numbers](README.md#strings-and-json) |
| `error.h` | Retrieve an error code and print its message | [logging](README.md#logging-and-crash-diagnostics) |
| `flag.h` | Parse typed flags, positional arguments, and a configuration file | [flags_config](README.md#cli-and-configuration) |
| `fs.h` | Create, inspect, move, and remove temporary files and directories | Pending |
| `json.h` | Parse, construct, update, and serialize nested JSON | [json_roundtrip](README.md#strings-and-json) |
| `log.h` | Configure log levels and output, then capture a crash report | [logging and crash_report](README.md#logging-and-crash-diagnostics) |
| `md5.h` | Compare an MD5 digest against a known test vector | Pending |
| `mem.h` | Allocate aligned memory and manage object lifetime with coost pointers | Pending |
| `murmur_hash.h` | Hash known inputs and compare against expected values | Pending |
| `os.h` | Inspect process information, executable paths, and environment variables | Pending |
| `path.h` | Join, normalize, and inspect paths | Pending |
| `print.h` | Print with `co::println`, including from two threads | [hello_coost](README.md#examples), [flags_config](README.md#cli-and-configuration) |
| `rand.h` | Generate bounded values, random bytes, and strings from a chosen alphabet | Pending |
| `rpc.h` | Register a service and exchange JSON requests and responses | [rpc_manual, rpc_generated](README.md#rpc-and-generated-data-types) |
| `sha256.h` | Compare a SHA-256 digest against a known test vector | Pending |
| `sock.h` | Exchange loopback messages over low-level TCP and UDP sockets | [socket_tcp, udp_echo](README.md#loopback-sockets) |
| `stl.h` | Store and retrieve values in containers backed by the coost allocator | Pending |
| `string.h` | Modify strings, search substrings, and convert numbers | [strings_and_numbers](README.md#strings-and-json) |
| `tasked.h` | Run one-shot and recurring tasks and stop their scheduler | [timers_and_jobs](README.md#threads-and-scheduled-jobs) |
| `tcp.h` | Run a coroutine-based TCP client and echo server | [tcp_echo](README.md#loopback-sockets) |
| `thread.h` | Coordinate OS threads with a synchronization event | [threads_and_atomics](README.md#threads-and-scheduled-jobs) |
| `time.h` | Measure elapsed time and format calendar time | [timers_and_jobs](README.md#threads-and-scheduled-jobs) |
| `unitest.h` | Run test groups and observe a failing assertion in the exit status | Pending |

The [rpc_generated and json_struct examples](README.md#rpc-and-generated-data-types) use `gen` to turn a coost `.proto` file into a service interface and a JSON data type.
