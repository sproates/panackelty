# First non-alpha readiness assessment

GI#265 / RM#126, 2 January 2027. Assessed core `b9022c76` and retained delivery,
release and acceptance records. GitHub issue states and the latest nightly
failure record were read; no compiler, application, benchmark or verification
suite was run. This is a bounded evidence assessment, not independent execution
of a release candidate or a new engineering programme.

## Owner decisions proposed, 2 January 2027

The [release-promises proposal](nonalpha-release-promises.md) presents P1–P6
together: compatibility, tested platforms, maintenance/support, supported scope,
separate performance dispositions and a finite independent acceptance journey.
The owner subsequently clarified the direction: a few more alpha releases
(approximately two or three, not a fixed countdown), then concurrent LTS and
experimental tracks. Detailed promises remain undecided; stable 0.x and the
90-day support window are no longer assumed. Continue practical gap-driven alpha
work rather than require all release-policy decisions now. No version, non-alpha
performance acceptance or execution/publication is authorised.

## F1 delivery follow-up, 2 January 2027

The release policy now identifies the installer-promoted published baseline and
links its acceptance record, while keeping independently versioned browser/editor
coordinates in that record. It documents the existing fresh/reused/focused
validation routes, separate native package modes and bounded historical profile.
No release mechanism or non-alpha support promise changes.

The offline policy check runs through both local and hosted documentation checks.
It compares the installer default with the policy and acceptance-record identity,
and compares documented mode/profile tables with the release workflow. Fifteen
mutation/control cases include stale coordinates, changed/missing declarations,
valid future promotion and independent development-version changes. Existing Ruby
workflow-check infrastructure runs those controls; CI routes the checker itself
as workflow tooling, without requiring product verification.

F1 implementation is complete subject to this change's focused checks and merge.
The assessment below records the original findings and recommendation; F2/F3 and
the owner decision table remain open. No further implementation or publication
is selected by this follow-up.

## Finding

Panackelty now has substantial evidence for practical use: namespaces and reusable
packages, HTTP, exact data processing, public workers/channels, six applications,
installation and application management, editor/compiler/runtime diagnostics,
and a coherent examples curriculum. Several October milestone statements are
obsolete. Crediting those deliveries does not automatically establish a non-alpha
support contract or make every later feature a prerequisite.

No new compiler or runtime defect was established by this assessment. One current
documentation defect is confirmed: the release policy describes alpha.19 as latest
and presents a full-build-only release path, contradicting the published alpha.20
record and the implemented evidence-reuse paths. Other remaining items are scope
and acceptance decisions, selected-candidate preparation, or unknowns requiring
a bounded check. Do not relabel those as discovered implementation failures.

**Recommendation:** complete the policy-consistency correction first, then obtain
the finite owner decisions below and prepare only the acceptance they require.
The examples programme remains parked. No version, date, publication or new
language feature is selected here. “Non-alpha” does not automatically mean 1.0;
the owner must choose the release designation and associated promises.

## Milestone evidence reconciliation

“Accepted” below credits the recorded contributing scope, not automatic acceptance
of the entire first non-alpha milestone. Links are the evidence entry points;
historical versions, platforms and limitations remain attached to their results.

