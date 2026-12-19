# Install and run applications

An application author publishes an archive containing their program and its
manifest. Install it once, then run its named tools through `panack` from any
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

Installation reads the publisher's manifest and dependency lock, restores the
locked dependencies, and compiles every declared command before making any of
them available. `--offline` prevents remote acquisition; local or already cached
dependencies must be sufficient. Add `--sha256 DIGEST` to check the archive
against a SHA-256 digest supplied by the publisher.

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

The first form rereads the recorded archive location. For a publisher's new URL
or a moved local archive, use `--source`. Add `--sha256 DIGEST` to constrain the
new archive bytes. An update must retain the installed package identity, but may
add or remove commands. All new commands are compiled and checked for collisions
before one registry replacement makes the whole set available. Failure preserves
the working revision and its source record.

Local paths are recorded absolutely, so updates work from another directory.
Older development installations with relative source records need `--source`.
Offline local-archive updates work when their pinned dependencies are available.
Offline HTTPS root acquisition is not implemented; it fails without replacement.
An immutable URL does not discover a newer release automatically.

`panack info my-tool` includes the source and archive digest. Installation and
invocation never implicitly update an application. Repair and rollback remain
later work.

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

Cleanup keeps each active revision and one verified previous revision. Once an
application is uninstalled, all its recognised revisions become eligible for
removal. Active or uncertain invocations prevent cleanup. A launcher crash leaves
an uncertain lease even if its PID no longer exists; automatic recovery of those
leases is not implemented yet. Establish that the tool and its background work
have stopped before manual recovery.

Interrupted deletion can be retried. Changed or added files in a retired revision
are preserved and reported. Unrecognised directories, unfinished staging and
revisions predating the cleanup protocol are retained for inspection. Cleanup
does not manage arbitrary detached processes or remove user projects. See the
[lifecycle contract](../internals/APPLICATION_LIFECYCLE.md) for recovery boundaries.

Installing the same archive again is harmless. An existing application with
different archive bytes, or a command name owned by another application, is
rejected; use `update` to select different archive bytes deliberately.

## Publish your application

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

Create a portable tar.gz archive with the manifest at its root. From the
application directory, for the dependency-free example above:

```sh
COPYFILE_DISABLE=1 tar --format ustar -czf ../my-tools.tar.gz panack.json src
panack install ../my-tools.tar.gz --offline
panack my-tool
```

Include the lock, vendored dependencies and assets when present. Archives reject
unsafe paths, links, special files and colliding names. A public `panack pack`
command and installation directly from Git or a working directory are later work.

Applications receive `PANACKELTY_APPLICATION_ROOT`, the retained archive root,
so they can locate bundled assets without changing the caller's directory. Treat
that tree as read-only: changing it invalidates the installed revision. Write
outputs or persistent state elsewhere. The application runtime variables are set
by Panack; compiler and stdlib path overrides are not passed to the application.

See the [installation contract and acceptance record](../internals/APPLICATION_INSTALLATION.md)
for storage, publication and recovery boundaries.
