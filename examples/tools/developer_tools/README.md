# Developer tools

One application demonstrating configurable file discovery, explicit subprocess execution, a small build loop and configured task sequences. The [complete guide](https://github.com/sproates/panackelty/blob/next/docs/guides/DEVELOPER_TOOLS.md)
defines matching, output, limits, failure behaviour and publication.

From the repository root, using the matching native alpha.20 toolchain:

```sh
./bin/panack run --project examples/tools/developer_tools/panack.json --help
./bin/panack run --project examples/tools/developer_tools/panack.json find examples '**/*.panack' '**/generated/**'
./bin/panack run --project examples/tools/developer_tools/panack.json run 'hello λ' /bin/cat
```

The project has no package dependencies. Its installable name is `dev-tools`;
`panack pack` from this directory produces a portable application archive.
The manifest pins the alpha.20 toolchain. Use it with the matching library and VM.

Run `sh tests/developer_tools.sh` from the repository root for focused acceptance.
The original `find_files.panack` and `pipe_input.panack` remain small API recipes;
this project demonstrates their composition and the broader configurable contract.

## Configured tasks

The development version adds `dev-tools tasks CONFIG` and `dev-tools task CONFIG NAME`.
The [task guide](https://github.com/sproates/panackelty/blob/next/docs/guides/DEVELOPER_TASKS.md)
defines the strict JSON schema, exact environment, directory rules and failure policy.
`tasks.example.json` is included in packed distributions:

```sh
./bin/panack run --project examples/tools/developer_tools/panack.json tasks examples/tools/developer_tools/tasks.example.json
./bin/panack run --project examples/tools/developer_tools/panack.json task examples/tools/developer_tools/tasks.example.json message
```

Steps are serial, bounded and stop on failure. Completed effects remain; there is
no rollback, implicit shell or general worker API. Run `sh tests/developer_tasks.sh`
for focused configuration, task-sequence and installed-command acceptance.

## Development worker builds

The matching development toolchain supports `build --jobs 1..4` before the input
and output paths. Discovery streams into bounded queues; workers overlap child
processes and publish each successful output. Per-file failures are counted while
other work continues. Progress order is unspecified. The command without this
option and configured task sequences retain their serial behaviour.

See the concurrent-build section of the complete guide. This worker mode is not
available in the published alpha.20 toolchain. Its focused acceptance is
`sh tests/developer_workers.sh`.
