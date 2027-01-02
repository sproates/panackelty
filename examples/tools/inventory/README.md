# File inventory and change reporting

Record a bounded directory tree, then compare two content snapshots. The tool
reports added, removed and changed files in a stable order, including same-size
content changes. It does not use modification times to decide whether to hash.

From this directory:

```sh
panack run --project panack.json snapshot /path/to/tree /path/to/before
panack run --project panack.json snapshot /path/to/tree /path/to/after
panack run --project panack.json diff /path/to/before/snapshot.json /path/to/after/snapshot.json
```

Each destination must be new and its parent must exist. Keep snapshots outside
the scanned tree. To install the named command:

```sh
panack install --path . --offline
panack file-inventory --help
panack file-inventory snapshot /path/to/tree /path/to/saved --exclude .git --exclude build
```

Exclusions are literal relative file or subtree names, not globs. Both snapshots
must use the same exclusion policy. `diff ... --json` emits a versioned report.
Exit status 0 means success/no changes, 1 means differences, 2 means invalid
arguments or snapshots, 3 means filesystem failure, and 4 means output failure.
A failed success-message write does not undo an already published snapshot.

Version 1 stores `version`, `algorithm: "sha256"`, sorted `excluded` paths and
sorted `files`, each with `path` and lowercase hexadecimal `digest`. It omits
absolute roots, timestamps and permissions. Empty directories are not tracked;
renames appear as removal and addition. Digests serve change detection, not a
security guarantee. Duplicate/unknown fields and noncanonical paths are rejected.

The scan accepts real directories and regular files. Links and special files
must be excluded or scanning fails. Bounds are 256 files, 4096 discovered entries,
16 directory levels, 8 MiB per file and 32 MiB total; digest input uses 64 KiB
chunks. Snapshot files are limited to 1 MiB. Paths use UTF-8 with spaces allowed,
up to 1024 bytes, and no control characters, backslashes, `.` or `..` components.
There are at most 32 distinct exclusions.

This is a live, non-atomic scan. Size changes and a replaced root are detected,
but same-size rewrites and directory changes between operations may escape.
Use a quiescent tree for a repeatable snapshot. Chunk reads reopen the file;
this example does not provide a stable open-file view or a filesystem sandbox.

The complete snapshot is encoded before a staging directory is acquired.
Publication is create-only; failed writes/publication discard the stage. Digest
contexts are explicitly closed after read/update failures; finishing consumes them.

See the [guide](https://github.com/sproates/panackelty/blob/d2c2eb809434371eb8d28162c98902c92806191b/docs/guides/FILE_INVENTORY.md) for the implementation tour.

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