| Original area | Evidence and current disposition | What remains for GI#265 |
| --- | --- | --- |
| Compiler understanding | GI#180 is closed. [Alpha.15 acceptance](../../history/alpha15/COMPILER_UNDERSTANDING_ACCEPTANCE.md) covers checker explanations and instruction attribution. The old paused/undefined description is stale | Retain that accepted scope. Runtime tracing, counterfactual compilation and new inference are separate proposals, not missing parts of this acceptance |
| Namespaces, packages and HTTP | [Package final acceptance](../../design/PACKAGE_FINAL_ACCEPTANCE.md), [HTTP streaming](../../design/HTTP_STREAMING_ACCEPTANCE.md), [install/create/run](../../internals/INSTALL_RUN_ACCEPTANCE.md) and later releases establish implemented workflows. GI#233 remains open with stale alpha.13 wording | Reconcile the umbrella against delivered children before closing it; its open state is not evidence that these capabilities are absent. Preserve package transaction/Git limitations and candidate-specific checks |
| Practical library coverage | [67 learning units and six applications](idiomatic-coverage-current.md), [examples handover](idiomatic-release-handover.md), public JSON/numeric/Map facilities and [accepted workers](public-worker-pw6-acceptance.md) supply concrete use cases | Agree this practical native-tools scope, or name a specific missing supported use case. Broad “expanded stdlib” is not a finite release criterion |
| Developer tooling | VS Code 0.3.0 editing/check/run acceptance is recorded in [alpha.20](../../releases/ALPHA20_RELEASE_ACCEPTANCE.md) and the [editor record](../../../editors/vscode/RELEASE.md). GI#136 is closed; [source-aware errors](../../guides/RUNTIME_ERRORS.md) are available through an explicit option. Project/application commands and developer tools are delivered | Confirm supported edit/build/test/debug workflows. Opt-in runtime diagnostics are documented, not an established defect. No formatter, debugger, LSP or new test framework is automatically required |
| Maintainability | [Engineering assurance](engineering-assurance-programme.md) credits nine accepted stages, including depth fixes, bounded fuzzing and shared-contract extraction. Later code changes retain their own focused evidence | GI#132 still has no selected remaining hotspot. Decide what targeted review satisfies the original tidying requirement; do not claim that every component has been reviewed or require a general rewrite |
| Documentation | Examples guides, API references, installed workflows and the accepted unpublished website preview have retained evidence | Fix current release-policy contradictions; align final versions and links. The website is prepared, not published |
| Independent website | GI#178 is closed with production-verified separation; [alpha.20 delivery](../../releases/ALPHA20_RELEASE_ACCEPTANCE.md) demonstrates independent website promotion | Credit the original separation requirement. Future publication still needs approval; no new extraction work is required |
| Performance | [Worker scope](public-worker-pw6-acceptance.md) explicitly accepted; [HTML first version](html-functional-completion.md) and [managed launch](../../internals/MANAGED_LAUNCH_PERFORMANCE.md) have recorded limitations; compilation and validation improvements have their own records | The non-alpha workload envelope and acceptable costs are unagreed. Accepted alpha limitations remain credited but do not silently become non-alpha acceptance |
| Development feedback | GI#106's [alpha.15 milestone](../../history/performance/VALIDATION_SPEED_ACCEPTANCE.md) was accepted; later reuse/focused-validation improvements are delivered. GI#106 and GI#133 remain open | Decide whether existing feedback costs are acceptable for the selected workflow. End-to-end active/waiting/administrative cost is not established by compiler timings or this assessment |
| Installation and release | [Alpha.20 exact-artifact delivery](../../releases/ALPHA20_RELEASE_ACCEPTANCE.md), retained clean-Mac earlier-release evidence and [current packaging correction](idiomatic-distribution-readiness.md) provide substantial support | Select platforms, compatibility/support promises and a candidate. Independently verify the required clean-install/multi-file public-doc journey on that candidate, crediting unchanged steps |

Existing assertions, fuzzing and sanitizers are correctness evidence, not a proof
that arbitrary programs are defect-free. This assessment makes no new security,
production-soak, universal performance or platform-coverage claim.

## Confirmed correction and release-dependent work

### F1: correct release-policy drift and prevent recurrence

`docs/releases/RELEASE_POLICY.md` currently says alpha.19 is latest, the website
selects alpha.19 and the browser remains alpha.17. In contrast,
[alpha.20 acceptance](../../releases/ALPHA20_RELEASE_ACCEPTANCE.md) records native
alpha.20, browser 0.6.0, VS Code 0.3.0 and completed website promotion. The same
policy describes complete validation and independent native builds for every
release. `.github/workflows/release.yml` supports validated `fresh`, `reused`
and `focused` routes; alpha.20 actually reused accepted native artifacts.

This is a confirmed current documentation defect and a required correction.
Update the policy to reflect implemented routes and current published facts,
without removing checks or inventing non-alpha compatibility guarantees. Add a
small consistency check through the existing documentation/release-contract
infrastructure so a published-version promotion cannot leave these claims stale.
Use published installer/release coordinates, not development `VERSION` alone,
as the comparison source. Historical acceptance records must remain historical.

Acceptance: current policy agrees with released coordinates and implemented
validation modes; deliberate stale-version/mode fixtures fail the check; genuine
new development versions do not cause false failures; no network, native build,
release dispatch or publication is needed. Do not implement this correction as
part of the present assessment.

### F2: prepare a coherent candidate after version/scope selection

Current development manifests still spell alpha.20 while public workers and other
later APIs require newer compiler/library/runtime inputs. Exact equality is the
package-tool contract. The [examples handover](idiomatic-release-handover.md)
already defines pin/lock alignment, inventory/provenance checks and recipient
replay. This is known release preparation, not a newly discovered type-system
or package-validation defect.

`scripts/candidate_packages.sh` intentionally pins alpha.20 and an accepted tree.
It must not be reused for a later candidate by bypassing its allowlist. Select or
adapt a release-evidence route for the new scope. Existing release machinery is
not absent; its historical scoped route simply is not evidence for arbitrary
new product changes. Reuse accepted artifact bytes where applicable.

Acceptance: a selected source commit, matching toolchain/manifests/locks, actual
candidate artifacts, supported-platform results and traceable retained evidence.
This work waits for release selection and does not authorise publication.

### F3: close the clean-user acceptance gap on the selected candidate

The milestone explicitly calls for independently verified clean installation and
a useful multi-file application through public instructions. B5's installed-user
replay ran on an already configured Mac and covered earlier ledger/dev-tools
versions; assisted owner walkthroughs were not clean-machine execution. Earlier
installer/clean-Mac results are valuable but do not by themselves establish the
complete post-worker candidate journey.

