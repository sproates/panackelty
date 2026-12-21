# Opaque record implementation

17 December 2026. RM#191 / GI#789. This implements the language prerequisite
agreed in the [public HTML value design](html-public-value-design.md). Public
HTML handles, the identifier helper and the crawler remain separate work.

`pub opaque record` exports a nominal type with module-private construction and
fields. The compiler checks canonical module identity through aliases and
re-exports, including contextual literals, updates and empty destructuring.
Private layout types are allowed without relaxing public callable signatures.
Owner-defined guards remain usable through `validate`; only the generated
predicate reads fields in the guard's defining module. Its input and subsequent
caller code retain the caller's ordinary access rights.

Opacity travels through versioned compiler caches and the bounded `OPQ1` v10
schema extension. Rendering emits `Name(<opaque>)` before visiting fields,
including nested values, generic conversions and retained snapshots. Ordinary
record equality, key eligibility and hidden stored-field snapshot checks remain
in force. The extension does not grant bytecode authority or hide stored bytes.

Library checks, explanation, inventory and source-map tooling retain checked
module graphs without constructing an executable transparent substitute.
Semantic preparation checks the exact source/package context; legacy executable
preparation rejects opaque graphs even when a matching preparation is cached.

## Validation

Two fresh self-compilations per compiler, with order reversed on the second
pair, produced identical artifacts. The retained baseline compiler took 16.06
and 15.73 seconds; the candidate took 15.73 and 15.76 seconds. Peak resident
memory was 613.5/606.5 MB and 616.3/613.1 MB respectively. This small local
comparison shows no material slowdown, not a universal performance guarantee.

Focused checks cover owner factories/methods, private backing types, aliases and
re-exports, rejected field/construction/update/destructuring access, public guard
validation, generic conversion, library checking, explanation, source maps and
cache invalidation after a privacy edit. Native checks cover malformed extension
framing/order/targets, nested redaction after snapshot retention, missing value
metadata, and hidden State/callable fields versus phantom type arguments.

Independent review identified the check-only frontend and generated guard scope
issues; both were corrected and received follow-up review. Full regression also
identified a diagnostic regression for an existing unresolved generic method;
the detailed error was restored and the correction reviewed. Incomplete graphs
containing opaque declarations still receive a generic semantic-preparation error
when no earlier diagnostic exists; this limits diagnostic detail, not rejection.
Fresh bootstrap stages two, three and four match byte for byte, including their
standard-library artifacts. The unchanged-program native artifact preflight also
passes. Integration requires the full local `make check` and hosted checks on the
exact PR head; their final results accompany the implementation PR. No release
or website publication is claimed by this implementation record.

The full run also exposed an existing installation-inventory omission: the JSON
module was packaged correctly but absent from the expected file list. The list
now includes `share/panackelty/stdlib/json.panack`; installation behaviour is
unchanged.
