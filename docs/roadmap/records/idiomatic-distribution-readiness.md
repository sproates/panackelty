# Examples distribution readiness

GI#310 bounded inspection, 2 January 2027. Product/source baseline:
`3f74cd28d6414ff69e385b111a1f6812da093e0f`. No release was built or published.
The owner accepted website preview #100 at website commit
`0a3ce83fdc85502a88260fe30329dfb8fb73e93a`. Its canonical guide snapshot remains
core `926e7d3a`. This acceptance covers the reviewed content, not deployment.

## Packaging correction follow-up, 2 January 2027

The development install recipe now includes `packages/crawl`, applies the same
interrupted-project guard and transient-lock cleanup as the other packages, and
registers its files in the installed inventory. Both native archives and macOS
installers consume that recipe. No new release artifact is published.

All six application READMEs now use immutable repository links for material
outside their minimal archive and offer the complete source workspace ZIP at
`d2c2eb809434371eb8d28162c98902c92806191b`. The catalogue explains extraction,
workspace-root commands and matching development-toolchain requirements. The
snapshot includes all authoring inputs; named application installation does not
supply the ledger task/batch workspace. Release version and lock alignment remain
separate, with no version selected here.

The focused `tests/examples_distribution.sh` checks the real install recipe,
complete installed inventory, crawler file bytes, relocated source/saved help for
the auditor and collector, both vendored preparation routes and rejection when
the crawler is removed. Existing application behaviour/installation evidence is
reused. Local macOS inventory, both relocated application checks and the missing-
dependency negative case pass. Documentation targets were checked against the
immutable Git tree; website snapshot/rendering checks remain focused. This is not
a signed installer or selected-release acceptance run.

The sections below preserve the original assessment; its native omission and
README-link findings are corrected by this follow-up. Actual release-package
inspection and version-specific replay remain on the release checklist.

## Three different deliverables

1. **Source workspace:** the immutable core source archive contains the learning
   examples, manifests, sample inputs, project task files, worker-batch fixtures,
   public packages and complete repository guides. Building a matching toolchain
   remains a contributor workflow until the release is selected.
2. **Named applications:** six source application archives can be prepared and
   installed through `panack install ARCHIVE --offline`, then invoked through
   `panack NAME`. They are not standalone native executables. They contain only
   the source/manifest/lock and explicitly selected supporting files.
3. **Native toolchain archive / macOS installer:** the current Makefile install
   recipe supplies runtime tools, stdlib and selected packages. `package-archive`
   additionally copies the complete examples tree, README/LICENSE and only
   `docs/guides/INSTALLATION.md`; it does not include the full guide tree. The macOS
   package wraps that native package tree. Recipe inspection is not acceptance
   of a future built archive or installer.

## Local application archive inspection

Used the existing `panack pack --list` and `panack pack --output` commands, then
unpacked each locally created archive. Inventory comparison normalised tar's
`./` prefix, directory slashes and ordering. Every listed file's bytes matched
its original source or prepared distribution. Counts below exclude directories.
Packing invokes its existing command-compilation check; no application was run
or installed in this batch. These are inspection artifacts, not release assets.

| Application / installed command | Regular files | Included supporting content | Installation route |
| --- | ---: | --- | --- |
| Ledger / `panack ledger` | 10 | README, balanced/discrepancy JSON, five source modules, manifest and lock | Pack `examples/tools/ledger` directly |
| Inventory / `panack file-inventory` | 8 | README, five source modules, manifest and lock | Pack `examples/tools/inventory` directly |
| Developer tool / `panack dev-tools` | 11 | README, `tasks.example.json`, seven source modules, manifest and lock | Pack `examples/tools/developer_tools` directly |
| Site auditor / `panack site-audit` | 51 | App source/README, `vendor/http`, `vendor/html`, `vendor/crawl`, manifest and lock | Run the HTML preparation helper, lock, then pack |
| Catalogue / `panack catalogue-collect` | 52 | App source/README and the same three vendored packages, manifest and lock | Run the HTML preparation helper, lock, then pack |
| Work queue / `panack work-queue` | 28 | Server/client source, README, `vendor/http`, manifest and lock | Run its preparation helper, lock, then pack |

The HTML helper is `examples/html/prepare_application.panack`, with application
selector `site_audit` or `catalogue_collector`. The queue helper is
`examples/network/work_queue/prepare.panack`. Both use create-only staging and
rewrite dependency paths inside the resulting directory. Each prepared manifest
was locked before packing. No external checkout paths are needed by these
vendored application distributions.

