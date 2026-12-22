# One-shot incremental compilation

Use `--incremental` to reuse compiler work between separate commands. Panackelty
checks the inputs before reusing cached results. The alpha.16 compiler accepts:

```sh
panack compile --incremental main.panack -o main.bc
panack check --incremental main.panack
panack compile --incremental --project panack.json -o main.bc
```

Each invocation finishes normally. No watcher or background compiler is needed.
Panack manages disposable local state under
`$XDG_CACHE_HOME/panackelty/compiler`, or `$HOME/.cache/panackelty/compiler` when
XDG_CACHE_HOME is unset. The existing `PANACKELTY_COMPILE_CACHE_DIR` override
selects an existing private directory instead. Cache storage must be outside
project, standard-library and dependency trees. Missing, unavailable, damaged
or incompatible state causes fresh compilation, not a source-program failure.
Deleting the directory is safe; it only removes potential reuse.

### Development v10 output

The development launcher emits only v10. Plain compilation first checks for
a whole artifact. On a miss, the writer can read one private, bounded
`.cache.typed` snapshot per application. The same dependency keys described
below decide which modules still match. Setting PANACKELTY_COMPILE_CODE_CACHE=0
bypasses this layer. Mapped compilation always rebuilds source origins.

The snapshot records checked declarations, the type table, direct calls,
dependency work and emitted code. The writer reconstructs the current
signatures, guards, reachable functions and contracts. It rechecks changed
modules and importers, including their effects. It never grants local State
permissions from disk. Modules containing anonymous functions are checked
again to reconstruct closure environments.

Each reused body needs the same emitted name and ordered type prefix.
The writer interns saved additions against current binders. It sends the
assembled bytes to the VM for verification without executing them. Missing
code, incompatible layouts or failed verification cause a fresh build.
Only a successful build with unchanged inputs can replace the snapshot.
See the [measurement and recovery cases](../roadmap/records/typed-module-cache.md).

## What is reused

An exact whole-build match requires a v10 header and matching digest. After
edits, unchanged modules can supply checked declarations and function bytes.
The compiler replaces the typed snapshot atomically. Different entry paths have separate module-file
namespaces. The whole-build shortcut retains one last successful build per cache
directory. Standalone file and resolved application commands first check the recorded successful source
closure against current file contents and toolchain bytes. An exact match returns
the artifact without lexing/parsing. A mismatch uses normal source discovery and
module reuse. Package commands retain descriptor and confinement validation on
every invocation; unchanged application inputs can skip discovery and parsing.

After a whole-build miss, signatures, guarded-type checks and global effect permissions run fresh. The
compiler combines fresh and cached function records, recomputes core-function
reachability, sorts function names and writes the unchanged version-9 format.
Core functions are cached before pruning, so an edit can make a previously unused
helper reachable. Record and enum layouts still come from the current declarations.
Cached functions need no checked-body reconstruction or lowering. Tooling queries
retain their full explanation/source-map path, and program execution is never cached.

The body-cache fallback preserves established diagnostics if code preparation
cannot complete. Rich checking never uses the compact-fact route. The fallback
also provides a direct performance comparison during this staged adoption; it
is not a second independently maintained language checker.

The disk format remains conservative:

- Keys include exact toolchain bytes and paths, roots, resolved package data,
  module identities/order, source paths and source contents. Modification times
  are not evidence of unchanged input.
- A source change invalidates that module and its transitive import consumers.
- A change to implicit core, or to any import, type, record or enum declaration
  invalidates every module entry. Declaration text, structural index and source
  coordinates are inputs. An ordinary function-body edit in the same file can
  reuse unrelated modules when those declarations and coordinates remain unchanged.
  Moving a declaration still invalidates globally, preserving retained origins.
- A graph/order, root or toolchain change invalidates stored module work.
- Only successful plain compilations seed the cache. Entries have content
  digests and bounded decoding. They are private trusted local compiler state,
  not a portable or downloadable build-artifact format.

Current reuse limits are inherited from the earlier local-cache trial: 256
source files and 8 MiB of source, 16 MiB toolchain inputs and 16 MiB per cache
file. Larger inputs compile normally. The body decoder bounds nesting to 512
and checks collection/string lengths and complete consumption. Cache files can
be discarded between compiler versions; there is no migration requirement.

## Standalone unchanged-build fast path

A successful standalone compile writes `compilation-v1.cache.inputs` beside its
whole artifact. This bounded `PANACK-INPUTS-1` ledger records the entry, roots,
toolchain paths and ordered source paths, with the compilation key and a payload
digest. Fast lookup rereads all recorded source and toolchain bytes using bounded
non-following reads and reconstructs the existing content key. It also checks the
whole artifact key and digest. Modification times are never trusted.

Imports resolve to explicit paths, so identical source bytes preserve the source
closure. An import edit invalidates the key and runs discovery again; missing or
changed dependencies cannot hit. Adding an unrelated, unimported file does not
change the program. Symlink substitutions fail the bounded read and fall back.
Resolved applications use the additional checks below. Rich tooling remains
outside this shortcut.

