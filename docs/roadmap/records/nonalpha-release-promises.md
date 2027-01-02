# Proposed promises for the first non-alpha release

GI#265 / RM#126, 2 January 2027. **Owner direction recorded; detailed release promises remain provisional.** Baseline: core `d1fb89b5`, after
release-policy consistency correction #1070. This proposal reuses the
[readiness assessment](nonalpha-readiness-assessment.md) and existing acceptance;
no program, benchmark, installer or release was run.

## Owner direction: further alphas, then concurrent tracks

The owner expects a few more alpha releases, approximately two or three, to make
Panackelty a truly useful and solid language before its first non-alpha release.
This is a planning expectation, not a fixed countdown, release allocation or date.
Choose alpha work from practical gaps and evidence of usefulness, correctness and
usability. Do not make settling every future release promise the next prerequisite.

The intended future model has **concurrent LTS and experimental tracks**:

- **LTS:** a dependable baseline for real projects, maintained with conservative
  fixes and predictable compatibility while experimental development continues.
- **Experimental:** a place to try language and implementation changes before
  they become part of a future stable baseline, with breaking changes identified.

Users should be able to keep a working project on its chosen toolchain while
trying the experimental track separately. Side-by-side installation, project
pinning and upgrade behaviour need a later design against the existing tools;
this document does not claim that track-aware selection is already implemented.

The stable 0.x recommendation and 90-day previous-line support window from the
initial proposal were not accepted and are no longer the assumed direction.
Keep version numbering, LTS lifetime, backport eligibility, overlapping LTS lines,
experimental cadence, promotion criteria and channel command syntax undecided.
Concurrent tracks do not require creating maintenance branches or changing the
installer now. No current alpha is designated LTS by this decision.

## Questions retained for later decisions

The owner has agreed the direction above, not the detailed P1–P6 promises below.
Keep these as preparation for a later decision as the next alphas supply evidence.
There is no request to accept the whole release contract now.

| Area | Direction or evidence retained | Still to settle |
| --- | --- | --- |
| P1: compatibility | Dependable LTS alongside explicitly experimental evolution | Version numbering, compatibility boundaries, deprecation and migration rules |
| P2: platforms | Use actual installation and candidate evidence | The advertised OS/version/architecture matrix for each track |
| P3: support | Maintain LTS while experimental development continues | Support lifetime, fix/backport policy, overlap and end-of-support rules |
| P4: supported scope | Practical applications expose gaps; retain completed engineering evidence | Final public surface and bounded maintainability acceptance |
| P5: performance | Retain accepted worker results and honest parser/startup/development-feedback evidence | Any additional fixes and explicit non-alpha limitation acceptance; GI#106 remains open |
| P6: final acceptance | Retain the independent maintenance journey as a possible acceptance approach | Candidate, exact acceptance scope and experimental-to-LTS promotion criteria |

The remaining sections preserve useful compatibility questions, performance
evidence and an acceptance sketch from the initial proposal. They are provisional
options, not adopted policy or prerequisites for the next alpha. No new inference,
formatter, test framework, debugger, platform or multicore implementation is
selected here. Public workers provide concurrency, not CPU parallelism across
cores inside one VM.

## P1: provisional compatibility sketch

A minor line means releases with the same major and minor numbers. A patch update
within that line should continue to accept supported source and preserve its
documented observable behaviour after the documented toolchain/lock update.
This includes exact numeric semantics, public types/functions, effect/ownership
rules, configured limits, exit-status meanings and documented machine-readable
output schemas. Unspecified scheduling order, internal layout and wording of
ordinary English diagnostics are not frozen.

- Patch releases fix defects without intentional feature removals or source/API
  breaks. Tightening acceptance of invalid programs can be a correctness fix;
  explain the affected cases and migration rather than disguising it as no change.
- An exceptional security or data-integrity fix may need an incompatible change.
  Require a documented reason, affected-use analysis, focused regression evidence
  and explicit release-owner approval. Give a safe migration path where possible;
  do not promise to preserve unsafe behaviour.
- A breaking minor release needs an enumerated migration guide and changed-example
  evidence. Announce planned removals in at least one prior released minor line
  where practicable; the exception must be explained. This is a documentation
  commitment, not a requirement to build a new compiler-warning system.
