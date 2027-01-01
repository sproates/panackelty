# File inventory and change reporting

The [inventory application](../../examples/tools/inventory/README.md) records a
directory tree and answers a practical question: which files have appeared,
disappeared or changed since the previous scan? It combines paths, bounded binary
I/O, incremental digests, strict JSON and staged publication without external
dependencies.

## Try it

From the repository root, install the example:

```sh
panack install --path examples/tools/inventory --offline
mkdir -p /tmp/inventory-demo/tree
printf 'first\n' > /tmp/inventory-demo/tree/note.txt
panack file-inventory snapshot /tmp/inventory-demo/tree /tmp/inventory-demo/before
printf 'second\n' > /tmp/inventory-demo/tree/note.txt
panack file-inventory snapshot /tmp/inventory-demo/tree /tmp/inventory-demo/after
panack file-inventory diff /tmp/inventory-demo/before/snapshot.json /tmp/inventory-demo/after/snapshot.json
```

The last command exits 1 and prints:

```text
Added: 0; removed: 0; changed: 1
~ note.txt
```

Choose unused destination names when repeating this example: publication never
overwrites an existing directory. Keep snapshots outside the source tree, or a
later scan will include the earlier snapshot. Add `--json` to `diff` for an
ordinary machine-readable report. A nonzero exit does not always mean failure:
1 is the documented differences result; 2–4 are errors.

`--exclude .git --exclude build` excludes those literal paths and their descendants.
It does not interpret wildcards or match similarly named siblings. A comparison
requires the same sorted exclusions on both sides so a changed policy cannot
quietly masquerade as added or removed content.

## Snapshot contract

Version 1 stores only the policy and content inventory:

```json
{"version":1,"algorithm":"sha256","excluded":[],"files":[{"path":"empty.txt","digest":"e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855"}]}
```

Files and exclusions are sorted and unique. Paths are canonical relative UTF-8
names; spaces are allowed. Unknown fields, duplicate JSON keys, unsupported
versions/algorithms, bad digests, file/ancestor conflicts and excluded entries
are errors. Absolute root paths and timestamps are omitted so matching trees
produce identical snapshots wherever they are scanned. Permissions and empty
directories are outside the comparison. A rename is a removal plus an addition.

## Read the implementation

| Lesson | Source | What to notice |
| --- | --- | --- |
| B3-22: bounded tree traversal | [scan.panack](../../examples/tools/inventory/src/scan.panack) | Explicit pending directories, literal exclusions, metadata policy and aggregate bounds |
| B3-23: incremental digest ownership | [scan.panack](../../examples/tools/inventory/src/scan.panack) | 64 KiB reads, observed-size checks, close on failure and consuming finish |
| B3-24: durable comparison format | [contract.panack](../../examples/tools/inventory/src/contract.panack), [model.panack](../../examples/tools/inventory/src/model.panack) | Validate before comparing, canonical policy and a linear merge of sorted paths |
| B3-25: publish after computation | [publication.panack](../../examples/tools/inventory/src/publication.panack), [main.panack](../../examples/tools/inventory/src/main.panack) | Encode before acquisition, write chunks, create-only commit, discard on failure and distinct output errors |

The scanner hashes every included file rather than trusting timestamps or sizes.
That detects same-size content changes between snapshots. Sizes help enforce
bounds and detect some concurrent changes; they are not content identities.

The ownership pattern is explicit. After acquiring a digest context, failed reads
or updates close it. `finish` consumes it even if finishing fails. After acquiring
a staging directory, failed writes/publication discard it. Successful publication
consumes the stage. A failure writing the later console message cannot reverse
that commit, so callers should inspect the destination before retrying.

## Limits and honest guarantees

The first version permits 256 files, 4096 discovered directory entries, 16 directory
levels, 8 MiB per file and 32 MiB total. Snapshot JSON is bounded to 1 MiB. There
are at most 32 exclusions; relative paths have at most 1024 UTF-8 bytes and reject
control characters, backslashes and dot components. These are application limits,
not language limits. They make resource use and rejection testable.

Symbolic links and special files fail unless explicitly excluded. Unreadable files
fail the whole scan without publishing partial results. Exclusions are applied
before metadata inspection; invalid path spelling still fails validation.

A live directory traversal is not an atomic filesystem snapshot. Files may change
between reads; same-size rewrites and directory mutations are not fully detectable.
The public chunk operation reopens the path on each read. Root identity and size
checks improve failure detection without supplying stable open-file handles.
Use a quiescent tree. This is a change-reporting application, not a sandbox,
backup system or security verification service.

## Check it

From the repository root, `sh tests/inventory.sh` exercises source and saved
bytecode, strict malformed snapshots, content changes, bounds, cleanup and an
installed command after the original package source has moved. The independent
expected reports keep comparison checks separate from the implementation.
