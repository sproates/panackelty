# Build a small developer tool

The [developer-tools project](../../examples/tools/developer_tools/README.md)
combines file discovery, explicit subprocess execution and a small build loop.
It uses the alpha.17 language and existing filesystem/process APIs;
it does not add a build-system runtime or require a shell to interpret commands.

The application declares one installed command, `dev-tools`. Its three operations
are `find`, `run` and `build`. Install the released example directly from its
Git repository (Git 2.29 or newer is needed):

```sh
panack install --git https://github.com/sproates/panackelty.git --ref 03e7a0208a8f8343dc55307b12aeb79ad582e1cc --subdir examples/tools/developer_tools
panack dev-tools --help
```

The publisher supplies the manifest and lock; recipients need neither a source
checkout nor a manually created project. To adapt the program, start from the
linked project source. From its directory, `panack pack --output ../dev-tools.tar.gz`
creates an archive that another user can install with
`panack install ./dev-tools.tar.gz --offline` using the matching toolchain.
See [sharing a tool](SHARE_A_TOOL.md) for the complete installation workflow.

The development version also supports [configured task sequences](DEVELOPER_TASKS.md),
with a strict JSON contract and named steps. That guide explains how to install
the current source; the pinned published installation above retains its original
command set.

## Find inputs

Create a small tree:

```sh
mkdir -p demo/input/sub demo/input/generated demo/output
printf 'hello\n' > demo/input/greeting.txt
printf 'world\n' > demo/input/sub/place.txt
printf 'ignored\n' > demo/input/generated/cached.txt
panack dev-tools find demo/input '**/*.txt' '**/generated/**'
```

Expected output:

```text
greeting.txt
sub/place.txt
```

Quote patterns so your terminal passes them unchanged. One include pattern is
required; zero to four excludes are allowed. An exclude takes precedence, and a
matching directory is pruned before its children are listed.

| Pattern | Meaning |
| --- | --- |
| `*.txt` | A matching file directly in the root |
| `**/*.txt` | A matching file at any depth, including the root |
| `docs/?.txt` | One Unicode character before `.txt` beneath `docs` |
| `**/generated/**` | A `generated` directory at any depth and its descendants |

Matching is case-sensitive. `*` matches zero or more characters within one
component; `?` matches one Unicode scalar; `**` must occupy a whole component and
matches zero or more path components. Hidden names are ordinary names.
There is no bracket syntax, brace expansion, backslash escaping or absolute/parent
pattern. Empty, `.` and `..` components are rejected. Patterns are at most 128
characters. These rules belong to the example, not a general stdlib glob API.

Results are regular-file paths relative to the supplied root, sorted by the
language's string ordering. Symbolic links and special files are skipped; a
symlink supplied as the root is rejected. Missing/unreadable directories, invalid
UTF-8 filenames and control characters in names fail rather than silently omit
files. No matches succeeds with no output. Discovery completes before printing,
so a discovery failure does not leave a partial list.

The walk accepts at most 4,096 listed entries, 256 matching files, 16 nested
directory levels and 1,024 characters per relative path. The entry budget is
checked after the filesystem API returns a directory listing, so it is not a
whole-process memory guarantee. The tree should remain stable during a run;
these metadata checks are not race-proof filesystem confinement.

## Run a process

```sh
panack dev-tools run 'hello λ' /bin/cat
```

`run` takes input text, an executable path, then zero or more arguments. It sends
the UTF-8 input on stdin, forwards decoded stdout and stderr separately and exits
with the child's exit status. Output need not end with a newline. A signalled
child, launch failure, invalid UTF-8 output or failed console write produces a
diagnostic and exit status 1. Invalid CLI usage exits 2.

The program creates a `process.Command` with an explicit argument array, the
caller's working directory, an exact environment containing `LC_ALL=C`, a
five-second timeout and a combined stdout/stderr limit of 65,536 bytes. It does
not search PATH or interpret arguments as shell source. If a caller explicitly
chooses a shell executable, that shell's own semantics apply. Both streams are
collected by the existing process API; the example does not read one pipe while
leaving the other blocked. Timeout/output-limit errors discard captured output
and use the process API's group-termination/cleanup behaviour.

This example uses bounded capture, not live streaming or an interactive terminal.
It has no public cancel command; timeout handling demonstrates bounded child
lifetime without adding a job-control interface.

