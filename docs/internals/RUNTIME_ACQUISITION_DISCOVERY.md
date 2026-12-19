# Application runtimes and release discovery

This RM#163 batch lets application installation obtain its declared runtime and
adds explicit official-release discovery. It builds on the installer/toolchain
stack integrated by PR #923. No release or website publication is included.

## Application preparation

The package tool inspects and validates a canonical exact runtime requirement
before acquisition. That inspection does not relax ordinary project commands:
restoration and preparation still use exact executing-runtime validation.

An application using the executing runtime keeps the existing preparation path.
For another version, the protected manager reuses a verified official receipt or
invokes the bundled installer in non-selecting preparation mode. It does not add
explicit retention. Offline preparation requires that runtime already cached with
its official provenance. Local installer provenance alone cannot satisfy a
request for a different official application runtime.

The outer protected invocation remains registered throughout acquisition and
preparation, preventing runtime retirement. The application adapter releases the
mutation lock for the installer, then reacquires it and rechecks the current
registry. A changed update target, newly installed package identity or command
collision aborts publication. The selected runtime's current reserved-command
set is checked under the final lock, including after a concurrent default change. It preserves concurrent default selection changes.
Receipt, executable and protocol checks run under mutation exclusion before the
candidate compiler, package tool and standard library prepare the application.
The revision retains its verified VM and bytecode; invocation never downloads or
recompiles. Active and retained previous revisions remain runtime retention roots.

## Release selection

The shell adapter owns bounded HTTPS transport to the fixed public GitHub release
endpoint. Panackelty's public JSON parser validates the response. Version policy
ignores drafts and unsupported tag spellings, rejects contradictory prerelease
flags and repeated canonical identities, and orders numeric components without
host-width limits. The alpha channel includes stable releases. The stable channel
excludes prereleases. Duplicate keys and malformed later pages fail the whole
request; no partial listing or selection is published.

At most 80 pages, 25 releases per page and 1 MiB per page are admitted. Reaching
the pagination bound without a final short page fails explicitly. Transport has
bounded timeouts and retries. Pages are disposable private staging, never an
offline authority for latest-release selection. A catalogue changing during
pagination can produce a retryable duplicate error; this is not a server snapshot.

Asset names and download URLs must match the fixed official release paths.
Listing reports platform-asset availability and unknown protocol eligibility;
the API has no management-protocol field. Archive acquisition performs protocol
checks. Update selects the highest version first, then checks eligibility. It
never falls back to an older supported release. Exact acquisition, same-version
identity checks, downgrade refusal and atomic selection reuse the established
installer and toolchain paths.

## Acceptance and limits

Focused acceptance covers semantic ordering, malformed metadata, offline hit/miss,
automatic acquisition without default/history changes or explicit retention,
compilation against a runtime-specific standard-library module, pinned invocation
after default changes, channel updates, unavailable newest releases, pagination,
late-page failures, rate limits and invalid options before network access.
Existing selection, receipt integrity, update, rollback and concurrent selection
controls run in the same installed suite. Release fixtures are relabelled complete
builds; they do not establish interoperability between two published releases.

Performance scope is installation and explicit discovery. Normal invocation gains
no catalogue parsing or network request. Parsing the saved 295,246-byte, 16-release public response took 0.20, 0.22 and
0.23 seconds locally (median 0.22 seconds), excluding network and acquisition.
No new startup-performance claim is made. Two published compatible releases,
signed/notarised macOS packaging and clean-Mac graphical acceptance remain release
gates. Website installation, application and toolchain guidance follows alpha.17
publication through the existing RM#163 follow-up.

### Validation and review

The final local checks passed: 30 policy assertions; 20 installed toolchain and
discovery scenarios; eight application-installation scenarios; eight lifecycle
scenarios; relocated installed-tool acceptance; 15 coverage-inventory/policy
checks; documentation links and shell syntax. The [delivery PR](https://github.com/sproates/panackelty/pull/924) records hosted
acceptance for the final revision; integration takes effect on its validated merge.
Compiler/VM semantics and the bootstrap seed are unchanged, so this batch uses
focused installed-consumer validation rather than another whole-project run.

Independent review identified a reserved-command collision after concurrent
default selection and an unrealistic 100-release page size for a 1 MiB limit.
Both are corrected. A paused-acquisition regression proves the collision refusal;
25 entries with 18 KiB bodies exercise realistic pagination. Follow-up independent
review found no remaining implementation blockers.