- Keep compiler, VM, standard library and package metadata matched. Exact manifest
  pins remain exact: source compatibility does not mean an old lockfile or saved
  binary can be run unchanged by a newer toolchain. Document relocking/rebuilding;
  retained toolchains provide the existing route for older artifacts.
- Promise saved-bytecode interoperability only within the identified toolchain
  release. Matching bytecode format numbers alone do not establish compatibility.
  No native ABI, compiler-internal AST/IR or cross-version source-map format is
  made public by this proposal.

CLI syntax, documented output schemas and the diagnostic-location forms consumed
by the supported editor require compatibility checks. Human-readable explanation
text may improve; the editor must still locate the right file and position.
Independently versioned applications and the VS Code/browser packages keep their
own version and runtime requirements. The six applications are maintained examples
and acceptance cases, not a promise that every sample file is a permanent API.

## P2–P3: platforms and support

The initial proposal considered a specific release matrix: Ubuntu 22.04
and 24.04 on x86-64, plus macOS 15 on Apple silicon. These correspond to retained
installation/CI evidence, not an agreed future support matrix. Revisit the matrix
when a candidate and track commitments are selected.
Other OS versions can be added before release if the same focused checks pass
and the support table is updated. Until then, other POSIX environments are best
effort. Do not infer Windows, Intel Mac or Linux ARM64 support from source portability.

This proposed non-alpha matrix is not a retroactive reduction of alpha.20's
published claims. Its existing policy remains unchanged until a new contract is
accepted and published. Browser support stays separately documented and verified;
a native file/process/server promise does not extend to the browser playground.

LTS maintenance would continue alongside experimental development. The duration,
which fixes qualify, whether successive LTS lines overlap and what backport
validation requires remain open. The earlier 90-day window is not a commitment.
A later support design should name maintained lines and end dates, distinguish
retained downloads from supported releases, and explain migration between tracks.

Existing vulnerability reporting remains in place. This proposal creates no new
response-time, availability or commercial support guarantee, and does not alter
the published security policy. Final support promises should reflect maintenance
capacity as well as the needs of people using the language in real projects.

## P4: supported scope and maintainability

Before candidate acceptance, record the public surface by linking the selected
language specification, stdlib/package references, CLI help/diagnostic contracts
and project/tooling guides. Explicitly label any experimental surface; a file being
importable does not make it a supported public interface. The existing supported
HTML/CSS boundaries, crawler policies, in-memory queue limits and worker ownership
rules remain visible. No undocumented broader conformance claim is introduced.

Use the already accepted practical coverage: exact data processing, files,
subprocesses, HTTP, parsing/crawling and scoped workers. Require a discoverable
route to create, edit, check, test, inspect failures, package and maintain one
multi-file project. Existing assertions and developer-task commands count; no new
`panack test` command is required merely to standardise a spelling.

For GI#132, propose crediting completed engineering assurance and reviewing only
changes since its accepted baseline that affect the selected critical workflows.
Retain existing implementation reviews; identify any unreviewed responsibility,
obsolete transition path or concrete maintenance defect that could obstruct safe
fixes. Repair such a bounded finding before acceptance. Defer general aesthetic
refactoring and unselected component surveys. The owner must approve this finite
disposition of the original tidying requirement; this draft does not waive it.

## P5: performance limits and their evidence

