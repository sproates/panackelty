# A6: file inventory and change reporting

GI#310 A6 delivery. The snapshot format and command contract were recorded before
implementation; delivery takes effect on validated integration into `next`.

## Commands and snapshot

```
file-inventory snapshot ROOT DESTINATION [--exclude RELATIVE ...]
file-inventory diff BEFORE_JSON AFTER_JSON [--json]
file-inventory --help
```

Installed spelling: `panack file-inventory ...`. Snapshot creates a new directory at
DESTINATION containing `snapshot.json`. Its parent must exist; an existing
destination is never replaced. Scanning and encoding finish before staging begins.
Keep destinations outside ROOT so later scans do not inventory earlier snapshots.
On success stdout says `Snapshot published: N files`. Diff writes sorted text by
default or one versioned JSON report, with `added`, `removed`, `changed` arrays.
Content change means a different SHA-256 digest; timestamps/permissions, empty
directories and rename inference are outside this format.

Snapshot JSON has exactly `version:1`, `algorithm:"sha256"`, `excluded:[...]` and
`files:[{"path":"relative/name","digest":"64 lowercase hex digits"},...]`.
Root paths, timestamps and redundant counts/sizes are not stored: the snapshot
compares relative content across relocated roots. File sizes are used during the
scan to enforce resource bounds and detect growth/truncation, not as identity.
The digests are for ordinary change detection, not a security guarantee.

Paths use `/`, are relative, and contain no empty, `.` or `..` components,
backslashes or control characters. UTF-8 names and spaces are supported, bounded
to 1024 UTF-8 bytes and 16 containing directory levels. Exclusions are literal
relative paths, matching the named entry and its descendants, not glob patterns.
At most 32 unique exclusions are stored in sorted order. Files are also strictly
sorted and unique; file/ancestor conflicts are invalid. Snapshot readers reject
unknown fields, duplicate JSON keys, invalid digests, files beneath exclusions,
wrong order and unsupported versions. Diff requires identical exclusions and
algorithm/version; it does not mistake a scope change for removed files.

## Scan and failure policy

Traverse real directories and regular files. Symlinks, special files and unreadable
entries fail unless explicitly excluded before metadata inspection. Unsupported
path spelling fails before exclusion matching.
The root must be a real directory. Bounds: 4096 discovered directory entries,
256 files, depth 16, 8 MiB per file, 32 MiB total bytes, 64 KiB read/hash chunks.
Snapshot input/output is bounded to 1 MiB, JSON depth 8 and 4096 values. No silent
truncation, automatic retries, implicit exclusions or partial snapshot publication.

For each file, read the observed size, check for premature EOF or growth, then
recheck its kind and size. Check the root identity before and after scanning.
These checks detect some changes, not an atomic filesystem snapshot: same-size
rewrites, replacement between chunk reads and concurrent directory changes can
escape detection. Readers need a quiescent tree for a coherent point-in-time
inventory. The supported chunk API reopens files between reads; this tool does
not invent a stable file handle, filesystem transaction or sandbox guarantee.

A digest context is closed explicitly on read/update failure; finish consumes it.
Staging is discarded on failed write/publication. Successful publication survives
a later stdout failure. Snapshot does not alter source files. Reports can be
partial only when a later stdout write fails; consumers must check exit status.

Exit 0: published snapshot, no differences, or help. Exit 1: differences (report
written). Exit 2: bad arguments or invalid/incompatible snapshots. Exit 3: input,
scan or publication failure. Exit 4: output failure, overriding differences.

## Acceptance

Pure path/schema/diff cases; source/saved independently expected change reports;
binary/empty/Unicode files, multiple chunks and known digest values; exclusion
policy, traversal/link/read/resource failures; stale-size detection and digest
cleanup; create-only publication and failure cleanup; 256-file workload; packed
installed use after relocation. Guide and programme records accompany delivery.
No full verification, release assignment or website publication. Website follow-up:
link the repository guide when a release containing the application is selected.

## Implementation decisions

The installed name is `file-inventory`: `inventory` already belongs to the
compiler's built-in commands. Packaging/installed acceptance caught the conflict
before publication. No launcher or reserved-command changes are needed.

The scanner requests fixed 64 KiB chunks and rejects a chunk extending beyond
the observed size. This avoids unnecessary mutable-counter subtraction while
retaining growth, truncation and final metadata checks. Repeated stale-size
failures exercise digest cleanup independently of successful scans.

## Validation evidence

The final focused local gate passed in 8.47 seconds, including the pure-boundary
assertions. It checks source/saved reports, 256-file multi-chunk output,
32 MiB acceptance and overflow, entry/depth/file limits, digest cleanup, failure
publication and packed installation after source relocation. Final local and
hosted exact-head evidence is attached to the delivery PR. Workflow routing,
fixture inventory, source layout and documentation checks apply; no full
verification was run. The stable installation remains published alpha.20.

The manual workflow reached GitHub's 25-input limit during dispatch preparation.
Ledger and inventory now share the `application` choice (`none`, `ledger`,
`inventory`) while retaining separate isolated jobs and unchanged application
gates. Routing checks enforce the limit and selection/exclusion contracts.
