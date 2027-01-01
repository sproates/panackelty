# B3: practical I/O and resource handling

GI#310, 31 December 2026. This first B3 batch teaches real input, filesystem
boundaries and resource ownership through complete public-API programs. The
[worked guide](../../guides/PRACTICAL_IO_EXAMPLES.md) maps ten learning units to
canonical sources. It is an increment, not completion of the B3 curriculum.

## Delivered behaviour

The new [text-report project](../../../examples/io/text_report/README.md) accepts
bounded stdin or a confined file read, preserves missing versus empty environment
values, encodes a JSON report and optionally publishes it create-only. It defines
command, output, limit and exit contracts. Input, publication and entry-point
policy live in separate modules. It is a teaching project, not an additional
application-suite slot.

The temporary-note pattern is retained: save the operation's Result before cleanup
and preserve both errors if cleanup fails. The publication-note example now uses
current enum spelling and separates work on an acquired stage from its cleanup.
It continues to remove only its own temporary published files. The report project
leaves committed output to its caller and explains why a later console failure
cannot undo publication.

All three historical HTML programs now declare `html/document` as a public package
dependency. Their manifests and lockfiles replace bootstrap-root/internal imports;
source is under each project's `src/`. Public opaque handles replace indexed node
access. Saved-page and fragment extraction preserve HTML namespace filtering,
inert-template behaviour, tree order and diagnostic counts. Query extraction keeps
its selector/error contract. Existing success and failure expectations are retained.
This closes GAP-003's internal-API teaching problem for these three templates.

## Focused evidence and boundaries

`tests/practical_io_examples.sh` covers:

- Source/saved JSON transcripts for empty, Unicode, exact-limit and split-character
  input; over-limit and malformed UTF-8 failures.
- Missing/empty/escaped/excessive labels, argument rejection and help.
- Confined reads with space-containing roots, missing/oversized/invalid files,
  parent traversal, absolute relative paths and a symlink outside the root.
- Create-only publication, collision preservation, invalid destination and missing
  parent, failed-input refusal, and no abandoned stages after returned failures.
- A committed report surviving stdout failure on Linux (`/dev/full`).
- Source/saved transcripts for the three retained console/resource examples.
- The existing saved-page fixture matrix and query/fragment success and failure
  cases. Each program has source/saved transcript parity; the focused fixture
  matrix then reuses the checked saved artifact.

`tests/html_example_contracts.sh` owns the migrated example checks once. The three
existing parser/query suites invoke it after their unchanged internal unit/corpus
checks, retaining their complete source matrix. B3 avoids recompiling an unchanged
entry for every input fixture while preserving all fixture assertions. An initial
local run was stopped after the I/O/resource checks passed because repeated source
invocations were taking tens of seconds per fixture. This extraction allows B3 to run only the
changed example contracts. The opt-in practical-I/O hosted route selects Linux and
macOS and excludes all other profile jobs. No full verification is required.

The code changes do not alter compiler, VM, filesystem, parser or crawler
semantics. Existing conformance evidence for those components is reused. Input is
bounded at 4096 bytes; report labels at 128 scalars; publication at one 64 KiB chunk.
HTML examples retain their bounded parser configuration and use public query
budgets. Public handle preparation adds bounded work relative to the historical
internal extraction path; the focused fixture matrix checks practical execution,
not a parser performance comparison. Larger-workload acceptance remains separate.

The examples do not promise cleanup after process termination, atomic live-tree
snapshots, a grapheme-aware character count or general source-created workers.
Native stage shutdown behaviour remains covered by existing resource tests.
Independent newcomer replay and release-specific website handover remain open.

The later [A3 delivery](idiomatic-a3-developer-tasks.md) supplies the configured
developer tool and six subprocess/composition lessons. The remaining-work list
below describes the position at this first B3 batch.

## Remaining work at the first B3 delivery

The [B3 completion record](idiomatic-b3-completion.md) and [current ledger](idiomatic-coverage-current.md)
supersede this historical remaining-work list.

B3 still needs broader subprocess, timing, HTTP/client/service, supported
concurrency and compression teaching, plus the remaining coverage assessment.
A2–A6 and cross-suite adaptation acceptance continue under the programme design.
The public-worker design remains separate in GI#1013; no private workaround is
introduced here. Numeric conversion and collection API proposals are unchanged.
No release or website/article publication is included.

Local macOS acceptance passed for the I/O/resource phases and each public HTML
example group. Documentation, workflow routing, fixture inventory and harness
layout checks passed. Final hosted acceptance checks the combined gate at the
exact PR head, including explicit HTML failure exit-status assertions.
