# Install and run applications

An application author supplies their program and manifest as an archive, Git
repository or local directory. Install it once, then run its named tools through `panack` from any
directory. You don't need to write a manifest, find the installed source files
or add another executable to PATH.

## Install a tool

Use the archive URL supplied by its publisher:

```sh
panack install https://example.com/releases/my-tools.tar.gz
panack my-tool --help
```

The URL and tool name above are illustrative. A downloaded archive works too:

```sh
panack install ./my-tools.tar.gz --offline
panack my-tool input.txt
```

You can also install from a project directory or an HTTPS Git repository:

```sh
panack install --path ./my-tools --offline
panack install --git https://example.com/my-tools.git --ref v1.0.0
panack install --git https://example.com/tools.git --ref main --subdir apps/my-tools
```

These forms take a private copy of the selected project files. Editing the original
working directory or moving a Git branch doesn't change the installed tool.
Git records the resolved full commit as well as the requested ref. Git URLs must
use HTTPS without embedded credentials; acquisition uses the existing isolated
Git transport. Choose a publisher you trust.

Installation reads the publisher's manifest and dependency lock, restores the
locked dependencies, and compiles every declared command before making any of
them available. `--offline` prevents remote acquisition; local or already cached
dependencies must be sufficient. Add `--sha256 DIGEST` to check the archive
against a SHA-256 digest supplied by the publisher.

To reinstall an HTTPS application offline, give the same original URL and archive
digest used by a retained installation:

```sh
panack install https://example.com/releases/my-tools.tar.gz --sha256 DIGEST --offline
```

Replace `DIGEST` with the publisher's 64-character SHA-256 value, also shown by
`panack info my-tool`. Both URL and digest must match a verified retained revision.
The restored source and locked dependency cache are copied locally, including
from an intact recovery copy if the original is damaged or missing. No archive
download or redirect discovery occurs. This can reuse installations made before
offline HTTPS support; no separate archive cache needs warming.

The application declares an exact Panackelty version. A protected managed
installation obtains that official runtime when needed, without changing your
default or the runtimes used by other tools. Compilation uses the required
runtime's compiler and standard library. `--offline` requires a verified cached
runtime as well as the source and dependencies; it never downloads a missing
runtime. A different cached runtime must have official release provenance.
An unmanaged source checkout can install only for its own version.

Installation does not run the application or any installation hooks. Running it gives it the
normal permissions of your user account.

## Run and discover commands

```sh
panack list
panack info my-tool
panack my-tool --help
```

`panack --help` also lists installed commands. After the command name, all
arguments belong to the application, including `--help`. Its current directory,
standard input/output/error, environment and file-creation permissions come from
your shell. Its exit status becomes the exit status of `panack`.

Invocation uses saved bytecode and the retained runtime. It verifies their
integrity and the retained source/assets, but does not compile, download or
restore dependencies. Removing the original downloaded archive or moving the
author's source directory doesn't affect an installed tool.

## Update an application

```sh
panack update my-tool
panack update my-tool --source ./my-tools-2.tar.gz --offline
```

The first form rereads the recorded source: an archive location, the selected
files in a directory, or the latest commit of the recorded Git ref. For Git,
`panack update my-tool --ref v2.0.0` selects another ref explicitly.
`--source` applies only to archive installations; updates cannot change source kind.

For archive installations with a publisher's new URL
or a moved local archive, use `--source`. Add `--sha256 DIGEST` to constrain the
new archive bytes. An update must retain the installed package identity, but may
add or remove commands. All new commands are compiled and checked for collisions
before one registry replacement makes the whole set available. Failure preserves
the working revision and its source record.

