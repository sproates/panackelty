# Alpha.17 release readiness

Checked 20 December 2026 against core `cbe0425c` and website draft
[PR #92](https://github.com/sproates/panackelty-website/pull/92), head `61860c9`.
This is the current completion checklist, not release approval. Alpha.16 remains
the latest published native release. No release artifacts were built or tested
by this documentation audit.

## Agreed purpose and scope

Make Panackelty capable of building useful tools, and make those tools easy to
develop, install and run. The owner's scope decision is recorded in
[PR #787](https://github.com/sproates/panackelty/pull/787); its publication to
`main` is still pending. This record applies that existing decision to `next`.

| Area | Current position | Remaining for alpha.17 |
| --- | --- | --- |
| Language ergonomics | ER01–ER14 and decimal interpolation formatting implemented; existing acceptance retained | Complete release-facing guides and migration advice, then exact-release example acceptance |
| Workers and concurrency | Native-owned cooperative implementation and measured costs accepted on 14 December | Explain the supported model and native/browser boundaries; verify release artifacts. General public worker construction and multicore execution are outside the accepted scope |
| HTML parser and crawler | First version accepted on 18 December with known performance limits; repository references and practical guides merged in PR #934 | Owner review of website draft, installed-consumer release acceptance and publication |
| Other useful programs | Existing HTTP, filesystem and process examples provide building blocks | Reconcile and finish the retained typed HTTP, configurable file discovery, subprocess and tiny-build-tool demonstrations against their issue acceptance |
| Installation and running tools | Functional author/recipient journey integrated through PR #931; recovery, updates and exact runtime acquisition implemented | Startup acceptance, signed package delivery, clean-Mac graphical acceptance and published-version interoperability |
| Documentation and distribution | Repository installation/application guides exist; HTML/crawl website draft prepared | Finish guide gaps and website promotion, then complete the cross-repository release sequence |

Further language changes, the separate inference/diagnostics assessment and
unfinished broad engineering reviews are deferred. Completed engineering work
keeps its credit; fixes necessary to deliver this scope remain in scope. Do not
reinstate every historical alpha.16 carry-over as an alpha.17 release blocker.
The unmet Beautiful Soup speed target is retained evidence, not an instruction
to reopen accepted parser implementation.

## Work that can proceed before release

- [ ] **Practical demonstrations:** map existing programs and tests to
  [GI#166](https://github.com/sproates/panackelty/issues/166),
  [GI#167](https://github.com/sproates/panackelty/issues/167),
  [GI#168](https://github.com/sproates/panackelty/issues/168) and
  [GI#169](https://github.com/sproates/panackelty/issues/169), all open at this
  audit. Deliver only missing acceptance, with a complete runnable program and
  focused source/saved-bytecode checks for each. Existing APIs are not evidence
  that the complete demonstrations are accepted.
- [ ] **Guides:** complete the gaps in the inventory below. Use the implemented
  language and public APIs, retain explicit recovery/cleanup, and test complete
  examples. Do not introduce a finally block or imply general worker creation.
- [ ] **Package publication:** connect the existing
  `scripts/macos/build-package.sh` to an approved release-delivery path, including
  signed/notarised package verification, checksum/provenance and asset upload.
  The current `.github/workflows/release.yml` uploads tar archives only and does
  not invoke this builder. Its signed mode exists; unsigned local package tests
  are not release evidence. Credential availability has not been inspected by
  this audit and must be established without printing secrets.
- [ ] **Planning-record reconciliation:** preserve unique reviewed material from
  the open planning PRs before retiring or merging them; see the disposition
  table below. Do not merge stale status text over current completion records.
- [ ] **Release candidate preparation:** confirm supported platform/runtime
  requirements, v10 compatibility and source-recompilation guidance; prepare
  VERSION, changelog and release notes in the release PR. Keep advertised
  downloads and installer defaults on the verified published release meanwhile.

Recommended first completion batch: the file-discovery and subprocess
demonstrations together with their small build-tool consumer. Reuse existing
examples and process/filesystem APIs; establish the precise matching and rebuild
rules before implementation. Typed HTTP exchange is a separate bounded example,
not a new RPC framework. Size and implementation gaps need that focused inventory;
this audit does not assert all four programs are absent.

## Guide and example coverage

This is a source/navigation audit, not a new execution result. Reuse retained
acceptance for unchanged programs; run focused checks for revised ones.

| Reader task | Existing material | Concrete gap or release check |
| --- | --- | --- |
| Use the new language syntax | [Specification](../reference/SPEC.md), [implementation register](../roadmap/records/language-ergonomics-implementation.md), contextual HTTP examples | The [language tour](../guides/LANGUAGE_TOUR.md) still says interpolation accepts only variables; [API recipes](../guides/API_RECIPES.md) retains the old local-binding advice. Add a coherent ergonomics guide covering the full accepted feature set, not decimal formatting alone |
| Understand concurrency | [Accepted integration record](../roadmap/records/concurrency-integration-acceptance.md), [HTTP guide](../guides/ASYNC_AND_HTTP.md), [crawler guide](../guides/CRAWLING.md) | A concise user guide should explain cooperative scheduling, ownership/copying, cancellation and limits through supported APIs. Internal implementation records are not the user guide |
| Extract and crawl HTML | [HTML extraction](../guides/HTML_EXTRACTION.md), [crawling](../guides/CRAWLING.md), [public-surface inventory](../internals/HTML_CRAWL_DOC_COVERAGE.md) | Repository delivery complete. Website PR #92 has nine reviewed pages, focused rendering/link tests and phone/desktop layout evidence; owner review and publication remain |
| Install, create, share and run tools | [Installation](../guides/INSTALLATION.md), [projects](../guides/PROJECTS.md), [applications](../guides/APPLICATIONS.md), [toolchains](../guides/TOOLCHAIN.md), [complete journey](../guides/SHARE_A_TOOL.md) | Add Projects to the guide index; release-specific commands, defaults and package contents still need final verification. Website install/toolchain/HTTP pages have not been promoted |
| Exchange typed HTTP messages | [HTTP playbook](../guides/HTTP_PLAYBOOK.md), stateful HTTP examples | GI#166 requires two independent services, a typed round trip and rejection of a malformed/incompatible message. Existing stateful-server acceptance alone does not establish this |
| Discover files | [find_files.panack](../../examples/find_files.panack) | Existing sorted recursive suffix search is a starting point. GI#167 asks for configurable include/exclude patterns and explicit filesystem/symlink behaviour |
| Run subprocesses | [API recipes](../guides/API_RECIPES.md), [pipe_input.panack](../../examples/pipe_input.panack) and existing host fixtures | Map success, stdin/stdout/stderr, nonzero exit, spawn failure and cleanup to GI#168 before claiming completion |
| Build a small project | GI#169 acceptance | Identify or supply a complete discovery/process consumer and clean/repeat/changed-input/failure evidence. No dedicated tiny-build-tool example was identified in this audit |

## Decisions and external acceptance

- [ ] **Managed startup:** the owner must accept the measured cost or select a
  further bounded design. [Permission batching](../internals/MANAGED_LAUNCH_PERFORMANCE.md)
  remains implemented. The subsequent [record-helper experiment](../internals/MANAGED_RECORD_VALIDATION.md)
  was rejected: its 10,000-command registry median rose from 0.073 s to 1.197 s.
  Do not silently restore that helper or call startup accepted. Measurements of
  different workloads/runs are not interchangeable performance promises.
- [ ] **Signing and clean Mac:** establish signing/notarisation access and a
  clean supported Mac for real Finder/Installer and Gatekeeper acceptance,
  administrator interaction, fresh-terminal PATH discovery, coexistence,
  upgrade/removal and rollback. Sandbox package activation is supporting evidence,
  not a substitute. This audit authorises neither credential changes nor system
  installation of an unpublished build.
- [ ] **Published-version interoperability:** test official acquisition,
  discovery, migration and retained-runtime behaviour with the actual compatible
  published artifacts. Alpha.16 predates the new manager protocol. If testing a
  particular transition needs another compatible published version, record that
  unavailable case and seek an explicit disposition rather than fabricating one
  or claiming local synthetic versions establish public-release compatibility.
- [ ] **Website preview:** obtain owner review of the prepared HTML/crawl pages;
  integrate them into the complete release candidate later. An isolated draft
  is not approval of the eventual full website promotion.

## Open planning PR disposition

Read on 20 December; none is closed or merged by this audit. Their stale summaries
do not override current implementation acceptance.

| PR | Current role | Required disposition |
| --- | --- | --- |
| [#787: alpha.17 scope](https://github.com/sproates/panackelty/pull/787), targets main | Records the owner's narrower release purpose | Preserve the agreed scope, refresh stale statements and use the existing main-specific approval rule. This readiness record does not approve its merge |
| [#788: installation design](https://github.com/sproates/panackelty/pull/788), targets next | Reviewed design predating implementation | Its `docs/design/INSTALL_CREATE_RUN.md` is absent from current next. Preserve useful design decisions with implemented/superseded annotations before deciding whether to merge a reconciled PR or retire it |
| [#790: HTML/crawl design](https://github.com/sproates/panackelty/pull/790), targets main | Historical design/probes with obsolete progress claims | Some design/probe records, including representation-choice and original toolkit design, are absent from next. Inventory unique material before archival; do not close it merely because implementation is accepted |
| [Website #92](https://github.com/sproates/panackelty-website/pull/92), draft | Current nine-page HTML/crawl snapshot at core cbe0425c | Keep unpublished until alpha.17; owner review, release-specific reconciliation and production integration remain |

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
