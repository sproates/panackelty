# A3: configured developer tasks

GI#310. This batch extends the existing `dev-tools` application with reusable,
ordered task sequences and linked subprocess lessons. It preserves `find`, `run`
and `build`; it does not create a second build tool or a general worker scheduler.

## Command and configuration contract

```text
dev-tools tasks CONFIG
dev-tools task CONFIG NAME
```

`tasks` validates the complete configuration and prints task names in declaration
order, one per line. `task` validates the same configuration, selects exactly one
task, and runs its steps in order. It stops at the first failed step. No implicit
task dependencies, parallel execution, shell expansion or PATH search are added.

```json
{
  "schema": 1,
  "tasks": [
    {
      "name": "check",
      "steps": [
        {"name": "source", "executable": "/usr/bin/make", "arguments": ["check"]},
        {"name": "package", "executable": "/usr/bin/make", "arguments": ["package"]}
      ]
    }
  ]
}
```

The root requires `schema: 1` and `tasks`. Each task requires `name` and `steps`;
each step requires `name` and `executable`. Unknown fields, duplicate JSON keys,
duplicate task names, duplicate step names within a task, wrong kinds and explicit
nulls reject. Names contain 1–64 ASCII letters, digits, `_` or `-`. All tasks,
including unselected ones, are validated before any child is started.

Optional step fields are `arguments` (default `[]`), `directory` (default `.`),
`stdin` (default empty text) and `environment` (default `["LC_ALL=C"]`). Arguments
and stdin are literal values. `environment` is the exact child environment as
`NAME=value` strings, with distinct ASCII variable names; an explicit empty array
means no configured variables. There is no interpolation or implicit inheritance.
Children may establish their own environment values, particularly when the chosen
executable is a shell.

A relative directory is joined to CONFIG's parent, independent of the directory
from which the command was invoked. Absolute directories are permitted. The
executable is an exact path; relative executables resolve in the child's working
directory, as specified by `process.Command`. Arguments remain unchanged, so their
relative path interpretation belongs to the selected child. Paths are lexical:
this is an execution tool, not a filesystem sandbox. Executable/directory existence
is checked by process launch, allowing an earlier step to prepare a later one.

Limits: CONFIG is at most 64 KiB of UTF-8 JSON, with at most 32 tasks and 16 steps
per task. Argument/environment arrays contain at most 64 entries; each argument
and path has at most 1024 UTF-8 bytes, each environment entry at most 4096 bytes,
and stdin at most 4096 bytes. Embedded NUL is refused. JSON depth/value/string
budgets also apply. Each process retains the existing five-second timeout and
65,536-byte combined output limit. These are per-step limits, not a whole-task
wall-clock guarantee. Configurable numeric limits are outside this first batch.

Both captured streams are checked as UTF-8 before either is forwarded. Child
stdout stays on stdout, child stderr on stderr. Task progress and failure context
use stderr and identify the task and step. An unterminated child stderr line
gets a newline before the following task diagnostic. A nonzero child exit is distinct from
a launch error, signal, timeout or output-limit failure. All make `task` exit 1;
configuration/selection/usage errors for these new commands exit 2, success exits
0. Legacy command exit contracts remain unchanged.

Previously forwarded output and completed steps' filesystem effects remain after
a later failure. There is no rollback or automatic retry. External commands may
have their own effects. Timeout/output-limit handling uses the existing process
API's child-group termination and cleanup; arbitrary external effects aren't undone.

## Implementation and acceptance

Keep decoding pure and separate from execution. Extend the existing process helper
so both old and configured commands use the same deadline, output bound and process
result model. Document complete examples and the decisions behind environment,
arguments, working directory, stop-on-failure and partial completion.

Focused acceptance retains the existing discovery/build/process checks and adds
strict configuration cases, declaration order, literal arguments, exact environment,
relative directory/executable resolution, step ordering and failure stop. Use a
20-file project with nested/Unicode/space paths, exclusions and symlinks; exercise
repeat and changed builds, child exit/signal/launch failure, timeout cleanup,
output limits and publication refusal. Check source/saved parity, packed relocation
and installed named dispatch. Reuse saved artifacts across failure fixtures.

No compiler, VM or process-library change is planned. Public workers stay separate
under GI#1013. No full verification, release or website publication is included.

## Delivery and programme effect

The implementation adds a pure configuration decoder and a serial task executor
inside the existing project. Legacy commands share the existing process helper
with the new executor, retaining their defaults. The manifest includes a runnable
sample configuration and README in packed distributions. The
[task/subprocess guide](../../guides/DEVELOPER_TASKS.md) supplies six linked B3
learning units, B3-11 through B3-16, with canonical source rather than copied code.

Local focused acceptance covers 42 schema assertions, source/saved ordered task
execution, a 20-file nested build, exact environments and relative paths, stopped
sequences, timeout cleanup, malformed/oversized configuration, packed relocation
and installed named dispatch. Retained discovery, process, build, publication and
resource-boundary checks pass. The dedicated `developer_tasks` profile runs both
focused scripts on Linux/macOS with documentation/workflow checks; all other
profile jobs are excluded. Its final result is recorded on the PR and GI#310.

Performance scope is bounded: one small configuration is decoded once before any
step starts; 20-file repeat and changed-input builds exercise a realistic small
workflow. Child deadlines/capture limits and the original traversal/file limits
remain unchanged. No general benchmark claim or larger-build acceptance is made.
Compiled artifacts and the existing compilation cache are reused across fixture
failures; unchanged compiler/runtime conformance is not rerun.

A3 now provides an installable configured developer application alongside A1.
A2 and A4–A6, broader HTTP/concurrency/compression teaching, coverage completion
and independent newcomer replay remain. Public-worker implementation is still
separate; serial ordering here is explicit, not a private concurrency workaround.
No new language/library feature was needed. Configurable numeric resource limits
were not part of this batch; the existing five-second and 64 KiB process contract
remains visible rather than being silently widened.
