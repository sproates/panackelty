# Installer foundation

Integrated into `next` through PR #923 on 19 December 2026. This record preserves
the original batch boundaries; subsequent runtime acquisition and discovery are
described in [the current delivery record](RUNTIME_ACQUISITION_DISCOVERY.md).


This records the original installer batch. The
[shared manager foundation](SHARED_MANAGER_FOUNDATION.md) supersedes its v1
selection and removal behaviour for protocol-2 distributions: runtime/application
generations become authoritative, and whole-installation removal is deferred.

The installer work implements automatic Bash/zsh PATH setup and the macOS arm64
package foundation for RM#163 / RM#120 (GI#255). Application command registration,
named-tool dispatch and the shared application generation are later batches.
This foundation retains the existing `panackelty-installer-v1` per-user runtime
layout; it must not claim support for application records that do not exist yet.

## Terminal installation

`scripts/install.sh` offers PATH integration for Bash and zsh. Automation chooses
`--configure-path` or `--no-configure-path`. `--bin-dir` selects a different absolute
command directory. Interactive consent is read from the terminal, so a piped
installer does not consume its own source as an answer. Supported shell lookup is
checked in fresh login and interactive shells, with a minimal starting PATH.
Users normally only need to open a new terminal afterwards.

Bash integration covers `.bashrc` and its selected login profile. zsh integration
respects `ZDOTDIR` and covers `.zshrc` and `.zprofile`. The installer quotes the
absolute path as shell data, preserves existing text and permissions, records the
original and resulting configuration, and does not duplicate a managed block.
Records are keyed by the actual profile path, so changing shell or `ZDOTDIR`
retains every uninstall record. Uninstall restores unchanged managed profiles and
preserves externally changed profiles with a diagnostic. It refuses symlinked
configuration and conflicting commands. Recovery records are persisted before
profile edits; handled failures restore unchanged edits, and abrupt interruption
can be retried after clearing the dead installer's lock. Failed fresh-shell lookup
also rolls back runtime/command activation.

A verified local archive is also accepted:

```sh
sh scripts/install.sh --version 0.1.0-alpha.16 \
  --archive /absolute/path/panackelty-0.1.0-alpha.16-macos-arm64.tar.gz \
  --sha256 EXPECTED_DIGEST --configure-path
```

Use the actual trusted digest, not the placeholder. The same checksum, archive
layout, version and compiler smoke checks run as for downloaded releases. This
is the package bootstrap's offline input path, not a different runtime installer.

## macOS package build

Build on macOS arm64 from the validated native package tree. Release builds require
Developer ID Application and Developer ID Installer identities plus a notarytool
keychain profile. Credentials are not committed or supplied in command-line
password arguments.

```sh
make package-macos-pkg \
  MACOS_APPLICATION_IDENTITY='Developer ID Application: YOUR IDENTITY' \
  MACOS_INSTALLER_IDENTITY='Developer ID Installer: YOUR IDENTITY' \
  MACOS_NOTARY_PROFILE='panackelty-release'
```

The builder signs Mach-O payloads with Hardened Runtime and timestamps, builds
and signs the Installer product, submits it for notarisation, staples and verifies
the ticket, and assesses the final package before producing the requested output.
It never installs the package. Failed steps leave no output advertised as complete.
The [release integration](MACOS_RELEASE_DELIVERY.md) makes this artifact mandatory
for publication. Signing provisioning and real signed/clean-Mac acceptance remain
release gates.

For local package structure tests only:

```sh
sh scripts/macos/build-package.sh --runtime build/package/panackelty \
  --output /absolute/path/panackelty-test.pkg --unsigned-test-package
```

Unsigned output is explicitly labelled as a test artifact. It is not a release
candidate, and Gatekeeper must not be disabled to claim acceptance. Package signing
and notarisation credentials were unavailable during foundation development.

## Ownership and upgrade boundary

The package installs immutable versioned payloads under `/Library/Panackelty` and
an owned `/usr/local/bin/panack` link. `/etc/paths.d/panackelty` registers that
command directory for standard macOS login shells. Privileged scripts inspect
only system destinations. They never read a user's profile, run their toolchain
or select a user based on the console session.

The bootstrap runs as the invoking user. First use copies and verifies the
included archive through the same installer, without network access or another
PATH link. Later invocations use the retained per-user runtime. Package upgrades
change the system default for new users; existing users keep their selected
runtime until an explicit terminal-installer upgrade. Bootstrap protocol 1 is
checked before activation; incompatible downgrades are refused.

A root-owned system mutation lock serialises package changes. A per-user lock
serialises user preparation. Failed first-use copying never activates a partial
runtime. An interrupted package mutation leaves its lock for administrator
inspection: after confirming Installer has stopped, inspect the recorded slot and
remove only `/Library/Panackelty/.mutation` before repeating installation. Do not
remove payloads while diagnosing an active installation.

System command removal is explicit:

```sh
sudo /Library/Panackelty/current/uninstall --system-only
```

It removes owned command/PATH activation and retains user data and system payloads.
Payload reclamation is deliberately not part of this foundation; the later shared
lifecycle/retention implementation will own it. Reinstalling the package restores
the system command. Package receipts alone do not authorise removal of user data.

## Validation and remaining acceptance

`make installer-check` runs the offline terminal tests and, on macOS arm64, builds
and expands a real unsigned product package. The package install scripts are
rewritten to a disposable filesystem for execution tests; they never target the
host's `/Library`, `/usr/local` or `/etc`. Tests cover consent, quoted paths,
Bash/zsh discovery, rollback, profile preservation, archive failures, system
conflicts, repeat package activation, protocol refusal and isolated first use.
The optional `PANACK_PACKAGE_TEST_RUNTIME` input adds a real package-tree smoke:
build/expand the package, install its included archive into a temporary user home,
run a Panackelty program and check the bundled HTTP tool's help. This passed with
the existing alpha.16 package tree. It does not install a development runtime as
the user's stable release.

Independent review found and corrected restrictive-umask package permissions,
profile records lost during shell changes, and legacy terminal-link ownership
during package coexistence. Added regressions cover each finding, persistent
profile recovery after abrupt interruption and failed-lookup rollback. The final
follow-up found no remaining material concerns in this foundation.

An additional repository-layout harness run passed its installer-adjacent layout
checks, then stopped at the existing `tests/no_python.sh` policy conflict with
tracked comparative Python fixtures in `tests/comparisons/`. Those files and that
policy are unchanged from the branch's `next` baseline. This is recorded as a
failing broader check, not a pass or a reason to remove the comparative evidence.

This is focused installer evidence. It does not establish Finder/Installer GUI
acceptance, signed Gatekeeper acceptance, notarisation, actual administrator
permissions or the eventual application-management workflow. Those remain explicit
release/implementation gates. No published release, stable local installation or
live website is changed by this batch. Compiler and VM behaviour are unchanged;
first-use copies add one-time installation work, while warm bootstrap dispatch
performs only local ownership/protocol checks before executing the selected runtime.
