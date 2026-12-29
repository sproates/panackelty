# Independent HTTP tool ownership

The managed launcher keeps `panack http-server` stable while allowing the official
server to be updated independently. A toolchain installation leaves the bundled
server selected. `panack update http-server` is the explicit opt-in.

HTTP server 0.1.0 is public and accepted with the alpha.19 manager. Retain its
declared alpha.18 runtime for preparation/execution. Alpha.18 alone rejects
GitHub's signed asset redirect; see the
[first-release record](../releases/HTTP_0_1_0_ACCEPTANCE.md).

## Commands and selection

```sh
panack toolchain install 0.1.0-alpha.18
panack info http-server
panack update http-server
panack update http-server --version 0.1.0
panack update http-server --offline
panack repair http-server
panack repair http-server --offline
panack rollback http-server
panack uninstall http-server
```

The version above is published and accepted with alpha.19. Default discovery
selects the newest published official HTTP version. Its declared runtime must be
available and support HTTP ownership. Missing prerequisites stop the update with
an explicit installation instruction; the manager does not acquire a language
version or silently select an older HTTP release. Offline selection uses verified
retained releases only. An identical release is a no-op and preserves history.
Default discovery never downgrades an installed version; use an explicit version
or rollback to choose an older release.

Only an absent independent selection uses the bundle. A missing or damaged selected
revision fails visibly. Repair first uses the exact original or verified recovery
copy. If both are missing or damaged, online repair uses a retained recovery
record to reacquire the same official source archive. It verifies the current
release/asset identities and digest against that record, restores the publisher's
locked dependencies and compiles with the exact retained toolchain. The complete
rebuilt revision must match the original registry pin before activation, including
bytecode, runtime and rollback history. Changed metadata, dependencies or build
output cannot become a replacement revision.

Offline repair never downloads and still needs one intact payload copy. Online
reconstruction needs the small recovery record, the matching verified toolchain
and available publisher assets. Missing prerequisites fail with the current
selection unchanged; repair does not upgrade or acquire another toolchain. New
installations retain the record automatically. An intact older independent
installation gains it through `panack repair http-server --offline`; a record
cannot be recreated retrospectively after both older payload copies are lost.

Rollback restores the prior independent revision, or the bundle after the first
independent selection. Uninstall explicitly restores the bundle. It does not remove
the bundled server. `info` identifies the owner, independent version, pinned
toolchain and bundled fallback; `list` has one `http-server` entry. The separately
installed `http-server-pilot` is untouched.

## Admission and receipts

Ordinary manifests describe command-name syntax. Generic application packing,
archive/path/Git installation and preparation still reject reserved names.
Project creation also retains its non-reserved-name rule. The internal official
preparation operations accept only package `panackelty.http_server` with the single
command `http-server`. Calling a preparation operation does not install anything
or grant ownership.

The managed update route acquires metadata from `sproates/panackelty` on GitHub:

* Tag: `http-server-vVERSION`.
* Source asset: `panack-http-server-VERSION.tar.gz`.
* The published release and uploaded asset must have matching official API and
  download URLs, numeric release/asset identities and an API-provided SHA-256 digest.

The metadata parser is Panackelty code. The shell adapter handles bounded HTTPS
metadata acquisition and publication. Archive extraction, digest verification,
manifest policy, dependency restoration and compilation use the existing package
tool. Generic source URLs, local paths, Git selectors and caller checksums cannot
replace the official source through this route.

The immutable application revision includes `http-release.json`, the validated
five-line `http-receipt`, and `source-kind=official-http-v1`, alongside the existing
source, dependency closure, metadata, bytecode and runtime. Its existing whole-tree
pin binds these files to the generation's registry entry. Dispatch revalidates
ownership without a network lookup. Changed release or asset identities/digests
are refused when a verified retained receipt for that version exists. Publication
must independently refuse overwriting versions; local cleanup is not a permanent
catalogue of every release ever used.

The separate `applications-v1/http-repair/REVISION` directory retains only the
original control files, not another source, bytecode or runtime copy. Those files
are bounded, owned-file recovery hints, never independent authority: reconstructed
contents must satisfy the committed whole-tree pin. A failed attempt preserves
damaged payloads for diagnosis. Successful repair creates a fresh immutable pair
and uses the existing atomic selector transaction. Cleanup removes a matching
record only when its verified payload is unreferenced and eligible for retirement;
changed or unknown record contents are preserved.

## Migration and compatibility

The generation layout, manager protocol and bytecode version are unchanged.
Selection and rollback use the existing atomic registry transaction. Running
applications retain their existing leases and runtime copies. Failed preparation
or publication does not replace the selected generation.

Capable distributions include `share/panackelty/http-command-ownership` with value
`1`; their package tool also reports `app-http-capability=1`. Toolchain switching
and installer activation require this capability for an active HTTP selection
and verify its ownership receipt. Older managers' reserved-command checks already
refuse an active `http-server` registry entry.

After explicit uninstall, ordinary cleanup can retire the unselected revisions.
Their underlying tree, recovery and previous-pin formats remain readable by the
existing generic machinery; no incompatible generation format needs migration.
The focused fixture proves refusal while selected, return to bundled operation,
selection of a capability-missing candidate and cleanup.

New `panack-http-server` wrappers call the public `http-server` command. The
internal `--bundled-http` route remains explicit. Retained distribution bytes and
unrelated user launchers are not rewritten. Unmanaged archives keep bundled
operation. This adds no PATH entry.

## Evidence and remaining acceptance

Use `make http-command-ownership-check` for the managed lifecycle and local TLS
extraction fixtures. The release-metadata and manifest-policy unit fixtures are
registered with the existing compiler/package tests. Managed coverage includes
opt-in, both launchers, listing, idempotence, discovery, changed release identity,
damage refusal, repair, rollback, uninstall, mutation exclusion, failed publication,
compatible runtime switches and incompatible installer/selector refusal.
Recovery cases delete or corrupt both payload copies, exercise local TLS archive
reacquisition with a locked dependency, preserve pins/history across default-toolchain changes,
and reject offline recovery, missing records/runtimes, symlinked records, changed
release identities, unavailable metadata and changed archive/control bytes.
The test distribution maps the fixed official archive request to a local TLS peer;
it uses the real extraction, preparation, compilation and admission paths. This
transport seam grants no production URL override and is not live-release evidence.

Existing application, relocation, project creation, HTTPS and recovery checks cover
the unchanged generic paths and lease machinery. This is focused evidence, not
whole-project validation. Official publication and Linux/macOS source-archive
acceptance, stock released-manager interoperability and alpha.19 macOS package
acceptance are complete. The [bounded startup comparison](../roadmap/records/http-startup-comparison.md)
finds a local repeat-launch readiness median of 0.56–0.73 seconds for the
independent application against 0.24–0.27 seconds bundled. Managed dispatch is
the recommended optimisation target; performance acceptance remains open. The
follow-up consolidates duplicate checks inside application-admission phases,
retaining complete validation after mutation and lease gates. Interleaved local
readiness medians improve from 0.600 to 0.525 seconds; this is a bounded local
gain, not general performance acceptance. The
[publication integration](HTTP_TOOL_PUBLICATION.md) now assembles a pinned source
archive, checks it on Linux/macOS and supplies create-only publication gates;
live installation uses the published package-manager correction described above.
No website publication follows from this implementation.
