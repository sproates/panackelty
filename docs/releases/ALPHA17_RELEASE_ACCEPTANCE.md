# Alpha.17 release candidate and acceptance

Version: `0.1.0-alpha.17`. Prepared 21 December; candidate refreshed 22 December 2026.
Status: native packages, installer-default promotion and browser v0.5.0 are
published. Final macOS package graphical/lifecycle checks passed on 22 December;
website publication and live verification passed. Cross-version managed update/rollback cannot
yet be tested against a second compatible published version. Source was promoted through owner-approved
[PR #949](https://github.com/sproates/panackelty/pull/949). All 33 checks passed
on head `d87a3e9532814c4ec9d2179071e460a1b82535b3`, including
[run 51022352545](https://github.com/sproates/panackelty/actions/runs/51022352545).
The merged tree at `1035d89789c6673e605cec60c13b7ab6b1b676f6` was identical.
The two route-specific skipped checks were expected; no reruns were needed.

Publication notes were finalised for 22 December 2026 through PR #950. That
documentation-only change altered no executable, seed, manifest, test or workflow
inputs. Documentation checks and release-note extraction passed; the validated
implementation evidence above remained valid. Final artifact identity and the
remaining acquisition/installation acceptance are distinguished below.

The complete runtime targets took 49m41s on Ubuntu 22.04, 50m53s on Ubuntu 24.04
and 60m09s on macOS arm64. These are hosted observations, not whole-release
durations. The owner agreed that validation speed is the first post-release
engineering priority, with a target below 30 minutes for complete release
validation while preserving coverage. Feasibility remains to be measured;
GI#106 is not closed by the current improvement.

Preparation starts from integration commit
`f40453c446338b2a8614b7ecc71008018dee4142`. The original candidate was promoted by
[PR #945](https://github.com/sproates/panackelty/pull/945) to main commit
`08fff68f96d5dab06fc5064e07fe1a3fc80ca5a4` after
[run 50880533106](https://github.com/sproates/panackelty/actions/runs/50880533106)
passed on its exact head `564bb5b7eae932053ae87109084b3c610f24bd06`.
The refreshed implementation baseline is integration commit
`6754982e6e68786705c031bcac0291b749be48f1`, containing PRs #946–#948.
The subsequent publication and artifact identity are recorded below. The public
installer default now selects alpha.17 through PR #953.

## Native publication, 22 December 2026

[Alpha.17](https://github.com/sproates/panackelty/releases/tag/v0.1.0-alpha.17)
was published at 17:50:01 UTC by successful
[run 51101352685](https://github.com/sproates/panackelty/actions/runs/51101352685),
from `03e7a0208a8f8343dc55307b12aeb79ad582e1cc`. The annotated version tag resolves
to that exact commit. Owner-approved PR #951 corrected the bundle inventory
failure described below; its one-off required-check exception ended immediately
after merge, with the original branch protections restored and verified.

Signing prerequisites, browser-runtime preflight, complete project validation,
both native package jobs, macOS signing/notarisation and publication passed.
All 11 public assets were downloaded and compared byte-for-byte with the retained
workflow artifacts. Checksums, source provenance and signed-package provenance
passed the complete release-asset verifier. Independent checks of the downloaded
package passed signature validation, stapled-ticket validation and Gatekeeper,
which reported `Notarized Developer ID`.

The downloaded macOS archive passed the complete relocated release smoke test
locally, including source/saved execution, HTTP checks and installed project
consumers. The owner's stable installation was updated through its existing
`current` link to published alpha.17/v10, preserving alpha.16 for rollback.
Installed compiler, source execution, saved-bytecode execution, named HTTP dispatch
and the existing HTTP launcher passed. This is archive acceptance on the owner's
Mac; the separate graphical Installer results are recorded below.

| Public artifact | SHA-256 |
| --- | --- |
| Linux x86-64 archive | `38567b273592c1086741e0a785539823cea322f4f54a3fbfce95ec4a711bb3cd` |
| macOS arm64 archive | `325023c538d10b066cfa396e6b0831d252fa79959bb71a527741b5545e6b72dd` |
| Signed macOS Installer package | `64da1c9b700656e5f5038a78c381847338d55f2d68e6ebbb0a45ebc6ccb06b71` |
| Browser-runtime dependency bundle | `01967b4dd890ff9f15a35063c05aa03a67da6d2c3610bc590c7e398694ade970` |

This establishes native publication and artifact identity. Subsequent installer
and browser acceptance is recorded below; website rollout remains open.

## Website publication, 22 December 2026

Owner-approved website PR #92 merged as `1ddbe190668df87acc3eababe6b84ddc90182477`.
Its tree exactly matches validated PR head `5c86b75306762a7b99858dc65582fe60ee99b365`.
[PR run 51163756449](https://github.com/sproates/panackelty-website/actions/runs/51163756449)
passed assembly, published-release integrity, all 33 browser execution tests and
all 15 editorial/mobile tests. The browser job allowance was raised from five
to ten minutes after the old cap interrupted the additional editorial suite;
test coverage and individual test timeouts were unchanged.

[Publication run 51165259056](https://github.com/sproates/panackelty-website/actions/runs/51165259056)
reused that exact validated artifact. Deployment and live byte/provenance checks
passed for the site pages and every playground asset, including Wasm MIME type.
The live `publication.json` identifies the merged website revision, PR check run
and publication run above. Independent live checks confirmed the installation
page's alpha.17 package and automatic PATH instructions, both approved article
release notes, ergonomics/concurrency/HTTP guides, and successful interactive
playground execution producing `Hello, browser!`.

Native alpha.17, browser v0.5.0 and website publication are complete. The known
installation startup cost and unavailable second-compatible-release transitions
remain explicitly bounded as above. Validation-speed improvement remains the
owner's first post-release engineering priority.

## Candidate refresh, 22 December 2026

The promotion carries three completed batches onto the already prepared alpha.17
candidate. Main is an ancestor of the selected integration baseline; no conflict
resolution or product changes are needed to reconcile their histories.

| Batch | Change | Retained evidence |
| --- | --- | --- |
| PR #946 | Private per-entry compilation reuse and two-worker scheduling for 34 validation units; source-startup handshake correction | Complete local and hosted group evidence in the [performance record](../history/performance/RUNTIME_VALIDATION_REUSE.md) |
| PR #947 | One compilation for 36 HTML test modules and prepared application matrices, retaining source integration and behavioural assertions | [Run 50948184794](https://github.com/sproates/panackelty/actions/runs/50948184794), both platforms passed; failed four-worker experiment reverted |
| PR #948 | Validate unchanged project inputs before parsing, preserving descriptor/content/root checks; refreshed compiler seed | [Run 51010578282](https://github.com/sproates/panackelty/actions/runs/51010578282), all 34 units and cache regressions passed on both platforms; local compiler fixed point, 41 driver tests and 48 cache tests passed |

The final two-worker group observations are 10m14s on Linux and 14m09s on macOS.
They meet the investigation target for those groups, not a whole-release timing
budget or closure of GI#106. The measured warm catalogue compilation median falls
from 27.73s to 0.26s with identical bytecode. Cold compilation remains necessary.
No accepted language, concurrency, HTML/crawl, installation or compatibility
scope is reopened. The bytecode version remains 10; version and lock pins remain
alpha.17. The current changelog includes the project-input reuse improvement.

This promotion's implementation, seed, fixtures and workflow files are identical
to the selected integration baseline. Its new changes reconcile acceptance and
release-status documentation. The main-targeting PR will run the existing full
hosted compiler/runtime, bootstrap, sanitizer, conformance and package matrix
once on the settled candidate. That wider gate checks the refreshed seed and
validation machinery in their release context; no duplicate local full run is
needed. Prior evidence remains attributable to its recorded revision, rather
than being relabelled as a pass for the new head.

Focused promotion preflight checks documentation/local links, repository policy,
the release-note extractor, alpha.17/v10 identity and the seed checksum. Version
and project-lock files are unchanged from the original candidate. Hosted check
results and the final tested head belong to the promotion PR's live check record;
they must be verified before main merge and again when selecting publication.

Publication, installer-default changes, final signed-package acceptance, public
acquisition, matching browser promotion and the complete website review remain
separate release steps. A green promotion PR does not complete those gates.

## First publication attempt, 22 December 2026

[Release run 51064924763](https://github.com/sproates/panackelty/actions/runs/51064924763)
selected main `6b81ab91817d21f05e8bbabc9c20bb3773df446d` after the owner-approved
documentation-only PR #950. Its one-off required-check exception ended immediately
after merge; the original strict required checks and other protections were
restored and verified before dispatch.

Signing prerequisites and complete project validation passed. The validation job
took 94m47s including setup; this is distinct from the runtime-only timings above.
The Linux native archive passed its smoke and quick-start checks, then publication
stopped because the browser-runtime bundle's explicit inventory lacked the newer
worker and crawler files (`crawl_registry.h` was the first missing include).
No release was published by this attempt.

The correction adds the ten worker/crawl implementation and header pairs without
changing their contents. A regression check compares every VM C/header/include
file with the bundle, retaining the deliberate `host_capabilities.c` exclusion.
The release workflow runs this inexpensive check before complete validation.
Final browser compilation and playground acceptance remain separate; native
compile/link verification of bundled sources is not browser acceptance.

## Scope and compatibility

The [readiness record](ALPHA17_RELEASE_READINESS.md) defines the accepted scope:
language ergonomics, native-owned cooperative concurrency, the first HTML
parser/crawler, practical programs and guides, and installation/application
management. The owner accepted managed startup cost as a known limitation on
21 December. The parser's unmet Beautiful Soup performance target remains a
documented limitation. Neither performance programme is reopened by this release.

Native targets remain Ubuntu 22.04+ x86-64 and macOS 15+ arm64. Ubuntu requires
`libcurl4`, `zlib1g`, `libssl3` and `ca-certificates`; macOS uses system curl/zlib
and bundled OpenSSL crypto. Git 2.29+ is needed for uncached Git acquisition.
Final archives must establish these dependencies on their target systems.

The compiler emits v10 and the VM accepts only v10. Recompile older `.bc` files
from source using the matching compiler and stdlib, or retain their original
toolchain. Remove an old `PANACKELTY_EXPERIMENTAL_TYPED=0` setting. Rebuild
distributed applications for alpha.17; changing a project pin does not convert
existing bytecode. The language guide supplies source migration advice.

The candidate updates bundled project toolchain pins and regenerates committed
locks through `panack deps update`. Historical installer fixtures, live download
links and the public installer default retain their published-version context.
The changelog's date is pending and must be set to the actual release date during
final preparation; its candidate wording must be reviewed before publication.

## Focused preparation and final validation

Preparation checks cover documentation, release-note extraction, version identity,
lock consistency and a relocated candidate archive. Record observed outcomes
below. These checks do not substitute for the final release pipeline.

After the source is selected, run native/compiler/runtime, bootstrap, sanitizer
and package release checks for that exact revision. Reuse unchanged implementation
evidence while preparing the candidate; perform the full release gate once the
candidate is ready, rather than once per documentation edit. A changed source
after validation requires an explicit assessment of invalidated evidence.

The original preparation reconciled `main` at `d9ec8ebe`, resolving 26 conflicting files.
The executable conflicts retain the current integration versions: bounded
artifact-download retries, signing-gated release publication, focused CI routing
and nightly source/failure diagnostics. Main's corresponding earlier fixes are
already present there. Documentation conflicts retain current scope, v10 cache
behaviour, acceptance evidence and navigation. Four main-only ergonomics design
records are retained with explicit historical status; the completed GI#274
assessment is preserved. The merge introduces no executable changes relative to
the preparation branch. Focused workflow contracts verify the retained wiring;
the final release pipeline remains pending.

The release workflow must sign, notarise and verify the macOS package. Repeat the
applicable graphical Installer, administrator, Gatekeeper, fresh-Terminal,
two-user and lifecycle checks in the preserved disposable VM using final bytes.
The accepted rehearsal is evidence for the installation design, not the final
artifact identity. The host's stable installation remains on a published release.

### Public installer promotion, 22 December 2026

Installer promotion PR #953 merged as `e8dc6010` with owner approval using the
focused public-release evidence below. Browser PR #21 merged as `810e563b`;
publication run 51137691205 passed and published browser v0.5.0. Its public archive
checksum is `2fc973f3c8aeb22dcc02543dfd80355b91ce2dadf53ab49c43a4cab39d7f5b26`,
verified against the published checksum file. Website promotion remains separate.

The installer promotion changes its default to the published alpha.17 archive
and updates installation instructions, including the signed macOS package route.
On macOS arm64, the public-release installer acceptance passed first installation,
repeat installation and the documented source/check/compile/saved-bytecode journey
in an isolated home whose path contains spaces. A separate alpha.16 installation
migrated to alpha.17 and passed the same journey.

Public alpha-channel discovery, official alpha.17 acquisition, repeat offline
acquisition and an equal-version offline update also passed. There is still no
second published manager-compatible version for a genuine cross-version
managed update or rollback check.

The acceptance also verifies that an incompatible alpha.11 downgrade and
whole-install removal are refused, preserving the selected alpha.17 command.
The older acceptance script assumed legacy whole-install removal remained
available; the guide now states the managed-installation restriction explicitly.
Hosted run [51132587077](https://github.com/sproates/panackelty/actions/runs/51132587077)
passed both documented archive installation and the public-installer journey on
Ubuntu 22.04, Ubuntu 24.04 and macOS 15 at `00470e57`. Subsequent edits only record
that result; installer, acceptance scripts and workflow bytes are unchanged.
Final graphical package acceptance subsequently passed as recorded below. No compiler or VM implementation
changed in this promotion.
The installed-toolchain workflow has an explicit published-release mode that
runs these network acceptance journeys on Ubuntu 22.04, Ubuntu 24.04 and macOS 15
without rebuilding the already validated compiler or native packages.

The final guide refresh replaces HTTP examples' distribution-relative setup
with `panack init --http`, current-directory execution and named static serving.
Using the published alpha.17 archive in an isolated managed home, the generated
starter, all three complete HTTP guide programs and static serving passed.
The developer-tools guide's pinned Git installation and named `dev-tools --help`
also passed. JSON, sharing and toolchain descriptions now identify the released
alpha.17 features rather than their earlier development status.

### Final macOS package verification, 22 December 2026

The published package passed graphical installation, administrator authentication,
Gatekeeper, automatic command discovery in a fresh login shell, source and saved
bytecode execution, and named HTTP-tool dispatch. Two distinct macOS users passed
independently. Repeat installation, system-only removal and reinstallation
preserved user files and selections; execution also passed after reboot.

The [macOS delivery record](../internals/MACOS_RELEASE_DELIVERY.md#published-alpha17-package-acceptance-22-december-2026)
records the exact package digest and test provenance. Final-byte testing used the
successful rehearsal VM with active Panackelty state cleared and backed up;
it was not a new OS restore. The earlier pristine-OS rehearsal remains separately
attributed. No compiler/runtime rebuild was needed to verify these published bytes.

Official discovery/acquisition, retained runtimes and migration require public
artifacts. Alpha.16 predates the manager protocol, and no second compatible
published version currently exists. Record unsupported or unavailable transitions
individually and obtain an explicit disposition; synthetic version fixtures do
not establish public-release compatibility. Test existing-installation coexistence
separately from the clean-Mac and identical-package rehearsals.

Browser promotion must use the matching compiler, VM and stdlib and pass its own
runtime and browser checks. It remains a required part of rollout; native-only
host APIs need not become browser APIs. Website draft PR #92 is the HTML/crawl
starting point, not the complete release website candidate. Assemble installation,
language, reference, examples, downloads, browser pins and release notes together
for owner review, then publish the website last. Propose published-article edits
separately before changing them.

## Preparation evidence

- The development command reports `panack 0.1.0-alpha.17 (bytecode 10)`.
- All 28 committed lockfiles were regenerated with `panack deps update` and
  verified with `panack deps lock`. Bundled source manifests select alpha.17.
- The v9 fixture is rejected with `unsupported bytecode version`, matching the
  corrected migration guidance.
- Documentation/local links, whitespace and release-workflow contract checks
  passed. The release-request helper extracts the candidate changelog section;
  this was a local input check, not a workflow dispatch.
- After reconciliation, workflow YAML/action-pin contracts, nightly source and
  failure-reporting contracts, repository layout checks and documentation checks
  passed. Self-review compared every conflict with its main-branch change;
executable files are identical to preparation commit `3a8e787c`.
- `make package-checksum` passed on macOS arm64. Its relocated archive smoke
  passed in 194 seconds, including source/saved execution, diagnostics, coverage
  commands and independent HTTP client checks. The historical 15-second warning
  was emitted; this is not new validation-speed acceptance or a final signed
  release package. This preparation archive was assembled before the history-only
  main reconciliation, which changes no packaged executable or manifest bytes.

No final release artifact, publication or cross-version acceptance is claimed
by this preparation record.

### Validation corrections, 21 December 2026

The following chronology records failures corrected before PR #945's successful
validation and promotion. These are resolved findings, not current blockers.

The first hosted run on `a4f7525b` exposed a stale release-gate assertion,
a synthetic manager fixture whose second version collided with alpha.17, and
a Ruby invocation inside the interpreter-free compiler lane. The assertions now
require signed-package publication, the fixture selects a distinct version, and
the release harness extracts the literal workflow shell blocks using native tools.
Preflight and cleanup execution checks remain present and pass with Ruby absent
from PATH. The 81 coverage-integrity tests and manager-generation tests pass locally.

Continued installed-consumer checks found a nested project coordination file
copied into the static-HTTP package. Installation now excludes that known nested
project's coordinator and refuses its pending transaction directory or symlink.
Regression cases use a private source fixture and preserve the source coordinator.
The corrected installed inventory, relocated application, publishing, installer,
stdin and complete author/recipient journey checks pass locally. This packaging
correction changes the candidate after the initial archive rehearsal; final
hosted checks must cover the corrected head before promotion.

The resumed archive check passed and then exposed unsorted entries in the
expected installed-file list. The list is now C-locale sorted with an identical
file set, and the fast layout check requires that ordering. This changes test
data order only; it does not add or remove distribution files.

The local runtime suite also exposed a fixture scope error: the package-root
replacement race included project preparation, whose transaction inspection can
correctly refuse the unstable path before source loading. Both project identities
are now resolved before replacement begins; the race exercises only the intended
compiler loader. Mixed output, unknown errors and failure to observe a changed
identity still fail. The harness also requires preparation to precede the race.

Hosted Linux then reached the distribution harness's 480-second combined
watchdog in both compiler lanes. The independent package lane on the same head
passed relocated archive smoke in 353 seconds and quick-start in one second.
The harness runs beside compiler probes, so its finite watchdog now allows
900 seconds for contention and prints the existing per-phase timings. Assertions
and reported performance budgets are unchanged; this is not performance acceptance.

Continued functional acceptance found an outdated offline-HTTPS installation
assertion. It now requires the current diagnostic requesting an exact digest and
an earlier online acquisition, and verifies that rejection preserves the registry.
The complete application-install suite passes. The isolated macOS compiler lane
also lacked `pkgutil` on its native-tool PATH; the allowlist now includes it, and
the real package expansion and installer lifecycle fixtures pass under that same
restricted PATH. No application or installer implementation changed in these fixes.

## Governing checklist

The checklist below follows the governing release checklist. Preparation boxes
are marked only for the work recorded above; candidate approval, publication and
final-artifact acceptance remain separate.
## 1. Confirm scope and prepare the release

- [x] Reconcile the agreed scope with delivered work, issues and acceptance
      records. Identify every remaining blocker before starting publication.
- [x] Confirm supported platforms, runtime dependencies, compatibility changes,
      migration instructions and the intended browser capabilities.
- [x] Prepare and review the version, changelog and release notes. Distinguish
      current features from historical releases and future work.
- [x] Identify the core, browser and website changes needed for this release.
      Include installer defaults, documentation, examples and all version pins.
- [x] Record the full remaining sequence in `docs/NEXT_RELEASE_STATUS.md` on the
      integration branch. Do not describe browser promotion as optional follow-up
      while calling the overall release complete.

## 2. Publish and verify release packages

Follow [the release policy](RELEASE_POLICY.md#release-gate).

- [x] Complete the required native, compiler, runtime, sanitizer and package
      checks for the exact release source.
- [x] Publish the versioned native archives, checksums and browser runtime
      dependency bundle through the release workflow.
- [ ] Download the public artifacts and verify their hashes and source provenance
      against the tested artifacts. Verify installation and execution on every
      supported target platform.
- [x] Confirm public release notes, asset names and download URLs are correct.
      Preserve older release assets and links; do not overwrite releases.

## 3. Update and verify the installer

Follow [installer maintenance](RELEASE_POLICY.md#optional-installer-maintenance).

- [ ] Update and merge the default release version, help/examples and affected
      installer tests together, after the public archives are verified.
- [ ] Verify the published installer selects the new release without a version
      argument. Check explicit version selection, repeat installation and upgrade
      behaviour using the relevant existing acceptance tests.
- [ ] Keep manual installation and supported older-version installation accurate.
      Verify platform requirements and dependencies in installation guidance.

## 4. Build, publish and verify the browser playground package

Follow the [browser publication procedure](https://github.com/sproates/panackelty-browser#website-artifact-publication).

- [ ] Update the browser's compiler, VM and standard-library inputs together to
      the verified release bundle. Update browser package version and provenance.
- [ ] Resolve compatibility failures and update affected playground examples and
      guidance. Test compilation, execution, diagnostics and relevant new language
      features in the supported browsers.
- [ ] Publish the tested browser artifact and verify its public archive, checksum
      and recorded core version. A core browser-runtime bundle is a dependency,
      not a published playground package.
- [ ] Prepare the website dependency pin for that exact browser release. Confirm
      the website candidate actually loads and runs the new compiler; changing a
      version label alone is insufficient.

Native-only capabilities need not become browser capabilities. Explain browser
limitations accurately, but do not silently leave the playground on the previous
compiler version. Any exception to this checklist requires an explicit owner
scope decision before website publication, recorded in the acceptance record.
An implementing agent must not invent a deferral to declare completion.

## 5. Prepare and approve the complete website candidate

Follow the [website promotion procedure](https://github.com/sproates/panackelty-website#publish-and-promote-releases).

- [ ] Update native downloads, hashes, installer source/version pins, browser
      dependency pins, release notes, installation requirements and examples.
- [ ] Audit all current-release and older-release references: homepage, releases
      and roadmap, getting started, capabilities, API/reference pages, explanation
      guide, playground, navigation and articles. Remove stale upcoming/current
      claims, broken documentation paths, incorrect ordering and duplicated
      release sections. Historical descriptions must retain their correct
      version context and link to the intended older release where appropriate.
- [ ] Before changing published articles, tell the owner which articles and what
      changes are proposed. Show the changes in context and obtain review; a
      general website audit is not permission to silently rewrite articles.
- [ ] Validate the assembled website, downloads, executable examples and browser
      integration against the exact candidate. Verify release links and pins.
- [ ] Provide a working phone/desktop preview of the complete candidate and obtain
      the required publication approval. Include the updated playground in that
      preview; do not publish the native promotion first and catch up later.
- [ ] Reconcile release issues and records. The status must say that only website
      publication and live verification remain. Prepare the completion record
      without claiming it has already happened.

## 6. Publish the website — final delivery step

- [ ] Immediately before publication, confirm steps 1–5 are complete for the
      exact candidate and that no package, installer or playground work remains.
- [ ] Merge/publish the approved website candidate through its normal deployment
      workflow. This is the last user-facing delivery action in the release.
- [ ] Verify production deployment identity and bytes, then check the live
      homepage, release history, downloads, installer instructions, updated
      articles/guides and playground. Confirm the live playground reports the new
      compiler version and successfully compiles and runs an example.
- [ ] Record the live verification evidence, reconcile completed issues and update
      the release acceptance record and integration-branch status. Only now report
      the release as complete. Administrative recording must not conceal another
      unfinished delivery step.

If a gate fails, report the exact blocker and remaining work. Do not publish the
website to make partial progress appear complete. If failure is found after
publication, report the rollout as incomplete and fix or roll back the affected
promotion through the existing procedures.
