# Decimal formatting implementation

Started 3 December 2026 from `next` at `945989a1`, following the
[agreed contract](../../design/DECIMAL_FORMATTING_CONTRACT.md) published in
[PR #785](https://github.com/sproates/panackelty/pull/785).
This is one coherent compiler, library and runtime delivery. Release allocation
is alpha.17; it does not change the completed ER01–ER14 scope or weights.
No separate issue is assigned to this batch.

Delivery review: [PR #786](https://github.com/sproates/panackelty/pull/786), targeting
`next`. Local acceptance is complete. The owner authorised hosted checks and merge
on 4 December; acceptance takes effect when this PR merges with its exact head green.

## Implementation

`stdlib/format.decimal` accepts the four exact numeric types and compatible
numeric guards. Its canonical declaration has a compiler check; ordinary
functions named `decimal` are unaffected. Named arguments, defaults and evaluation
order use existing call binding. Generic callable references retain the existing
restriction; a concrete pure wrapper supports higher-order calls.

`DecimalPlaces` retains the ordinary guarded-Nat validation boundary, from zero
through 1,000. Rounding constructors are explicitly re-exported from the nominal
`Rounding` type. The private native operation uses exact integer coefficients and
rational remainders. Decimal digit positioning avoids building enormous powers of
ten for tiny values. Runtime operand checks also protect untrusted bytecode.

Both HTTP State examples format uptime to three decimal places. Counting,
concurrency, 503 responses and startup/listen failure policies are preserved.

## Acceptance

Focused tests cover the DF01–DF09 contract: numeric and guarded inputs, rejected
non-numeric inputs, precision bounds, rounding modes and signs, carry and zero,
large exact values, 1,000-place rational output, purity, input preservation,
canonical aliases, named/default calls, evaluation order and callable references.
Native tests check verifier metadata, malformed operand kinds and allocation
failure cleanup. Full local `make check` passed in 854 seconds, including 646
functional transcript assertions, both HTTP State styles and their failure cases,
relocated installation, release smoke and quick start. Focused runs passed 335
checker assertions, 752 native-contract assertions and 2,521 allocation-failure
injections. French locale settings retain the exact expected formatting transcript.

The seed fixed point is `4966b413c9d30b5e049d54967efd123293f4104c187ca61ca207886e31ac2158`;
stages 2–4 agree and the existing stdlib conformance artifact is unchanged.
Source coverage passed with 114 files, 80 sessions and 123 executions, retaining
all previous scope. Every measured source and toolchain hash was checked. The
new formatting wrapper covers all eight executable lines, both functions and
all five branches. Reviewed declaration exclusions follow existing classifications;
no executable exclusion or weaker coverage gate was introduced. All 84 report
integrity tests pass. This working-tree report is local evidence, not published coverage.

This completes the planned implementation batch locally. The accepted merge of
PR #786 into `next` completes the batch; its hosted check and merge records
provide integration evidence.
No release or website publication is included.

## Website follow-up

At the alpha.17 release, the maintainers should document the whole ER01–ER14
ergonomics programme and this separate numeric-to-text API. Follow the
[release-wide documentation scope](next-release--agreed-scope-2026-10-06.md#alpha17-ergonomics-and-website-documentation--4-december-2026),
including references, concepts and complete examples; do not limit the update to
formatted numbers in interpolation. No live website update is selected before release.
Changes to the
published HTTP State article need a separate proposal and rendered review.
Do not promote the API as alpha.16 support. No website or article publication is
authorised by this implementation.

## Performance observations

Same-source compiler builds took 15.65 seconds with the baseline seed and 16.12
seconds with the candidate and produced identical bytecode. These are single local
observations, not a new budget or proof of a regression. The canonical-call check
adds an identity comparison to call checking; ordinary execution is unchanged.
A saved-bytecode probe formatted a 60-digit numerator divided by seven 1,000 times
at 1,000 fractional places in 0.14 seconds, producing 1,060,000 output characters.
Compilation is excluded from that runtime observation. Output cost grows with
integer length and precision; the precision bound is not a total allocation cap.
