# Contributing to coost-examples

Start with the [build instructions](README.md#build-and-run) and check the [API index](API-COVERAGE.md) for related examples. Keep each example focused on one observable behavior. Submit changes to the coost library in its own repository.

## Add an example

1. Choose a descriptive `snake_case` target name. Create `examples/<target>.cc` and add the same name to the `examples` list in [xmake.lua](xmake.lua). See [hello_coost.cc](examples/hello_coost.cc) for a minimal program. Put small input files in [examples/data](examples/data/).
2. Check the result in the program, including in Release builds. Print a stable success message and return zero on success. Return a nonzero code with a diagnostic on unexpected failure. For network examples, use loopback, bound the wait time and stop both endpoints before exiting.
3. Add a row to the [README table](README.md#examples) linking to the source. Document the build and run commands, arguments, expected output and exit status. Mention required ports, privileges, cleanup and any intentional failure. Update the example and scenario counts where applicable.
4. Update [API-COVERAGE.md](API-COVERAGE.md). Link each relevant header to the README section with the run commands. Extend an existing row when the header is already listed.
5. Add a regular case to `Invoke-Suite` in [scripts/verify.ps1](scripts/verify.ps1). Use stable output fragments instead of timestamps, thread IDs or benchmark timings. The runner starts each program in a temporary working directory containing a copy of `examples/data`.

For example, the greeting check uses the default exit code of zero.

```powershell
Invoke-Example hello_coost 'Hello, coost!'
```

Give additional cases unique names with `-Case`. For an expected error, check the diagnostic and specify the actual exit code. For example, the unit test demonstration returns 1.

```powershell
Invoke-Example unitest_example 'wrong_extension' -Case failure -Arguments @('--paths', '--demo_failure') -ExitCode 1
```

Keep a small regular case for every target. Register additional load cases in `Invoke-LongSuite` and update the long scenario count. The runner derives the long build targets from those registrations. Only the regular group checks coverage of every source in `examples/*.cc`. Both groups must select at least one scenario.

## Verify the change

From the repository root, run `pwsh -NoProfile -File scripts/verify.ps1 -Toolchain mingw -CatalogOnly` for a quick check. Use target names as link labels in the header table, separated by commas for shared links. Keep the counts in the README and header index consistent with the catalog output. Document individual operations and their limits separately from header coverage.

The runner enumerates both suites before building. Keep registrations deterministic and guard fixture writes with `if (!$listing)`. Use a unique target and case pair within each group. Only the optional Windows symlink check can skip (errors 1314 and 50).

Run the affected example from the repository root with MinGW-w64. For a new target or a change to shared tooling, run both suites in sequence so they can reuse the same ports.

```powershell
pwsh -NoProfile -File scripts/verify.ps1 -Toolchain mingw
pwsh -NoProfile -File scripts/verify.ps1 -Toolchain msvc
pwsh -NoProfile -File scripts/verify.ps1 -Toolchain mingw -Group long
pwsh -NoProfile -File scripts/verify.ps1 -Toolchain msvc -Group long
git diff --check
```

Review the [verification reports](README.md#verify-all-examples). Push and pull request checks run the regular group. To verify load cases in CI, dispatch the [workflow](.github/workflows/verify.yml) with `long` and inspect the artifacts for both compilers. In the pull request, describe the behavior, list the commands and compilers you used, and explain any skipped checks. Leave generated files, build outputs and local settings out of the change.

Write code comments and repository documentation in English. Original contributions follow the [MIT License](LICENSE). For third-party material, follow the [licensing guidance](AGENTS.md#licensing).
