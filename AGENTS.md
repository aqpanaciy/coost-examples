# Repository guidance

## Scope

This repository contains runnable examples that demonstrate coost APIs. Keep each example focused on a specific use case. Put changes to the coost library in its own repository.

## Build and verification

- Use xmake for example targets and MinGW-w64 GCC on Windows as the primary toolchain. Use C++17.
- Document how to obtain the coost dependency, including the version or revision an example uses. Keep personal paths and toolchain installation directories out of versioned build files.
- For each example, document the xmake target, how to build and run it, any required arguments, and the expected output or behavior.
- Build and run the affected examples with MinGW-w64 before reporting changes as verified. For a client/server example, verify the full exchange and document how to stop both programs.

## Language and documentation

- Write all repository documentation and code comments in English. Keep instructions needed to build, run, and understand the examples close to the code.
- Write project plans, research, design explorations, and similar working documents in Notion in the developer's language. Keep repository documentation current when those decisions affect how an example is used.
