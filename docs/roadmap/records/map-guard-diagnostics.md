# Nested guarded Map insertion diagnostics

RM#64 / GI#170, 2 January 2027. Follow-up to the
[Map context correction](map-context-inference.md), based on next `87071091`.
This corrects a known diagnostic gap without changing inference or guard rules.
Delivery takes effect on validated integration; no release or publication is selected.

## User-visible change

An insertion with a mismatched nested guarded type now identifies the offending
argument, its actual type and its required type:

```panackelty
type Positive = Nat where n => n > 0
main(): Void {
  values: Map[Str,Option[Positive]] = map()
  print(values.put("bad", Some(0)))
}
```

The message starts `Map.put value is Option[Nat], expected Option[...:Positive]`
and continues: `Cannot establish the required nested type; convert or validate
the payload before inserting it.` The source location is `Some(0)`, not the
enclosing function declaration. Keys receive the corresponding key message.
Nested arrays and failures inside callbacks use the same diagnostic; callback
failures do not also emit a duplicate internal message.

This does not claim that every unaccepted payload violates the guard. Inserting
an unconverted `Some(1)` into the same Map was also rejected before this change
and remains rejected. Establish the payload's type before wrapping it:

```panackelty
positive: Positive = 1
updated = values.put("valid", Some(positive))
```

Runtime input can instead pass through `validate[Positive]`, with the caller
handling its Result before inserting the successful value. Removing a guard from
an existing composite likewise requires converting its payload first. There is
no new implicit conversion through Option, arrays or other containers.

## Why the correction is at the failure boundary

Some guard obligations intentionally remain deferred during ordinary checking;
later proof handling can accept them. Changing a deferred result into an early
error would risk rejecting supported programs. The correction therefore runs
only after identity emission has already refused a function. It examines the
solved Map receiver and argument types to replace the generic internal fallback
where a nested guarded mismatch is established.

No checker, proof-retention, inference, VM or cache-schema rule changes. Successful
emission does not run the new traversal. Unrelated unresolved obligations retain
their existing fallback rather than receiving a guessed guard explanation.
The scope is Map insertion, not every deferred diagnostic in the compiler.

## Focused evidence

`tests/map_context.sh` retains six complete source/saved execution fixtures and
now has twenty rejection cases. Coverage adds invalid and unproven nested values,
nested arrays, guarded keys, reverse guarded-to-base conversion and callback
failures. Exact source-position and single-message assertions protect the new
diagnostic. The former exception permitting an internal message for the nested
guard case has been removed.

The positive fixture adds established and runtime-validated guarded payloads.
It passes on the previous seed as well as the candidate. Six paired negative
probes reject with both seeds; only their diagnostics change. Existing empty
values, concrete conflicts, effects, restricted keys, rigid generic parameters,
evaluation order and cold/warm/imported-body cache checks remain in the focused
regression route.

The `map-context` Linux/macOS profile is reused, including seed self-reproduction,
Map tests, named/default callback regressions, value ergonomics, documentation
and workflow checks. No full verification or publication.

The refreshed seed reproduces itself byte-for-byte and has SHA-256
`c45950624c32692a380841803ce16d3a91b423956c482264f3e7e1801b687da2`.
The expanded positive Map fixture produces identical bytecode with the previous
and new seeds. Existing named/default callback and value-ergonomics suites pass.

Seven local Node/WASI probes use the retained browser adapter/VM asset
`474ba105e35ede0f89cee06885d481e51000492f4fc59a18d6923cc2d2dfb263`
with the new seed: one successful source-free execution and six rejections with
the corrected diagnostic. This is backend compatibility evidence, not new browser
UI acceptance or a browser release-pin update.

## Remaining scope and website impact

This closes the specific nested-guard diagnostic limitation recorded by the Map
context batch. GI#170 remains open for separately selected inference/diagnostic
work. No broader conversion support or release promise is implied.

Existing website examples remain valid; no live correction is required. Future
release notes can group this diagnostic improvement with the two inference fixes.
Browser release packaging must use the refreshed compiler seed when selected.
