# Configure repeatable developer tasks

Use a task file when a project's routine work has become a list of commands you
keep typing. `dev-tools` can validate that file, list its named tasks and run an
ordered sequence of bounded subprocesses. This extends the existing discovery,
process and build application; the source remains in one project.

Configured tasks are available on `next`, using the alpha.20 language and public
APIs. They are not in the earlier published developer-tool example. From the
repository root, try it without installing:

```sh
panack run --project examples/tools/developer_tools/panack.json tasks examples/tools/developer_tools/tasks.example.json
panack run --project examples/tools/developer_tools/panack.json task examples/tools/developer_tools/tasks.example.json message
```

This uses the project's manifest and does not register a named application. If
you want `panack dev-tools` available from any directory, install the source:

```sh
panack install --path examples/tools/developer_tools --offline
panack dev-tools tasks examples/tools/developer_tools/tasks.example.json
panack dev-tools task examples/tools/developer_tools/tasks.example.json message
```

The list is `inspect`, then `message`. The message task prints:

```text
HELLO FROM A CONFIGURED TASK
```

Its progress goes to stderr. `inspect` runs `wc` and `cksum` on the example's
README; output values depend on that file's current contents. These commands use
native macOS/Linux executable paths. If the tool is already installed, use the
normal [application update workflow](APPLICATIONS.md) to select the new local
source, or run the project directly with the checkout's `./bin/panack`:

```sh
./bin/panack run --project examples/tools/developer_tools/panack.json task examples/tools/developer_tools/tasks.example.json inspect
```

## Describe a sequence once

[The shipped configuration](../../examples/tools/developer_tools/tasks.example.json)
is a runnable example. A project that already has Make targets could use:

```json
{
  "schema": 1,
  "tasks": [
    {
      "name": "check-and-package",
      "steps": [
        {"name": "check", "executable": "/usr/bin/make", "arguments": ["check"]},
        {"name": "package", "executable": "/usr/bin/make", "arguments": ["package"]}
      ]
    }
  ]
}
```

Save the configuration beside that project's Makefile. `dev-tools tasks FILE`
validates the whole file and lists names in declaration order. `dev-tools task
FILE check-and-package` runs `check` before `package`. If `check` fails, `package`
doesn't start. Each process has five seconds, so choose appropriately small tasks;
this example doesn't remove the tool's existing execution bounds.

Tasks are independent named sequences, not dependencies in a build graph. There
is no cycle resolution, parallel scheduler, implicit retry or incremental cache.
The existing `build` command remains useful for bounded file transformations;
configured tasks can invoke any suitable executable, including a prepared tool.

## Keep the launch inputs explicit

A step requires `name` and `executable`. Optional fields are:

| Field | Default | Meaning |
| --- | --- | --- |
| `arguments` | `[]` | Literal argument array, with no shell expansion |
| `directory` | `.` | Child directory, relative to the configuration file's parent unless absolute |
| `stdin` | `""` | Literal UTF-8 text sent to the child |
| `environment` | `["LC_ALL=C"]` | Exact `NAME=value` entries; `[]` supplies no configured variables |

A relative executable resolves in the child's directory. There is no PATH search:
`./scripts/check` means that file, while `check` means an exact relative path, not
whichever command an interactive shell would find. A relative filename argument
is passed unchanged; its meaning belongs to the chosen program.

For example, a configuration in `project/tasks.json` with `directory: "tools"`
and `executable: "./check"` launches `project/tools/check`, even when the caller
runs the task from another directory. This is lexical path resolution, not a
sandbox or a promise that symlinks cannot lead elsewhere.

The environment isn't inherited implicitly. Add variables the child needs,
including HOME or PATH when appropriate. Configuration values are literal: writing
`HOME=$HOME` supplies the characters `$HOME`. A child shell may establish some
variables itself. Selecting `/bin/sh` explicitly gives that shell's arguments
their normal shell meaning; the task runner itself never interprets them.

## Treat process results as data

[commands.panack](../../examples/tools/developer_tools/src/commands.panack) constructs
`process.Command` from the executable, arguments, input bytes, directory, exact
environment, deadline and output limit. Both the original commands and configured
tasks use this helper, so their resource policy doesn't drift.

