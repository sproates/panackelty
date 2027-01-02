# Map insertion context and diagnostics

RM#64 / GI#170, 2 January 2027. Second correction from the
[bounded assessment](inference-diagnostics-assessment.md), following
[named/default callback inference](named-callback-inference.md). Based on next
`8058e864`. Delivery takes effect on validated integration; no release is allocated.

## Behaviour

A Map's known key and value types now supply missing type arguments in an insertion.
There is no need to introduce a typed temporary just to insert `None()`:

```panackelty
main(): Void {
  values: Map[Str,Option[Nat]] = map()
  print(values.put("none", None()).lookup("none"))
}
```

This prints `Some(None())`. The same rule handles nested empty variants, arrays and
maps, plus the missing side of `Ok` or `Error`. Existing surrounding annotations
can also constrain `map().put(...)`. Imported generic helpers retain their declared
type parameters. Written evaluation order and exactly-once evaluation are unchanged.

Without enough evidence, `print(map().put("none", None()))` now reports
`cannot infer complete type for Map.put value; annotate the Map receiver or the supplied value`
at `None()`. An unconstrained key receives the corresponding key diagnostic.
An ambiguous inferred local keeps its existing local-annotation diagnostic.

## Safety and implementation

Map insertion already propagated argument evidence into receiver holes. It now
also propagates known receiver slots into argument holes. The existing solver
unifies these constraints; it does not replace concrete types or add conversions.
Ordinary argument checks still reject incompatible keys, values and rigid generic
parameters. Concrete numeric and guard rules are unchanged.

The final checked body is inspected after surrounding constraints are solved.
This both reports genuinely unresolved Map inputs and checks key restrictions
revealed by context. In particular, `None()` cannot conceal a callback or State
key type, including when that type arrives through an outer binding annotation.
Callbacks remain permitted as Map values. Earlier diagnostics suppress this
follow-up to avoid reporting missing inference as a second explanation for an
already-invalid function.

Nested guarded conversion remains a separate limitation: inserting `Some(0)`
into `Map[Str,Option[Positive]]` still rejects through the pre-existing deferred
check diagnostic. A direct invalid `Positive` value gives its ordinary type
diagnostic. This batch preserves both rejections and does not claim to improve
all deferred-type diagnostics.

Subsequent follow-up: the [nested-guard diagnostic correction](map-guard-diagnostics.md)
replaces that internal message with a source-positioned Map argument error while
preserving rejection. The preceding paragraph records this batch's original boundary.

## Focused acceptance

`tests/map_context.sh` covers six complete source/saved execution fixtures, including
existing collection/owned-method cases and grouped orders. Its dedicated fixture
includes nested values, both Result variants, an optional key, inferred receivers,
outer annotations, imported generic and return contexts, empty guarded/callback
values and observable argument order. Cold/warm artifacts agree, and an edited
caller reuses imported typed bodies.

Fifteen negative cases cover conflicting keys/values and numeric types, direct and
nested guards, callback/State key restrictions, Void, unresolved keys/values/locals,
late conflicting constraints and rigid generic parameters. The empty-value
diagnostic has an exact source-position assertion. The prior seed rejects the
motivating positive fixture; the new seed accepts it.

The focused `map-context` hosted route checks Linux and macOS, including seed
self-reproduction, this suite, named/default callback regressions, value ergonomics,
documentation and workflow contracts. Local nested-worker acceptance retains the
21 scope, ancestor/sibling, lifetime and cancellation cases. No full verification.

The refreshed compiler rebuilds itself byte-for-byte. Its v10 seed SHA-256 is
`444522cadf22a4fcb9157f5e1131182d2422d1242b4747b4c47a71abc9a8a488`.
No VM, bytecode format, cache schema or runtime collection change is needed.
Compiler-byte cache identities invalidate old results automatically.

Five alternating direct compilations of the unchanged Map-access fixture observed
elapsed seconds of `0.11, 0.10, 0.10, 0.09, 0.09` with the previous seed and
`0.10, 0.09, 0.09, 0.10, 0.10` with this seed. Both medians are 0.10 seconds at
the timer's 0.01-second resolution. This bounded smoke comparison is not a wider
compiler performance claim.

Six local Node/WASI probes use the browser checkout's retained adapter/VM asset
`474ba105e35ede0f89cee06885d481e51000492f4fc59a18d6923cc2d2dfb263`
with this seed. Typed, nested and outer-context insertions pass compilation and
source-free execution; ambiguity, concrete conflict and an outer-context callback
key reject. This is compatibility evidence, not new browser UI acceptance or a
browser pin/publication change.

## Remaining work and website impact

The two concrete inconsistencies selected by the bounded assessment are corrected;
GI#170 remains open for the wider inference/diagnostics programme. Nested guard
diagnostics are recorded above, not silently counted as fixed. Broader inference,
conversion policy and other collection operations are outside this change.

Existing website examples using typed temporaries remain valid. A future release
can document the shorter insertion form alongside the callback improvement; no
live correction or website publication is required. Browser release packaging
must use the refreshed seed when this work is selected for release.
