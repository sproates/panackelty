# Validated source maps

Source maps connect an emitted function and instruction index to the expression
that produced it. A wrong location is worse than an unavailable location, so the
first public consumer reproduces the compilation locally before reporting a
source range. Forward and reverse queries retain original source identity and
explain lowering, shared output and constructs with no standalone instructions.
For a runtime domain check the originating expression can be a guard in
another module. The instruction belongs to the validating caller. Use the
guard's module for a reverse query and the caller's function for a forward
query. Both refer to the same compiled instruction.

The interactive [compiler explorer](COMPILER_EXPLANATIONS.md) connects source
statements to compiler decisions and generated instructions. Runtime value derivations remain separate. The opt-in
[runtime diagnostics mode](RUNTIME_ERRORS.md) connects captured traps to these maps.

## Commands

```sh
panack compile program.panack -o program.bc --source-map program.pmap
panack locate program.bc --source program.panack --source-map program.pmap --function main --instruction 0
panack locate program.bc --source program.panack --source-map program.pmap --source-file project/program.panack --source-at 3 5
```

Both compile destinations must be distinct, nonexistent files in directories the
caller controls. The development compiler uses v10 for compilation and lookup.
Rebuild older artifacts and maps together from source before using `locate`.
Mapping is opt-in; running a program never discovers or opens a neighbouring map.
`locate` compiles and checks sources but does not execute the user's program.
Function names and zero-based instruction indices come from `panack disasm`.
Generic calls identify their shared erased body, without claiming specialised
runtime type arguments.

For an identity-emitted multi-module project, use the portable module identity
followed by `:` and the declaration name, such as
`project/library.panack:lookup`. An unqualified function name is accepted only
when it identifies exactly one loaded function. Ambiguous names and module
identities that do not own that function fail with a selector diagnostic;
they never choose whichever duplicate happened to be emitted last. When the
project compiles through the identity path, `locate` reproduces that same
identity-emitted artifact and retains the original expression span through
lowering before returning a location.

A successful lookup prints `source-map: expression` or `source-map: lowered`,
followed by function, instruction, portable file identifier, half-open range,
one-based start/end line and column, and the captured expression. Offsets and
columns count Unicode code points, not UTF-8 bytes. Console output uses the
compiler's diagnostic escaping for control and non-ASCII characters. `lowered`
means generated machinery attributed to its enclosing expression. Stores and loop-control instructions identify their enclosing statement. An
implicit return identifies the function block. An instruction with several
recorded origins lists each one. The reverse query starts from a one-based
source position and shows the instructions for the innermost mapped construct.
A compile-time declaration can have no standalone instructions.

An instruction without an entry in a validated map reports
`source-map: unavailable`. Missing, stale or invalid inputs prevent validation
and exit with a diagnostic and status 1. Creation failures exit 1
with a diagnostic and may leave a partial output pair, which the caller should
discard. Publication is not atomic. Existing file, hard-link and symlink outputs
are rejected; the second destination is checked again after the first write to
catch directory and case aliases. This is not protection against an adversary
replacing paths concurrently in the caller's output directories.

## Projects and captured frames

Project commands use the application's manifest and prepared dependencies:

```sh
panack compile --project panack.json -o program.bc --source-map program.pmap
panack locate --project panack.json program.bc --source-map program.pmap --frame 0 2 --frame 1 3
```

The numbers above are illustrative. Each `--frame` supplies a zero-based function
index in the exact artifact, followed by that function's instruction index.
Preserve the capture's order. These indices are not source line numbers and must
not be reused for another artifact, including a nested bytecode invocation.
Standalone lookup also accepts repeated `--frame` options alongside `--source`.
Named-function and reverse queries remain available for projects; they cannot be
mixed with a frame batch.

One lookup loads and compiles the project once, verifies the artifact and map,
then resolves all frames from that validated view. It accepts 1–32 frames and
prints their index, source declaration and existing location fields. All indices
are validated before any output; an invalid frame rejects the whole batch.
Rendered batches are limited to 32 KiB of escaped text. A valid instruction with
no retained source origin still reports `source-map: unavailable`.

Project preparation is network-free and requires an existing valid lock and
prepared dependencies. Use the normal dependency commands to prepare them first.
The map binds the resolved package names, versions, exports, dependency edges,
relative paths and toolchain constraint as well as the complete loaded source
closure and artifact. Formatting changes to a manifest or lock are not themselves
an identity change. Moving an unchanged package tree preserves lookup when its
relative layout is retained; physical filesystem identity numbers are not stored
in the map. Changing an unused export invalidates the map even if executable
bytes remain identical.

This is an explicit lookup command; it does not run the application or collect a
stack. The [runtime coordinator](RUNTIME_ERRORS.md) uses its private failure record
to bind captured frames to the executed artifact before requesting this lookup.

## Development typed profile

