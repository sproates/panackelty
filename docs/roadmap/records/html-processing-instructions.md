# HTML processing instructions

RM#191 / GI#789, 16 December 2026. This batch removes the explicit `<?` gate
within supported document contexts. Delivery takes effect on validated integration
into `next`; the overall parser/crawler programme remains in progress.

The internal tree gains `Kind.ProcessingInstruction`, with the case-sensitive
target in `Node.name` and literal data in `Node.text`. These nodes are inert:
no handlers, script execution, resource loading or pseudo-attribute API is added.
Extraction ignores their data. Existing resource bounds apply to target/data,
node allocation and original source positions.

The [HTML processing-instruction states](https://html.spec.whatwg.org/multipage/parsing.html#processing-instruction-open-state)
define target validation, whitespace handling, both closing forms, malformed
comment fallback and discarded incomplete tokens. Nodes follow the specified
comment-like placement rules without changing their distinct kind. Text modes
continue to treat the same bytes literally. General unsupported input-character
boundaries remain explicit; this batch does not add fragment or foreign parsing.

The pinned WPT corpus contains 124 complete trees. The adapter selects 122 and
checks the existing unsupported boundary on the two template cases. Raw inputs
and expected trees remain unchanged. Focused checks cover strict/capped errors,
document/table placement, text modes, extraction, source positions and limits.
Independent review found a combined transient-output accounting gap: target and
payload each received the full allowance, allowing an unfinished instruction to
exceed the combined allowance before EOF discarded it. The payload now receives
the allowance remaining after the target. Exact and one-short tests cover both
discarded and retained instructions. Review also added strict/permissive character
boundary tests and malformed-comment null diagnostic ordering. All eleven focused
groups pass. All 437 native assertions pass; the [coverage report](html-instruction-coverage.json)
records 134/137 functions (three unavailable), 2,847/3,021 branches and
4,637/4,688 lines (32 zero-observation, 19 unavailable). It retains source,
compiler, VM and collection hashes. All 90 coverage-integrity tests, layout,
launcher syntax and documentation checks pass. All retained HTML source and
verified saved-v10 suites pass, including complete extraction/error paths,
upstream corpora, profile parity and wrong-oracle controls. Independent review
found no remaining implementation or evidence defect. This is focused component
validation, not a local whole-project acceptance claim.

## Performance

The [fixed controls](html-instruction-controls.csv) retain 252 samples against
`d12f8fd665a48d0f6847d71be9ae1f2ff19a5f49`, using the same compiler and VM with
no validation running concurrently. Cohort order is baseline/candidate/candidate/
baseline, with six samples per variant and 21 controls. Work/node counts match.
At size 512, ordinary pages improve 2.63–5.90%; explicit and omitted tables add
2.62% (+6.098 ms) and 2.35% (+4.297 ms). Foster controls change -3.27%, -4.95%
and +1.19% across sizes 32/128/512; the largest adds 5.363 ms.

The [three-version foster follow-up](html-instruction-foster-followup.csv) also
compares the pre-noscript `1d28890a` baseline, the merged noscript `d12f8fd6`
baseline and this candidate, in that order followed by the reverse order. Each
variant has six samples per size, 54 samples total. Work/node counts match.

| Foster rows | Before noscript, ms | After noscript, ms | This candidate, ms |
| --- | ---: | ---: | ---: |
| 32 | 23.054 | 23.992 | 24.088 |
| 128 | 91.289 | 91.805 | 94.195 |
| 512 | 442.281 | 443.026 | 436.339 |

The earlier 7.63% large-foster slowdown is not reproduced: noscript adds 0.17%
in this follow-up, and the current candidate is 1.34% faster than pre-noscript.
Smaller cases cost more in this cohort. The earlier observations remain intact;
these results neither identify a cause nor establish that all regressions are
resolved. Independent review confirms that the follow-up satisfies the requested
investigation and provides no basis for a targeted implementation change now.
Mixed costs remain recorded under RM#123. The existing foster512 work-budget
breach and comparative acceptance remain open; no limits are raised.

## Programme position

The fixed programme weights and provisional 24.75-point estimate remain unchanged.
Templates, foreign content, fragments and framesets remain ahead, alongside public
queries, crawling, applications and comparative acceptance. This internal batch
does not change release allocation or create a released website claim.
