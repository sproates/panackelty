# Developer tools

One application demonstrating configurable file discovery, explicit subprocess
execution and a small build loop. The [complete guide](../../../docs/guides/DEVELOPER_TOOLS.md)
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
