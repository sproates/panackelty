# Maps: traversal and optional lookup

`Map[K,V]` is persistent: `put` returns a new map and leaves previous maps unchanged.
The `keys` and `lookup` methods below are available on `next` after alpha.20 and
require the matching compiler, VM and core library.

| Pure method | Result | Behaviour |
| --- | --- | --- |
| `values.keys()` | `[K]` | Snapshot containing each key once |
| `values.lookup(key: K)` | `Option[V]` | `Some(value)` when present, `None()` when absent |
| `values.get(key: K)` | `V` | Existing partial lookup; traps when absent |
| `values.has(key: K)` | `Bool` | Whether the key is present |
| `values.put(key: K, value: V)` | `Map[K,V]` | New map with that association |
| `values.len()` | `Nat` | Number of associations |

```panack
mut totals: Map[Str,Rat] = map()
previous = totals.lookup("Ada") ?? 0 / 1
totals = totals.put("Ada", previous + 3 / 10)
for name in totals.keys() { print(totals.get(name)) }
```

Lookup does not confuse absence with a stored zero, empty string or `None()`.
For `Map[Str,Option[Nat]]`, a stored `None()` is returned as `Some(None())`;
an absent key returns `None()`. Generic key/value types come from the receiver.
No import is required for these core methods.

On `next`, the receiver also supplies missing insertion types: a
`values: Map[Str,Option[Nat]]` accepts `values.put("none", None())` directly.
Nested empty values follow the same rule. Concrete type conflicts still reject;
an insertion with no usable type context asks for an annotation.

A mismatch involving nested guarded types reports the actual and required types
at the insertion argument. Establish or validate the payload's guarded type before
wrapping it in `Some` or another container. This diagnostic does not introduce
implicit conversion through containers.

## Traversal order and lifetime

Each `put` removes any equal previous key and appends the supplied key/value pair.
`keys()` exposes that existing order. Thus putting `b`, then `a`, then replacing
`b` produces keys `["a", "b"]`. Equivalent maps built by different update sequences
need not have identical key-array order. Keys are not sorted automatically.

For a sorted report, sort the snapshot with an appropriate comparator, as in
[grouped orders](../../examples/group_orders.panack). That example no longer keeps
a parallel key array. Calling `get` for a key from the same unchanged map is safe.

The snapshot retains immutable keys independently of the map. Later `put` calls
cannot change it, and it remains valid after the originating map is released.
Producing it takes linear time and additional array storage. It is an ordinary
array, not a lazy iterator or mutable view.

`lookup` currently uses `has` followed by `get` on the same immutable map. A hit
uses two existing indexed searches and a miss uses one. Runtime resource failures
are not reported as missing keys. Existing key equality and restrictions remain
unchanged; this API adds no conversion or coercion policy.
