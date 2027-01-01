# B3 completion: composition and diagnosis

GI#310, 1 January 2027. The selected B3 curriculum now has 39 named units,
complementing B2's 28 and the six implemented applications. The
[composition guide](../../guides/COMPOSITION_EXAMPLES.md) adds B3-30–B3-39;
the [current coverage ledger](idiomatic-coverage-current.md) reconciles all 24
strands without treating historical assessments as current missing work.

## Delivered teaching

Five standalone sources cover exact duration/deadline arithmetic, gzip chunks and
errors, raw async stream ownership, and a failing/repaired diagnostic exercise.
A small public-package body-fold project teaches HTTP framing and bounded
accumulation. Retained timing, digest, gzip, testing and diagnostic-client sources
stay canonical. Application guides supply subprocess, publication, State and
crawler composition; they are linked and explained, not copied or counted twice.

The source-diagnostic exercise deliberately fails. Its repaired version performs
a checked boundary conversion to Result. A one-character mutation of the booking
example must fail the existing exact-boundary assertion and exit nonzero. These
are automated adaptation exercises by the implementer, not independent usability
replay or a claim that a newcomer can complete B5 unaided.

## Focused acceptance

`tests/composition_examples.sh` checks:

- New standalone source/saved transcripts, with exact duration and deadline
  boundaries rather than wall-clock timing assumptions.
- Gzip three-byte input, exact/failing expansion budgets, incomplete/invalid data
  and a closed alias. Cleanup preserves the primary and cleanup errors.
- Raw stream wire-byte counts, exact/exceeded response budget, argument refusal,
  fresh invocation after failure and a controlled slow-peer deadline.
- Body folds for Content-Length, chunked and connection-close responses; 404
  remains a response, while malformed/truncated or oversized bodies fail.
- The retained diagnostic client's HTTP/status contract and the existing
  wrong-host private-CA fixture's TLS detail assertions.
- Matching source/saved runtime frames, the checked repair, retained transcript
  examples and source/saved failure of the mutated boundary test.

The manual `application=composition` profile runs this gate on Linux and macOS,
plus documentation, workflow and inventory checks. No full verification is
selected. The ordinary functional runner still owns the unchanged retained
example transcripts. New nested teaching sources and the peer-dependent project
are selected explicitly by the composition gate, not added to the standalone
no-argument transcript inventory.

The compiler seed, VM, libraries and six applications are unchanged. Reuse the
accepted revisions listed in the coverage ledger. No additional parser, crawler,
worker or numerical semantics are introduced. New gzip data/output and HTTP body
budgets are tiny and fixed; the raw stream counts without accumulating its input.
There is no new performance experiment or wider throughput claim.

## Completion boundary

This completes the selected B3 teaching batch, not the whole examples programme.
B5 independent task replay, release-specific documentation handover and separate
API-gap decisions remain. No website publication, release or non-alpha acceptance
is claimed. Website follow-up is the existing GI#310 curriculum/application
handover after release selection; these checkout-only sources must not be
advertised as present in the alpha.20 archive.

Local focused execution passed the complete composition gate, documentation/link
checks, workflow routing, fixture inventory and mutation checks, harness layout
and whitespace review. The delivery PR carries exact-head Linux/macOS hosted
evidence. The primary implementer reviewed the sources and records; this is not
an independent usability study.
