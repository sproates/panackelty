# Next release status

The [live status on the integration branch](https://github.com/sproates/panackelty/blob/next/docs/NEXT_RELEASE_STATUS.md) is authoritative.
This main-branch copy is a snapshot. Read the linked next copy for current progress.

Updated: 28 November 2026. Next release: **v0.1.0-alpha.17 (planned)**. Integration branch: **next**.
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
Release allocation remains unagreed. The separate [decimal formatting contract](design/DECIMAL_FORMATTING_CONTRACT.md)
is agreed, with implementation and DF01–DF09 acceptance pending. No finally or
automatic cleanup is introduced.
The integration-branch release summary remains authoritative for delivered work.
This record does not expand alpha.17 scope.

## Additional active design, updated 14 December 2026

The [implementation-readiness checkpoint](roadmap/records/html-crawl-implementation-readiness.md)
continues the HTML/crawl design against the accepted concurrency foundation on
`next`. It proposes a typed two-handler API, consolidates lifecycle contracts
and sequences delivery from an independently useful offline HTML toolkit through
bounded crawling and comparative acceptance. Real HTTP owner integration remains
work for the crawler. The proposals are not accepted implementation; the
original HTML/crawl weights and 0/100 accepted delivery are unchanged.
The review follow-up addresses both contract findings and the sequencing
suggestion: explicit transport eligibility/rejection, conditional shared-fetch
acceptance and independent offline HTML gates. These are documentation changes;
the proposed API and runtime acceptance cases have not been executed.
The [parser profile proposal](roadmap/records/html-parser-profile.md) adds concrete
recommendations for standards coverage, strict/recovery behaviour, diagnostics,
document/fragment ownership and reproducible corpus inputs. The next bounded
preparation is a representation/options probe and corpus inventory. Parser
implementation has not started and accepted progress remains unchanged.
Parser review findings are addressed in the draft: processing-instruction nodes
and their query semantics, a pinned standards revision, and separate deterministic
selector budgets/errors now have explicit acceptance cases. No runtime test or
implementation completion is claimed by those corrections.
The [representation/options probe](roadmap/records/html-representation-probe.md)
now passes basic immutable-value behaviour in source and saved v10. It also
demonstrates that ordinary public records cannot meet the proposed opaque-handle
contract unchanged. The [corpus inventory](roadmap/records/html-parser-corpus-inventory.md)
records 76 verified files and 110 pending case classifications. No parser has
been implemented or run against those cases; the programme denominator and
accepted completion remain unchanged.
The [representation comparison](roadmap/records/html-representation-choice.md)
now records source/saved-v10 closure results and recommends module-private
representation for the eventual exported value types. Exact visibility semantics
and spelling remain design work; internal tokenizer/diagnostic implementation
need not wait for that public API decision. The pending-spec tokenizer fixture is
explicitly applicable against the pinned standard, without changing corpus counts.

[RM#191: HTML toolkit and crawling framework](roadmap/records/html-toolkit-and-crawler-design.md),
tracked by [GI#789](https://github.com/sproates/panackelty/issues/789), is
**in progress in the design phase**. The first draft records the HTML/query APIs,
permissive and strict parser modes, crawler scope, language-gap approach and
comparison goals against Beautiful Soup and Scrapy. Implementation has not
started; accepted contribution is 0/100 on its own provisional scope baseline.
Release allocation is unagreed. This is a separate active design item and does
not change alpha.17's scope or release progress denominator.
Package names `html` and `crawl` are agreed. The combined page-handler proposal
and its typed emission/follow-up interface have received design review, which
supports the architecture. Bounded scheduling, errors, delivery semantics and
handle lifetimes remain proposed. Supporting native concurrency is accepted;
the crawler adapter and its real HTTP acceptance remain outstanding.
An admission/backpressure proposal now defines queued/skipped outcomes, explicit
frontier limits and independent sink progress for discussion. No implementation
or design-acceptance credit is added by this proposal.
The admission review distinguishes temporary working-queue pressure from genuine
hard limits and requires successful-pressure probes. The default stop/drain
policy is still awaiting agreement.
