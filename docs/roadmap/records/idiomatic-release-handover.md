# Examples release handover preparation

GI#310, 2 January 2027. The selected curriculum, six applications and three
assisted owner review journeys are delivered. This batch prepares the website
and installation/version guidance; it does not allocate or publish a release.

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

## Evidence reused and focused checks

The [review pack](../../guides/EXAMPLES_REVIEW.md) records the accepted developer,
site-auditor and ledger journeys. The [coverage record](idiomatic-coverage-current.md),
[B5 adaptations](idiomatic-b5-replay.md), [installed-user replay](idiomatic-b5-installed.md)
and [worker acceptance](public-worker-pw6-acceptance.md) retain execution evidence.
No application, compiler, runtime or installed-toolchain checks were repeated.

Website validation covers snapshot hashes, guide anchors, code-block preservation,
shared rendering and isolation from production assembly. Seven focused renderer
checks pass. The local preview's 15 served HTML bodies and 675 local links/anchors
were checked, with browser review of the landing and installation navigation.
Core record updates use documentation/link checks only. No full verification,
release validation or publication is claimed.

## Remaining release work

1. Owner accepted the candidate website at `0a3ce83f` on 2 January 2027. Release/toolchain scope still needs selection.
2. Confirm archive contents, compiler/VM/library compatibility and application
   distribution choices. Replace candidate/version wording and source/package
   acquisition links with the accepted release coordinates. Do not imply examples
   are bundled without checking the actual archive inventory.
3. Compare that package/source revision with retained evidence; run focused
   acceptance for material differences rather than repeating unrelated checks.
4. Promote the reviewed routes through normal website navigation and assembly
   under explicit publication approval, then verify the deployed content.

Preparation and owner preview acceptance are complete. The
[distribution assessment](idiomatic-distribution-readiness.md) records six checked
application inventories and concrete remaining release gates, so GI#310 stays open. The 67 learning units and six applications do not
change, and this is not acceptance of the first non-alpha release.
