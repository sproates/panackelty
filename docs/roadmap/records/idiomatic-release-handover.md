# Examples release handover

GI#310, 2 January 2027. The selected curriculum, six applications and three
assisted owner review journeys are delivered. The handover maps intended
deliverables to retained evidence and specifies release-dependent checks. It does not allocate or publish a release.

## Prepared material

[Website PR #100](https://github.com/sproates/panackelty-website/pull/100) contains
an isolated, unpublished 15-page learning area. Its source snapshot is core
`926e7d3a3ffa7249603ad7185bfc422216f7b5e6`, after the ledger acceptance record.
Thirteen canonical source documents are copied byte-for-byte, with source paths
and hashes. Website-owned introductions provide the landing and installation
pages. Code blocks are preserved, included guides cross-link locally and other
source links use the immutable core revision.

| Website route | Material |
| --- | --- |
| `/examples/` | Choose a learning path or one of six applications |
| `/examples/install/` | Toolchain/source/application distinction, version matrix, installation and sharing |
| `/examples/tasks/` | Task-oriented catalogue and source navigation |
| `/examples/language-data/`, `/examples/practical-io/`, `/examples/composition/` | The selected language/data and I/O/composition curriculum |
| `/examples/workers/`, `/examples/worker-build/` | Public worker patterns and the real ledger subprocess workload |
| `/examples/developer-tasks/` | Configured project check/compile/sample/package workflow |
| `/examples/site-audit/` | Auditor contract, budgets, findings and partial results |
| `/examples/catalogue/`, `/examples/catalogue-command/` | Extraction walkthrough, command and report contract |
| `/examples/work-queue/` | Stateful service and client |
| `/examples/ledger/` | Exact arithmetic and checkpoint reconciliation |
| `/examples/file-inventory/` | Snapshot and change-report workflow |

## Version and installation boundary

The published website/toolchain remains alpha.20. Public workers, checked numeric
conversion, Map additions and the developer-task timeout implementation need the
matching post-alpha.20 compiler, VM and standard library. Updating a toolchain
does not update an installed application's owned sources. The site-auditor flags
use updated application code over existing HTTP/crawl APIs.

The preview offers immutable source references and the existing contributor
setup, not invented release assets. Application manifests are supplied. It shows
local installation for dependency-free apps and the existing preparation/lock/
pack workflow for the HTML apps. Recipients of a prepared archive use named
`panack` dispatch, without reconstructing a manifest or adding per-app executables
to PATH. Inputs remain ordinary caller-selected paths.

## Initial website handover evidence

The [review pack](../../guides/EXAMPLES_REVIEW.md) records the accepted developer,
site-auditor and ledger journeys. The [coverage record](idiomatic-coverage-current.md),
[B5 adaptations](idiomatic-b5-replay.md), [installed-user replay](idiomatic-b5-installed.md)
and [worker acceptance](public-worker-pw6-acceptance.md) retain execution evidence.
That initial website handover repeated no application, compiler, runtime or
installed-toolchain checks. The later packaging evidence is distinguished below.

Website validation covers snapshot hashes, guide anchors, code-block preservation,
shared rendering and isolation from production assembly. Seven focused renderer
checks passed. The original preview's 15 served HTML bodies and 675 local links/anchors
were checked, with browser review of the landing and installation navigation.
Core record updates use documentation/link checks only. No full verification,
release validation or publication is claimed.

## Distribution and evidence map

Consolidated at core `3c6a82ae` after packaging PR #1067. This is a handover for
future release preparation, not a release allocation. The implementation,
selected curriculum and agreed assisted reviews are complete. GI#310 stays open
for the release-dependent steps below; no further examples implementation batch
is currently identified.

The release owner must choose which of these deliverables to offer. Six working
applications do not imply six independently published release assets. Named apps
may remain source projects that users pack themselves. Do not invent download
URLs or promise a platform until its artifact and acceptance are selected.

| Potential download or delivery | Contents and existing evidence | Candidate-specific evidence still needed |
| --- | --- | --- |
| Complete source workspace | All 67 learning units, six application projects, guides, packages, task files and batch inputs. Current README download is immutable `d2c2eb80`; the [coverage ledger](idiomatic-coverage-current.md), [B5 adaptations](idiomatic-b5-replay.md) and owner [review pack](../../guides/EXAMPLES_REVIEW.md) establish the selected teaching/application scope | Inspect the final source archive at its selected commit, including task/batch inputs and guides. Verify the documented acquisition/extraction route and matching compiler/VM/library instructions. Update immutable links together; a source ZIP is not a native runtime |
| Native toolchain archives | Compiler/VM/library and launchers; native packaging also includes examples and selected packages. #1067 adds crawl. [Distribution check](../../../tests/examples_distribution.sh), head `e72401002314b6bb5634c1ded40b29e42347cb50`, passed [Linux/macOS run 53337294569](https://github.com/sproates/panackelty/actions/runs/53337294569): complete installed inventory, crawler bytes, relocated auditor/collector source and saved help, preparation and missing-dependency rejection | Inspect actual release archive paths, permissions, inventory, checksums and provenance; install/relocate the selected artifact on each advertised platform and check the affected commands. The #1067 test used a temporary install tree, not a final release archive |
| macOS `.pkg`, if selected | Wraps the native payload. Existing installer acceptance belongs to the corresponding earlier release; #1067 establishes the corrected native recipe, not a signed installer | Check that the wrapper contains the accepted native payload, then satisfy the release's signing/notarisation, installation/PATH and upgrade/recovery requirements. Reuse unchanged installer logic evidence, but do not claim a newly signed package was tested from its source recipe alone |
| Source application archives, if offered | Six local archives passed inventory and byte comparison at `3f74cd28`; [distribution record](idiomatic-distribution-readiness.md) lists files and preparation routes. HTTP applications vendor dependencies. Later #1067 changes README bytes and native packaging, not application behaviour | Pack from the selected source with current exact pins/locks, compare the resulting inventory/bytes, check documentation targets, and install each offered command offline into an isolated store. Move the author tree away and exercise the advertised command with recipient-owned inputs |
| Website guides | Draft [website #100](https://github.com/sproates/panackelty-website/pull/100): 15 pages, 13 canonical guide snapshots at `926e7d3a`. Owner accepted preview `0a3ce83f`. Installation follow-up through `4ed6c33` retains that snapshot; seven focused tests and 15 served pages / 676 local links and anchors passed for the rendered content | Align selected versions, source links and real download locations; check snapshot hashes, preserved code blocks, links and navigation in the final preview. New substantive content needs review. Publication and deployed-site checks require separate approval |

The source, website and package-inspection revisions differ intentionally. They
are evidence baselines, not interchangeable artifact identities. Record the
final source commit and hashes for every selected deliverable, and explicitly
compare it with the evidence being reused.

### Application evidence to retain

Use these records and their delivery PRs for the precise revision, platform and
case results. The named scripts identify existing acceptance mechanisms; this
handover does not schedule all of them again.

| Application / command | Retained evidence and limits | Existing focused acceptance when affected |
| --- | --- | --- |
| Developer tool / `dev-tools` | [Configured project workflow](idiomatic-developer-workflow.md), [real worker workload](idiomatic-worker-workload.md), accepted owner journey. [B5 installed replay](idiomatic-b5-installed.md) covers an earlier alpha.20 task version, not the later worker mode | `tests/developer_tasks.sh`, `tests/developer_tools.sh`, `tests/developer_workers.sh`, `tests/developer_worker_lifecycle.cjs`; select the changed contract, not all worker benchmarks |
| Auditor / `site-audit` | [A1](idiomatic-a1-site-audit.md), [configurable budgets](idiomatic-site-audit-budgets.md), accepted report/partial-result/custom-check walkthrough; #1067 relocated preparation | `tests/site_audit.sh`, using controlled local fixtures and checking report, exit status and partial results |
| Collector / `catalogue-collect` | [A2 and pacing correction](idiomatic-a2-catalogue.md); #1067 relocated preparation. No separate owner walkthrough is claimed | `tests/catalogue_collector.sh`, preserving typed extraction and pacing/failure cases |
| Queue / `work-queue` | [A4](idiomatic-a4-work-queue.md): in-memory service/client, API boundaries and installed dispatch | `tests/work_queue.sh`, including a complete client/service round trip and failure responses |
| Ledger / `ledger` | [A5](idiomatic-a5-ledger.md), B5 offline install/update/rollback and accepted owner journey | `tests/ledger.sh`, preserving exact balanced output and discrepancy exit/report semantics |
| Inventory / `file-inventory` | [A6](idiomatic-a6-inventory.md): bounded snapshot/diff, filesystem and installed-use cases | `tests/inventory.sh`, preserving snapshot/diff results and input/error boundaries |

[Public-worker acceptance](public-worker-pw6-acceptance.md) and its accepted
performance scope remain credited. No new benchmark campaign, clean-machine
human study or non-alpha acceptance is implied by packaging these examples.
The B5 Mac replay is representative agent evidence, not coverage of all six
applications or every supported platform.

## What a future release must check

### Always establish for the selected artifacts

1. **Identify the candidate.** Record version, source commit, supported platforms,
   artifact filenames and hashes, build producer/run/attempt and the existing
   results proposed for reuse. Choose whether application archives are published
   independently or obtained through the source workspace.
2. **Align compatibility metadata.** Match compiler, VM, standard library,
   application/dependency manifests and locks to the selected version. Toolchain
   pins are exact equality, not minimum versions. Regenerate affected locks and
   confirm an older incompatible toolchain is rejected before executing the app.
   The development alpha.20 spelling is not proof of released compatibility.
3. **Check the actual bytes offered.** Inspect each selected archive and installer,
   including crawl and all declared app dependencies, documentation links and
   source-workspace inputs. Verify checksums and provenance against the accepted
   artifacts. Reuse acceptance of byte-identical artifacts; do not rebuild them
   merely for promotion and then assume the new bytes are already accepted.
4. **Exercise the distribution boundary.** On each advertised native platform,
   use an isolated destination and the selected runtime to check acquisition,
   installation, relocation and version reporting. For each offered application,
   use its actual archive and named dispatch from outside the author tree, with
   a useful success case and a meaningful failure/report case from existing
   fixtures. Check affected source/saved execution using that toolchain; `--help`
   alone does not establish application behaviour. Batch shared preparation.
5. **Check final guidance.** Ensure the documented command/input paths work in the
   advertised workspace or package. Refresh only changed canonical snapshots,
   check links and rendering, and retain the owner acceptance boundary. Signing,
   publication and deployed verification remain governed by the selected release
   procedure and explicit approval, not by completion of this handover.

These are acceptance outcomes, not a demand to repeat identical executions.
A successful candidate job may satisfy several rows. Reference its exact input
hashes, platform and result once; only rerun when relevant inputs change or the
required result is missing. Existing alpha.20 artifacts cannot satisfy the
post-alpha.20 worker/application candidate requirements.

### Repeat only when the corresponding inputs change

| Difference from retained evidence | Additional focused work |
| --- | --- |
| Informational prose, navigation or source URLs only | Documentation/link checks and affected website rendering. No compiler, runtime or application execution solely for prose |
| Version, manifest or lock changes | Exact-version rejection, dependency/lock consistency, packing and recipient restoration. Reuse unchanged parsing, arithmetic and business-logic cases |
| Package layout, launchers or dependency inclusion | Installed inventory, containment/relocation, logical imports and affected source/saved/named commands. Add update/rollback or interrupted-install cases if their paths or behaviour changed |
| Application code or executable guide examples | The relevant application cases above, including changed failure/boundary cases and expected output. Do not infer success from compilation |
| Compiler, VM, standard library or worker implementation | Assess affected consumers and run the relevant semantic/lifecycle/source/saved checks. Revisit performance only where the change can affect the accepted workload. This is not an automatic full-verification trigger |
| New platform or changed installer/signing behaviour | Platform-specific native and installer acceptance; do not extrapolate Mac evidence to Linux or source-install evidence to a signed `.pkg` |

If a required prior result lacks a recoverable revision, artifact identity or
case outcome, mark that evidence unavailable and perform the smallest check that
fills the gap. A green run on another revision is not a substitute for comparing
the relevant inputs. Human walkthroughs need reopening only for material changes
to their contracts or user journeys, not a version label alone.

## Release procedure and completion boundary

`scripts/candidate_packages.sh` is tied to alpha.20, accepted commit
`4ed17f6ef7d281099b6717c892cde40a910e3c3a` and an explicit changed-file allowlist.
Do not invoke it for this programme by changing only the version or bypassing
its checks. Before producing candidates, select/adapt the release-evidence route
for the new scope, with the identity comparisons and focused checks above.
That later implementation is release work; this document neither changes the
script nor authorises artifact production.

The release owner supplies version/platform/artifact choices. The implementing
maintainer records the candidate-to-evidence comparison, resolves differences,
collects focused results and updates the checklist. The owner separately approves
publication; website promotion follows accepted release coordinates.

The [distribution checklist](idiomatic-distribution-readiness.md#release-checklist)
is the single remaining-work checklist. This handover defines how to satisfy it,
not another parallel set of implementation tasks. Programme delivery and handover
consolidation are complete; GI#310 remains open for release-dependent completion.
Until release selection, park the programme rather than inventing more examples
or repeating accepted tests. Counts remain 67 learning units and six applications.

This consolidation uses documentation checks only. No candidate was built,
application executed, release version selected, performance scope reopened or
publication performed.
