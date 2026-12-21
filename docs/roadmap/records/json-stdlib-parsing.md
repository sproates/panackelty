# JSON parsing in the standard library

RM#73, selected on 15 December 2026 while replacing the HTML data generators
with Panackelty programs. JSON parsing belongs in `stdlib/json`; repository tools
should not depend on an internal manifest parser for this general capability.

The implementation covers pure parsing into a tagged value, ordered object
members, duplicate-key rejection, Unicode escapes, structured errors with source
offsets, and explicit input/depth/value/string/number limits. The entry point is
`json.parse(text, options: json.defaults())`; the options argument may be omitted.
Parsing bytes requires an explicit UTF-8 decode first. The owner confirmed exact
numeric values, including decimals and exponents. `Value.Number` contains `Rat`;
the original spelling and negative-zero sign are not preserved.

Encoding, typed record decoding, guarded domain conversion, sorted-key output,
and special JSON literal syntax remain separate RM#73 work. This first delivery
must not claim that the wider JSON programme is complete.

The compiler's existing manifest parser is a frozen bootstrap dependency. Its
behaviour is unchanged; migration is separate, with compiler/bootstrap validation.
This is the reason the internal manifest parser is retained alongside the new
public module. The public module has no compiler, project-model or HTML dependency.

The HTML entity-table and reference-corpus generators now use the public module,
standard filesystem/SHA-256 APIs and ordinary Panackelty sorting. Both new Node
generators were removed. Expected corpus values derive from the pinned codepoints;
the production table uses the separately decoded characters. The generated table
matches the previously verified table apart from its generator-name comment.
The deliberately incorrect oracle still fails exactly two context assertions.

## Validation and review

All 88 focused checks and 318 pinned JSONTestSuite cases pass in source and
verified v10, as do complete file-inspection output and error paths. The
[corpus policy](../../../tests/fixtures/json/README.md) explicitly classifies all
implementation-defined cases and the two duplicate-key policy differences.
The wrong-expectation mutation produces exactly one failure. All 86 coverage
integrity tests pass; the new sources are explicitly unmeasured in that corpus.

A temporary installation was built with `make install`, relocated, and tested
outside the checkout with source and saved-v10 execution: all 88 checks and the
file-inspection output passed. The latest published stable installation is still
alpha.16 and was left unchanged. No compiler or bootstrap input changed.

Independent review covered both HTML and JSON. It identified quadratic object-key
detection and inconsistent EOF offsets. Duplicate detection now uses a private AVL
tree; tests cover ordered, reversed and permuted keys, duplicate error precedence,
all rotation shapes, and truncated strings/escapes at original UTF-8 EOF offsets.
The wider parser
project aims to compare favourably with Beautiful Soup and Scrapy: standards and
malformed-input coverage, usable extraction APIs, predictable errors and limits,
and measured throughput/memory are acceptance dimensions. These are goals to
demonstrate with comparative evidence, not claims about the current subset.

## Initial performance evidence

`tests/json_profile.panack` measures saved-v10 parsing plus structural equality
against one warmed expected result, excluding compilation and fixture construction.
Five samples per workload were collected on arm64 macOS 26.5, without other task
checks running. Other host activity was uncontrolled. Raw samples are retained in
[json-parser-profile.csv](json-parser-profile.csv).

| Workload | Input bytes | Parses per sample | Median per parse |
| --- | ---: | ---: | ---: |
| Ordinary string | 4,098 | 20 | 1.335 ms |
| Ordinary string | 16,386 | 20 | 5.177 ms |
| Ordinary string | 65,538 | 20 | 20.298 ms |
| WHATWG entity data | 145,897 | 5 | 206.807 ms |

The complete profiling process used about 20.2 MiB peak resident memory and took
8.13 seconds. String scanning copies complete UTF-8 segments; escaped segments
use binary-carry assembly. Powers of ten use exponentiation by squaring. This
avoids the initial byte-at-a-time string construction and bounds retained pieces.
The measurements show roughly linear scaling on these string inputs, not a
general complexity proof or a speed advantage over another JSON library.

Comparative throughput, broader allocation/scaling tests and public default-limit
acceptance remain open. The delivery owner retains those follow-ups under RM#73
and the HTML comparative-acceptance area; review them before claiming competitive
performance or replacing existing compiler JSON consumers. No numeric acceptance
budget has been invented for this first implementation.

### Review-driven scaling correction

The initial duplicate-key Map scanned and copied its accumulated entries on each
insertion. Review measured 25.770 seconds to parse 65,535 unique members within
the defaults (709,776 bytes). The replacement AVL set keeps logarithmic height
and preserves immediate duplicate detection and input member order. Independent
invariant probes confirmed ordering, stored heights and balance on 4,096 sorted,
reversed and permuted keys, including duplicate detection for every key.

The expanded [five-sample profile](json-parser-reviewed-profile.csv) uses the same
saved-bytecode method above, including equality and excluding construction. Median
times for 1,024 / 4,096 / 16,384 / 65,535-member objects were 34.85 / 161.94 /
688.77 / 3,021.26 ms. The earlier review numbers were single parse-only samples,
so this is evidence of the scaling correction, not a controlled speedup ratio.
Arrays at those widths measured 11.86 / 45.21 / 190.98 / 755.17 ms. A 98,306-byte
escaped string took 110.38 ms; a 4,096-digit number with exponent -4096 took
16.58 ms. These workloads complete under the existing defaults; this does not
establish a comparative performance target. Reference-dense HTML text coalescing
was a work-bounded quadratic path at this checkpoint. The
[HTML follow-up](html-text-assembly.md) measures and improves body/title runs;
remaining contexts still need broader comparative acceptance.

Follow-up review found no remaining blockers within this batch. The HTML review
found no correctness blocker within its documented subset.

Status: implementation, review and focused validation complete. Delivery takes
effect on PR #827 merging after current-head hosted acceptance.
The wider RM#73 remains open. No release allocation or website publication is selected.
