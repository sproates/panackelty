# Shared preparation for the remaining HTML suites

26 December 2026. The owner selected the eight-suite implementation proposed by
the [bounded validation diagnosis](VALIDATION_COST_DIAGNOSIS_2026_12.md), with
focused checks and no full verification. This batch changes validation tooling
and entry wrappers, not the HTML parser, compiler or VM implementation.

## Workload and preparation

References, text, script, open tags, tree, topology, attributes and page structure
now join the existing two-worker pool. Their old serial Makefile recipes are
removed, so each leaf executes once. The complete pool grows from 34 to 42 leaves.
The tree leaf retains its real-site and additional-corpus child suites.

The shared HTML driver imports 53 programs, up from 36. Seventeen mechanical
entry wrappers expose the existing program bodies with explicit arguments;
standalone `main` forwards the original host arguments. Reversing those wrappers
reproduces all 17 original source files byte for byte, including the topology
profile's explicit argument handoff. Assertions, expected counts, fixture hashes,
oracle mutations and diagnostic strings are unchanged.

Each selected program executes through the source launcher and verified saved
bytecode, in separate processes. Compilation is shared; runtime results are not.
The driver preserves topology backend/count arguments, wrong-fragment cases,
generator check/mutation flags and expected nonzero statuses.

The references suite shares its two immutable generators. Its generated fixture
is compiled separately and re-executed after changing the expected data, so it
still detects a stale cache or a weak oracle. Real-site project checks keep their
project descriptor/import boundary, source and saved execution, wrong-oracle
failures and exact output checks. The existing per-entry cache spans the pool and
nested scripts, then is deleted at the end of the run. No persisted cache or
cached test outcome is added.

The tokenizer remains in its existing cheap serial recipe. Direct leaf-script
entry points and `RUNTIME_VALIDATION_PREPARED=0` still use standalone programs.
The separate `tests/html_check.mk` retains its explicit standalone core route;
this batch optimises the normal functional group runner and its focused selectors.

## Focused selection and regression contracts

`make functional-groups` still defaults to the complete pool. Set
`RUNTIME_VALIDATION_GROUP=html` for its 36 HTML leaves, excluding worker/crawler
tests, or `RUNTIME_VALIDATION_GROUP=foundations` for the eight newly pooled leaves.
The manual profile workflow forwards the same selection and defaults to `all`.
Its existing exclusive opt-in, platform matrix, artifact retention and worker
limit are retained. No automatic profiling trigger is introduced.

Regression contracts independently enumerate the 42 complete leaves and the
eight foundations, check HTML selection excludes the six worker/crawler leaves,
and exercise serial/two/four-worker scheduling, bounded concurrency, leaf failure
propagation, preparation/verification failure before scheduling and temporary
cache cleanup. A four-worker contract test is not performance acceptance for
four workers; measured acceptance retains two.

The shared-driver contracts enumerate 53 unique selectors, verify source/saved
dispatch and copied-bytecode behaviour, check generator fallback outside the
tests directory, preserve multiple arguments and propagate failure statuses.
The existing real-compiler cache tests retain dependency-change and invalid-source
refusal. No parser conformance or source-coverage percentage is added by this work.

## Acceptance boundary

Acceptance covers the complete HTML selection, all eight foundations with shared
preparation disabled, and a matched two-worker foundations comparison including
preparation. Focused hosted HTML execution checks Linux and macOS. Results and
limits are recorded below when observed; the complete runtime suite is not run
solely to refresh the earlier 43/62-minute totals.

GI#106 and the under-30-minute complete-validation goal remain open. Any selected
group improvement is distinct from total release duration. There are no installed
API, release asset or website changes and no new parser/crawler scope.

## Local evidence

The initial complete 36-leaf HTML run passed 33 leaves and exposed three harness
migration failures. The references fixture inherited a bootstrap-root assignment
across a shell-function call; three saved negative-oracle invocations in tree and
attributes still used the old command form. Subshell-scoped generator settings
and explicit saved selectors correct those errors. The failed aggregate is not a
pass. Its successful, unchanged leaves remain valid evidence.

After those corrections, all eight foundations passed with shared preparation in
93.62 seconds wall time on the development Mac, including compilation and native
bytecode verification. Tree retains its real-site and additional-corpus children.
The same eight suites also passed with shared preparation disabled.

| Local run, two workers | Wall time |
| --- | ---: |
| Standalone programs, per-entry cache | 254.41 s |
| Shared preparation, per-entry cache | 93.62 s |

This single development-Mac pair saves 160.79 seconds (63.2%) and includes fresh
shared preparation in the candidate time. Both routes execute the same suites
and negative cases. It isolates shared preparation with the pool already at two
workers; it does not measure the additional benefit of moving the old serial
recipes into that pool. It is not a hosted or whole-validation timing estimate.

The first hosted attempt stopped in scheduling contracts on both platforms,
before HTML acceptance: the workflow's selected group was inherited by a
default-selection assertion. The test now clears inherited group and worker
settings before exercising explicit selections. It passed locally with the
hosted environment reproduced. The corrected focused hosted run passed on both platforms.

Scheduling/inventory contracts, shared dispatch/fallback contracts, real-compiler
cache invalidation, CI routing, workflow YAML, repository layout and documentation
checks passed. The reverse-wrapper identity check also passed for all 17 programs.
These checks do not replace a complete-validation performance measurement.

The local pair used `sh tests/run_validation_groups.sh foundations`, first with
shared preparation and then with `RUNTIME_VALIDATION_PREPARED=0`. Both used the
default two workers and per-entry reuse, with a fresh disposable cache per run.
The implementation is commit `709a3a6507d8d0e23687b1465b1850a0141acb80`;
`46e2502a` changes only the scheduling contract's environment isolation. Later
record-only edits do not change the measured programs or harness.

## Hosted acceptance

[Run 51970687755](https://github.com/sproates/panackelty/actions/runs/51970687755)
passed on exact code revision `46e2502a81762c4eea4b0ce475b68d677cb82912`.
Both artifacts record `group=html`, `workers=2` and `reuse=1`; each has 36
HTML leaf rows, all status zero. Scheduling, shared dispatch, source/saved
assertions, negative oracles and real-compiler cache invalidation passed.

| Hosted observation | Linux x86-64, Ubuntu 22.04 | macOS ARM64, macOS 15 |
| --- | ---: | ---: |
| Complete selected HTML pool, including shared preparation | 687 s | 628 s |
| Clean selected target, including native/tool prerequisites | 728 s | 665 s |
| Largest leaf: existing HTML handles | 434 s | 420 s |
| Tree leaf, including real-site/additional children | 100 s | 82 s |

These are current selected-workload observations, not a matched hosted before/after
comparison. Leaf timings overlap within the pool and must not be added to its
wall time. The clean selected target excludes workflow setup, scheduling contracts
and the subsequent cache-invalidation check. The retained artifacts contain the
full profile, invocation records and runner image/compiler metadata.

The later completion-record commit changes only informational Markdown. Its
documentation/link checks pass; code acceptance is reused from the revision above.
PR #979 merged as `4d152ef146f7a04ce2d1dfbc712af84ea3a9da9f`, with its
validated tree unchanged. No full
verification was run, no assertions were removed, and GI#106 remains open.