Local paths are recorded absolutely, so updates work from another directory.
Older development installations with relative source records need `--source`.
Offline local-archive updates work when their pinned dependencies are available.
For HTTPS, `panack update my-tool --offline` reuses the currently installed archive
digest and URL. It does not discover a newer version. Supply `--sha256 DIGEST` to
select another retained revision at that URL. Supplying `--source URL` offline
also requires an explicit digest, even when the URL is unchanged. Missing or
changed cached contents fail without replacement; there is no online fallback.
An immutable URL does not discover a newer release automatically.

Offline Git updates without `--ref` retain the recorded full commit. An offline
Git install, or an update supplying `--ref`, requires a full commit already
retained for the same URL and subdirectory. Branches and tags are never resolved
from stale offline data. Cleanup can remove that retained source; offline Git
reuse is not a permanent repository mirror.

HTTPS source reuse has the same retention boundary: uninstall leaves revisions
available until cleanup removes them. Cleanup preserves active and direct-previous
revisions and their recovery copies, but this is not a permanent download cache.
Offline install/update still compiles and verifies every command. Use repair or
rollback to restore already-compiled commands without recompilation.

`panack info my-tool` includes source kind, source digest and Git provenance. Installation and
invocation never implicitly update an application.

## Repair an installation or undo an update

```sh
panack repair my-tool
panack rollback my-tool
```

Repair restores the exact installed source, dependencies, runtime and compiled
commands from a verified local recovery copy. It does not contact the publisher,
resolve a newer version or compile again. `--offline` is accepted explicitly;
repair already works offline without it. An intact installation with an intact
recovery copy is left unchanged.

Rollback restores the most recent retained previous revision, including all its
commands and its required runtime. Names added by the update disappear and names
removed by the update return. A collision with another installed application
prevents the entire change. Repeating rollback returns to the revision just left.
Repair preserves that history. Neither command changes the default toolchain.

New installs and updates keep an independent recovery copy of each retained
revision. This costs one extra full copy, including its private VM and dependency
cache. Each copy uses the existing 256 MiB and 16,384-entry tree limits. Repair
can recreate a missing revision, but cannot recover when both the original and
its recovery copy are missing or changed. Older installations can acquire a
recovery copy by running repair while their contents are still intact. If exact
recovery is unavailable, the command fails without changing registration; preserve
any local edits before reinstalling from trusted publisher files.

Damaged originals and recovery copies are marked as quarantined and left in place.
Existing invocations keep their original paths; repair cannot undo edits already
made to files that a running program is reading. Quarantined files are preserved
and reported by cleanup for inspection. There is no automatic quarantine removal.

## Remove an application and reclaim space

```sh
panack uninstall my-tool
```

This removes every command belonging to that application. An already running
tool can finish. Its retained files remain until explicit cleanup. After stopping
tools and any background work they started, run:

```sh
panack cleanup
```