Select one existing application and an actual maintenance change. Cover fresh
command discovery, project/dependency setup, build/test, an understandable
compiler/runtime failure, named invocation and an affected update/recovery path.
Reuse independently evidenced unchanged steps and keep this to one defined
journey per agreed platform scope. Do not start another six-application review or
recruit a reviewer without authorisation. Record the independent participant and
actual environment; if unavailable, leave that acceptance pending.

## Decisions needed before claiming non-alpha readiness

These are proposed bounded choices for the owner, not requirements silently added
by this assessment. They can be settled together rather than in repeated rounds.

| Decision | Proposed starting position | Evidence or action needed |
| --- | --- | --- |
| Release meaning and stability | Native practical tools and services using the delivered APIs; choose beta/other non-alpha designation explicitly. Preserve a clear compiler/VM/library pairing | Agree source/library/CLI compatibility, deprecation/migration rules, bytecode expectations and whether any surfaces remain experimental. Do not assume 1.0 guarantees |
| Platforms and support | Start from evidenced Ubuntu x86-64 and Apple-silicon macOS routes; name exact supported OS baselines. Treat browser capabilities separately | Confirm OS/architecture scope, support lifetime, security-fix policy and known unsupported cases. Windows, Linux ARM64 and Homebrew are not automatically required |
| Library and tooling completeness | Use the accepted examples and project/editor workflows as the initial coverage envelope. Existing `stdlib/testing` and task tools count; absence of a `panack test` command alone is not a defect | Name any required workflow that those facilities cannot support. GI#170 inference expansion and GI#142 service contract testing remain unselected unless a concrete blocker emerges |
| Performance | Retain accepted worker scope. Consider bounded crawler workloads and long-lived tools with explicit limitations, rather than promising competitive parser speed or negligible launch overhead | Decide whether known parser/short-command costs fit the supported uses. If not, select one fixed workload and an agreed target before optimisation. Review compilation/memory/developer-feedback evidence for that envelope, filling only missing or invalidated measurements |
| Maintainability | Credit completed assurance and choose a concrete remaining hotspot only where evidence justifies it | Explicitly dispose of GI#132's broad tidying requirement; do not waive it or declare a codebase-wide audit complete |

The older 120-second full-check and 15-second focused-check figures in historical
issue text are not current automatic acceptance thresholds. Wider GI#106
acceptance remains the owner's decision. No new numeric budget is adopted here.
HTML's accepted first version still misses its Beautiful Soup comparison target;
that acceptance does not imply speed parity or complete HTML/CSS conformance.
Managed-launch figures are historical whole-invocation measurements, not a
fresh benchmark of current `next`. Missing current evidence is unknown, not zero
cost and not proof of regression.

## Nightly evidence, without reopening resolved investigations

The latest observed scheduled failure is
[run 53284248788](https://github.com/sproates/panackelty/actions/runs/53284248788).
Its workflow SHA `a5f4f6f` is not its tested product SHA `8cd2f8eb`.
The [recorded diagnosis](nightly-worker-contract-drift.md) identifies six stale
worker/v11, CLI and inventory contracts. PR #1054 merged at `58832b03`; focused
[Linux/macOS run 53290252157](https://github.com/sproates/panackelty/actions/runs/53290252157)
passed at `b4c468658245d13951a6d0c57f037d440158ee8a` and exercised all reported
failure categories. The current assessment baseline contains that correction.

Retain that failure and correction together. Do not claim a subsequent complete
nightly passed, infer a new current product defect from the old run, or wait for
another scheduled run to rediscover the same causes. Selected-candidate evidence
must still account for later changes; a focused correction is not whole-system
acceptance. No nightly was launched during this assessment.

## Recommended first implementation batch

**F1: release-policy consistency and a narrow drift check**, small, approximately
one core PR. It is the only newly confirmed present defect in this bounded
assessment and can be corrected without a version or publication decision.
Scope the change to the policy's current facts/validation-route explanation and
an existing focused documentation/release-contract check, with negative fixtures.
Do not change release dispatch, signing, installer defaults or language semantics.

This outranks a new inference project because no inference blocker has been
established; it outranks another performance campaign because the supported
workloads and acceptance decisions remain unagreed. It is smaller than candidate
preparation, which depends on the owner choosing the release contract.

After F1, settle the decision table and select F2/F3 against that scope. If the
owner needs more practical evidence before deciding, the strongest alternative
is a bounded GI#133 maintenance-workflow replay using one existing application;
its assessment is small–medium, roughly one record/fix PR, with any discovered
implementation separately bounded. Reuse B5 rather than repeat its completed
journeys. A newly reproduced correctness defect would take precedence over this
ordering.

The outcome sought is a truthful release contract and one finite acceptance plan,
not an indefinitely expanding feature list. GI#265 remains open. This assessment
neither accepts non-alpha readiness nor starts F1, F2, F3 or publication.
