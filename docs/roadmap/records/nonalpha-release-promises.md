# Proposed promises for the first non-alpha release

GI#265 / RM#126, 2 January 2027. **Proposal for owner review. None of the decisions
below is accepted by this document or its merge.** Baseline: core `d1fb89b5`, after
release-policy consistency correction #1070. This proposal reuses the
[readiness assessment](nonalpha-readiness-assessment.md) and existing acceptance;
no program, benchmark, installer or release was run.

## Recommended direction

Aim for a **stable 0.x release** of the delivered native language and tools, with
explicit promises inside one minor release line. Select its exact version only
after agreeing the contract. This would be a supported language for practical
command-line tools, automation, data processing and bounded HTTP services. It
would not promise universal suitability, zero defects, parser speed parity or
long-term bytecode compatibility.

A beta is a valid alternative if we still need to change the supported language
or library contract freely. A 1.0 release would be a larger commitment to stability
across future feature releases. I recommend stable 0.x because the practical
capability is demonstrated, while leaving room for deliberate evolution between
minor lines. The version label alone supplies none of these guarantees: the
compatibility rules below are the proposed contract.

The accepted examples and public APIs define the initial use cases. More inference,
a formatter, a new test framework, an interactive debugger, Windows, Homebrew and
multicore VM execution are not added as prerequisites. A concrete blocker in an
agreed use case can still require a fix. Public workers provide scoped concurrent
execution; they do not promise CPU parallelism across cores inside one VM.

## Decisions to review together

Every row is **proposed, awaiting owner decision**. Rows P1–P6 can be accepted or
amended together; P5 has distinct performance choices so it cannot become an
accidental blanket acceptance. Approval of this proposal would select scope and
promises, not accept an unbuilt candidate or authorise publication.

| Decision | Recommendation | Main alternative / consequence |
| --- | --- | --- |
| P1: release meaning and compatibility | Stable 0.x; preserve documented source/library/CLI behaviour within each minor line, with compatible patch releases and documented migrations between breaking minor releases | Beta if interface changes are still expected without these commitments; 1.0 if broader compatibility is intended now |
| P2: platforms | Initially claim Ubuntu 22.04 and 24.04 x86-64 and Apple-silicon macOS 15. Add another OS version only with recorded candidate evidence | Broader “or newer” support requires a clearly stated compatibility/testing policy; Windows/Linux ARM64 remain separate work |
| P3: support | Maintain the latest stable minor line; give the previous stable minor line 90 days of critical security/data-integrity fixes after its successor ships. Community support, no response-time SLA | Latest-line-only support costs less, but users must migrate immediately for fixes; a longer support window adds maintenance work |
| P4: supported interfaces and scope | Published language/library/CLI contracts, documented bundled package APIs and project/editor workflows; maintainability review focused on changed critical paths | Broader promised tools or a whole-codebase tidying gate need named gaps and bounded acceptance, not an open-ended quality label |
| P5a: worker performance | Retain the explicitly accepted worker workload scope and budgets; refresh only invalidated evidence | Reopen only for a changed supported workload, invalidated evidence or demonstrated regression |
| P5b: parser performance | Carry the recorded first-version parser cost as an explicit limitation for bounded extraction; do not claim Beautiful Soup performance parity | Make a fixed parser workload and target a release blocker, with a separately bounded optimisation batch |
| P5c: startup and development feedback | Permit documented managed-launch cost for ordinary tools/services, subject to the maintenance journey remaining usable. Do not promise cheap repeated process invocation. Review compile/test feedback separately | Treat short-command latency as a required use case and agree a measured target before implementation. GI#106 is not closed by this proposal |
| P6: final acceptance | One independent clean-user developer-tool/ledger maintenance journey, plus focused exact-artifact platform checks and retained service/library evidence | Broader independent journeys add cost; select them only for gaps the existing evidence cannot answer |

## P1: compatibility people can rely on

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

The recommended initial release matrix is deliberately specific: Ubuntu 22.04
and 24.04 on x86-64, plus macOS 15 on Apple silicon. These correspond to retained
installation/CI evidence; they still need the selected candidate's acceptance.
Other OS versions can be added before release if the same focused checks pass
and the support table is updated. Until then, other POSIX environments are best
effort. Do not infer Windows, Intel Mac or Linux ARM64 support from source portability.

This proposed non-alpha matrix is not a retroactive reduction of alpha.20's
published claims. Its existing policy remains unchanged until a new contract is
accepted and published. Browser support stays separately documented and verified;
a native file/process/server promise does not extend to the browser playground.

Normal bug fixes go to the latest patch of the latest stable minor line. Under
the recommended transition window, the immediately previous stable minor line
receives fixes for critical security defects and defects that can corrupt user
data for 90 days after its successor's publication. Older lines receive no promised
backports. Publish the end date; retain old immutable downloads without describing
them as maintained. There is no prior stable line when the first one ships.

This is a real maintainer obligation, not just reassuring wording. Adopting it
requires a supported-lines table and a way to build/test a critical backport;
it does not require running multiple maintenance branches now. If that obligation
is disproportionate, explicitly choose latest-line-only support instead.

Use the existing private vulnerability-reporting channel and coordinated fixes.
Offer community bug reports and migration guidance, with no guaranteed response
time, availability or commercial support contract. Applications remain responsible
for deployment-specific testing, backups and operating limits. The project should
stand behind its stated correctness contracts without claiming absence of defects.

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

## Effect of a decision

After owner review, record P1–P6 as accepted, amended or deferred in GI#265 and
this document. Implement only necessary contract/support documentation and any
agreed fixes, then prepare candidate acceptance using the
[existing handover](idiomatic-release-handover.md). Further alpha releases remain
possible; agreeing the target does not select a version or force immediate release.

For now, the published alpha policy, security policy, platform claims and installer
defaults are unchanged. This proposal's validation is documentation/link and
whitespace checks only. No full verification or publication is authorised.
