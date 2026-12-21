# Bounded crawl redirects

RM#191 / GI#789, 17 December 2026. Delivery takes effect on validated integration
into `next`. This extends typed routes at the package layer; compiler, VM and
bytecode contracts are unchanged.

`FetchPolicy` now explicitly selects refusal or bounded same-origin following.
The helper follows GET redirects with a single chain deadline, checks every
resolved target before transport, rejects cycles and ambiguous Location fields,
and returns requested/final URL provenance plus a bounded hop history. Original
and final addresses remain distinct processing identities. Byte limits are per
response, with at most seventeen responses; intermediate bodies are discarded.
The public package README specifies bounds, error behaviour and transport limits.

The complete catalogue example opts in and resolves product links against the
final response URL. Focused coverage exercises redirect statuses, relative
chains, case-insensitive headers, cycles, malformed/missing/duplicate Location,
origin refusal with a target-request counter, policy validation, hop limits,
a chain-wide timeout, policy-key separation and original/final identity. Source
and saved-bytecode execution include a moved catalogue with relative links.
Existing crawl lifecycle probes remain in the same focused gate.

Independent review found no implementation blocker and requested stronger
timeout, intermediate-response-limit and cancellation evidence. Those cases were
added and re-reviewed without remaining findings. No
whole-project local check is required for this package-only change. Robots,
retries, richer origin allowlists, structured partial failure histories, direct
route captures and comparative crawler acceptance remain separate work.

Website impact: this remains unpublished development functionality. Public
reference updates belong with release allocation; no published article changes.

Final focused acceptance passed the complete crawl gate: source and verified saved
bytecode, direct and redirected catalogue outputs, compile-time type rejection,
and existing native lifecycle/descriptor checks. Fixture inventory, coverage
manifest tests and documentation/link checks passed. The retained two-request
idle control measured 0.529 seconds elapsed and 0.010 seconds CPU; this is a
supporting lifecycle observation, not comparative crawler performance acceptance.