Nonzero exit is a completed process result, not a spawn failure. The focused
tests demonstrate status 7 with separate stdout/stderr, a missing executable,
timeout cleanup and output-limit refusal using controlled fixtures.

## Build the selected files

```sh
panack dev-tools build demo/input demo/output '**/*.txt' '**/generated/**' /usr/bin/tr a-z A-Z
```

Expected report:

```text
built greeting.txt
built sub/place.txt
built 2 file(s)
```

`demo/output/greeting.txt.out` contains `HELLO` followed by a newline;
`demo/output/sub/place.txt.out` contains `WORLD` followed by a newline.
The root and output directories must already exist and must not overlap.
Intermediate output directories are created as needed. Build takes exactly one
include and one exclude pattern; use an exclude that matches nothing when no
exclusion is needed.

For each sorted input, the program reads up to 65,536 bytes and invokes the same
explicit command with that file's contents on stdin. Successful stdout becomes
the output file, preserving binary bytes. Successful stderr is decoded and
reported with the input name. The output path is the relative input name with
`.out` appended. Existing regular outputs are atomically replaced; symlink or
non-directory parents and non-regular destinations are refused. Unrelated files
and outputs for inputs no longer selected are left alone.

**Every invocation rebuilds every selected input.** This first example deliberately
has no timestamp or content cache. Repeating a build gives the same report;
changing an input changes its next output. This avoids pretending that input
timestamps alone describe dependencies on the executable, arguments and environment.
A future incremental design would need to specify all of those inputs.

Processing is serial. The first failure stops further work and reports the input
and cause. A failed command or read does not replace that input's existing output.
Files successfully published earlier in the run remain, and empty output
directories may remain. Publication is atomic per file, not across the whole
build. External commands may have their own effects; the tool does not undo them.
The pinned released version has a five-second process limit per input. On the
current development version, builds default to 60 seconds per child and accept
`--timeout-seconds 1..3600` before the input directory, with or without `--jobs`.
This is not a deadline for the whole build.

## How the pieces fit

- `patterns.panack` parses the small pattern grammar and matches path components.
  Iterative matching avoids recursive expansion of wildcard combinations.
- `discovery.panack` walks with an explicit pending-directory list, applies
  exclusions and budgets, and returns sorted relative paths.
- `commands.panack` owns process configuration, stream handling and output
  publication. It composes discovery for the build operation.
- `main.panack` translates CLI arguments into those operations and exit statuses.

`sh tests/developer_tools.sh` checks source and verified saved bytecode, packs
and relocates the project, and exercises success, repeat/changed builds and
failure/limit cases with independent expected output. It is also registered in
the functional suite. This is a bounded example suitable for learning and small
local transformations, not a replacement for a dependency-graph build system.

## Concurrent builds in the development version

For a real project workload, follow [batch ledger reconciliation](LEDGER_BATCH.md).
Compile the ledger once, then process independent account files into exact JSON
reports. After that guide's preparation, the build command is:

```sh
./bin/panack run --project examples/tools/developer_tools/panack.json build --jobs 4 --timeout-seconds 60 examples/tools/ledger/batch build/ledger-batch/reports '**/*.json' none ./bin/panack run build/ledger-batch/ledger.bc reconcile - --json
```

One producer discovers inputs incrementally. A bounded queue feeds the requested
number of workers; each reads a file, runs the command and atomically publishes
successful output. A collector reports results as they finish. This overlaps
subprocess and I/O work; it does not make Panackelty computation multicore.

Progress order is unspecified. A failed file is reported on stderr while other
files continue. The final stdout line is `built N file(s); failed M file(s)`;
any failed file makes the command exit 1. Its previous output is preserved.
Discovery or pipeline failure cancels outstanding work and reports an error,
without a final success summary. Already published files remain.

Use one to four workers. `--timeout-seconds` accepts 1–3600 whole seconds and
defaults to 60 per child. Either option order is accepted before the build paths;
duplicates or invalid values reject before discovery. The separate `run` command
retains its five-second limit. Existing discovery, file-size and process-output
limits still apply.
Both queues hold at most the requested number of items. Input discovery and
output-parent creation belong to one producer, so workers do not compete to create
shared folders. Omit `--jobs` to keep the original sorted serial behaviour.
Configured task sequences are unchanged. The pinned released installation above
does not include this development-only worker mode.

The implementation is in [pool.panack](../../examples/tools/developer_tools/src/pool.panack).
Run `sh tests/developer_workers.sh` for focused source/saved acceptance.
