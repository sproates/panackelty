# Runtime diagnostics and editor release readiness

29 December 2026. Planning only: no release version, publication, default-pin
change or full verification is authorised by this record. The next numeric native
version would be alpha.20, but that is not a new allocation of the former
alpha.18–20 roadmap scope. VS Code 0.3.0 remains an unpublished candidate.

## Position and exact baseline

The functionality is implemented, but the release is **not ready to dispatch**.
The compiler seed has now been refreshed and a separate focused evidence route
has been prepared locally. See the [seed and evidence preparation record](RUNTIME_RELEASE_EVIDENCE.md)
for its exact scope and remaining hosted acceptance. Version selection, final
candidate evidence, archives and delivery checks remain outstanding. No full-suite
run is selected by this preparation.

Reviewed inputs:

- Latest native release: alpha.19, commit
  `3171592913cde0a6b2bee05e1e23411602441d21`.
- Current `main`: `852a62309ba7db34373ca246a0cfcedc224dfbd2`.
- Product candidate `next`: `079d27a05758ed4588a555c5d3807b464dbcd60e`,
   including merged #995. The subsequent preparation changes the seed and release
   evidence tooling, not these accepted compiler/runtime sources.
- Extension: `sproates.panackelty`, candidate 0.3.0; published 0.2.0 remains live.
- Independent HTTP server: published 0.1.0 remains pinned to its alpha.18 runtime.
- Browser playground: alpha.17. No compatibility or promotion decision for the
  new candidate has yet been made.

Use tree comparisons, not the long unique-commit list, to determine release
content: prior squashed promotions make that list misleading. The reviewed
candidate differs in 185 tracked paths from `main` and 197 from the alpha.19 tag,
including documentation, editor tooling and validation infrastructure. The exact
inventory is reproducible with `git diff --name-only BASE CANDIDATE` using the
revisions above. Refresh it if product inputs change.

## Proposed release contents