| Area | Retained observation/acceptance | Proposed release treatment |
| --- | --- | --- |
| Workers | [Accepted PW scope](public-worker-pw6-acceptance.md): fixed sixteen-file W1 added-time budget is the larger of 25 ms or 20%; delayed W4 is below half serial/W1 elapsed time | Retain these workload-specific results. Do not turn them into universal throughput, memory, tail-latency or multicore guarantees |
| HTML extraction | [Accepted first version](html-functional-completion.md): about 1.55 seconds for its fixed 1,024-card extraction. The earlier comparison was about 45.8× Beautiful Soup/lxml; that external comparison was not refreshed by the later run | Explicitly propose accepting this limitation for the initial supported bounded extraction use cases. Performance parity remains unmet, not waived by implication. If the owner rejects it, select one workload/target before another optimisation batch |
| Managed invocation | [Historical measurements](../../internals/MANAGED_LAUNCH_PERFORMANCE.md): tiny invocation medians around 0.41–0.49 seconds and asset-rich observations around 0.52–0.91 seconds in different runs | Explicitly propose carrying the known cost for ordinary tools/services. These are not current guarantees or upper bounds. A repeated-short-command requirement would reopen this decision |
| Compilation, checking and maintenance | Existing compiler/cache and validation evidence is distributed across accepted deliveries; [GI#106's earlier milestone](../../history/performance/VALIDATION_SPEED_ACCEPTANCE.md) is not acceptance of all current feedback costs | In the final journey, report first compile, unchanged repeat, one-file edit/check, focused test and named invocation separately, with revision/host/cache state. Present a compact table for owner acceptance; fill only missing or invalidated evidence |

No benchmark is run by this proposal. Do not combine incomparable hosts or cold/
warm samples into a new claim. If candidate inputs affecting a retained result
change, repeat the corresponding bounded workload under comparable conditions,
including correctness checks. Report meaningful slower results and observed
variation; a timed-out or incomplete run is not a performance sample.

The old 120-second full-validation and 15-second focused-check figures are not
newly reinstated, and no replacement threshold is invented here. There must be
an explicit decision on any remaining unacceptable feedback cost before release;
passing functional tests is not that decision. GI#106 stays open unless the owner
separately accepts its scope. Agreement to P5b/P5c would accept only the described
limitations, not an unlimited future regression or an end to performance work.

## P6: finite final acceptance

Use the existing developer tool with the ledger project and worker-batch inputs.
It exercises a real multi-file project, exact data, subprocesses, worker lifetime,
error handling and application distribution without adding a new demonstration.

1. Select the candidate commit/toolchain and immutable source workspace; align
   manifests/locks and verify actual archive contents. Preserve original producer
   identities and hashes when reusing accepted artifacts.
2. From a clean user environment, follow public installation instructions and
   verify fresh-shell command discovery. Obtain the workspace from the documented
   download. The participant must not need private project instructions.
3. Check/compile/run the ledger task sequence and worker build; compare expected
   reports. Make one specified maintenance change, add or adapt a regression test,
   observe its failure first and then its success after the correction.
4. Inspect a deliberate compiler error and runtime error through documented CLI
   or VS Code paths. Check source locations and usable recovery instructions.
5. Package and install the maintained command into a separate recipient environment;
   move the author source away, invoke it with recipient inputs, and exercise the
   relevant update/rollback or repair path. Failures must preserve working state
   according to the existing contract.
6. Record active work, waiting, compilation/check/test/invocation times and any
   undocumented knowledge required. Classify findings as required correction,
   disclosed accepted limitation or deferred improvement. Do not hide assistance.

An authorised independent participant performs that full public-doc journey on
one agreed primary platform. It can be an independent agent if the owner expressly
authorises that work, or a human; the implementing agent's own replay is useful
but does not fulfil the independence requirement. This proposal starts no agent
or VM and requests no installation.

Separately, automate the existing focused exact-artifact installation, relocation
and affected source/saved checks on every advertised OS/architecture target.
Retain controlled local HTTP/crawl/service fixtures and worker lifecycle evidence
rather than repeat the complete functional corpus in the independent walkthrough.
No live-site crawl or new production soak is required by this proposed scope.

Finish with one acceptance pack: public-interface and platform lists, artifact
identities, retained versus refreshed evidence, independent journey results,
performance dispositions, support/migration text and the remaining defect list.
No unresolved defect that breaks an agreed workflow or correctness/security
boundary may be silently deferred. Missing evidence stays missing. The owner
accepts the candidate explicitly, then publication requires separate approval.

## Next steps and boundaries

Continue alpha development around concrete practical gaps. Retain existing
acceptance and record new evidence as the language becomes more useful and solid.
Select each alpha's scope separately; do not assign work to numbered future
releases or start candidate preparation merely because this proposal exists.

Revisit P1–P6 and the track details when there is enough evidence to make useful
commitments. The [existing handover](idiomatic-release-handover.md) remains
available for a selected release; it does not require that release to be non-alpha.
The examples programme's release-dependent work remains parked pending selection.

Published alpha policy, security policy, platform claims and installer defaults
remain unchanged. This update uses documentation checks only; no full verification,
track implementation, release candidate or publication is authorised.
