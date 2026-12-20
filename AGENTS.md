# Repository guidance

## Scope

This repository contains runnable examples that demonstrate coost APIs. Keep each example focused on a specific use case. Put changes to the coost library in its own repository.

## Licensing

- Contribute original examples, sample data, scripts, and documentation under the repository's [MIT License](LICENSE).
- Before adding third-party material, including adapted snippets, check that its terms permit the intended use and redistribution. Record its source, revision, author, and license alongside the material. Preserve required notices and identify any changes.
- When distributing binaries, review the licenses of the linked dependencies at the revisions used for the build. Include any required license texts and notices in the distribution.

## Build and verification

- Use xmake for example targets and MinGW-w64 GCC on Windows as the primary toolchain. Use C++17.
- Keep the full coost commit ID in `scripts/coost.rev`. Use that file for local and CI checkouts and run `scripts/check-coost.ps1` before verification. When updating the pin, review the dependency license link and API coverage. Keep personal paths and toolchain installation directories out of versioned build files.
- For each example, document the xmake target, how to build and run it, any required arguments, and the expected output or behavior.
- Build and run the affected examples with MinGW-w64 before reporting changes as verified. For a client/server example, verify the full exchange and document how to stop both programs.
- Register each new target in `scripts/verify.ps1` with its expected output and exit status. Run the MinGW-w64 and MSVC suites sequentially when changing shared build or verification code. Keep generated files under the corresponding toolchain directory and reports separate by group. Run both groups when changing shared tooling. Keep the catalog check, header index and documented counts consistent.

## Language and documentation

- Write all repository documentation and code comments in English. Keep instructions needed to build, run, and understand the examples close to the code.
- Write project plans, research, design explorations, and similar working documents in Notion in the developer's language. Keep repository documentation current when those decisions affect how an example is used.
