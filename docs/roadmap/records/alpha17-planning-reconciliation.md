# Reconcile the alpha.17 planning PRs

20 December 2026, against integrated `next` at `a98eec608be87c1d67bc7e11e90f77813ce51571`.
The owner requested reconciliation of the older scope and design PRs. This batch
preserves their unique decisions and evidence without merging old status over
completed implementation. The [release-readiness checklist](../../releases/ALPHA17_RELEASE_READINESS.md)
remains the current completion list.

## PR disposition

| PR and preserved head | Material retained | Disposition on validated integration |
| --- | --- | --- |
| [#787](https://github.com/sproates/panackelty/pull/787), `8fcc3c8f14e8e8ce53d3b5ff59df6faab10aa2d2` | Owner's 4/18/19 December scope, application-distribution correction, deferred assessments and full-programme website timing | Superseded by the reconciled scope record and current completion records; close without merging its stale main-targeting snapshot |
| [#788](https://github.com/sproates/panackelty/pull/788), `0a3d50bb6d332705ed01d0ba7e6335263c1bd757` | Full reviewed installer/application design, including PATH, macOS package, ownership, recovery and acceptance rationale | Preserve the design with a historical notice; close the superseded development proposal |
| [#790](https://github.com/sproates/panackelty/pull/790), `7daba5eef0f976699e53cdc9c4b6c23929de0c11` | Seven original HTML/crawl design, profile, corpus and representation records | Preserve all seven with historical notices and current-contract links; close the superseded main-targeting draft |

Closure follows this batch's merge. The original PRs, commits and branches remain
available; no branch is deleted and no old main-targeting PR is merged. This is
reconciliation of existing owner decisions, not new strategic scope or release
approval. Normal release promotion will carry the reconciled records to `main`.
GI#789 remains open for its recorded release/documentation acceptance. This
bookkeeping task has no separate issue.

## Preserved documents and subsequent decisions

The eight documents below retain their original bodies, with only a delimited
notice inserted after the first heading. Historical commands, probe results,
counts and review statements describe their original revisions. They are not
new executable examples, fresh test evidence or current support promises.

| Preserved record | How to read it now |
| --- | --- |
| [Install/create/run design](../../design/INSTALL_CREATE_RUN.md) | Its independent-publisher and single-`panack` model is delivered through PR #931. Use [applications](../../guides/APPLICATIONS.md), [toolchains](../../guides/TOOLCHAIN.md) and the [complete journey](../../guides/SHARE_A_TOOL.md) for commands. The old gap list and 4–6 batch estimate are historical. |
| [Original HTML/crawl design](html-toolkit-and-crawler-design.md) | Preserves motivation, parser/crawler separation, two-handler reasoning, typed-route experiments and comparative goals. Current [HTML](../../reference/html.md), [crawl](../../reference/crawl.md), [policy](../../reference/crawl-policy.md) and [reports](../../reference/crawl-report.md) define the shipped-development surface. |
| [Implementation readiness](html-crawl-implementation-readiness.md) | Preserves the component and admission/delivery design. Its six-stage plan and unfinished-work statements are superseded by [first-version acceptance](html-functional-completion.md#first-version-acceptance). |
| [Parser profile](html-parser-profile.md) | Preserves the pinned standard and strict/permissive design rationale. Proposed signatures, scripting policy and query forms are not current contracts; use [HTML options and methods](../../reference/html.md) and [supported conformance](html-supported-conformance.md). |
| [Corpus inventory](html-parser-corpus-inventory.md) | Preserves the original 76-file accounting, hashes and unresolved classifications at that checkpoint. Later [tree audit](html-tree-conformance.md), [wider conformance](html-wider-conformance.md) and supported-conformance record own accepted coverage; old open counts are not new backlog. |
| [Representation probe](html-representation-probe.md) | Preserves reproducible source/saved-v10 observations against its stated revision. No re-execution or new memory/scaling claim is made. |
| [Representation choice](html-representation-choice.md) | Preserves public-data/closure/private-representation trade-offs. The later [opaque record implementation](opaque-record-implementation.md) and [public HTML handles](html-public-handles.md) settle the previously open choice. |
| [Owned-worker design](owned-worker-execution-design.md) | Preserves supervision, bounded transport and cancellation rationale. The accepted native-owned cooperative model is described in the [concurrency guide](../../guides/CONCURRENCY.md); it does not expose general task/queue construction or promise multicore execution. |

The HTML public API uses `select`/`select_first` and `identifier`, rather than
reviving an independent `find` family or proposed escape names. Route handlers
can retain validated immutable captures under the delivered contract. Existing
records on [route captures](crawl-route-captures.md), [rolling scheduling](crawl-rolling-scheduling.md),
[retries](crawl-retry-handling.md) and [scope](crawl-scope-policy.md) supersede early
proposals where their details differ. Functional acceptance retains the unmet
Beautiful Soup speed target; archival design ambition is not a performance claim.

The installer design preceded explicit toolchain install/update/recovery commands
and subsequent migration/retirement decisions. The [toolchain design](../../design/TOOLCHAIN_INSTALL_UPGRADES.md)
and delivered guides take precedence for that evolution. Signed/notarised package
publication and clean-Mac acceptance remain open; copying the design does not
complete them. No installer or application behaviour changes here.

## Other changed material in the original PRs

- Scope and release summaries: the [scope record](next-release--agreed-scope-2026-10-06.md#alpha17-purpose-and-scope-18-december-2026)
  now retains the agreed inclusion/deferral boundaries, with current progress.
  ROADMAP and NEXT_RELEASE_STATUS point to completed demonstrations and guides.
  Obsolete percentages, initial implementation estimates and pending-language-work
  statements are not reinstated as current status.
- Installation scope and website handover: retain the one-command, independent
  publisher and graphical-installer decisions. RM#120 / GI#255 remains part of
  RM#163, not a second implementation programme. Existing release gates remain.
- Decimal/ergonomics allocation: existing implementation records already allocate
  accepted work to alpha.17. The decimal contract's remaining unallocated wording
  is corrected. The older language design files absent from `next` remain available
  in published history; their PR #787 edits only repeated this allocation, so no
  duplicate design copies are introduced.
- Navigation: add links to the preserved installer and HTML/crawl history.
  Reconcile the stable identifier reservation through RM#191 without renumbering
  delivered work or restoring old progress claims.

## Validation and publication boundary

Verify each preserved body against its exact original Git blob after removing
only the delimited reconciliation notice. Review the scope/status changes against
all three PR diffs. Preservation comparisons and documentation/local-link and whitespace checks passed; no product,
fixture, compiler, runtime or build inputs change. Historical probe code is not
registered or rerun as a new acceptance suite. Hosted checks remain the integration
gate for the final head.

No website content changes: this is internal decision/provenance reconciliation.
Existing alpha.17 website handover and publication gates still apply. No published
article edits, stable installation changes, release publication or main merge are
authorised by this record.
