# Release validation evidence

This is an eligibility checker for a proposed validation-reuse contract. It does
not fetch GitHub records, issue trusted receipts, verify release artifacts, or
skip any existing release checks. The release workflow is unchanged. A matching
local JSON file is not permission to publish.

Use a published alpha.17 toolchain:

```sh
panack run tools/release-evidence/src/main.panack REQUEST.json RECEIPT.json
PANACK_RELEASE_PANACK=/absolute/path/to/panack sh tests/release_evidence.sh
```

The [request](../../tests/fixtures/release_evidence/request.json) and
[receipt](../../tests/fixtures/release_evidence/receipt.json) fixtures show the
complete schema. Their identities and timestamps are deliberately fictitious.
Inputs are bounded to 64 KiB, must be UTF-8 JSON, and reject duplicate keys,
unknown fields, wrong types and missing fields. Decimal identifiers/times are
canonical strings of at most 16 digits; times are Unix seconds.

## Version 1 rules

The request identifies the evidence the release coordinator needs. The receipt
records what a trusted producer actually ran. Both must agree on every identity:

| Field | Meaning |
| --- | --- |
| `schema` | Exactly `release-evidence-v1` |
| `repository` | Exactly `sproates/panackelty` |
| `source_commit`, `source_tree` | Full lowercase Git object identities; both must match |
| `workflow` | Exactly `.github/workflows/release.yml`; workflow bytes are part of the source tree |
| `profile` | Exactly `complete-native-linux-v1` |
| `runner` | Exactly `ubuntu-22.04` |
| `environment` | SHA-256 identity of the validation environment manifest described below |
| `run_id`, `attempt` | Positive GitHub run and attempt identifiers, verified externally |

The request also supplies the coordinator's trusted `now`. The receipt supplies
`completed_at`, `conclusion`, `event`, `ref` and `checks`. It must be successful,
completed no later than now and no more than seven days ago, from a manual run on
`refs/heads/main`. Each of `release-identity`, `browser-inventory` and `make-check`
must be present exactly once and have status `success`. Skipped, pending,
cancelled, neutral and failed checks cannot stand in for successful execution.

This first contract deliberately accepts neither PR merge refs nor `next-smoke`,
split CI suites, tag runs or documentation-only source differences. Their
coverage and provenance are not interchangeable. Equal Git trees on different
commits are also rejected initially. A future relaxation needs its own input and
coverage proof; do not broaden version 1 by changing the supplied profile name.

## Trusted acquisition remains a separate gate

Before using this result in production, a coordinator must acquire run/attempt,
repository, event/ref, checkout identities, job/step conclusions and completion
time from authenticated GitHub metadata, not from user-provided JSON claims.
The producer must record the actual clean checkout and environment after all
required steps complete. Fork artifacts, expired or unavailable records, omitted
steps and mismatches must fail closed. Receipt files must be bound to that run
and attempt through the artifact service. The checker alone cannot establish
these facts; the acquisition/producer adapter is not implemented in this batch.

The environment manifest must record the runner image and version/architecture,
OS packages and compiler/tool versions, bootstrap seed and validation tool
identities, dependency resolutions, the exact command, and all effective build
and validation options (including worker settings and feature flags). Use a
versioned canonical encoding and compare its digest. Unknown options or missing
inventory prevent reuse. Do not record credential values. Defining and testing
that producer encoding is a prerequisite to issuing real receipts; the current
fixtures test identity comparison, not environment capture.

## Coverage map and retained obligations

| Existing work | Rule in this batch |
| --- | --- |
| Release identity and browser-bundle preflight | Individually required receipt checks; retain a current cheap identity/preflight check at publication |
| Release `make check` | Require the complete command's successful outcome, with unchanged source/environment; never infer it from a smaller suite |
| Promotion Linux/macOS compiler, runtime, bootstrap and both conformance suites | Retain their platform/profile evidence separately; not substitutes for the v1 complete-check receipt |
| Sanitizers, coverage, source-policy and workflow contracts | Retain applicable integration obligations; no waiver through this checker |
| `make package` / archive smoke on Linux and macOS | Still required; artifact promotion is a later batch |
| Installer signing, notarisation, provenance and complete asset verification | Still required; a validation receipt proves none of these |
| Installed-tool/browser/site acceptance | Still required where applicable, with their own source/artifact identities |

See the [release plan](../../docs/roadmap/records/release-boundaries-and-validation-reuse.md)
for timings and the order of work. The next delivery must implement trusted
capture/acquisition and prove artifact identity before release promotion can
consume receipts. Missing evidence runs the applicable checks or stops the
release; it must never silently convert to a pass.
