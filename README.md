# coost examples

Small C++ examples for learning [coost](https://github.com/idealvin/coost) and trying its APIs in isolation. Each example will be a runnable program with a clear purpose and an expected result.

## Intended examples

- Start coroutines with `go` and wait for them with `co::wait_group`.
- Exchange messages over TCP with a client and server on the same machine.
- Read command-line flags, parse JSON, and log the results.
- Define and call a JSON RPC service.

## Development environment

- **Build system** — xmake.
- **Primary toolchain** — MinGW-w64 with GCC on Windows.
- **Language standard** — C++17.

The repository currently contains documentation. Build and run commands will be added with the first example, along with instructions for obtaining the version of coost it uses.

## Documentation

Source comments and in-repository documentation are written in English. Project plans, research, and design notes are kept in Notion in the developer's language. See [AGENTS.md](AGENTS.md) for repository conventions.
