# HTML tokenizer foundation

RM#191 / GI#789, started 14 December 2026. This implements the first internal
scanner batch following the [design checkpoint](https://github.com/sproates/panackelty/blob/7daba5eef0f976699e53cdc9c4b6c23929de0c11/docs/roadmap/records/html-representation-choice.md).
The design remains in draft PR #790; this development delivery targets `next`.
It doesn't publish the proposed `html` API or require a new opacity feature.

## Delivered behaviour in this branch

The pure [comment scanner](../../../src/html/comment.panack) consumes one
`<!--` comment using all comment-state transitions, including malformed endings,
nested-comment recovery and EOF. Its private cursor normalises line breaks,
tracks original UTF-8 spans and Unicode-scalar positions, and reports input
control/noncharacter diagnostics. Strict mode stops on the first error;
permissive mode returns counted, bounded diagnostic detail. Explicit input,
output and deterministic-work limits fail with structured errors. A binary-carry
builder avoids repeated concatenation of the entire growing token.

The [component contract](../../../src/html/README.md) defines units, zero limits,
input conversion limits and unconsumed suffix behaviour. This is one token scanner,
not a complete tokenizer, document parser, exported package or crawler.

## Validation and performance

- Forty focused checks cover transitions, normalisation, supplementary Unicode,
  error ordering, zero/capped diagnostic detail, strict failure, exact work
  boundaries, byte-based limits, independent calls and a 4,608-byte Unicode body.
- All 198 [pinned comment cases](../../../tests/fixtures/html_tokenizer/README.md)
  pass token text/end-offset assertions; the 183 supplied diagnostic expectations
  also pass with an explicit UTF-16-to-scalar coordinate adaptation.
- Source and saved-v10 executions agree. The verifier accepts both saved test
  artifacts. An incorrect expected token is required to fail the corpus harness.
- Local full `make check` and hosted integration validation are pending at this
  checkpoint. No compiler/VM/standard-library implementation changed, so the
  existing bootstrap seed is retained; the full suite still checks integration.

The scanner is new opt-in internal code and isn't loaded by existing compiler or
VM workloads. No existing execution path changes. Work accounting and the
large-comment correctness case bound the implemented algorithm, but aren't a
parser throughput or peak-memory benchmark. Broader parser measurements remain
required before accepting the offline toolkit; no speed comparison is claimed.

## Programme state and next batch

HTML implementation has started. The original provisional weights remain:

| Area | Weight | State | Accepted completion | Earned |
| --- | ---: | --- | ---: | ---: |
| Design and capability probes | 10 | Design/probes recorded; public representation decision open | 0% | 0 |
| Parsing, document model and diagnostics | 25 | Internal comment scanner implemented; integration pending | 0% | 0 |
| Navigation, selectors and extraction | 20 | Design scope | 0% | 0 |
| Crawl orchestration and item delivery | 25 | Design scope; supporting concurrency accepted separately | 0% | 0 |
| Applications, packaging and documentation | 10 | Design scope | 0% | 0 |
| Comparative and integrated acceptance | 10 | Corpus inventory and first subset checks; overall acceptance open | 0% | 0 |
| **Total** | **100** | **Implementation started; no whole area accepted yet** | | **0/100** |

Next: reusable token/cursor assembly for data, tag and attribute states, character
references, then the remaining tokenizer states and tree construction. Preserve
the explicit subset boundary until the relevant pinned cases pass. Public handle
visibility, allocator release/scaling, fragment construction, numeric defaults,
selector semantics and 110 corpus classifications retain their design gates.
This intermediate slice does not close GI#789 or allocate a release. Website
publication follows a supported release; no website content change is needed.
