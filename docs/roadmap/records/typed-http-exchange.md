# Typed messages between independent HTTP services

RM#87 / GI#166. Completion takes effect on validated integration into `next`.
The [example](../../../examples/network/typed_http/README.md) and
[guide](../../guides/TYPED_HTTP.md) supply the remaining typed HTTP demonstration
in the accepted alpha.17 useful-program scope.

Two independent Panackelty processes run a gateway and greeting service. The
gateway decodes a `GreetingRequest`, serializes it to a bounded HTTP POST and
decodes the received `GreetingResponse`. The greeting service validates the same
versioned JSON contract before invoking its typed handler. Request and response
codecs are explicit pure functions shared as source, with no shared process
state, reflection, generated bindings or new RPC framework.

The missing reusable capability was POST in the diagnostic HTTP client.
`http/client/async` now exposes `post` and `post_with_limits`, preserving the GET
wire format and error model through shared dispatch. POST bounds its request
including headers at the transport's existing 64 KiB limit, rejects unsafe
content-type bytes, counts Content-Length in bytes and retains response/deadline
limits. It sends one request without retries or
redirects. Native transport, compiler and bytecode semantics are unchanged.

## Acceptance

`tests/typed_http.sh`, registered through `tests/http_package.sh`, covers:

- Independent source and saved-bytecode services, exact typed round-trip output
  and Unicode data.
- Malformed JSON, invalid UTF-8, missing/wrong/extra fields, duplicate keys,
  incompatible versions, exact name-byte bounds and media-type refusal.
- Deliberately malformed, incompatible and HTTP-error upstream services;
  distinguishable transport, serialization, contract and upstream-status failures.
- Empty and binary POST bodies, exact echoed bytes, content-type injection
  refusal, exact 64 KiB encoded-request acceptance and one-byte-over refusal,
  invalid limits, response bounds and GET dispatch.
- Startup argument errors, process termination/reaping and closed listeners.
- A newly created `--http` project, archive publication, extraction, recompilation
  after relocation and a real request to the relocated service.

Targeted diagnostic GET framing, truncated-response and oversized-response
regressions also pass in source and saved modes. These checks exercise the
changed package and consumers; a whole compiler/runtime suite adds no useful
coverage for this example/library-only change. Exact-head hosted checks still
gate integration. Official release-artifact acceptance remains separate.

The complete focused suite passes on macOS and in an Ubuntu 22.04 container
with a freshly built VM. The final head's hosted integration outcome is recorded
in the delivery PR. No full nightly or release acceptance is implied.

## Limits and release follow-up

The version-one codec deliberately rejects unknown fields and versions. More
permissive evolution is a future application-policy choice. The greeting service
has no persistence, authentication, retries, discovery or generated client code.
Messages are bounded and small; no throughput comparison is claimed.

The manifest and lock use the current development VERSION and must move with the
alpha.17 release pins. Creating and relocating a portable application is tested;
this does not establish published-runtime interoperability or accept managed
startup performance. Other gates remain in the
[release-readiness checklist](../../releases/ALPHA17_RELEASE_READINESS.md).

Website follow-up: promote the typed HTTP guide, POST reference entries and
practical-example navigation with alpha.17, after release. The website maintainer
owns rendering, preview review and publication. No published article changes or
live website updates are included in this batch.
