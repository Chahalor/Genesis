# Tests

Genesis is tested with **Probe**, a declarative test runner for command-line
programs. A library is not a command, so each tested module has a **control
program**: a small C program that exercises the module's public API and prints
what it observes as JSON. Probe runs the control programs and compares their
output with the expected values written in YAML cases.

```
tests/
├── Makefile                 build flavors, Probe targets, static checks
├── project.yml              Probe project: binary, cases, inherited env
├── control                  Probe binary: control <program> <scenario> [args...]
├── controls/
│   ├── support/control.[ch] scenario dispatch and JSON writer
│   └── <program>.c          one control program per tested module
└── cases/<program>/<behavior>/case.yml
```

## Test-first module workflow

The module skeleton is complete before implementation starts. First write its
public headers (`types.h`, the module API header, and `setting.h` or `error.h`
when needed). Specify the contract of each public function in the API docs:
accepted arguments, results and error codes, effects on state, ownership,
defaults and limits. Then write the control scenarios and Probe cases for
those contracts. An initially failing case is expected at this stage.
Implement the module only after the API, contracts and cases are reviewable
together.

For a behavior bug, add a case that fails on the old behavior before fixing
it, and mark its description as a regression. Keep the case afterward. For a
public API change, update the contract and its cases first. This workflow
also applies when existing modules are revised.

## Writing a control and its cases

A control program declares a table of named scenarios and calls `ctl_main`.
A scenario calls the API under test and prints the **observed** values with
the helpers of `tests/controls/support/control.h` (`ctl_begin`, `ctl_status`,
`ctl_int`, `ctl_bool`, `ctl_str`, `ctl_mem`, `ctl_object`, `ctl_array`...,
`ctl_end`). `ctl_status` prints a status code symbolically: `0` as `"OK"`,
known errno values by name (`"EINVAL"`, `"ENOMEM"`...), negative module codes
as integers. A scenario never asserts: the **expected** values belong to the
cases only. Scenarios may take inputs from argv so that one scenario serves
several cases. New `controls/<program>.c` files are picked up by the Makefile
automatically.

```c
static int	scenario_strerror(int argc, char **argv)
{
	ctl_begin();
	ctl_str("message", core_buffer_strerror(atoi(argv[0])));
	ctl_end();
	return (0);
}
```

```yaml
# tests/cases/buffer/strerror_module_error/case.yml
description: -BUFFER_ERROR_SOURCE_OUT_OF_RANGE a son message propre
kind: command
run: [buffer, strerror, "-1"]
expect:
  exit: 0
  stdout:
    json: {message: "Source range is outside the buffer contents"}
```

Each case runs in a fresh temporary directory, with `HOME` and `TMPDIR`
inside it. A case whose program exits from inside the library (for example
`args --help`, which calls `exit`) leaves memory that Valgrind reports as
leaked: it declares `requires: [unwrapped]` and is skipped by
`test-valgrind` only. Expected objects are matched as subsets; lists must have the same
length. The complete case format is in `build/vendor/probe/README.md` once
Probe is extracted.

## Running

Prerequisites: a C11 compiler with AddressSanitizer and
UndefinedBehaviorSanitizer, Python 3.10+ with PyYAML and jsonschema
(`python3-yaml`, `python3-jsonschema`), Valgrind and Cppcheck. pytest is not
required. Probe itself is pinned in `third_party/dist` and extracted offline
under `build/vendor/probe` by `scripts/build-deps.sh` (see
[third_party/README.md](../third_party/README.md)).

```sh
make test
```

`make test` delegates to `tests/Makefile` and runs these targets in order:

| Target | Check |
| --- | --- |
| `test-strict` | Compile the reviewed modules (core, error, memory, random, times, log, format, UUID) as ISO C11 with `-pedantic -Werror`, without output. |
| `test-cases` | Run every case against the plain controls. |
| `test-bucket` | Run the `memory/` and `memory_arena/` cases against controls built with the bucket memory manager (`GENESIS_MEM_MANAGER_TYPE=0`). |
| `test-sanitize` | Run every case under AddressSanitizer and UndefinedBehaviorSanitizer, plus the bucket memory cases. |
| `test-valgrind` | Run every case under Valgrind Memcheck; an error or a leak exits 99 and fails the case. |
| `test-cppcheck` | Analyze all of standards, core and lib with Cppcheck warnings, style, performance and portability checks (project `tests/genesis.cppcheck`). |

Select cases with Probe selectors through `CASES`: by number, range, name or
domain.

```sh
make -C tests test-cases-list                      # numbered cases
make -C tests test-cases CASES="buffer/"           # one program
make -C tests test-cases CASES="3-9 uuid/"         # combination
make -C tests test-sanitize CASES="format/"
```

Each flavor (plain, san, bucket, bucket-san) compiles the library once into
`build/tests/<flavor>/`; the control programs link against that archive, so a
second `make test` without changes rebuilds nothing.

Archive integrity is checked with `make -C tests test-archive`. The root
`make norm` runs Cppcheck through `tests/Makefile`.
`make -C tests test-dev-format` is an optional local check of the ignored
`.dev/main.c` demo.

The sanitizer target defaults to leak detection. In an environment where
LeakSanitizer cannot run under process tracing, use
`ASAN_OPTIONS=detect_leaks=0:halt_on_error=1`; Memcheck still checks leaks.
`CPPCHECK`, `VALGRIND` and `PYTHON` can name custom executables.

Cppcheck is configured by the project file `tests/genesis.cppcheck`: analyzed
paths (`src/standards`, `src/core`, `src/lib`), include directories, the
`gnu` library (Genesis uses GCC
builtins such as `__builtin_expect` in `GENESIS_LIKELY`/`GENESIS_UNLIKELY`; without it
Cppcheck misreads those conditions) and suppressions. Cppcheck project
files cannot hold the enabled checks, the exit code or inline suppressions, so
`test-cppcheck` passes only `--enable`, `--error-exitcode=1` and
`--inline-suppr`. Analysis results are cached under `build/tests/cppcheck`; the cache is reset
whenever `tests/genesis.cppcheck` changes.

Cppcheck 2.13 incorrectly reports `unsignedLessThanZero` on the bounds checks
for the error message tables, so that diagnostic is suppressed in the project.
`variableScope` is also suppressed: the norm declares variables at the start
of their scope, which is what that diagnostic asks to change. Other enabled
diagnostics fail the target.
