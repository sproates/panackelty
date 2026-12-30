# Faster explain startup: alpha.20 investigation

GI#663 / RM#157. The explorer spends most of its startup time loading and checking
the project. The proposed first improvement is automatic reuse of a completed,
successful review when every input is unchanged. This is a proposal, not an
implemented optimisation or acceptance of GI#663.

The owner subsequently selected this slice for implementation and accepted the
completed unchanged-review improvement on 30 December 2026. GI#663 is Done for
that agreed scope; first-visit optimisation remains separately selectable. The
[implementation record](explain-review-reuse.md) records validation and measured
results; the original measurements and proposed targets below remain unchanged.

## Published baseline, 30 December 2026

Measurements use the installed `0.1.0-alpha.20` toolchain, bytecode v10, on an
Apple M5 Pro, macOS 26.5, arm64. The checkout is `d430bf2c`; `src/`, the explorer
and dispatch workload are identical to release `7c6dfbb8`. No compiler rebuild,
full verification or concurrent validation ran during sampling.

| Workload and selector | Check median (range), seconds | Text explain median (range), seconds | Interactive first screen median (range), seconds |
| --- | --- | --- | --- |
| `examples/validated_dispatch.panack`, `handle_request` | 0.15 (0.13–0.16) | 0.14 (0.14–0.15) | 0.151 (0.146–0.519) |
| `src/packages/main.panack`, `hash_archive_file` | 5.99 (5.78–6.02) | 5.39 (5.15–5.43) | 5.689 (5.430–5.991) |
| `src/compiler/main.panack`, `prior_index` | 16.81 (16.69–17.15) | 13.84 (13.63–14.33) | 14.427 (14.357–14.769) |

Each cell has three sequential fresh-process samples. Round two reverses check
and text order. Filesystem caches were not flushed; these are ordinary repeat
invocations, not cold-disk measurements. The first dispatch PTY sample was slower
and remains in the range. The old alpha.15 observations were 0.31, 9.50 and 40.15
seconds for the explorer. Source, toolchain and possibly host conditions differ,
so those are historical context, not paired improvement percentages.

The explorer and text command use a different preparation path from ordinary
check; the faster explanation time does not establish identical work or a
diagnostic discrepancy. All selected projects reported successful preparation.

First statement/detail opening across all nine sessions took 0.120–1.213 ms.
Following the captured binding's source in the established `capture.panack`
navigation case took 0.125, 0.141 and 0.193 ms. These are local PTY event-to-footer
observations, not a general UI latency guarantee; origin navigation was measured
on that small fixture, not every origin in the three larger workloads.

A separate uninstrumented VM replay of initial render and quit measured peak RSS
of 29.0, 302.5 and 743.1 MiB respectively. Each is one observation, excludes the
public launcher/terminal adapter, and is not steady-state navigation memory.
The initial PTY observer did not retain its timing stderr, so no public-launcher
RSS claim is inferred from those sessions.

## Where the time goes

A disposable explorer copy adds stderr markers immediately around existing
stages. It is compiled once with alpha.20 and run three times per workload.
No stage is removed, reordered or replaced. The observer timestamps each marker
and waits for the first complete screen. These separate instrumented samples
explain costs; their medians need not add up to the public-command medians above.

| Stage, median seconds | Dispatch | Package tool | Compiler |
| --- | ---: | ---: | ---: |
| `load_project_explained`, including parsing and checking | 0.0946 | 4.9818 | 13.9496 |
| `prepare_project_program` after that load | 0.000045 | 0.000071 | 0.000284 |
| Selector and selected-function facts | 0.0037 | 0.0292 | 0.0311 |
| Whole-program source-mapped emission | 0.0057 | 0.3595 | 0.7824 |
| Instruction rows and origins | 0.0060 | 0.0324 | 0.0013 |
| Section construction and entry into rendering | 0.0028 | 0.0823 | 0.2268 |
| Final render to observed footer | 0.00012 | 0.00030 | 0.00010 |

Loading/checking accounts for over 90% of measured preparation on the two larger
workloads. Deferring emission would save roughly 0.36/0.78 seconds and charge it
later when instructions are requested. It cannot remove the dominant wait.
Further parsing-versus-checking attribution is outside this bounded pass.

The existing compiler reuse path is not a switch the explorer can enable:
`load_project_explained` requests retained explanation evidence, while the loader's
existing checked-body reuse conditions reject retained-evidence snapshots.
Typed executable caches also do not contain a complete interactive Review.
Changing those contracts would require a broader compiler-cache design.

## Proposed first implementation

Cache the completed presentation model for a successful function review in the
existing private, disposable cache area. A repeated command still validates its
inputs before displaying anything, but can avoid repeating project checking,
emission and model construction. The cache contains review data, never executable
user code. Normal invocation should benefit automatically; no extra user command
or background service is proposed.

