# Next release status

The [live status on the integration branch](https://github.com/sproates/panackelty/blob/next/docs/NEXT_RELEASE_STATUS.md) is authoritative.
Copies on other branches or release tags are snapshots, not current progress.

Updated: 29 November 2026. Next release: **v0.1.0-alpha.17 (planned)**. Integration branch: **next**.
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

All unfinished alpha.16 work is explicitly allocated to **alpha.17**: GI#166
Typed HTTP exchanges; GI#167 Recursive file discovery; GI#168 Subprocess examples;
GI#169 Tiny build tool; GI#138/GI#310 Tested guides and examples; GI#170 Inference
and diagnostics assessment; remaining RM#157 Performance review; GI#435 Guard
alternatives; native-interface/compiler decoupling; coverage approach review;
continuing RM#162 Real-program fixes; and [RM#163: Install and run usability](roadmap/records/install-and-run-usability.md).
RM#163 is planned, with implementation not started: simplify installation, project
creation and running third-party programs, retaining locks and reproducibility.
The clean-install HTTP status service is its acceptance case. Completed RM#157/RM#162 batches remain
credited to alpha.16. GI#552 Full API reference and GI#553 Load profiling remain
candidates, not extra commitments.

Previous alpha.17 scope is now **alpha.18**, previous alpha.18 is **alpha.19**,
and previous alpha.19 is **alpha.20**. See the [allocation table](roadmap/records/next-release--agreed-scope-2026-10-06.md#release-boundary-agreed--28-november-2026).
**Stdlib test coverage improvement is complete**, the first accepted alpha.17 task.
All four slices are accepted: SCV1 baseline 15/15, SCV2 measurement 30/30,
SCV3 assertions 40/40 and SCV4 publication 15/15: **100/100 earned**.
All 69 stdlib modules are accounted for; 68 contain executable source.
The integrated report measures 907/1058 lines (85.7%), 290/316 functions (91.8%)
and 780/905 branch outcomes (86.2%), with no unavailable measurements.
These figures include measurement/attribution improvements as well as new tests;
success was behavioural, not a percentage target.

Core PR #721 merged as `c85039c`; [hosted collection 46209316883](https://github.com/sproates/panackelty/actions/runs/46209316883) passed with 78 sessions over 103 production sources. [Publication 46210239490](https://github.com/sproates/panackelty-coverage/actions/runs/46210239490) passed, including live-file verification. The public source provenance identifies that exact core commit.

Final local `make check` passed in 791 seconds, with source/bytecode, native
lifecycle/fault and unchanged-artifact evidence recorded in the
[completed plan](history/stdlib-coverage/STDLIB_COVERAGE_PLAN.md) and
[per-module comparison](history/stdlib-coverage/STDLIB_COVERAGE_RESULTS.md). Explicit subprocess
measurement exclusions remain visible; the broader coverage redesign has not
started. RM#163 remains planned; other alpha.17 allocations are unchanged.

Documentation housekeeping: current guides and reference are indexed in
[Documentation](README.md); completed delivery records and experiments are grouped
in the [archive](history/README.md). This changes navigation, not release scope.

## Selected next programme

[RM#164: Engineering assurance](roadmap/records/engineering-assurance-programme.md),
tracked by [GI#725: Programme tracker](https://github.com/sproates/panackelty/issues/725), is being executed sequentially
during alpha.17 development. E1–E9 cover security reporting, truthful
workflow rules, current documentation, CI evidence, pinned action dependencies,
runtime depth, bounded fuzzing, one compiler-contract extraction and final acceptance.
E1, [GI#726: Private security reporting](https://github.com/sproates/panackelty/issues/726),
is accepted after PRs #737/#738, green focused checks and public policy/settings
verification. Accepted progress is **75/100**. E2,
[GI#727: Truthful contribution and review rules](https://github.com/sproates/panackelty/issues/727),
is accepted after PRs #739/#740 and published-policy verification. E3,
GI#728: Current engineering documentation, is accepted after PRs #741/#742, focused
CI and public MIT detection. E4, GI#729: Honest and proportionate CI results, is
accepted after PRs #743/#744 and inspection of their hosted summaries. E5,
GI#730: Pinned workflow dependencies, is accepted after PRs #745/#746 and successful
non-publishing action smoke on both branches. E6, GI#731: Runtime value-depth
safety, is accepted after PR #748, full local validation and Linux/macOS sanitizer
checks. E7, GI#732: Bounded bytecode fuzzing, is accepted after PR #749 and Linux sanitizer verification; E8 compiler intrinsic-contract extraction is in progress; E9 remains planned.
Other release allocations are unchanged.
