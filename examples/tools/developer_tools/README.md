# Developer tools

One application demonstrating configurable file discovery, explicit subprocess execution, a small build loop and configured task sequences. The [complete guide](https://github.com/sproates/panackelty/blob/d2c2eb809434371eb8d28162c98902c92806191b/docs/guides/DEVELOPER_TOOLS.md)
defines matching, output, limits, failure behaviour and publication.

From the repository root, using the matching development toolchain:

```sh
./bin/panack run --project examples/tools/developer_tools/panack.json --help
./bin/panack run --project examples/tools/developer_tools/panack.json find examples '**/*.panack' '**/generated/**'
./bin/panack run --project examples/tools/developer_tools/panack.json run 'hello λ' /bin/cat
```

The project has no package dependencies. Its installable name is `dev-tools`;
`panack pack` from this directory produces a portable application archive.
The manifest still records alpha.20, but current source uses post-alpha.20 APIs,
including workers and checked numeric conversion. Use the matching development
compiler, library and VM; the manifest pin does not establish alpha.20 compatibility.

Run `sh tests/developer_tools.sh` from the repository root for focused acceptance.
The original `find_files.panack` and `pipe_input.panack` remain small API recipes;
this project demonstrates their composition and the broader configurable contract.

## Configured tasks

The development version adds `dev-tools tasks CONFIG` and `dev-tools task CONFIG NAME`.
The [task guide](https://github.com/sproates/panackelty/blob/d2c2eb809434371eb8d28162c98902c92806191b/docs/guides/DEVELOPER_TASKS.md)
defines the strict JSON schema, exact environment, directory rules and failure policy.
Start with the real [ledger project workflow](https://github.com/sproates/panackelty/blob/d2c2eb809434371eb8d28162c98902c92806191b/examples/tools/ledger/tasks.json): check,
compile, run a balanced ledger and create an application archive.

```sh
./bin/panack run --project examples/tools/developer_tools/panack.json tasks examples/tools/ledger/tasks.json
./bin/panack run --project examples/tools/developer_tools/panack.json task examples/tools/ledger/tasks.json package
```

Configured steps default to 60 seconds. Set `timeout_seconds` on a task to change
its per-step default, or on a step to override it (whole seconds, 1–3600).
The ledger workflow allows 600 seconds for compilation/packing and 60 for its
sample. It requires the repository layout; it is not included in the developer
tool's standalone archive. The smaller `tasks.example.json` remains bundled.

Steps are serial, bounded and stop on failure. Completed effects remain; there is
no rollback or implicit shell. Run `sh tests/developer_tasks.sh`
for focused configuration, task-sequence and installed-command acceptance.

## Development worker builds

The matching development toolchain supports `build --jobs 1..4` and
`--timeout-seconds 1..3600` before the input and output paths, in either order.
Builds default to 60 seconds per child, including the serial form. The separate
`run` command retains five seconds. Discovery streams into bounded queues; workers overlap child
processes and publish each successful output. Per-file failures are counted while
other work continues. Progress order is unspecified. The command without this
option and configured task sequences retain their serial behaviour.

The [batch ledger workflow](https://github.com/sproates/panackelty/blob/d2c2eb809434371eb8d28162c98902c92806191b/docs/guides/LEDGER_BATCH.md) uses the real
ledger application to produce independent account reports, with exact balances
and per-file recovery. See the concurrent-build section of the complete guide.
This worker mode is not
available in the published alpha.20 toolchain. Its focused acceptance is
`sh tests/developer_workers.sh`.

## Get the complete source workspace

The [source workspace ZIP](https://github.com/sproates/panackelty/archive/d2c2eb809434371eb8d28162c98902c92806191b.zip)
contains the examples, task files, sample data, public packages and full guides
used by these links. Extract it into a directory you own and work from its root.
Installing this application only installs its named command and selected files;
it does not create that authoring workspace. In particular, the ledger task
workflow and worker-batch inputs belong to the full workspace.

This snapshot is development source, not a native toolchain download. For the
post-alpha.20 examples, follow its [contributor setup](https://github.com/sproates/panackelty/blob/d2c2eb809434371eb8d28162c98902c92806191b/CONTRIBUTING.md)
and use the compiler, VM and library from that same snapshot. The current
manifest spelling of alpha.20 does not establish compatibility with the published
alpha.20 toolchain. Release-specific downloads and pins will be selected separately.