`process.run` returning `Ok` means a process result was collected. It does not
mean the child succeeded. Inspect `Exited(status)` or `Signalled(signal)` and
check for status zero. Launch failures, timeout and output exhaustion arrive as
errors instead. [tasks.panack](../../examples/tools/developer_tools/src/tasks.panack)
adds the task/step name when reporting either kind of failure.

Both streams are bounded and collected by the process API; the application doesn't
block reading stdout while neglecting stderr. It checks both byte streams as UTF-8
before forwarding either. Invalid text stops the task. This interface is captured
text output, not an interactive terminal, live stream or binary pipeline.

Progress identifies `task-name/step-name` on stderr. Child stdout stays on stdout,
and child stderr stays on stderr. An unterminated child stderr line gets a newline
before the next task diagnostic. For configured tasks, success exits 0,
configuration/selection/usage errors exit 2, and execution or output failure exits
1. A child's nonzero status appears in the diagnostic; it isn't propagated as the
task runner's own status. The original `run` command still forwards child status.

## Failure doesn't undo completed work

Each child has a five-second deadline and a combined stdout/stderr limit of
65,536 bytes. Timeout and output-limit failures use the process API's termination
and cleanup of the child group. Those limits apply per step; they are not an
exact whole-sequence wall-clock bound.

The first failed step stops the sequence. Earlier output has already been forwarded,
and earlier filesystem changes remain. Even the failed child may have made changes.
The runner doesn't roll them back. The underlying `build` command still publishes
per file, preserving prior output for a failed input while leaving earlier completed
files in place. See [the build contract](DEVELOPER_TOOLS.md#build-the-selected-files).

Avoid automatically retrying a sequence unless its steps are designed for repetition.
The application tests repeat and changed-input builds explicitly; that evidence
belongs to those fixture commands, not to every arbitrary executable a user supplies.

## Validate before running anything

[task_config.panack](../../examples/tools/developer_tools/src/task_config.panack)
is a pure JSON-to-domain decoder. It checks all tasks before selecting one. A typo
in an unselected task still rejects the file, so partial validation cannot start
some commands and discover a schema error later.

Unknown fields, explicit nulls, duplicate keys/names and wrong kinds fail. Names
use 1–64 ASCII letters, digits, underscores or hyphens. The schema allows 1–32 tasks
and 1–16 steps per task. Arguments/environments allow 64 entries; paths/arguments
are limited to 1024 UTF-8 bytes, environment entries and stdin to 4096 bytes.
Embedded NUL is rejected. The UTF-8 configuration is limited to 64 KiB, JSON depth
8 and 4096 values, with additional string/number budgets. Environment names use
ASCII letters/underscore first, then letters/digits/underscore, and must be distinct.

Executable and directory existence is a launch-time matter. An earlier step may
create a later step's directory or executable. Configuration validation doesn't
claim that external commands will succeed or that the filesystem won't change.

## Subprocess learning units and acceptance

| Unit | Question answered by the canonical implementation |
| --- | --- |
| B3-11 | How do I launch with literal arguments, input and an exact environment? |
| B3-12 | How do config-relative directories and child-relative executables compose? |
| B3-13 | How do I distinguish nonzero exit, signal and launch failure? |
| B3-14 | How do deadlines/output limits bound child lifetime and capture? |
| B3-15 | How do I stop a sequence while reporting prior partial completion? |
| B3-16 | How do I validate a JSON task schema before causing effects? |

`sh tests/developer_tasks.sh` checks configuration boundaries, source/saved task
parity, a 20-file nested build with Unicode/space paths and exclusions, literal
arguments, exact environments, ordering, failure stop and installed relocation.
`sh tests/developer_tools.sh` retains the discovery/build boundary and failed-output
checks. This is focused acceptance, not full verification or general performance
acceptance. The [composition guide](COMPOSITION_EXAMPLES.md) covers the related
HTTP/compression lessons; the [worker guide](WORKERS.md) covers the accepted public
worker API on `next`. Human examples acceptance remains separate.
