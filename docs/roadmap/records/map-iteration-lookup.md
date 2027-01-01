# Map traversal and optional lookup: GAP-007

The grouped-order example keeps a separate key array and checks membership before
retrieval. These are ordinary tasks that the public Map API should support directly.
This batch adds two pure owned methods after alpha.20:

```panack
// For Map[K,V]:
keys(): [K]
lookup(key: K): Option[V]
```

`keys()` returns a complete array snapshot containing each key once. It uses the
map's existing storage order: each put removes an equal previous key and appends
the supplied key/value pair. Replacing a key therefore moves it to the end. This
is deterministic for the same update sequence, not sorted order or a canonical
order for equal maps built differently. The grouped-order report sorts explicitly.
No existing update, equality, hash or get behaviour changes.

`lookup` distinguishes absence from any stored value, including `None()` or zero.
It is a small generic core method using `has` and `get` on the same immutable
receiver. A hit performs two existing indexed searches; a miss performs one.
This avoids introducing native Option construction or changing the partial get
contract. It does not turn allocation failures or invalid forged inputs into None.
A future single-search optimisation must preserve this public contract.

Only key traversal needs a native operation. `keys` allocates a new array and
retains its key values; it neither clones map values nor exposes a mutable view.
Time and additional array storage are linear in map size. The array remains valid
when the originating map is released or a new map is produced by put. This batch
does not introduce lazy iterators, entry tuples, set traversal or mutation APIs.

The compiler owns `keys` through its existing Map intrinsic identity and infers K
from the receiver. Generic lookup uses the normal core-owned method mechanism.
Wrong arity/key types, unrelated receivers and attempts to call the private native
name remain errors. Existing intrinsic cache tags stay fixed; the new tag is
appended. Compiler, runtime and library need to match; bytecode remains version 10.

Acceptance covers empty maps, replacement order, repeated keys, snapshots, generic
keys/values, missing versus stored optional values, pure calls, source and saved
bytecode, warm compilation, native ownership/type defence and retained collection
behaviour. The grouped-order transcript must remain identical with no parallel
key array. Validation is focused; no release publication or full verification.

## Focused validation route

`tests/map_access.sh` exercises the new source/saved functional case and retained
collections, owned-intrinsic and core-method transcripts. It checks the unchanged
grouped-order output, wrong receiver/key/result/arity and native-name/owner rejection,
missing-get traps and a repeated compilation. The native contract checks that key
snapshots retain keys after the map is released without retaining its values.

The refreshed compiler's stages 2, 3 and 4 matched at
`3ca79a99f7031bcf37c7ce9a5cb3dee644fc07b13833675cf4e7f10849f08597`;
standard-library conformance artifacts matched and executed. The focused hosted
route (`application=map-access`) compares current source with that seed once,
runs the 810 shared native-contract assertions and checks generated cache codec
consistency plus its independent persisted-tag oracle. It does not repeat the
whole-project suite. Unchanged numeric-conversion acceptance is reused from #1029.

This is implementation and example acceptance, not a new independent human replay.
GAP-001 public worker creation, human acceptance and release handover remain separate.