| Area | Included outcome and compatibility |
| --- | --- |
| Runtime diagnostics, #991–#995 / GI#136 | Opt-in `run --source-errors` for source, saved bytecode and projects; bounded native capture, private reports, one validated replay and source locations. No exceptions, debugger or bytecode-format change. |
| Editor, #983/#985/#987/#988/#995 / GI#139 | Already-published highlighting and Check project remain credited. Publish 0.3.0's runtime command and clickable workspace locations after a supporting toolchain is publicly verified. |
| HTTPS reporting, #982 / GI#586 | Distinguish certificate/trust verification failures through `HttpError.TlsVerificationFailure`. Existing exhaustive matches need the added variant. Document this migration; do not describe the release as entirely source-compatible. |
| Process launch, #990 | Parent-owned process-group setup and child acknowledgement, preserving cancellation and descendant cleanup. Historical Darwin attribution remains limited; do not claim an unobserved kernel cause was proved. |
| Application startup, #977 | Remove duplicate managed-generation/registry checks within the same admission phase, retaining checks at ownership boundaries. No new HTTP tool release. |
| Engineering and validation | Retained nightly diagnostics, corrected crawler pacing observation (#989), HTML validation reuse (#978–#981), workflow compatibility/reconciliation and retirement of the alpha.19-specific release exception. These are not new parser or concurrency features. |

No new language ergonomics, concurrency programme, parser/crawler expansion,
Homebrew distribution or coloured diagnostics. No change to the independent HTTP
archive merely to match the language version. Preserve its retained runtime and
verify that installing the new toolchain does not break dispatch or rollback.

## Reusable evidence and its limits

| Evidence | Reuse for this release | Remaining boundary |
| --- | --- | --- |
| [#982 HTTPS run](https://github.com/sproates/panackelty/actions/runs/52031199831), Linux/macOS | Both client facades, streams, package acquisition, non-retry classification and specific TLS diagnostics | Verify the new archive contains the accepted library/compiler inputs; include migration notes. |
| [#989 crawl run](https://github.com/sproates/panackelty/actions/runs/52354904516), Linux/macOS | Source/saved retry pacing, delayed observation and exact-clock admission assertions | Does not turn the failed old nightly into a passed run. |
| [#990 process run](https://github.com/sproates/panackelty/actions/runs/52359039068), Linux/macOS | Ordering, process isolation/faults, descendant cleanup and selected source/compile/saved trials | No natural reproduction of the historical Darwin failure or full post-fix nightly acceptance. |
| [#992 capture run](https://github.com/sproates/panackelty/actions/runs/52402654079) and [#993 replay run](https://github.com/sproates/panackelty/actions/runs/52405946357) | Native lifetime/sanitizer contracts and project-aware source-map identity | Candidate packaging/seed remain to be verified. |
| [#994 diagnostic run](https://github.com/sproates/panackelty/actions/runs/52414967976), Linux/macOS | Private channel, one execution/replay, I/O, signals, fallback, installed layout and sanitizer checks | #995 adds rendering only; its 82 map, 57 CLI, 121 observer and 18 coordinator local checks cover that addition. |
| [#995 editor run](https://github.com/sproates/panackelty/actions/runs/52480793042), minimum/stable Linux/macOS | Actual installed-terminal stdin/Ctrl+C, command wiring, grammar and editor behaviour | Real 0.2.0-to-0.3.0 upgrade and public Marketplace delivery still required. Local 21-test run also exercised real compiler/candidate output. |
| #977 local admission/manager/dispatch evidence | Unchanged startup optimisation and boundary checks, with bounded timing claims | Check published HTTP 0.1.0 dispatch with the new installed manager/runtime combination. |
| [#804 action compatibility](https://github.com/sproates/panackelty/actions/runs/52169923492) | Updated workflow actions and focused contracts | Neither notarisation nor publication of new artifacts is proved by action smoke tests. |

Reuse requires comparing each producer's changed inputs against the frozen release
candidate. Retain the exact producer heads and scope from the linked PRs. A green
job does not automatically validate later edits, different compiler seeds or
new archive bytes. Do not repeat successful component suites merely because the
release changes version metadata.

## What the failed nightly means

[Run 52285848277](https://github.com/sproates/panackelty/actions/runs/52285848277)
started on 28 December. The API's workflow revision is `852a6230…`, but its
source-resolution/evidence summary pins the actual tested source to
`34d87a3d71346b74ce7660f1a1d05c96dbe0b982`. That predates #989, #990 and
runtime diagnostics. The run is failed, not current-candidate acceptance.

The macOS runtime lane failed `crawl-batch`, phase `saved-contracts`, with
`retry_checks: retry bypassed shared site pacing`. Its message omitted the
individual values, so it does not prove which subcondition failed. #989 reproduced
a false-failure mechanism by delaying server observation and replaced that
measurement with client elapsed/admission checks while retaining counts and
completion. Its subsequent focused Linux/macOS run passed. #990 separately
addresses the earlier process-group race; the two failures must not be conflated.

The other 16 workload jobs passed, including Linux validation/sanitizers and both
platforms' compiler, bootstrap and source/bytecode conformance lanes. Their
successful unchanged phases can support an evidence matrix; the failed macOS
lane cannot be labelled passed, and its incomplete timing is not a full-duration
measurement. Nightly artifacts were available and unexpired at this review.

There is no newer completed run at assessment time. Review the next naturally
scheduled result by its actual pinned source. Do not rerun the whole nightly
solely to obtain a green badge. A later relevant failure must be explained before
publication; if no suitable run exists, record the residual confidence limit and
use explicitly scoped release checks rather than claiming full nightly acceptance.

## Remaining work, in order

1. **Freeze scope and prepare the toolchain candidate.** Select the version,
   write release notes including the TLS enum migration, update package pins
   together, and refresh the committed compiler seed from the accepted compiler
   sources. Check reproducibility/fixed-point using the existing bootstrap tools
   in isolation, then exercise `--source-errors`, help, ordinary check/run and
   mapped source/saved/project examples with that actual seed. Seed regeneration
   is now prepared with matching stages two through four; final version and pin
   selection remain outstanding.
2. **Make validation reuse concrete before dispatch.** The current Release
   workflow accepts either fresh complete validation or a verified original
   Release producer with the matching profile/environment/input inventory. Empty
   evidence inputs select fresh complete validation. Focused profile jobs and a
   failed nightly are not accepted producers, and alpha.19's one-off maintenance
   exception has been retired. Add an explicitly scoped, fail-closed release
   route which binds the reviewed component evidence plus the remaining focused
   checks to the exact candidate and new seed. This is now implemented locally as
   `runtime-editor-v1`; hosted producer and live consumer acceptance remain pending.
   Preserve negative/mismatched-input
   tests. Do not relabel partial evidence as complete-native validation, forge a
   receipt, silently bypass the gate or dispatch the fresh path under this plan.
3. **Build fresh release artifacts and verify them.** Compiler, VM and library
   inputs changed, so alpha.19 archives are not reusable artifacts. Build Linux
   x86-64 and macOS arm64 archives and the browser dependency bundle once for the
   frozen revision. Verify inventory, installed-source/bytecode/runtime-diagnostic
   examples, relocation, fresh install and upgrade, manager recovery/rollback and
   retained HTTP dispatch. Reuse unchanged component assertions. Record exact
   hashes and provenance for later publication, rather than rebuilding on retry.
4. **Verify signing and installer delivery.** Inspect configured prerequisites
   without displaying credentials; historical signing success is not proof that
   credentials remain usable. Produce and check the new signed/notarised macOS
   package from those archive bytes. Reuse installer implementation acceptance,
   but run focused payload installation/upgrade and signature/notarisation checks
   on the candidate. Do not add a broad clean-Mac exercise merely by habit; state
   any installer change that would require it.
5. **Assess and prepare the browser pairing.** The standard checklist requires
   an updated playground before website promotion. The alpha.19 browser deferral
   was justified by unchanged language/runtime inputs; this release changes those
   inputs and cannot inherit that exception. Assess the new bundle in the browser
   checkout and plan a matching browser release with its focused checks. If a
   native-only rollout is preferable, request an explicit scope decision supported
   by the browser impact assessment. Do not silently leave alpha.17 while calling
   the overall rollout complete.
6. **Prepare the exact editor artifact.** Refresh the editor release guide
   (it still describes 0.2.0 and its old payload inventory), then finalise 0.3.0 notes and toolchain
   requirements, package once, record its SHA-256, and test upgrade from real
   Marketplace 0.2.0 into a disposable profile. Use the actual candidate installed
   toolchain for runtime-link acceptance and retain older-toolchain refusal.
   Existing minimum/stable editor checks need only repeat for changed payloads.

These are bounded release tasks, not permission to start publication. Likely
sequence: one core candidate/evidence-route PR, one core promotion PR, browser
PR(s) after assessment, one extension release-record PR and one website promotion
PR. Splits depend on the evidence-route and browser findings; no elapsed-time
promise is made before those gaps are assessed.

## Publication order and completion

After review and explicit approval for main/release publication:

1. Promote the exact core candidate, publish its immutable archives/bundle and
   notarised installer, then verify public bytes, provenance and installation on
   both supported platforms.
2. Promote installer defaults only after those checks. Update this Mac's stable
   toolchain under the existing owner direction, retaining rollback versions.
3. Publish and verify the paired browser artifact, unless the owner has explicitly
   approved and recorded a native-only scope exception.
4. Publish the approved exact VSIX, then verify public 0.3.0 installation and the
   explicit Marketplace 0.2.0 upgrade with the now-published toolchain.
5. Publish the reviewed website candidate last. Include release history, native
   downloads/checksums/defaults, runtime debugging guidance, VS Code workflow and
   HTTPS error-enum migration, plus the actual browser pin/limitations. Obtain a
   phone/desktop preview review. Identify any proposed published-article edits
   separately before changing them; none is selected by this readiness plan.
6. Verify the live site and reconcile release/issue records and `main` into `next`
   using the validated released tree, without another full suite for reconciliation.

Ready-to-publish means those exact artifacts, evidence and approvals exist.
This record establishes the remaining work; it does not claim those gates passed.