The ledger's `tasks.json` and `batch/` inputs are intentionally not selected by
its application manifest. Nor does the developer tool package contain the ledger
project that its walkthrough operates on. The full source workspace supplies
those authoring inputs. Installing a named command does not install an arbitrary
project workspace or make input filenames globally available.

## Concrete release gates

### Native example dependency completeness

The native `install` recipe copies `packages/http`, `packages/static_http` and
`packages/html`, but omits `packages/crawl`. `package-archive` copies the auditor
and collector manifests, whose relative paths require that missing package.
The HTML preparation helper also reads it from the source tree. The same omission
passes into a macOS installer built from that tree.

Before advertising those bundled examples as runnable, include the crawl package
in the native installation/package inventory and check the two affected manifests
and preparation route from a relocated candidate. The separate prepared app
archives inspected above already contain it. This batch records the missing
native dependency; it does not change the packaging implementation.

### Exact version pins and locks

`src/packages/manifest.panack` requires equality between the manifest's toolchain
field and the running version. It is not a minimum-version range. All six app
manifests, relevant vendored packages and current development `VERSION` still
say alpha.20. The development code includes later APIs, so that spelling alone
does not establish compatibility with the published alpha.20 compiler/library.

Once a release version is chosen, align the application and dependency manifests
with the selected toolchain, regenerate locks and use the resulting source tree
for packages and guide snapshots. Confirm an older incompatible toolchain rejects
those artifacts before claiming compatibility. Do not invent the version now.

### Source-workspace and archive documentation

Retain an immutable source-workspace download for lessons and author workflows.
The native archive includes examples but not the whole guide tree. Application
READMEs can contain repository-relative links beyond their packed inventory;
for example the ledger README links to `tasks.json`, `batch/` and repository
guides. Those are valid in the repository, not within the minimal ledger package.
Before publishing application archives, make those links usable through the
selected immutable source/website URLs, or explicitly include and support the
referenced workspace. Do not imply those extra files are already bundled.

### Select the release procedure deliberately

`scripts/candidate_packages.sh` is explicitly tied to the historical alpha.20
accepted revision and narrow changed-file allowlist. It is not a generic current
candidate-release command. Select/adapt the release-specific evidence route for
the new release rather than rerunning that historical script or bypassing its gate.

## Release checklist

The [consolidated handover](idiomatic-release-handover.md#distribution-and-evidence-map)
maps each delivery to existing evidence and defines the candidate-specific checks
and change-based reruns. This remains the single release checklist; implementation
and handover are complete pending release selection.


- [x] Owner accepted the 15-page preview at the revision above.
- [x] All six local application archives match their inventories and source bytes.
- [x] Prepared HTTP apps contain their needed public packages.
- [x] Source-workspace versus named-application boundaries are documented.
- [ ] Select the release version, supported artifacts and distribution ownership.
- [x] Correct the native crawl recipe and verify its relocated installation inventory.
- [ ] Inspect the actual selected release archive/installer contents.
- [ ] Align exact manifest pins and dependency locks with the chosen toolchain.
- [x] Resolve packaged README links and provide the immutable author-workspace acquisition route.
- [ ] Select the final release snapshot for those links and downloads.
- [ ] Select a release-evidence route appropriate to this revision.
- [ ] Replay affected installation/relocation and source/saved commands using the
      actual selected packages; reuse unchanged evidence elsewhere.
- [ ] Replace website candidate wording with verified versions and real downloads.
- [ ] Obtain explicit publication approval, publish, then verify deployed content.

## Evidence and completion boundary

Existing [B5 installed-user evidence](idiomatic-b5-installed.md), the
[developer workflow](idiomatic-developer-workflow.md),
[worker workload](idiomatic-worker-workload.md),
[site-auditor budgets](idiomatic-site-audit-budgets.md) and application-specific
acceptance remain credited. The new evidence is bounded inventory/byte comparison
for six locally packed apps and source inspection of installation/release recipes.
No fresh installed-user replay, native release acceptance, full verification or
publication is claimed.

This readiness assessment is complete. The explicit gates above mean distribution
is not yet release-ready. GI#310 remains open for release completion; no new
curriculum units, app scope or non-alpha acceptance are introduced.
