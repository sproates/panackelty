# Published installer discovery in CI

## Observed failure

[Nightly 52733694190](https://github.com/sproates/panackelty/actions/runs/52733694190)
failed in the macOS bytecode-conformance lane's optional-installer acceptance.
Installation, checksum verification and source/saved-bytecode smoke checks passed;
`panack toolchain list --available --channel alpha` then returned HTTP 403.
The retained log has no response headers or body establishing why GitHub refused
that request. Shared-runner anonymous rate limiting is consistent with the failure,
but is not proven by that log. Other compiler/runtime jobs passed; the failed lane
and final aggregate cannot be counted as successful.

## Cause addressed

The manual published-installation workflow already supplied repository-scoped
GitHub API authentication through a curl adapter. Nightly and ordinary integration
called the same installer test without that setup. This inconsistency left public
release discovery dependent on an anonymous API allowance in those jobs.

`scripts/ci_published_transport.sh` now owns the shared CI adapter. The three
workflows provide only their job token. Authentication applies only to the exact
repository release-list endpoint with a numeric page. API redirects are forbidden;
archive downloads and other URLs keep their existing anonymous transport.
Mixed authenticated/other URL invocations are rejected. The adapter preserves
arguments and process exit status and removes its temporary directory afterwards.
A missing token fails clearly instead of silently changing the acceptance mode.

This changes CI transport, not the published installer or user's discovery
behaviour. The real published executable, release selection, downloads, checksums,
installation, migration and removal assertions remain unchanged. It neither
retries a permanent 403 nor skips discovery to obtain a green result.

## Validation and integration

A deterministic fake transport reproduces the anonymous refusal and authenticated
success. Tests cover URL scoping, redirect controls, argument preservation, missing
credentials, mixed URLs, failed requests and cleanup. Workflow contracts ensure
all three callers use the helper; routing keeps these CI-only changes focused.
The existing manual published-release route exercises both complete public
installation journeys on Ubuntu 22.04, Ubuntu 24.04 and macOS 15 without a core
rebuild. Hosted evidence is recorded on the delivery PR.

The scheduled workflow is owned by `main`. Integration into `next` alone cannot
update its token setup. Promote the bounded CI change to `main` through a reviewed
PR; do not promote unrelated unreleased product changes. Manual workflow dispatch
on the candidate branch can verify integration immediately rather than waiting
for the next scheduled run. A future API refusal remains a real failure, not an
accepted skip; authentication does not establish immunity to network outages.

Website impact: none. No released product or installation instructions change.