The ledger is optional private trusted state, with at most 256 unique sources
and 8 MiB of source bytes. Its UTF-8 payload is limited to 1 MiB; paths containing
line breaks do not produce a ledger and keep the ordinary path. Invalid, absent
or mismatched ledgers safely fall back. An artifact/ledger publication race also
misses because both must agree on the content key; this does not introduce a
snapshot guarantee against concurrent edits after input reads. Existing artifacts
without a usable ledger may continue using the parsed whole-artifact hit until
a successful compilation publishes a replacement.

`PANACKELTY_COMPILE_INPUT_CACHE=0` disables the early lookup for controlled
development comparisons. `run` still executes the reused artifact with current
arguments. `compile` still refuses to overwrite its source file.

### Resolved application input reuse

Resolved applications also publish the successful input ledger. Before trying
early reuse, the package tool still resolves and validates manifests and locks;
the compiler still validates the descriptor, toolchain, package-root identities
and non-overlapping source roots. The exact descriptor bytes remain part of the
whole-compilation key, including dependency aliases, exports and identities.

Each recorded source is reread through the loader's confined package reader,
with the current owning root identity. Standard-library reads retain their own
root. The same per-file and total source limits apply. Missing files, changed
contents, invalid descriptors, root replacement and changed import mappings
cannot reuse the previous compilation. Cache storage inside any dependency
package is excluded as well as storage inside the application and standard
library. No parsed syntax or filesystem result is trusted from the ledger.

Only an unchanged closure skips parsing. A miss returns to the existing loader,
diagnostics and compilation path. Library-only checks retain their existing
export traversal. `PANACKELTY_COMPILE_INPUT_CACHE=0` disables this lookup too;
`project inputs hit` identifies an early application hit in the optional trace.

Run `sh tests/harness.sh compilation-cache` for the focused real-compiler
reuse/invalidation regression suite. It includes source and resolved-project
commands, fresh-bytecode comparisons, corrupt artifacts, dependency edits,
confinement and stale physical-root rejection.

## Standalone declaration-summary reuse

This section records the retired v9 implementation. The v10 compiler loads
complete sources on an input miss and ignores these files.

After an edited-build miss, the previous successful input ledger supplies candidate
source paths. Each summary is tied to the exact current source bytes, source path
and compiler/VM bytes. The loader still reads sources, checks paths and symlinks,
traverses imports and binds declarations. An unchanged module can supply its parsed
declarations without lexing and parsing its function bodies again.

The summary preserves guards, declaration/type positions, method metadata, loader
diagnostics and the implicit validation-library dependency. Program indexes are
rebuilt. Loaded modules explicitly distinguish complete bodies from summary-only
bodies; the body checker rejects the latter. Before checking a module without a
reusable compiled record, the loader parses its complete source and compares its
declarations with the summary. Dependency and global-declaration invalidation
continue to use the existing conservative keys. Signatures and effects remain fresh.

Missing, malformed or mismatched summaries are ordinary misses. If the compiled
route cannot complete, discovery restarts with complete source, so cached metadata
cannot determine fallback diagnostics. Package and rich-tooling commands retain
full loading; the lower-level rich checking entry point also restores any partial
modules supplied by a caller. This is private trusted cache state, with bounded
decoding and digests, not an interchange format.

