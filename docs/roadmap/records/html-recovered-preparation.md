# Preparing larger recovered HTML pages

17 December 2026. RM#191 / GI#789. Delivery takes effect on validated integration
into `next`.

The public parser previously rejected the preparation stage for recovered table
fragments containing 512 or 1,024 rows, even though parsing itself fitted the
existing defaults. Creation-order recovery used growing maps and repeated array
appends for preorder and parent-index remapping. This batch replaces that work
without raising limits or changing HTML recovery rules.

## Implementation

Natural preorder retains its existing fast path. Recovered order uses the
paged first-child and next-sibling indices, preserving original sibling order.
Balanced assembly produces the preorder index array. A private 32-way paged
index maps original node IDs to canonical positions; balanced node assembly
remaps parents after their canonical positions become available.

Ordering includes template-content roots; the final navigation builder excludes
their owner links. This
keeps template contents in the canonical tree while preserving their separate
fragment boundary. Internal query results continue to use original node IDs.

Paged operations and copies reserve work before execution. The storage limit
continues to bound each indexed structure's node capacity; it is not a heap-byte
limit. Temporary ordering structures use bounded multiples of that capacity.
The paged path uses logarithmic recursion depth, rather than document depth.
The original flat-map path remains a deliberately bounded fast path for at most
1,024 nodes: it preserves small-tree performance and charges its quadratic work.
Larger recovered arenas always use the paged path. Initial measurements showed
that allocating paged structures for every small tree added avoidable overhead.

Independent review identified repeated scalar-array validation across recursive
calls. Passing the constructor-origin nominal `Order` value instead avoids
rechecking the full index array at every call, without a compiler or VM change.

## Evidence and validation scope

The retained baseline profile rejects 512 and 1,024 recovered rows during
preparation. Five new regression groups cover complete default-budget extraction
at both sizes, reordered template ownership and isolation, exact/one-short work
and storage limits, and a breadth-first arena with an independent preorder oracle.
The oracle exercises both sides of the strategy boundary, including exactly
1,024 nodes. Template and exact-limit cases exercise both paths, with an explicit
node-count assertion for the paged fixture. A 1,103-node reordered chain verifies
that assembly recursion does not follow document depth. The native HTML runner and public-handle launcher include these cases.

Validation is limited to affected query/handle/recovered-preparation suites in
source and verified saved v10, a bounded before/after runtime comparison, fixture
registration and documentation. Parser, compiler, VM and installed-package logic
are unchanged; their existing evidence is reused. All five new groups, the 17
public-handle cases and the existing query suite passed in source and verified
saved v10. Fixture inventory regressions and documentation/link checks passed.
Independent review findings were addressed, including strategy-boundary cases
and the nominal `Order` argument. No whole-project validation was run for this
isolated change.

## Bounded runtime comparison

The [retained samples](html-recovered-preparation-profile.csv) use the existing
saved-v10 handle profile on the same local VM, with compilation outside timing.
Natural controls have three samples; recovered controls have one observation per
size, so these are regression controls, not statistical performance claims.

| Recovered rows | Nodes | Baseline preparation | Candidate preparation | Candidate preparation work |
| --- | --- | --- | --- | --- |
| 32 | 161 | 7.00 ms | 6.93 ms | 495,278 |
| 128 | 641 | 36.08 ms | 35.77 ms | 6,223,556 |
| 512 | 2,561 | Work limit | 354.49 ms | 7,593,983 |
| 1,024 | 5,121 | Work limit | 724.86 ms | 16,469,325 |

The two small-tree work charges are unchanged. The 1,024-row fixture uses
16,783,048 units including parsing, within the unchanged 67,108,864-unit default.
The paged path extends usable capacity; no universal speedup is claimed.

## Remaining scope

This closes a specific public-tree preparation capacity defect. It does not
establish broad HTML conformance or comparative acceptance against Beautiful
Soup/Scrapy. Parser-side resource limits, complete applications and crawling
remain separate programme work. No release or website publication is included.
