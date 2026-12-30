<!-- validation:positioning-copy-begin -->
# Panackelty

| Workflow | Branch | Status |
| --- | --- | --- |
| Core CI | `main` | [![Check status](https://github.com/sproates/panackelty/actions/workflows/check.yml/badge.svg?branch=main)](https://github.com/sproates/panackelty/actions/workflows/check.yml) |
| Core CI | `next` | [![Check status](https://github.com/sproates/panackelty/actions/workflows/check.yml/badge.svg?branch=next)](https://github.com/sproates/panackelty/actions/workflows/check.yml) |
| Nightly package build | `next` | [![Nightly status](https://github.com/sproates/panackelty/actions/workflows/nightly-packages.yml/badge.svg?branch=main&event=schedule)](https://github.com/sproates/panackelty/actions/workflows/nightly-packages.yml?query=event%3Aschedule) |
| Browser CI | `main` | [![Check status](https://github.com/sproates/panackelty-browser/actions/workflows/check.yml/badge.svg?branch=main)](https://github.com/sproates/panackelty-browser/actions/workflows/check.yml) |
| Coverage checks | `main` | [![Coverage status](https://github.com/sproates/panackelty-coverage/actions/workflows/check.yml/badge.svg?branch=main)](https://github.com/sproates/panackelty-coverage/actions/workflows/check.yml) |

**Exact arithmetic. Guarded types. Compiler explanations. Self hosted.**

Panackelty is an evolving, statically checked programming language. It combines arbitrary-precision integers and exact
rational and decimal arithmetic with guarded domain types, explicit effects,
structured data, and a portable bytecode VM. The `panack explain` command shows
evidence for selected natural-number subtraction proofs and local call/await
effect boundaries. Successive self-hosted compiler builds are checked for
byte-identical output.

The name comes from [panackelty](https://en.wikipedia.org/wiki/Panackelty), a
traditional North East English dish particularly associated with Sunderland
and County Durham. It brings meat and vegetables together in one pan; **Panack**
is also the name of this project's command-line tool.

<p align="center">
  <img src="docs/assets/panackelty.jpg" width="800" alt="A home-cooked plate of panackelty with beef, potatoes, carrots, and peas in gravy">
</p>
<p align="center">
  <sub>
    A home-cooked plate of panackelty, the North East English dish behind the
    name. Photograph by the project author,
    <a href="docs/assets/README.md">licensed under CC BY 4.0</a>.
  </sub>
</p>

[Website](https://panackelty.com) · [Documentation](docs/README.md) · [Examples](examples/README.md) · [Roadmap](ROADMAP.md) · [Contributing](CONTRIBUTING.md)

<!-- validation:positioning-copy-end -->

Alpha.17 includes the [HTML package](packages/html/README.md)
for bounded parsing, selectors and extraction. Applications import its public
`html/document` export through a manifest dependency.

The [project guide](docs/guides/PROJECTS.md) covers `panack init`, an HTTP starter,
current-directory `panack run`, and `panack http-server --root .`.
The `next` branch also implements [independent HTTP command ownership](docs/internals/INDEPENDENT_HTTP_TOOL.md)
and exact-release repair after loss of both local payload copies;
HTTP server 0.1.0 is published and accepted with the alpha.19 manager and retained alpha.18 runtime.

Alpha.17 adds [application installation and named tools](docs/guides/APPLICATIONS.md), including `panack pack`, directory snapshots and pinned Git installation:
install a publisher's archive, then invoke its commands through `panack NAME`.
Explicit `panack update NAME` and `panack cleanup` manage new revisions and
retained files while protecting running tools.
The [shared manager foundation](docs/internals/SHARED_MANAGER_FOUNDATION.md)
keeps default runtime and application selection consistent during installation
and updates. [Exact-version commands](docs/guides/TOOLCHAIN.md#manage-installed-versions)
now support installing, listing and selecting compatible versions. Exact updates
and rollback preserve application pins. [Protected runtime retirement](docs/internals/PROTECTED_ENTRY_COORDINATOR.md) adds reference-aware uninstall and cleanup. Release discovery and channel updates find official versions; application installation can obtain a required runtime without changing the default.
See the [delivery record](docs/internals/APPLICATION_INSTALLATION.md) for supported
sources, validation and remaining lifecycle work.

## Alpha.16

Alpha.16 adds anonymous functions and immutable retained
closures, including HTTP/TCP callbacks. `panack explain` shows capture decisions
and their binding origins. Ordinary and async State modules provide shared cells
with pure, atomic updates. See the [anonymous functions, closures and State guide](docs/guides/CALLABLES_AND_STATE.md)
for examples.

## Get started

**Latest native release: [0.1.0-alpha.19](https://github.com/sproates/panackelty/releases/tag/v0.1.0-alpha.19).**
Available for Ubuntu 22.04+ x86-64 and macOS 15+ Apple silicon. This is a developer preview:
source APIs and bytecode may change between releases.

For VS Code file recognition, highlighting and editing shortcuts, install the
[Panackelty extension](editors/vscode/README.md).

1. [Install the release](docs/guides/INSTALLATION.md), with checksum verification.
2. [Take the language tour](docs/guides/LANGUAGE_TOUR.md) and run the examples.
3. [Use the toolchain](docs/guides/TOOLCHAIN.md) to check, compile and explain programs.

Alpha.15 adds locked local, HTTPS and Git dependencies, validated domain types,
and interactive compiler explanations with source and instruction provenance.
It also includes the routed HTTP server framework, HTTP clients and static file server.
Read the [release notes](CHANGELOG.md) and [compatibility policy](docs/releases/RELEASE_POLICY.md).

Alpha.14 includes [type-owned methods](docs/reference/SPEC.md#type-owned-methods-next) for records, enums and built-in types. The alpha.14 compiler uses owned dot calls, without receiver-to-global fallback; the temporary arrow syntax is removed.

For migration from earlier releases, see the
[type-owned method migration guide](docs/guides/METHOD_MIGRATION.md) and
[P15 consumer acceptance](docs/design/type-owned-dispatch/p15-consumer-acceptance.md).
Runnable [owned and generic method examples](examples/README.md#type-owned-methods-alpha14)
show custom APIs, Map coexistence and typed callbacks.

Alpha.15 provides [explicit locks and local, archive and Git dependencies](docs/guides/TOOLCHAIN.md#locked-local-dependencies-on-next) through a separate package tool written in Panack.
[Package diagnostics](docs/design/PACKAGE_DIAGNOSTIC_EXAMPLES.md) explain failures, show dependency context and guide safe recovery.
Use `panack deps add http` for the bundled HTTP package, or add a dependency from
an explicit path, archive or Git source. `panack run` prepares missing dependencies
without moving existing pins. See [project creation and run modes](docs/guides/PROJECTS.md)
and `panack deps add --help`.
Its generic host APIs also provide exact-environment process launch and confined
symbolic-link operations; see the [standard-library contracts](src/stdlib/README.md).
Git dependencies support pinned HTTPS commits and shared repository subdirectories.
The generic HTTP-stream transport supports bounded blocking reads for
command-line consumers. The installed package workflow includes both tools; [final acceptance](docs/design/PACKAGE_FINAL_ACCEPTANCE.md) covers all four source forms together, relocation and offline builds.

In alpha.16, `panack compile --incremental main.panack -o main.bc`
reuses successful work between separate invocations. Panack manages the local
cache; ordinary compilation remains available without the option. See
[one-shot incremental compilation](docs/internals/COMPILER_PERSISTENT_REUSE.md) for current
reuse boundaries and costs.

## Explore

Since alpha.15, a function query in a terminal opens the interactive compiler explorer:
`panack explain program.panack --function main`. Choose a source statement,
inspect its decisions and follow supporting source. Use `--text` immediately
after `explain` for the non-interactive report. Terminal diagnostic colours and
plain-output controls are described in the [toolchain guide](docs/guides/TOOLCHAIN.md#diagnostic-colours). See the
[explanation guide](docs/guides/COMPILER_EXPLANATIONS.md). This command checks the
program without running it.

| I want to… | Start here |
| --- | --- |
| Understand the language | [Language specification](docs/reference/SPEC.md) |
| Find standard-library APIs | [Standard library](src/stdlib/README.md) |
| Use HTTP in a program | [HTTP package](packages/http/README.md) |
| Serve a directory | [HTTP server tool](tools/http-server/README.md) |
| Understand local packages | [Package roots and manifests](docs/design/MODULE_PACKAGE_DESIGN.md#package-roots-manifest-and-source-distribution) |
| Understand compiler decisions | [Compiler explanations](docs/guides/COMPILER_EXPLANATIONS.md) |
| Build the compiler | [Development guide](docs/internals/DEVELOPMENT.md) |
| Understand the implementation | [Architecture](docs/internals/ARCHITECTURE.md) |
| See what is planned | [Roadmap](ROADMAP.md) |

## Contribute

See [contributor guidance](CONTRIBUTING.md) for the development workflow and
[security policy](SECURITY.md) for reporting vulnerabilities.
Panackelty is [MIT licensed](LICENSE); the photograph has its own attribution above.
The native digest adapter uses OpenSSL 3 or later under
[Apache 2.0](docs/licenses/OpenSSL-Apache-2.0.txt). Archive collision tables use
[Unicode data](docs/licenses/Unicode-License.txt).

Alpha.16 async stdlib APIs are described in the
[stdlib guide](src/stdlib/README.md#choosing-an-async-api), with a complete
[HTTP uptime example](examples/network/http_uptime/README.md). Install the matching compiler, VM and standard library together.

Development on `next` adds [exact decimal formatting](docs/reference/decimal-formatting.md)
with explicit precision and rounding. This API is not part of released alpha.16.
