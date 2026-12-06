# Testing Chagylgan

Run the commands below from the repository root. Tests use an already-built
compiler; the test runner does not build it automatically.

## Setup

1. Build `chag` with the project's LLVM dependencies. Rebuild it after compiler
   changes so the tests exercise the current source.
2. Install Python 3.11 or newer and `uv`.
3. Make LLVM's `opt` and `FileCheck` executables available on your machine.
   Use tools compatible with the LLVM version used to build `chag`.
   Installing `lit` does not install these executables, and having LLVM libraries
   does not necessarily mean its command-line tools are installed.
4. Install the locked Python test dependencies:

   ```sh
   uv sync --project tests --locked
   ```

5. Create `tests/tools.local.toml` with absolute paths to real executables:

   ```toml
   [tools]
   chag = "/absolute/path/to/chag"
   opt = "/absolute/path/to/opt"
   filecheck = "/absolute/path/to/FileCheck"
   ```

   If LLVM tools are on your shell's `PATH`, `command -v opt` and
   `command -v FileCheck` can help locate them. Otherwise, use their installation
   paths. The local TOML file and `tests/.venv/` are gitignored; do not commit
   machine-specific paths. No tool-path environment variables are required.

The suite configuration checks that the TOML file can be read, that `[tools]`
contains the required string values, and that each path is absolute and points
to an executable file. Invalid setup stops discovery with a descriptive error.

## Running tests

Run the existing code-generation suite:

```sh
uv run --project tests --locked lit -v tests/code-gen
```

Run only the greeting test:

```sh
uv run --project tests --locked lit -v tests/code-gen/salam.test
```

Check test discovery without executing the compiler:

```sh
uv run --project tests --locked lit --show-tests tests/code-gen
```

`-v` shows commands and output for failing tests. A successful discovery run
only establishes that lit can load the configuration and find tests; it does
not establish that compilation or IR checks pass. These are direct lit commands,
not CTest commands or CMake build targets.

## Layout and responsibilities

```text
tests/
  README.md
  pyproject.toml
  uv.lock
  tools.local.toml
  code-gen/
    lit.cfg.py
    salam.test
    inputs/
      salam.suu
```

`pyproject.toml` and `uv.lock` define a shared Python environment for test suites.
`tools.local.toml` supplies machine-specific tool paths. `code-gen/lit.cfg.py`
defines the current suite: it discovers `.test` files, excludes `inputs/`, and
registers the tool substitutions. The configuration is in the same directory as
the test; lit can also discover suite configuration in an ancestor directory.

Test categories are separated by purpose. Only `code-gen/` exists today:

| Category | Status | Responsibility |
| --- | --- | --- |
| Code generation | Implemented | Compile Suu fixtures, verify LLVM IR, and check selected translation properties. |
| Unit tests | Future | Exercise individual C++ APIs, such as lexer tokenization and parser AST construction. These need not use lit or Python. |
| Diagnostics | Future | Check that invalid programs fail normally with useful diagnostics. |
| Runtime tests | Future | Compile and execute generated programs, checking output and exit status. These require additional execution/linking tools. |

New categories can have their own directories and runners while sharing Python
dependencies when needed. There is no requirement to make C++ unit tests use
lit. If multiple lit suites later need identical configuration, common setup can
be factored out rather than copied. Future categories are not currently runnable.

## How a code-generation test works

The existing `salam.test` performs four steps:

1. Remove and recreate a test-specific temporary directory.
2. Run `chag` there on `inputs/salam.suu`, producing `output.ll`.
3. Run `opt -passes=verify -disable-output` on the generated IR.
4. Run FileCheck against the expectations written in `salam.test`.

Each test must isolate its working directory because `chag` currently writes a
fixed filename, `output.ll`. This prevents parallel tests from overwriting one
another and prevents a stale file from satisfying a later check. Generated test
artifacts live under `code-gen/.lit/`; they are not source fixtures and should
not be committed.

The tools have distinct roles:

- **lit** reads `RUN:` directives, executes commands, and reports pass/fail.
  Commands normally must exit successfully.
- **opt** is LLVM's IR processing tool, not Clang. The verification pass checks
  structural validity without compiling the IR into an executable.
- **FileCheck** matches text against expectations. It does not understand LLVM
  semantics or execute the program.

The greeting test checks the exact UTF-8 bytes of the global string, a `main`
function, a `puts` call referencing that string, and a zero return value. It does
not check actual terminal output. That belongs to a future runtime test.

## Reading and adding tests

Keep Suu input in `inputs/<name>.suu` and commands/expectations in `<name>.test`.
Suu does not currently support comments, so do not put testing directives inside
the source fixture.

| Syntax | Meaning |
| --- | --- |
| `RUN:` | A command executed by lit. |
| `%chag`, `%opt`, `%FileCheck` | Custom substitutions loaded from the local tools file. |
| `%s` | Full path to the current test file. |
| `%S` | Directory containing the current test file. |
| `%t` | A test-specific temporary pathname; the test creates any directory it needs. |
| `CHECK:` | Find matching text after the preceding match; intervening text is allowed. |
| `CHECK-LABEL:` | Identify a logical section, such as a function. |
| `{{pattern}}` | A regular-expression portion of a FileCheck expectation. |
| `[[NAME:pattern]]` | Capture matching text for reuse as `[[NAME]]`. |

`CHECK` directives belong to FileCheck, not lit. For example, `%FileCheck "%s" <
"%t.dir/output.ll"` reads expectations from the test file and compares them with
the generated IR supplied through standard input.

For each new test, choose one behavior, use the smallest useful input, and check
only properties that matter. Avoid whole-IR snapshots or exact generated names
when captures can express the intended relationship. A verifier pass does not
prove correct translation, and a FileCheck match does not prove correct runtime
behavior. Keep regression tests for fixed compiler bugs.

## Troubleshooting

- **Configuration error:** check `tests/tools.local.toml`, spelling of its keys,
  absolute paths, and executable permissions.
- **Compiler failure:** inspect lit's verbose output and reproduce the compiler
  command. Ensure the configured binary was rebuilt after source changes.
- **Verifier failure:** inspect the generated `output.ll`; LLVM found invalid IR
  or the selected tool is incompatible with the emitted IR.
- **FileCheck failure:** compare its expected pattern with the reported input.
  Determine whether the compiler regressed or the expectation needs an intentional
  update; do not simply weaken the check to make it pass.
- **Missing Python imports:** use `uv run --project tests` rather than a different
  Python environment. Editor diagnostics are separate from test execution.