The development compiler uses v10 for both commands. The same commands and declaration
selectors apply. Mapped and ordinary typed compilation emit identical artifact
bytes. Origins use actual typed instruction indices and nearest source constructs;
generated completion is labelled `typed function epilogue`. Other instructions
conservatively report `typed lowering`, including conversions and control flow.
This does not claim one source operation per instruction.

The compiler asks the native VM to verify and describe the freshly emitted
artifact through `disasm -`, without executing it. The launcher supplies the
absolute `PANACKELTY_VM_PATH`; direct compiler-bytecode invocations must provide
it themselves. Inspection has a 30-second deadline and 16 MiB output limit.
Inspection failure prevents publication or lookup. The source and map bounds
below also apply. This support is unreleased.

## Trust and identity

The installed compiler loads the explicitly supplied entry source, including
all transitive imports and the implicit standard-library core. It retains exact
source bytes, checks the program, and regenerates both bytecode and a canonical
map. Both supplied files must match the regenerated bytes exactly. Attribution
then comes from the newly compiled in-memory mapping. A coherently forged range,
source name, instruction or source snapshot cannot establish trust by changing a
checksum: the lookup must reproduce the complete pair.

This establishes agreement with the local compiler and explicit local sources.
It does **not** authenticate an original producer, certify source safety, or
verify a historical build without its sources/toolchain. The compiler and
explicit source tree are trusted inputs. A changed compiler may make an older
map unavailable even if its executable bytes still happen to match. Source
changes, including comments, unused imported modules and unused core text,
invalidate the pair. Unloaded neighbouring files are irrelevant.

Project identifiers are relative to the entry source's directory with a
`project/` prefix; standard-library identifiers use `stdlib/`. Relative imports
outside the entry directory may produce `project/../...` identifiers. These are
descriptive names, never paths read from a supplied map. Relocating unchanged
source and standard-library trees preserves the map. Explicit source symlinks
are allowed because the captured target bytes are reproduced, not trusted by
pathname alone.

The compiler rereads the loaded sources before accepting the result, rejecting
observed changes since loading. This is not an atomic filesystem snapshot or a
promise that the editor's current contents have not changed immediately after
validation. Locations describe the exact captured bytes embedded in the map.
Use a stable source checkout for reproducible investigations.

## Format and bounds

The historical v9 format starts with `PANACKMAP1\nlocal-replay-v9\n`, followed by:

1. Entry identifier, then the complete executable artifact.
2. Snapshot count, then snapshots sorted by portable identifier; each has its
   identifier and complete UTF-8 source text.
3. Function count, then functions in emitted order, each with its name and entry
   count. Entries are ordered by instruction index and contain instruction index,
   snapshot index, start offset/line/column, end offset/line/column, and a lowered
   flag (0 or 1).

Counts and coordinates use big-endian unsigned 32-bit integers; text and byte
blobs have a 32-bit UTF-8/byte length prefix. The lowered flag is one byte.
The development typed profile uses `PANACKMAP1\nlocal-replay-v10\n` and appends
a length-prefixed UTF-8 lowering reason after each entry's lowered flag.
Snapshot indices are zero-based. The decoder is intentionally absent from the
production consumer: it reads foreign files only up to the expected locally
computed sizes and compares exact bytes. Foreign lengths, paths and indices
never control allocation, file access or attribution. Format changes require a
new marker and explicit compatibility tests; v9 executable bytes stay separate.

Map compilation limits each source to 1 MiB of valid UTF-8, the complete loaded
closure to 8 MiB and 256 files, and the resulting sidecar to 16 MiB. These are
input/output limits, not a hard CPU or memory budget for compiling arbitrary
trusted source. Serialisation joins chunks in a balanced tree to avoid copying
the captured source closure for every instruction. Lookup performs compilation
again and therefore has compilation-scale cost; see the measured compiler and
small-fixture results in [the validation profile](../../tests/VALIDATION_PROFILE.md).

**Sidecars contain the full source closure and artifact, including comments and
unused imported code.** Review their contents before sharing them. Portable
identifiers remove checkout-root names from metadata, but source literals and
artifact constants can still contain absolute paths or sensitive material.
There is no source-redaction or signature mode in this delivery.

## Acceptance evidence

The self-hosted unit and CLI suites cover deterministic serialisation, bytecode
identity, direct/lowered/unavailable locations, Unicode/imported generic ranges,
argument and size bounds, changed dependencies, corrupt maps, missing pairs and
output collisions. The native observer suite checks independently specified
locations against actual VM traps and constructs coherent binary forgeries.
It also checks core changes and relocated trees. All existing span/emitter tests
remain in place. The earlier JSON/checksum experiment has been removed: its
finding that checksums do not authenticate attribution is addressed by local
reproduction, not by another self-asserted producer identity.

Mapped locations also include a single-line `location: IDENTIFIER:LINE:COLUMN`
entry alongside `file`, `start` and `end`. It uses the same escaped portable file
identifier and one-based code-point coordinates. Editor integrations must resolve
that identifier against the corresponding source root rather than treating it as
an absolute filesystem path. The line does not change map identity or validation.
