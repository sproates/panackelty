# Alpha.17 release readiness

Initial audit: 20 December 2026 against core `cbe0425c` and website draft
[PR #92](https://github.com/sproates/panackelty-website/pull/92), head `61860c9`.
This is the current completion checklist, not release approval. Alpha.17 native
packages were published on 22 December by successful run 51101352685 at core
`03e7a020`; the [acceptance record](ALPHA17_RELEASE_ACCEPTANCE.md#native-publication-22-december-2026)
records public artifact identity and signing verification. Final macOS package
graphical/lifecycle checks, installer-default promotion and browser publication
have passed. Website PR #92 is merged and publication run 51165259056 passed
deployment and live verification; see the [final publication evidence](ALPHA17_RELEASE_ACCEPTANCE.md#website-publication-22-december-2026).
The final package used the earlier
rehearsal VM with application state cleared, not a fresh OS restore. The original audit
did not itself build or validate release artifacts; subsequent evidence is dated.

## Agreed purpose and scope

Make Panackelty capable of building useful tools, and make those tools easy to
develop, install and run. The owner's scope decision is preserved in the
[reconciled scope record](../roadmap/records/next-release--agreed-scope-2026-10-06.md#alpha17-purpose-and-scope-18-december-2026).
The [planning reconciliation](../roadmap/records/alpha17-planning-reconciliation.md)
supersedes the older PR snapshots; promotion to `main` remains part of release.

| Area | Current position | Remaining for alpha.17 |
| --- | --- | --- |
| Language ergonomics | ER01–ER14 and decimal interpolation formatting implemented; existing acceptance retained | Repository guide and migration advice delivered; exact-release example acceptance and website integration remain |
| Workers and concurrency | Native-owned cooperative implementation and measured costs accepted on 14 December | Supported-model and host-boundary guide delivered; verify release artifacts. General public worker construction and multicore execution are outside the accepted scope |
| HTML parser and crawler | First version accepted on 18 December with known performance limits; repository references and practical guides merged in PR #934 | Owner review of website draft, installed-consumer release acceptance and publication |
| Other useful programs | The developer-tools and typed HTTP batches supply the retained demonstrations | Exact-release acceptance remains; see the [developer-tools batch](../roadmap/records/developer-tools-examples.md) and [typed HTTP delivery](../roadmap/records/typed-http-exchange.md) |
| Installation and running tools | Functional journey, signed-package delivery, pristine-OS rehearsal, final-package graphical/lifecycle tests and public acquisition passed; startup cost accepted | Cross-version managed update/rollback awaits a second compatible published version; website publication remains |
| Documentation and distribution | Repository installation/application guides exist; HTML/crawl website draft prepared | Repository guide gaps completed; website integration and the cross-repository release sequence remain |

Further language changes, the separate inference/diagnostics assessment and
unfinished broad engineering reviews are deferred. Completed engineering work
keeps its credit; fixes necessary to deliver this scope remain in scope. Do not
reinstate every historical alpha.16 carry-over as an alpha.17 release blocker.
The unmet Beautiful Soup speed target is retained evidence, not an instruction
to reopen accepted parser implementation.

## Work that can proceed before release

- [x] **Discovery/process/build demonstrations:** the [developer-tools batch](../roadmap/records/developer-tools-examples.md) supplies the missing acceptance for GI#167–GI#169 on validated integration. Existing small recipes remain.
- [x] **Typed HTTP demonstration:** the [typed HTTP batch](../roadmap/records/typed-http-exchange.md) completes GI#166 on validated integration, including two independent services, typed request/response codecs, malformed-message rejection and focused source/saved/relocation acceptance.
- [x] **Repository guides:** the [language/concurrency batch](../roadmap/records/alpha17-language-guides.md) covers the accepted ergonomics, migration advice and supported ownership model, with source/saved checks. Website integration and release-artifact acceptance remain separate.
- [x] **Package release integration:** the [macOS delivery batch](../internals/MACOS_RELEASE_DELIVERY.md) connects signed/notarised package verification, checksum/provenance and mandatory asset publication on validated integration.
- [x] **Signing provisioning:** both Developer ID certificates and all seven restricted GitHub environment secrets are configured. Certificate/key matching, bundle reimport and timestamped executable/installer signing probes passed on 21 December. The unpublished full-package rehearsal also passed Apple notarisation, stapling and Gatekeeper, with signed-payload execution in two isolated homes. Final release-job and clean-Mac acceptance remain separate gates.
- [x] **Clean-VM rehearsal:** the unpublished signed package passed graphical installation and administrator authentication on fresh macOS 15.6.1 arm64 with Gatekeeper enabled. Fresh-Terminal PATH discovery, source/saved-bytecode execution, named HTTP dispatch and two distinct OS users passed. Repeat installation, system-only removal and reinstallation preserved both users' files and selections. See the [bounded evidence](../internals/MACOS_RELEASE_DELIVERY.md#clean-macos-vm-rehearsal-21-december-2026); final release bytes and cross-version transitions remain separate gates.
- [x] **Planning-record reconciliation:** the [reconciliation batch](../roadmap/records/alpha17-planning-reconciliation.md) preserves eight unique design/evidence documents and the agreed scope, with current-contract links. Older PRs #787, #788 and #790 are superseded and retired after validated integration.
- [x] **Release candidate preparation:** VERSION, bundled manifests and regenerated
  locks select alpha.17; changelog, platform/runtime requirements and v10
  source-recompilation guidance are prepared. The [candidate acceptance record](ALPHA17_RELEASE_ACCEPTANCE.md)
  distinguishes preparation from exact-source validation and release approval.
  Advertised downloads and installer defaults retain verified alpha.16.

The 22 December [candidate refresh](ALPHA17_RELEASE_ACCEPTANCE.md#candidate-refresh-22-december-2026)
promotes the completed validation-efficiency and project-input cache batches,
PRs #946–#948, from integration baseline `6754982e`. It retains the agreed scope
and final publication gates. The earlier PR #945 validation is recorded as
historical acceptance. The refreshed candidate passed all 33 checks and was
promoted through owner-approved PR #949 to main `1035d897` on 22 December.
Publication-note finalisation is documentation-only; final signed-artifact,
public-acquisition, browser and website acceptance remain open.

The retained useful-program demonstrations are complete on validated integration.
The ergonomics and supported-concurrency repository guides are complete;
installation acceptance and release delivery remain separate gates.

## Guide and example coverage

This is a source/navigation audit, not a new execution result. Reuse retained
acceptance for unchanged programs; run focused checks for revised ones.

| Reader task | Existing material | Concrete gap or release check |
| --- | --- | --- |
| Use the new language syntax | [Specification](../reference/SPEC.md), [implementation register](../roadmap/records/language-ergonomics-implementation.md), contextual HTTP examples | The [ergonomics guide](../guides/LANGUAGE_ERGONOMICS.md) covers ER01–ER14 together, with complete programs, migration advice and explicit cleanup. Tour, recipes and callable guidance are reconciled; release-artifact checks remain |
| Understand concurrency | [Accepted integration record](../roadmap/records/concurrency-integration-acceptance.md), [HTTP guide](../guides/ASYNC_AND_HTTP.md), [crawler guide](../guides/CRAWLING.md) | The [concurrency guide](../guides/CONCURRENCY.md) explains cooperative scheduling, ownership/snapshots, State, cancellation, acknowledgement and limits through supported APIs. Release-artifact checks remain |
| Extract and crawl HTML | [HTML extraction](../guides/HTML_EXTRACTION.md), [crawling](../guides/CRAWLING.md), [public-surface inventory](../internals/HTML_CRAWL_DOC_COVERAGE.md) | Repository delivery complete. Website PR #92 has nine reviewed pages, focused rendering/link tests and phone/desktop layout evidence; owner review and publication remain |
| Install, create, share and run tools | [Installation](../guides/INSTALLATION.md), [projects](../guides/PROJECTS.md), [applications](../guides/APPLICATIONS.md), [toolchains](../guides/TOOLCHAIN.md), [complete journey](../guides/SHARE_A_TOOL.md) | Projects is indexed; release-specific commands, defaults and package contents still need final verification. Website install/toolchain/HTTP pages have not been promoted |
| Exchange typed HTTP messages | [Typed HTTP guide](../guides/TYPED_HTTP.md), complete gateway/greeting project | GI#166 source/saved/relocated acceptance is delivered; match toolchain pins and repeat the relevant consumer checks for release artifacts |
| Discover files | [find_files.panack](../../examples/find_files.panack) | The [developer-tools guide](../guides/DEVELOPER_TOOLS.md) now supplies configurable patterns, exclusions and explicit filesystem/symlink behaviour |
| Run subprocesses | [API recipes](../guides/API_RECIPES.md), [pipe_input.panack](../../examples/pipe_input.panack) and existing host fixtures | Developer-tools acceptance covers success, stdin/stdout/stderr, nonzero/signal exit, spawn failure and cleanup |
| Build a small project | GI#169 acceptance | The developer-tools build operation supplies the complete consumer and clean/repeat/changed-input/failure evidence, with explicit full-rebuild semantics |

## Decisions and external acceptance

- [x] **Managed startup:** the owner accepted the current cost as an alpha.17
  limitation on 21 December, following the [assessment](../internals/MANAGED_LAUNCH_PERFORMANCE.md#alpha17-assessment-21-december-2026).
  Further optimisation is deferred to separately agreed work. [Permission batching](../internals/MANAGED_LAUNCH_PERFORMANCE.md)
  remains implemented. The subsequent [record-helper experiment](../internals/MANAGED_RECORD_VALIDATION.md)
  was rejected: its 10,000-command registry median rose from 0.073 s to 1.197 s.
  Do not restore that helper. Measurements of
  different workloads/runs are not interchangeable performance promises.
- [ ] **Final-package clean Mac:** credentials and clean-VM rehearsal acceptance
  are complete as recorded above. Repeat the applicable Installer, Gatekeeper,
  administrator, fresh-Terminal and lifecycle checks on the final release bytes.
  Existing-installation coexistence and cross-version upgrade/rollback remain
  unverified by the identical-package rehearsal. The VM authorisation does not
  authorise installing an unpublished build as the host's stable toolchain.
- [ ] **Published-version interoperability:** test official acquisition,
  discovery, migration and retained-runtime behaviour with the actual compatible
  published artifacts. Alpha.16 predates the new manager protocol. If testing a
  particular transition needs another compatible published version, record that
  unavailable case and seek an explicit disposition rather than fabricating one
  or claiming local synthetic versions establish public-release compatibility.
- [ ] **Website preview:** obtain owner review of the prepared HTML/crawl pages;
  integrate them into the complete release candidate later. An isolated draft
  is not approval of the eventual full website promotion.

## Planning PR disposition

The [reconciliation record](../roadmap/records/alpha17-planning-reconciliation.md)
lists original heads, preserved documents and superseding decisions. On validated
integration, PRs #787, #788 and #790 are closed without merging their stale
snapshots. No branch is deleted, release approval inferred or open acceptance
issue closed. The reconciled decisions travel to `main` with normal release
promotion.

[Website PR #92](https://github.com/sproates/panackelty-website/pull/92) remains a
draft nine-page HTML/crawl snapshot at core `cbe0425c`. Keep it unpublished until
alpha.17; owner review, release-specific reconciliation and production integration
remain. This documentation reconciliation does not change the website draft.

Dependency-update PR #804 is separate maintenance, not automatically a new
alpha.17 feature gate. Scope PR and design PR reconciliation should not overwrite
later accepted records or change release permissions.

## Release execution checklist

Follow the governing [end-to-end checklist](RELEASE_CHECKLIST.md) and
[release policy](RELEASE_POLICY.md). None of these boxes is completed by this audit.

1. [ ] Close the completion tasks and acceptance decisions above; prepare and
   approve the exact release source and compatibility notes.
2. [ ] Run the required native/compiler/runtime/sanitizer/package release checks
   for that source, then publish and verify versioned artifacts, provenance and
   checksums on supported platforms, including the agreed macOS package route.
3. [ ] Promote and verify installer defaults after public archives are verified.
   Exercise repeat installation, upgrades and explicit versions; retain rollback.
4. [ ] Update, test and publish the browser playground package using the matching
   compiler/VM/stdlib release bundle. Native-only capabilities remain explicitly
   native; leaving the old compiler in the playground needs an owner exception.
5. [ ] Assemble and review the complete website candidate: downloads, installer,
   browser pins, reference/guides, examples and release notes. Propose any changes
   to published articles separately before editing them.
6. [ ] Publish the approved website last, verify deployed bytes and live examples,
   reconcile issues and record final acceptance. Update this Mac's stable install
   to the latest published release using the established verified procedure.

The completion work above uses risk-based focused checks. Whole-project release
validation belongs to the selected release candidate, not every documentation
or example batch. No publication, issue closure or performance acceptance is
implied by preparing this checklist.