Summary files use a source-path digest in their name. They are written atomically
only after successful compilation and a current-source comparison, alongside
compiled records. Existing input, toolchain and file-size bounds apply. The manual
hosted-cache envelope recognises these files; automatic CI caching stays disabled.
See the
[complete-build measurements](../history/performance/COMPILER_EDIT_PROFILE.md#module-summary-integration-8-november-2026).

## Implementation

`module_cache.panack` owns input keys and disk I/O. `body_cache_codec.panack`
encodes either plain typed bodies or encoded functions/effect facts, using separate
format markers. It is generated from `scripts/body_cache_schema.json` and bounded
support routines using `scripts/generate_body_cache_codec.cjs`; generation is a
development operation, not a runtime dependency. Schema changes require regenerating
and testing round trips and malformed inputs.

The body, code and summary decoders build a shared `CacheTexts`
record after reading the string table. Each new reader carries
that record as its offset changes. The typed VM checks the array
when the record is built and can then use the record's type
identity. String and source location lookups still check indices
against the table length. The record only exists in memory.
The persisted layout and cache keys follow the same rules as before.

Code-cache hits require complete, unique function identities/names for the current
module and checked fact status. Each encoded function is parsed with the bounded
bytecode reader and re-encoded to check canonical bytes, name and core-call metadata.
This is structural validation of private trusted cache state, not authentication
against deliberate local forgery. The VM still verifies the assembled program
before execution. Compact facts recompute transitive local-resource permission;
a previous successful compilation is not itself a permission to skip effect checks.
No native capability, linker or VM bytecode format was added.

## Validation and measurements

The initial implementation merged in [PR #678](https://github.com/sproates/panackelty/pull/678).
Integration compatibility gates passed (full package builds are skipped on next
pushes); the coverage policy job found
four missing source-manifest entries, corrected in [PR #679](https://github.com/sproates/panackelty/pull/679).
The corrected integration run passed. All 117 focused checks, 15 CLI groups, unchanged-program
artifact compatibility and bootstrap fixed-point checks passed. Final
`make check` passed in 551 seconds, including unit, functional, packaging,
release-smoke and quick-start checks. The first full run caught a stale help
transcript; it was corrected and verified before the passing final run. No
development CI was triggered.

The fresh-process CLI tests cover automatic storage, unchanged builds, edited
entry modules, transitive invalidation, fresh diagnostics, damaged module files
and unavailable storage, alongside existing package, confinement, toolchain,
execution and concurrent-publication tests. Codec tests compare fresh versus
restored diagnostics and bytecode for collections, records/enums, callable and
async effects, domain constraints, owned core methods and string boundaries.

The initial serializer preserved bytecode/effect results but decoded the compiler
snapshot in 14.4 seconds. Interning repeated text reduced the snapshot from
38,193,316 to 8,680,806 bytes and decoding to 4.3 seconds. The final CLI uses
separate per-module dictionaries and files. A single-pass writer experiment
was stopped after its full-workload cache construction became much slower;
the shared immutable writer design appeared to introduce excessive copying.
The two-pass dictionary encoder remains the selected implementation. Three-cycle
end-to-end measurements on the same 49-module compiler source tree:

| Build | Median elapsed |
| --- | ---: |
| Ordinary fresh compilation | 16.015 s |
| First incremental build, creating state | 20.672 s |
| Unchanged incremental build | 2.513 s |
| Entry-file edit, reusing 48 modules | 14.018 s |

The entry-file timing changes a comment, deliberately invalidating the exact
source key without changing the emitted artifact. Actual dependency/body changes
and failures are covered by the CLI tests. Every measured artifact is byte-identical.
The edited-build median is 12.5% lower than fresh; unchanged is
84.3% lower. Creating state costs 29.1% extra in this workload.
These are local measurements, not a claim about every project or hosted CI.
The added codec also enlarges the compiler's own source workload; previous
14-second self-compilation figures used a smaller source tree and should not
be presented as a matched comparison. The final full check passed in 551 seconds.
The separate [hosted cache trial](../history/performance/COMPILER_HOSTED_CACHE_TRIAL.md) now verifies
authenticated reuse across two jobs. Ordinary CI cache use is not wired; bootstrap
proofs remain fresh.

This is an initial persistent module-body cache, not complete fine-grained
incremental compilation. Fresh parsing and signatures, conservative declaration
invalidation, cache decoding and cold-cache construction remain costs.

No website publication is part of this change. Website claims for alpha.15
remain unchanged; an alpha.16 release guide can introduce the command after
integration and release validation.

## Narrower declaration invalidation

The follow-up fingerprints non-function declaration source ranges separately
from ordinary bodies. This removes the previous whole-file contribution for
files that contain types. Global signatures, guards and effect closure remain
fresh; changed modules and transitive import consumers are still rechecked.
Imports remain global inputs because they can change how guarded bases resolve.
This is module reuse, not individual-function reuse within the edited module.

All 24 CLI groups pass, including a real body edit alongside a record, enum and
guarded type; independent sibling reuse; changed guards, fields and variants;
declaration removal; Unicode/position changes; same-width edits before a type;
import alias changes; failed checks and recovery. Fresh and incremental bytecode
and failure diagnostics match. Native-oracle artifact checks and regenerated
bootstrap stages 2–4 agree. Final `make check` passed in 591 seconds, including unit, functional, bootstrap,
packaging, relocated release smoke and quick-start checks.

Three isolated same-tree cycles changed the `module_magic` function in
`module_cache.panack`, which also declares records. The edit changes emitted
code; each edited incremental artifact matched its fresh counterpart. Medians:
fresh 15.906s, cold incremental 20.655s, unchanged 2.447s, edited 13.860s with
46 of 49 modules reused (12.86% less time than fresh). This measures a different
edit from the earlier entry-file trial; the percentages are not cumulative.

The coverage manifest now includes all four new compiler modules. The production
parser/inventory reviewed 484 declaration exclusions over 51 eligible files:
294 imports, 157 records and 33 enums. Executable functions remain eligible.
All 77 fast policy tests pass; this is not a new coverage collection or a claim
about coverage percentages.

The subsequent [edited-build profile](../history/performance/COMPILER_EDIT_PROFILE.md) separates cache
decoding, signature checking and remaining frontend/emission work. It also
records why automatic CI adoption was not enabled on the current next-push path.

The summary slice passes 1,954 focused assertions, 43 CLI cache groups, artifact
compatibility, bootstrap fixed points and final `make check` (570s). Median edited
self-builds measure 7.91s without summaries / 5.61s with them; a cold pair costs
13.20s / 15.09s. Full measurements and the recorded intermittent native TCP-test
failure are in the [trial record](../history/performance/COMPILER_EDIT_PROFILE.md#module-summary-integration-8-november-2026).
