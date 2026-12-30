# Nightly compiler fixture review, 30 December 2026

The bounded review of [nightly 52505991568](https://github.com/sproates/panackelty/actions/runs/52505991568)
uses existing logs. Workflow revision: `852a62309ba7db34373ca246a0cfcedc224dfbd2`.
Resolved and tested source: `079d27a05758ed4588a555c5d3807b464dbcd60e`.
These are distinct; the tested source predates alpha.20 preparation.

| Cause | Affected lanes | Correction |
| --- | --- | --- |
| `compiler_skeleton` stdout mismatch | Source/bytecode conformance, runtime, instrumented runner and coverage | Add the four documented runtime-diagnostics/project-map usage lines to the fixed transcript; retain exact comparison. |
| Typed nominal declarations `257/256` | Shared compiler preparation on Linux/macOS | Reproduced on current next. Split the eight suites into two shared artifacts and remove an unused driver import from module-binding tests. Retain the v10 limit and every assertion. |
| Browser bundle missing `failure_report.h` | Compiler harness | Already fixed during alpha.20 preparation; reuse that correction and run the complete portable-bundle inventory regression. |

The runtime failure is not another observed crawler-pacing or process-group race.
Launch traces include deliberate negative tests; they do not override the explicit
fixture mismatch. Earlier [launch investigations](nightly-launch-resilience.md)
remain evidence for those separate defects. Bootstrap and VM/oracle sanitizer
lanes passed. Failed lanes supply neither complete timing nor acceptance of work
after their first failure.

## Correction and prevention

Five compiler suites share the original artifact. Module bindings, loader
confinement and package-source limits share a second artifact. Both are prepared
once before worker execution; each suite still runs in a separate VM. Standalone
entry points remain available. No production compiler, bytecode format, timeout
or assertion is changed.

The manual Validation profile's `nightly_compiler_contracts` selection runs all
eight affected suites, the source/bytecode CLI fixture, both dispatcher/cache
regressions, browser inventory and workflow contracts on Linux/macOS. Other jobs
are excluded. Use this focused route for CLI usage or shared-test import changes;
it is not a full-verification replacement. Local command:
`sh tests/nightly_compiler_contracts.sh`.

Local acceptance passes 4,656 assertions across the eight real suites and four
CLI-fixture assertions. Both dispatchers retain tests for fresh execution, injected
failure, direct/transitive invalidation, unknown selection, corrupt/incomplete
cache recovery and missing imports. The original combined program fails locally
with the same `257/256` diagnostic. Final hosted evidence is recorded in the PR.
Whole-nightly acceptance awaits the next scheduled run; no full verification or
nightly rerun is requested. GI#106 performance acceptance remains open.

Website impact: none. Published behaviour is unchanged; these are test preparation
and expectation corrections.
