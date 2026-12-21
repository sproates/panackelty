# Named character reference data

`entities.json` is the unmodified [WHATWG HTML entity table](https://html.spec.whatwg.org/entities.json),
retrieved on 15 December 2026. Its SHA-256 is
`d741d877ac77c4194c4ad526b5b4a19aef8dfe411ab840a466891cdbb9f362e6`.
This content hash pins the data independently of the HTML design's source revision.
The upstream [licence](LICENSE), including the BSD 3-Clause terms for incorporation
into source code, is retained from [whatwg/html](https://github.com/whatwg/html/blob/main/LICENSE).
Copyright © WHATWG (Apple, Google, Mozilla, Microsoft).

The 2,231 entries include legacy names without semicolons and replacements with
two Unicode scalars. `scripts/generate_html_entities.panack` validates the hash,
count, spelling, codepoints and scanner name-length bound before generating the
immutable sorted Panackelty table. `--check` detects stale generated data.
It uses `stdlib/json`, filesystem and SHA-256 APIs. No network access is needed
to build or test it. Run from the repository root with
`PANACKELTY_BOOTSTRAP_ROOT="$PWD" ./bin/panack scripts/generate_html_entities.panack`.

`tests/html_references.sh` derives expected strings independently from the JSON
codepoints through `tests/html_references_generate.panack` and checks every entry
in text and attribute contexts: 4,462 assertions
in source and verified saved v10. A deliberately wrong expected value must fail
both context assertions. Both generators are also checked in source and verified
saved v10, with identical generated corpus output. Document tests separately cover longest matches,
legacy attribute exceptions, unknown names, numeric recovery, strict failures,
diagnostic caps and resource limits. This is complete table coverage, not full
HTML tokenizer or tree-construction conformance.
