# Next release status

**Install/run correction, 19 December:** RM#163 now centres on one PATH command,
`panack`, with installer-managed shell integration and independent application
installation, named invocation, runtime selection and update/removal. Users do not
initialise a project or write manifests to use someone else's tool. The
[revised design](roadmap/records/install-and-run-usability.md) is not yet implemented.

**Current alpha.17 scope, 18 December:** useful tools that are easy to develop,
install and run. Ergonomics, accepted native-owned cooperative concurrency and
first-version parser/crawler implementation are complete. RM#163 is now in design;
its implementation, retained practical-program gaps, guides and release acceptance
are the remaining delivery work. The [current scope decision](roadmap/records/next-release--agreed-scope-2026-10-06.md#alpha17-purpose-and-scope-18-december-2026)
supersedes older blanket carry-over and unallocated statements below. Further
language expansion, the separate inference/diagnostics assessment and broad
engineering reviews do not block alpha.17. Website publication waits until release.

The [live status on the integration branch](https://github.com/sproates/panackelty/blob/next/docs/NEXT_RELEASE_STATUS.md) is authoritative.
This main-branch copy is a snapshot. Read the linked next copy for current progress.

Updated: 4 December 2026. Next release: **v0.1.0-alpha.17 (planned)**. Integration branch: **next**.
Native release: **v0.1.0-alpha.16**, published and verified. The default installer and matching browser v0.4.2 are also published and verified. The complete rollout is finished: website publication and live verification passed.

The owner closed alpha.16 scope around completed work on 28 November. The
[release acceptance checklist](releases/ALPHA16_RELEASE_ACCEPTANCE.md) records the
completed delivery gates. Browser v0.4.2 subsequently added the reviewed anonymous-function, closure and
State playground examples (browser PR #20, website PR #82). The [implementation snapshot](history/alpha16/ALPHA16_IMPLEMENTATION_STATUS.md)
preserves detailed test and integration evidence.

## Completed baseline: alpha.16

| Work | State |
| --- | --- |
| VM optimisation batches | Accepted and integrated; bytecode remains v9. |
| Compiler optimisations and persistent incremental compilation | Accepted and integrated. |
| Ordinary/async stdlib redesign and documentation (RM#162, AS1–AS5) | Accepted, 100/100; website PR #77 published. |
| Anonymous functions, closures, State and combined examples (RM#162, CS1–CS4) | Accepted, 100/100; core PRs #701–#709 and website PR #80. |
| Exact-source native release validation and public packages | PR #710 merged after local validation (761 seconds) and all hosted gates passed, including one unchanged-source macOS retry. Release workflow 46098177472 succeeded. All eight public assets match GitHub digests and release provenance; both target package jobs and macOS public acceptance passed. |
| Default installer promotion and public-artifact acceptance | PR #711 merged as `2fa1da4` after every hosted gate passed, including Linux and macOS public installer acceptance. The public main installer is byte-identical to the tested script and defaults to alpha.16. |
| Matching browser playground package | Browser v0.4.1 is published after PRs #16–#19 and workflow 46106558913. Its public archive, asset digests, compiler seed and core manifest match the verified alpha.16 inputs. Runtime contracts and all three browser engines passed. |
| Website promotion and live verification | Website PR [#81](https://github.com/sproates/panackelty-website/pull/81) merged as `0ced1655`. Exact-head checks 46125684113 and publication 46126200959 passed. Live bytes/provenance, pages and alpha.16 playground execution are verified; the closure/State example returned `1`, `2`, `2`. The release is complete. |

## Alpha.17 scope

The owner confirmed on 4 December that completed ER01–ER14 ergonomics and exact
decimal formatting are included in alpha.17. Document the complete programme on
the website at release, after the supporting toolchain is published; no early
website or article update is selected. The [release record](roadmap/records/next-release--agreed-scope-2026-10-06.md#alpha17-ergonomics-and-website-documentation--4-december-2026)
sets out the full reference, guidance and example scope.


The 18 December scope retains GI#166 typed HTTP exchanges, GI#167 file discovery,
GI#168 subprocess examples, GI#169 tiny build tool and GI#138/GI#310 practical guides.
[RM#163: Install and run usability](roadmap/records/install-and-run-usability.md) is
in design, with implementation not started. Completed engineering work stays
credited. The separate GI#170 assessment and unfinished broad reviews are deferred
to alpha.18; further unselected language work retains its later allocation.

Previous alpha.17 scope is now **alpha.18**, previous alpha.18 is **alpha.19**,
and previous alpha.19 is **alpha.20**. See the [allocation table](roadmap/records/next-release--agreed-scope-2026-10-06.md#release-boundary-agreed--28-november-2026).
RM#163 and the carried allocations retain their existing acceptance boundaries.
The selected engineering programme is recorded below; its implementation has not started.

## Selected next programme

[RM#164: Engineering assurance](roadmap/records/engineering-assurance-programme.md),
tracked by [GI#725: Programme tracker](https://github.com/sproates/panackelty/issues/725), is planned for sequential
execution during alpha.17 development. E1–E9 cover security reporting, truthful
workflow rules, current documentation, CI evidence, pinned action dependencies,
runtime depth, bounded fuzzing, one compiler-contract extraction and final acceptance.
All are planned at 0%; weighted progress is **0/100**. Start with
[GI#726: Private security reporting](https://github.com/sproates/panackelty/issues/726). Other release allocations are
unchanged. No implementation or setting change is claimed by this plan.

## Syntax improvements, updated 3 December 2026

The owner selected [RM#181](roadmap/records/syntax-improvement-programme.md)
for programme design. Implementation and behavioural acceptance are complete on `next` through
PRs #780–#784, ending at `945989a1` on 3 December 2026. The
[implementation register](https://github.com/sproates/panackelty/blob/945989a10780a4b6cd966e90de9666b7b6e1f3dc/docs/roadmap/records/language-ergonomics-implementation.md)
records ER01–ER14, the provisional 100/100 accepted baseline and validation evidence.
These features are unreleased; alpha.16 does not support the new syntax.
Release allocation is alpha.17. The separate [decimal formatting contract](design/DECIMAL_FORMATTING_CONTRACT.md)
is agreed, with implementation and DF01–DF09 acceptance pending. No finally or
automatic cleanup is introduced.
The integration-branch release summary remains authoritative for delivered work.
This record does not expand alpha.17 scope.
