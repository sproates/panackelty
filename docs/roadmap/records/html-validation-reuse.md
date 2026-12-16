# Reusing compilation during HTML validation

RM#191 / GI#789, 16 December 2026. HTML validation repeatedly compiled unchanged
programs, including the saved-page extractor for each fixture and error case.
Standalone suites could also be repeated inside their parent document/recovery
launchers. This made validation dominate otherwise bounded implementation work.

The 16 existing HTML suite launchers now enable the compiler's existing validated
cache in a fresh private directory beneath each suite's temporary workspace.
Parallel suites never share caches. Cleanup removes the cache with the suite.
All existing program invocations, assertions, artifact verification, source/saved
comparisons, generated-oracle mutations and error-path checks remain unchanged.
The cache stores compilation artifacts, never program results. Source/import,
compiler/VM and context checks decide reuse; runtime arguments and fixture files
are consumed afresh. Existing confinement can decline reuse for temporary source
projects, in which case the normal compilation path remains available.

`make -f tests/html_check.mk -j4 OUTPUT=build/html-check-NEW` runs the full focused
cycle once, using the current built native toolchain. It groups native coverage,
document suites, recovery suites and remaining component suites independently.
Existing parent launchers retain ownership of their nested suites. Orchestration
checks verify the unique invocation set, failure propagation in every group,
stopping the serial group after failure, paths containing spaces and rejection
of an existing output directory. No global build, compiler, VM or CI logic changes.

Independent review found no blocking defect and requested explicit documentation
of the built-toolchain prerequisite and possible cache fallback. Both are recorded
in the component guide.

## Evidence

A direct extractor probe on the same toolchain took 24.43 seconds for its first
source invocation and 0.05 seconds for the next invocation with a different
fixture. Cache tracing confirmed a stored compilation followed by a validated
source-input hit. Both complete outputs matched their independent fixtures.
These are individual invocation timings, not a whole-suite speedup claim.

All 465 native assertions pass, as do the runner failure/isolation contracts,
shell syntax, documentation and layout checks. The final acceptance cycle runs
all retained HTML assertions and corpora using the new runner.
[PR #865](https://github.com/sproates/panackelty/pull/865) records its final result
and elapsed time, plus exact-head hosted integration checks. Delivery takes
effect only after those gates pass and the PR merges into `next`. Compiler/runtime behaviour and parser performance are unchanged;
this work reduces validation overhead. Whole-project acceptance, parser conformance
and the existing parser performance questions remain outside this change.

This is an internal development workflow improvement. No installed API, release
allocation or website publication changes are required. Parser, query and crawler
milestones remain as recorded in the [milestone register](html-crawl-milestones.md).
