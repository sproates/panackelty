# Engineering assurance: acceptance evidence

Completed on next, 29 November 2026. [Current completion summary](../../roadmap/records/engineering-assurance-programme.md).

This archive preserves the plan, weights and chronological delivery evidence.
Earlier candidate and in-progress statements describe their recorded stage, not
the final state. All nine stages are accepted; the final entries below supersede
those interim statuses.


[Roadmap](../../../ROADMAP.md#rm-164) | [GI#725: Programme tracker](https://github.com/sproates/panackelty/issues/725)

Selected by the owner on 29 November 2026 following the repository audit.
This is the next engineering programme during alpha.17 development. It does not
reallocate other release work or authorise a release, website changes or unrelated
repository settings changes. E1–E7 are accepted. E8 is in progress; E9 has not started.

## What finished means

The repository's reporting channel, contribution rules and CI results describe
what actually works. Current instructions agree. Workflow dependencies are pinned
and maintained. Runtime depth behaviour has evidence and scoped defects are fixed.
A bounded bytecode fuzzer works, and one coherent intrinsic-contract responsibility
is extracted from the compiler body checker. Final verification reconciles the
implementation, GitHub settings and delivery records.

This is a finite improvement programme, not a compiler rewrite or a claim of
exhaustive correctness. Coverage percentages remain informational.

## Ordered work register

Execute E1 through E9 in order. E1 and E2 are **accepted (100%, 5 points each)**;
E3 is **accepted (100%, 10 points)**; E4 is **accepted (100%, 10 points)**;
E5 is **accepted (10/10 points)**; E6 is **accepted (20/20 points)**; E7 is **accepted (15/15 points)**; E8 is in progress with no accepted points; E9 is planned. Accepted contribution is **75/100 points**. Weights reflect relative implementation, verification and
integration scope, not elapsed time. Runtime repair has the greatest uncertainty.
Each linked issue contains the detailed checklist and validation requirements.

| Order | Work item | Issue | Weight | Size | Acceptance outcome |
| --- | --- | --- | ---: | --- | --- |
| E1 | [RM#165: Private security reporting](#rm-165) | [GI#726](https://github.com/sproates/panackelty/issues/726) | 5 | Small | Private reporting is enabled, discoverable and accurately documented. |
| E2 | [RM#166: Truthful contribution and review rules](#rm-166) | [GI#727](https://github.com/sproates/panackelty/issues/727) | 5 | Small | Public and active review/merge rules agree; self-review is labelled honestly. |
| E3 | [RM#167: Current engineering documentation](#rm-167) | [GI#728](https://github.com/sproates/panackelty/issues/728) | 10 | Medium | The finite current-page checklist has no contradictory operational claims or broken links. |
| E4 | [RM#168: Honest and proportionate CI results](#rm-168) | [GI#729](https://github.com/sproates/panackelty/issues/729) | 10 | Medium | Run summaries distinguish executed, inapplicable and deferred checks; safe documentation routing is proven. |
| E5 | [RM#169: Pinned workflow dependencies](#rm-169) | [GI#730](https://github.com/sproates/panackelty/issues/730) | 10 | Medium | External actions use verified immutable revisions with grouped, reviewed updates. |
| E6 | [RM#170: Runtime value-depth safety](#rm-170) | [GI#731](https://github.com/sproates/panackelty/issues/731) | 20 | Medium; repair size uncertain | Reachable depth boundaries are tested; scoped failures are fixed or an existing bound is demonstrated. |
| E7 | [RM#171: Bounded bytecode fuzzing](#rm-171) | [GI#732](https://github.com/sproates/panackelty/issues/732) | 15 | Medium | Decoder/verifier harness, sanitizer smoke, bounded campaign and replayable failures work. |
| E8 | [RM#172: Compiler intrinsic-contract boundary](#rm-172) | [GI#733](https://github.com/sproates/panackelty/issues/733) | 20 | Medium to large | Shared intrinsic evidence and State checking have coherent ownership, with output/artifact parity. |
| E9 | [RM#173: Programme acceptance and repository health](#rm-173) | [GI#734](https://github.com/sproates/panackelty/issues/734) | 5 | Small | All acceptance evidence is verified after integration; issues, status and settings agree. |

The parent is not counted again. Every item begins at 0%; issue creation and this
plan earn no implementation credit. Record partial credit only against verified
acceptance outcomes. Keep weights stable unless the owner agrees a scope change.

## Why this order

E1 fixes the broken reporting route first. E2 and E3 establish truthful rules and
current guidance before E4 changes how CI communicates and selects work. E5
hardens the workflow dependencies used for the remaining changes. E6 establishes
runtime depth behaviour before E7 adds adversarial input testing. E8 then makes
the bounded compiler extraction behind established regression evidence. E9 checks
the result rather than starting another open-ended audit.

The delivery order is intentional even where tasks are technically independent.
Technical dependencies: E4 uses E2's review rules; E7 incorporates E6's cleanup
findings; E9 requires every earlier item. If a safety defect is discovered, fix
that blocker before moving on. Do not silently reorder or enlarge the programme.

## Work boundaries and existing ownership

<a id="rm-165"></a>
### E1: Private security reporting

Enable the intended private reporting channel and correct the security policy, including supported versions and a usable reporting route.

Security policy; no existing issue specifically delivers this repair. Expected delivery: 1 PR(s).
[Acceptance checklist and verification](https://github.com/sproates/panackelty/issues/726).

<a id="rm-166"></a>
### E2: Truthful contribution and review rules

Describe the actual review model: implementers review their own changes and record evidence; independent review/advice is optional unless the owner explicitly requests it. Never present self-review as independent. Reconcile public contribution/process/PR-template wording with the active private workflow without publishing private instructions.

GI#133: Development workflow assessment; this is a bounded correction, not closure of that wider issue. Expected delivery: 1 public; private alignment only if needed PR(s).
[Acceptance checklist and verification](https://github.com/sproates/panackelty/issues/727).

<a id="rm-167"></a>
### E3: Current engineering documentation

Reconcile active contributor/architecture/testing/release guidance with the current mechanisms. Keep one authoritative explanation of each operational workflow and link to it. Review current pages, not every historical paragraph.

GI#281: Public Markdown documentation; GI#552: API reference. This does not promise a full prose/API rewrite. Expected delivery: 1 PR(s).
[Acceptance checklist and verification](https://github.com/sproates/panackelty/issues/728).

<a id="rm-168"></a>
### E4: Honest and proportionate CI results

Expose exactly what ran and why. Preserve safe change selection while supporting demonstrably non-executable documentation/link corrections without full product validation.

GI#106: Efficient development and GI#287: Integration workflow. No general reduction in product assurance. Expected delivery: 1–2 PR(s).
[Acceptance checklist and verification](https://github.com/sproates/panackelty/issues/729).

<a id="rm-169"></a>
### E5: Pinned workflow dependencies

Pin external actions in core workflows and composite actions to verified full commit hashes and configure grouped, reviewable updates. Keep readable version comments.

Repository settings/tooling maintenance. This does not promise signed releases, an SBOM programme or bit-reproducible native archives. Expected delivery: 1 PR(s).
[Acceptance checklist and verification](https://github.com/sproates/panackelty/issues/730).

<a id="rm-170"></a>
### E6: Runtime value-depth safety

Establish the actual depth/resource behaviour for supported values and verified bytecode, then fix any demonstrated stack-exhaustion or cleanup defect within those paths.

GI#135: Systematic language-invariant testing and GI#304: Source readability/test coverage. The initial concern remains a hypothesis until reproduced. Expected delivery: 1–2 PR(s).
[Acceptance checklist and verification](https://github.com/sproates/panackelty/issues/731).

<a id="rm-171"></a>
### E7: Bounded bytecode fuzzing

Add an opt-in, reproducible fuzz harness for native bytecode decoding and verification, using the existing independent corpus. Do not execute arbitrary host-capable programs.

GI#135: Systematic invariant testing; complements E6 and existing fixed oracles rather than replacing them. Expected delivery: 1–2 PR(s).
[Acceptance checklist and verification](https://github.com/sproates/panackelty/issues/732).

<a id="rm-172"></a>
### E8: Compiler intrinsic-contract boundary

Extract the shared intrinsic-call contract/evidence helpers and the State call-checking path into a coherent compiler module boundary. Rename generic helpers to describe their actual contract; update HTTP/TCP/State callers. This is the first bounded extraction, not dismantling the whole checker.

GI#577: Native-interface coupling; GI#106: Modularity; GI#132: Component-sized refactoring; GI#313: API ownership. Do not close those umbrella issues for this subset. Expected delivery: 1–2 PR(s).
[Acceptance checklist and verification](https://github.com/sproates/panackelty/issues/733).

<a id="rm-173"></a>
### E9: Programme acceptance and repository health

Verify E1–E8 together, reconcile records and run a finite repository-health audit. Do not turn closeout into another search for unrelated improvements.

All preceding programme items; broader audit findings require a separate decision, not automatic scope growth. Expected delivery: 1 documentation closeout PR(s).
[Acceptance checklist and verification](https://github.com/sproates/panackelty/issues/734).

## How to continue

1. Read this register and the first unfinished issue. Resume that item; do not
   ask the owner to choose the next item again. Update its state before editing.
2. Use a descriptive branch from current next. Batch related work into a reviewable
   outcome; use focused checks while editing. Do not trigger development CI before
   owner authorisation or the agreed integration point.
3. Use documentation checks for informational edits; routing/workflow tests for
   CI-only changes. Compiler, runtime or shared harness changes retain one final
   canonical validation after the edits settle. Reuse exact-source evidence when
   later edits are only records. Keep the reasons for selection explicit.
4. Review the diff, record results and limitations, and integrate through the
   existing branch-specific approval rules. Main-targeting merges and protected
   settings changes still require their specific permissions. No administrator
   exception from an earlier PR carries over. Independent advice is used when
   explicitly requested, not a mandatory gate for every slice.
5. Perform specified post-merge checks. Update the issue, this register, roadmap
   and next-release summary together. Close an issue only when its entire checklist
   is evidenced; use refs while acceptance remains outstanding.
6. Continue directly to the next item within an authorised execution turn. Wait
   for running checks and prepare independent work meanwhile. Stop for a genuine
   blocker, a required permission or a material scope/semantic decision, not merely
   because a small batch finished.

A newly discovered unrelated issue is recorded separately, with no automatic
addition to these nine items. An unresolved scoped defect blocks acceptance.
Do not move it to a backlog and call its stage complete without an owner decision.
The full native-interface decoupling, general inference extraction, API-reference
expansion and broader coverage redesign remain under their existing owners/issues.

## Evidence and closure

The starting audit inspected next at 23f91df and main at eada048, plus live GitHub
settings. It found no demonstrated compiler/VM correctness defect; runtime depth
was explicitly a hypothesis. The documented private reporting route was verified
disabled. CI naming, mutable action tags and contradictory current docs were
confirmed. These observations guide the acceptance checks, not a blanket quality score.

At each delivery append a compact record: stage, exact commit/PR, checks actually
run, post-merge evidence, remaining criteria and earned weight. Keep historical
evidence linked rather than duplicating logs. E1, 29 November 2026: GitHub reporting changed from disabled to enabled.
The unauthenticated public Security page exposes the reporting link. Main and next
protection JSON is byte-identical before and after. Policy correction and scoped
CI routing merged in main PR #738 (`198d47b`) and next PR #737 (`e8f139b`).
Focused hosted checks passed in runs 46270231153 and 46270231318. The public
Security page displays the corrected policy; reporting remains enabled after
merge and both protection snapshots still match. E1 acceptance is complete. No fabricated report
was submitted. Only the private-reporting setting was written.

Website impact: no website or published-article edits are part of this programme.
If implementation changes a public contract, record the affected website follow-up
without silently publishing it. Performance evidence belongs to E6–E8 where
behaviour/build cost can change; documentation and reporting-only edits have no
compiler/runtime performance impact.

E2, 29 November 2026: main PR #740 (`cdc1bad`) and next PR #739 (`14cfec4`)
merged after documentation checks in runs 46271846778 and 46271848175.
The three published policy files match across both branches. Self-review, optional
independent advice and branch-specific merge permission agree with the active
workflow. No private tooling change, new approval gate or full suite was needed.
E2 acceptance is complete.

E3, 29 November 2026: next PR #741 (`428e2c5`) and main PR #742 (`1713898`)
merged after focused CI runs 46272832542 and 46272836993. The finite page
checklist and reader walkthrough are recorded in GI#728. Current coverage,
release, layout and status instructions agree; historical bootstrap evidence is
labelled. GitHub now identifies the published licence as MIT, with the grant
text and separate photograph attribution preserved. No protection bypass or
full compiler validation was needed. E3 acceptance is complete.

E4, 29 November 2026: main PR #744 (`7fd36b9`) and next PR #743 (`e04a4a2`)
merged after Check runs 46274113753/46274111294 and Linux/macOS upload contracts
46274113853/46274111253 passed. Hosted summaries were inspected: focused
validation executed, product/package work was correctly inapplicable, and
stable checks were labelled as policy gates. Local mutations cover genuine
product/specification/code edits, staged changes and failed/cancelled/missing
results. Real documentation PR #740 selects docs; product PR #721 selects full.
Required names/protection and coverage measurements are unchanged. E4 is accepted.

E5 is in progress: inventory and verify upstream action commits, pin direct
workflow/composite references, configure weekly reviewed updates, and verify
non-publishing action smoke plus publication-path contracts.

E5 candidate: 67 external references across ten workflows and two local action
definitions are SHA-pinned. Nine upstream release-series commits were verified
through their Git reference and commit APIs. Weekly grouped main-targeting
updates cover workflow and composite directories. Local focused workflow tests
pass; the dedicated hosted smoke and integration remain pending. Release/Pages
publication paths are explicitly contract-checked, not executed for this stage.

E5 accepted, 29 November: PR #745 merged into next at `332f798`; PR #746
merged into main at `3effbee`. Focused Check runs 46275706714/46275710785,
action smoke 46275706728/46275710801 and Linux/macOS upload contracts
46275706738/46275710950 passed on the approved heads. TLS and filesystem
classification correctly skipped compiler builds. Publication actions were not
executed. E6 investigation has started; native construction reproduces a crash
with one million nested arrays, but verified-bytecode reachability is not yet
established. This is not an accepted E6 result.

E6 candidate evidence: verified bytecode reproduces native-stack exhaustion in
rendering and last-owner cleanup at depth 30,000 on a 512 KiB pthread stack.
The iterative candidate passes nine shape/lifecycle cases, retained closure
checks, the existing native suite and 2,414 allocation-failure cases. The depth
and rendering-allocation tests also pass under ASan/UBSan on Apple silicon.
WASI compilation succeeds. Local full validation, browser runtime tests and
Linux/hosted acceptance remain pending. There is no new bytecode version or
language depth limit, and no compiler rebuild is needed to change this VM code.

Performance: ten alternating warm stdlib-check observations per VM, using the
same compiler seed and sources, were 0.212–0.246s before and 0.216–0.237s after.
These short observations show no obvious regression, not a speedup claim.
Value storage size is unchanged; cleanup adds no allocation; deep rendering
uses O(depth) heap memory after 32 inline frames. No website change is needed:
this repairs runtime safety without changing the released language/API claims.

E6 accepted, 29 November: PR #748 merged at `9cb498b`; integrated runtime,
tests and workflow match validated head `88c1ee4`. Full local make check passed
in 795s for the settled product changes, followed only by a separately checked
CI target/workflow addition. Hosted depth sanitizers passed on Linux and Apple
silicon in run 46277635532; Check 46277635527, TLS 46277635461, filesystem
46277635464 and action smoke 46277635463 passed. All 29 browser tests passed
against the candidate WASI build. Restoring either old traversal makes the new
regression fail. No reproduced defect in the scoped rendering/cleanup paths
remains. E6 earns 20 points; the broader invariant-testing issues remain open.
E7 is starting with decoder/verifier-only fuzzing; no arbitrary program execution.

E7 candidate, 29 November: the decoder/verifier-only harness replays 148
independent fixtures and empty input. The Apple silicon LLVM 23 ASan/UBSan
campaign completed 3,131,607 inputs in 601 seconds with exit 0, no finding,
and peak RSS 483 MiB. Seed 164, 2 MiB input, five-second input timeout,
256 MiB allocation and 1 GiB RSS bounds are documented in
[the operator guide](../../../tests/fuzz/README.md). Harness SHA-256:
`1c8ba462da902d53d0fc037abbb07d1519a79aa7c8aadbd70143bf7c00358826`;
binary SHA-256:
`826ed4500bdd26e846dc19379d9b7be977bc2a1b458727e1d9ff10bc9bb684cb`.
The recorded parent is `9cb498b`; source hashes identify the uncommitted
candidate. Corpus, metadata and logs are preserved outside the build tree.
Boundary tests prove verification follows successful decoding, cleanup follows
both outcomes, oversize input is ignored and runner failures propagate.
Full local make check passed in 779 seconds, including unit, functional and
bootstrap checks. Linux integration sanitizer acceptance remains pending.
No product code or ordinary runtime path changes; only opt-in fuzz targets incur
sanitizer/campaign cost. Existing language, architecture and website claims remain
accurate. Ten minutes of fuzzing is not a security proof. E7 has no accepted
points until integration and its remaining checks pass.

E7 accepted, 29 November: PR #749 merged at `0d695a9`; the integrated
fuzz harness, runtime and tests match locally validated head `3a01ff9`.
Integration Check 46284623550 and Linux ASan/UBSan fuzz smoke 46284623608
passed. The Linux run also passed the boundary/runner tests and all 148 corpus
inputs; its evidence artifact was uploaded successfully. The recorded ten-minute
Apple silicon campaign and full local make check complete the remaining criteria.
No defect was found that requires a regression fixture. E7 earns 15 points.
E8 and E9 remain planned; umbrella invariant-testing issues remain open.

## E8 extraction inventory, recorded before editing

E8 is in progress. The compiler baseline is `9cb498b`; E7 changes no compiler source.

Required direction:
module_bodies -> intrinsic_contracts -> body_model -> existing signature/binding/parser types.
module_bodies -> body_model. No reverse imports.
Existing module_bodies type imports remain supported by explicit public re-exports.

Move/rename:
body_http_shape -> body_intrinsic_shape (caller supplies unchanged HTTP evidence label)
body_http_failure -> body_intrinsic_failure
body_checked_http_call -> body_checked_intrinsic_call
body_tcp_stream_context_type -> body_intrinsic_value_type
body_check_state_core_call -> same name, intrinsic_contracts owner
body_result, body_failure, body_call_arity_evidence, body_nat_text -> shared contract helpers

The generic checker receives body_require_value as an explicit PureFn callback;
it never imports the main body checker. State passes that callback through.
HTTP buffer, lifecycle, connection, writer and state-core callers use the generic
functions; TCP core callers use the generic value-type and arity helpers.
The main core dispatcher supplies the callback to State. All other uses of the
moved shared construction/arity helpers import their single implementation.

Body model declarations required to avoid a cycle:
BodyLocalIdentity, BodyLocal, BodyTarget, BodyNode, GuardConversionEvidence,
BoundBody, BodyContext, BodyResult, BodyCheckStatus, ReturnTypeEvidence,
CallArgumentEvidence, BindingTypeEvidence, AssignmentTypeEvidence,
TypeJoinEvidence, CollectionCallbackEvidence, OperatorTypeEvidence,
BodyTypeCheckEvidence, BoundFunctionBody, BodySolution.
Move declarations unchanged, exposing BodyResult between compiler modules.
State payload restrictions remain in module_bodies because they depend on
nominal traversal and anonymous-resource analysis, outside the call-contract slice.

Acceptance preparation:
Keep baseline compiler outside build. Compare bytecode and explanation/check
outputs for State valid/invalid fixtures, HTTP server callbacks and TCP wrappers.
Compare complete independent artifact corpus. Preserve effect/diagnostic labels.
Run focused existing contracts, fresh/cached build timings without competing
validation, refresh settled bootstrap, then final make check. Update compiler map.

E8 candidate: `body_model.panack` owns the shared records and
`intrinsic_contracts.panack` owns the nine inventoried helpers/State path.
Existing exported body names are re-exported; the value checker is passed as a
pure callable and invoked through `.call`. HTTP evidence labels remain unchanged.
The 14 direct contract assertions pass. Eight valid source programs produce
byte-identical artifacts and matching check/explanation text; eleven invalid
State programs retain their diagnostics. Explicit invalid HTTP port and TCP
Duration cases also retain identical diagnostic/explanation text. The independent
native artifact corpus passes with the candidate compiler.

The refreshed compiler reaches byte-identical stage 2/3 artifacts at SHA-256
`bcda33ca62420619bea4620013e4c48e33eadbc5ad52867bf0a7c09cd2d6f4dd`;
standard-library artifact SHA-256 remains
`dae3879804075aa6675ccbd510eb0499324888b86e1fb63abf525930ae28b409`.
Comparable Mac fresh builds were 13.97s before and 14.21s after; populated-cache
builds were 0.19s and 0.16s. These single observations show no material regression,
not a speedup claim or replacement performance budget. Final make check and
integration remain pending. No public language/API or website claim changes.

The relocation fixture's explicit source-copy list now includes both extracted
modules; its existing source and saved-bytecode assertions pass unchanged.
The coverage manifest keeps the moved code measured by adding the two paths,
without changing its assertion corpus or removing an existing path. The previous
103-file exclusion inventory was verified against its policy hash. A fresh
compiler plan preserves the exclusions of all 47 unchanged measured sources it
contains. Across the three changed files, 22 record and three enum declarations
remain excluded; imports increase from 25 to 37. No executable path was newly
excluded. The reviewed 105-file exclusion hash is
`cd56b6c369a97b380ea649fb05ef8796efc3210f18650daab420fff09ec15a4b`.
Full local collection passed report integrity across 78 sessions and 121
executions, including the existing 47-case stdlib batch. All 102 unchanged files
retain identical exclusions. This is dirty-tree local acceptance evidence, not a
published coverage report. Percentages remain informational and no coverage
redesign is included.

Final E8 local verification: canonical make check passed in 771 seconds.
The only later build-file change registers the already-passing new unit in both
compiler targets; the affected complete unit-compiler target passed, including
all 14 assertions. Product sources and seed are unchanged from the full run.
The complete coverage collection and documentation checks also pass.

E8 accepted, 29 November: PR #751 merged at `9bdf75a`; product sources,
tests and bootstrap exactly match validated head `58f26e9`. Integration Check
46288081312 and Linux fuzz smoke 46288081409 passed. Local full validation,
the corrected compiler-unit registration, artifact/diagnostic/explanation parity,
bootstrap and complete coverage integrity evidence are recorded above. E8 earns
20 points. No scoped defect or acceptance check remains open for E1–E8.

## E9 final acceptance and repository health

The scoped outcome is accepted with this documentation closeout. E1–E8 issue
checklists and merged evidence agree. E9 and parent GI#725 close on completion
of this PR's integration verification. All original weights remain unchanged:
E1 5, E2 5, E3 10, E4 10, E5 10, E6 20, E7 15, E8 20, E9 5.
Accepted contribution is 100/100. This is a finite programme, not a release.

Read-only verification on 29 November confirmed:

- Private vulnerability reporting remains enabled. Default branch is `main`.
- Main retains strict `test`, `Package (linux-x86_64)` and
  `Package (macos-arm64)` checks, with force pushes and deletion disabled.
  Next retains its existing integration-trial protection; no setting was changed.
- The latest nightly package run, 46259757361, and the two preceding nightly
  runs are successful. Main's pinned-action delivery PR #746 has accepted
  validation; next's E8 Check and fuzz runs are successful on `9bdf75a`.
- Before closeout, main/next history diverges by 8/605 commits. The difference
  includes existing release/integration history and agreed alpha.17 coverage and
  assurance work. It is not treated as 605 new product changes. No promotion,
  history rewrite or released-baseline reconciliation is part of this programme.
- Weekly grouped GitHub Actions updates still target main across workflow and
  composite directories. The only unrelated open PR is Dependabot #747.
  It awaits ordinary owner review; it is not an abandoned delivery PR.
- Branch `ci/main-pinned-action-dependencies` is a verified cleanup candidate:
  PR #746 is merged and the branch tree exactly equals main's
  `ce28fd5ce06915b3cc0ed4c297d43f5cd6356b5c` tree. It was not deleted.
  Historical and next-only branches were retained; automatic deletion remains
  disabled. No unrelated branch or unique work was removed.
- Roadmap, next-release summary and archive navigation are checked together.
  The current programme URL and all RM#165–RM#173 anchors are retained.

There is no unresolved scoped defect, incomplete acceptance or new website
follow-up. GI#106 and the broader coupling/inference/invariant-testing issues
retain their remaining scope; this programme does not close them. Sanitizer and
fuzzing evidence is bounded, coverage amounts remain informational, and no
exhaustive memory-safety or compiler-correctness claim is made.
