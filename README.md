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

The [API coverage index](API-COVERAGE.md) maps public headers to runnable examples and identifies gaps in the catalog.

## Documentation

Source comments and in-repository documentation are written in English. Project plans, research, and design notes are kept in Notion in the developer's language. See [AGENTS.md](AGENTS.md) for repository conventions.