1. Use a versioned, bounded review representation containing the signature, status,
   sections, decisions and required source text/origins. Validate decoded values,
   lengths and source spans before use. Unknown, corrupt, truncated or oversized
   entries fall back to normal preparation.
2. Key and validate the selected function, canonical entry/project/stdlib roots,
   exact explorer/compiler/VM identities, preparation options and complete source
   dependency contents. Reuse the existing input-validation primitives where
   their contracts fit. Revalidate resolution context, manifests/locks and relevant
   directory membership so an added import candidate cannot leave an old review
   apparently valid. A filename, timestamp or version string alone is insufficient.
3. Verify the source snapshot again before atomic publication. Concurrent edits,
   dependency changes, toolchain changes, incomplete validation or cache access
   failures must produce a miss. Do not cache partial or rejected-project reviews
   in the first slice; imported errors retain the current diagnostic path.
4. Preserve first-screen content, decisions, instruction indices, source links and
   navigation byte-for-byte against a fresh review. Keep a cache-disabled control
   for diagnosis. Cache ownership and permissions follow existing private-cache
   conventions; no shared-system or network cache is proposed.

This first slice improves unchanged repeat opens only. A first visit, source edit
or changed dependency still pays full preparation. It does not claim to solve cold
startup, improve text explain, or establish reusable checked explanation graphs.

### Proposed targets and stopping point

For the same machine and three workloads, target median unchanged reopen at most
1 second for the package tool and 2 seconds for the compiler, with dispatch no
more than 50 ms slower. Allow at most 5% additional uncached preparation time for
the two larger workloads. These are proposed targets, not measured cache results.
Record memory and first navigation/origin costs again rather than moving work
behind the initial screen and calling it removed.

Use one implementation PR, with at most one follow-up acceptance PR if platform
validation warrants a split. First prove the two large unchanged-reopen targets
and invalidation behaviour with a bounded prototype. If input validation or model
decoding misses the targets, stop and report it before expanding into compiler
inference, persistent services or general module-cache work.

Focused acceptance covers all existing explorer PTY navigation, valid/invalid
imported programs, real source/instruction links, source/stdlib/import-resolution
edits, restored timestamps, toolchain changes, corrupted/partial cache entries,
concurrent publication and relocation. Compare fresh and replayed complete models
and terminal output. Linux/macOS focused checks suffice for this slice; no full
verification is proposed solely for the investigation or cache design.

## Replay method and raw samples

Set `PANACKELTY_BOOTSTRAP_ROOT` to the checkout and `PANACKELTY_STDLIB_PATH` to
the published installation's `share/panackelty/stdlib`. Use its `bin/panack` for
`check SOURCE`, `explain --text SOURCE --function NAME`, and the interactive command.
Wrap check/text with `/usr/bin/time -lp`. For interactive measurement, use the
existing Expect approach in `tools/explain/test.exp`: spawn in a PTY, timestamp
before spawn, wait for `q quit`, then time Enter to the next footer twice and quit.
Use Tcl `clock microseconds`. The source-origin sequence is the existing capture
case in that script, timed from its final Enter to the footer after the declaration.

For the separate VM memory control, pipe `resize`, `80`, `30`, `quit` as four lines
to `/usr/bin/time -lp INSTALL/libexec/panackelty/panack-vm run
INSTALL/share/panackelty/panack-explain.bc SOURCE --function NAME`.
The stage copy adds `host.stderr("PHASE name")` before/after the calls named in
the table, before the signature-result branch, and before `screen(...)`. An Expect
observer sends the same resize event, timestamps markers, then quits at the footer.
Its stderr markers are the only changes to the explorer; production files are unchanged.

| Workload | Check samples, seconds | Text samples, seconds | First-screen samples, seconds |
| --- | --- | --- | --- |
| Dispatch | 0.16, 0.13, 0.15 | 0.15, 0.14, 0.14 | 0.519409, 0.146237, 0.150832 |
| Package tool | 6.02, 5.99, 5.78 | 5.39, 5.15, 5.43 | 5.991159, 5.429610, 5.689147 |
| Compiler | 16.69, 16.81, 17.15 | 13.84, 13.63, 14.33 | 14.356996, 14.769308, 14.427182 |

SHA-256 identities of the installed measurement tools:

- Explorer: `3061a8ba9f17aa2b105a737f672ff511ccc191c27e7fe1ba2c0406a7052f008b`.
- Compiler: `347602d137fb144fad403383dfe02121b7170d1d9c259b1cd54d3de028583acd`.
- VM: `f013998707af150cf8bc2dcb2e2368d0d543d1d4a6521390c35d61e206cd0580`.

Historical reference: [alpha.15 acceptance](../../history/alpha15/COMPILER_UNDERSTANDING_ACCEPTANCE.md#final-cost).
Website impact: none; no user-facing behaviour or release allocation changes.
