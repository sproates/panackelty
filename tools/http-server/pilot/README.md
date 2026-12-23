# Independent HTTP application pilot

The pilot packages the existing HTTP server and its `static_http`/`http` source
dependencies as one application against **published alpha.17**. It does not
rebuild the language or alter the installed toolchain. Its own manifest version
is independent of the runtime version.

```sh
sh scripts/http_tool_pilot.sh /absolute/path/to/panack /new/output/directory
panack install /new/output/directory/http-server-pilot-0.1.0.tar.gz --offline
panack http-server-pilot --root ./public --port 8000
```

The output directory must not exist. Packing uses the existing package manager
for lock generation, compilation, archive selection and verification. Failed
staging remains available for diagnosis. Nothing is uploaded or published.
`timings.tsv` records whole-second lock/pack durations, the toolchain version,
source revision and whether the checkout was dirty. Zero means below the timer's
resolution, not no work.

`http-server-pilot` deliberately coexists with the bundled `http-server` command.
The server's `--version` remains its existing protocol version, while `panack info
http-server-pilot` reports the independently versioned package. No PATH entries
are added. The source-only archive contains the two local dependencies under
`vendor`; the consumer's package manager creates its private runtime and compiled
application using the existing installation rules.

## Focused acceptance

```sh
PANACK_RELEASE_PANACK=/absolute/path/to/panack \
  sh tests/http_tool_pilot.sh /new/results/directory
```

This uses a disposable home and leaves logs/timings for inspection. It checks
packing, checksum-constrained offline installation, invocation from an unrelated
directory after publisher relocation, serving binary and encoded-name files,
headers, refusal of missing/outside/traversal paths, invalid arguments, graceful
shutdown, an independently versioned update, failed-update preservation, rollback,
uninstallation and continued availability of the bundled command. The runtime
and product sources are unchanged. An existing C HTTP test client is compiled
only to select an available loopback port; no compiler or VM build is performed.

The existing Installed toolchain checks workflow has a manual `release_pilot`
mode. It downloads verified published alpha.17, runs the eligibility contracts
and this application test on Linux x86_64 and macOS arm64, and retains timing
and diagnostic artifacts. Its 15-minute backstop is a pilot budget, not a claim
about a future release pipeline. The normal installation suites are excluded
from that mode. Selecting both manual modes is an error.
Focused release-tool PRs also select this pilot instead of the ordinary installed
toolchain suites; changes to existing HTTP implementation or shared runtime inputs
keep their normal product route.

## Moving from pilot to supported tool

The current manager reserves `http-server`. Before independently updating that
command, define explicit ownership and precedence between the bundled default
and an installed official application. Preserve `panack http-server` and the
`panack-http-server` launcher, and specify fallback, repair, rollback and behaviour
when switching toolchains. Do not silently let arbitrary applications shadow
reserved commands. This migration needs a compatible manager release before an
independent HTTP application can take ownership on existing installations.

After that decision, add a separately approved application publication workflow
and immutable download locations. This pilot neither changes the reserved-name
policy nor publishes a tool. The [release plan](../../../docs/roadmap/records/release-boundaries-and-validation-reuse.md)
tracks those remaining decisions and separates observed timings from estimates.