Cleanup keeps each active revision, one verified previous revision and their
recovery copies. Quarantined revisions remain preserved. Once an
application is uninstalled, all its recognised revisions become eligible for
removal. Active or uncertain invocations prevent cleanup. After stopping the tool
and its background work, use `panack toolchain recover` on a recovery-capable
protected installation to archive abandoned invocation records, then retry cleanup.
A surviving child holding the invocation lock prevents recovery. Older unmarked
or altered records remain preserved; a missing PID alone never permits removal.
See [interrupted invocation recovery](TOOLCHAIN.md#recover-after-an-interrupted-invocation)
for supported installations and limitations.

Interrupted deletion can be retried. Changed or added files in a retired revision
are preserved and reported. Unrecognised directories, unfinished staging and
revisions predating the cleanup protocol are retained for inspection. Cleanup
does not manage arbitrary detached processes or remove user projects. See the
[lifecycle contract](../internals/APPLICATION_LIFECYCLE.md) for recovery boundaries.

Installing the same archive again is harmless. An existing application with
different archive bytes, or a command name owned by another application, is
rejected; use `update` to select different archive bytes deliberately.

## Publish your application

Use [project creation](PROJECTS.md) to generate a working application with its
manifest and lock, or supply your own structure as described below.

The archive root must contain `panack.json`. A minimal application looks like:

```text
panack.json
src/
  main.panack
```

```json
{
  "schema": 1,
  "package": "example.mytools",
  "version": "1.0.0",
  "language": "modules-v1",
  "toolchain": "IMPLEMENTING_RELEASE",
  "source": "src",
  "exports": {},
  "dependencies": {},
  "description": "Useful tools for my project",
  "commands": {"my-tool": "main.panack"}
}
```

Replace `IMPLEMENTING_RELEASE` with the exact toolchain version reported by
`panack --version`. It is a placeholder, not an accepted version. Each command
maps to a `.panack` entry file relative to `source`. For example:

```panackelty
main(): Void { print("Hello from my tool") }
```

Declare between one and 64 commands. Names contain one to 64 lowercase ASCII
letters, digits or hyphens and start with a letter. Core commands and planned
manager commands are reserved, including `run`, `install`, `list`, `init`, `pack`
and `http-server`. `description` is optional, with a 1,024-byte UTF-8 limit;
terminal control characters are rendered safely when listing tools.

If the application has dependencies, generate and include `panack.lock.json`
using `panack deps lock --project panack.json`. Consumers restore your pins;
they don't create or update the lock. Local dependencies must fit inside the
published archive. Never include `.panack_modules`. Applications declaring
commands cannot themselves be imported as library dependencies.

An existing lock also records the application's own manifest, even when it has
no dependencies. After editing `panack.json`, including a version bump, validate
it before packing:

```sh
panack deps lock --project panack.json
```

If this reports `PKG_LOCK_STALE`, follow its `deps update` guidance and review the
resulting lock before publishing; an explicit update may change dependency pins.
Do not delete a dependency lock to bypass the check. A dependency-free application
may omit its lock, but a lock included in the archive must match the manifest.
This separate validation is especially important with alpha.20: its pack command
can accept a stale dependency-free lock that a recipient's install/update rejects.
The development pack command now rejects that case before writing an archive.

From the application directory, inspect the selected files and build an archive:

```sh
panack pack --list
panack pack --output ../my-tools.tar.gz
panack install ../my-tools.tar.gz --offline
panack my-tool
```

Packing includes `panack.json`, `panack.lock.json` when present, and the declared
source directory. Add assets and vendored local dependencies with the optional
manifest field `"files": ["assets", "vendor"]`. These are project-relative paths,
not globs. The same selection applies to directory and Git installation. Unselected
files aren't copied. Selected directories exclude Git metadata, `.panack*` managed
records and `.DS_Store`; the output archive and its checksum are excluded too.

`pack --list` lists the inventory. `pack --output` additionally verifies the
existing lock and dependency cache, compiles every declared command, and checks
the archive by extracting it again. It never downloads dependencies or rewrites
the lock. Restore dependencies before packing if their cache is missing.
Local dependencies must be wholly included through `files`.

Packing writes `my-tools.tar.gz` and `my-tools.tar.gz.sha256`. Existing outputs
are refused. The two outputs aren't an atomic pair: if publication is interrupted,
inspect and remove incomplete outputs before retrying. Share the archive and its
checksum through your normal release hosting; packing doesn't upload them.

Selected trees are limited to 16,384 entries and 256 MiB. Unsafe paths, links,
special files and case-colliding names are rejected. Portable ustar path-length
limits also apply to packed archives. Packing checks for source changes; keep the
project unchanged until it finishes.

Applications receive `PANACKELTY_APPLICATION_ROOT`, the retained archive root,
so they can locate bundled assets without changing the caller's directory. Treat
that tree as read-only: changing it invalidates the installed revision. Write
outputs or persistent state elsewhere. The application runtime variables are set
by Panack; compiler and stdlib path overrides are not passed to the application.

See the [installation contract and acceptance record](../internals/APPLICATION_INSTALLATION.md)
for storage, publication and recovery boundaries.
