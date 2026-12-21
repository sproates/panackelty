# Create and run a project

For the complete author-and-recipient journey, see [create a tool and share it](SHARE_A_TOOL.md).

Start with an installed `panack` command. You don't need a compiler checkout,
a handwritten manifest or the location of Panackelty's bundled packages.

## Create a command-line tool

From the directory where you keep your projects:

```sh
panack init hello-tool
cd hello-tool
panack run
```

The program prints:

```text
Hello from Panackelty!
```

Edit `src/main.panack` to change the program. Initialisation creates `panack.json`
and `panack.lock.json`, records this toolchain's exact version, and declares
`hello-tool` as the application's installable command. The default package name
is `app.hello_tool`; use `panack init hello-tool --name example.hello` to choose it.

Directory names must form a lowercase tool name beginning with a letter, with
letters, digits or hyphens thereafter. Underscores become hyphens in command names.
Core command names are reserved. The destination's parent must already exist.
Run init from outside the destination: absent and empty directories are supported,
but `panack init .`, nonempty directories and symbolic-link destinations are refused.
No Git repository is created and no editor opens automatically.

`panack run` uses only `panack.json` in the current directory. It never searches
parent directories. Pass arguments to your program after `--`:

```sh
panack run -- input.txt --verbose
```

An explicit project still works from any directory:

```sh
panack run --project /path/to/hello-tool/panack.json input.txt
```

Run creates a missing lock and prepares missing dependencies before compiling.
An existing lock always keeps its pins: changed manifests or altered cached files
are refused. Generated projects are already prepared. `check` and `compile`
only verify existing preparation; source-file and bytecode commands are unchanged.

| Mode | Behaviour |
| --- | --- |
| `panack run` | Create a missing lock; acquire missing dependencies as needed. |
| `panack run --locked` | Require a matching lock; restore missing files at its exact pins. |
| `panack run --offline` | No network acquisition. Local archives can still be extracted. |
| `panack run --frozen` | Require a matching lock and fully prepared dependencies; no acquisition. |

Combine `--locked` with `--offline` for pinned local-only preparation. Put these
options before `--`, which begins your program's arguments. A first Git lock
requires network discovery, even when you supply a full commit. Cached, verified
Git dependencies can be used offline once locked.

## Add a dependency

From your project directory:

```sh
panack deps add http
panack deps add utilities --path ../utilities
panack deps add data --archive ../data.tar.gz
panack deps add parser --archive https://example.org/parser.tar.gz
panack deps add helpers --git https://example.org/helpers.git --ref v1.2.0
```

Choose only the dependencies your program needs. There is no package registry
lookup: `http` is a special bundled package, and every other dependency needs an
explicit source. Use `--subdir packages/helpers` for a Git subdirectory. A local
source path is relative to your current directory; Panack stores it relative to
the project, including when you pass an absolute path. Use `--project
/path/to/tool/panack.json` from elsewhere. `--offline` refuses network acquisition.

Addition updates the manifest and lock together, preserves all existing pins
(including shared transitive packages), and refuses an existing alias. The HTTP
shorthand copies the selected toolchain's package to `vendor/http` and includes it
in publishing. It does not update itself when the toolchain changes.

Use [explicit update or restore](TOOLCHAIN.md#locked-local-dependencies-on-next)
after manual dependency edits or cache damage. A present cache with missing or
stale state also needs explicit restore; normal run will not silently replace it.
If an edit was interrupted, Panack blocks project loading and points to
`panack deps restore --project panack.json`. Recovery refuses externally changed
metadata or affected dependency files. It may leave unused acquired files after
rollback; it never deletes them as if they belonged to the old graph.

## Create an HTTP service

```sh
panack init status-tool --http
cd status-tool
panack run
```

In a second terminal:

```sh
curl http://127.0.0.1:8082/status
```

The response is `Hello from Panackelty!`. Stop the service with Ctrl-C.
To choose another port, use `panack run -- 8083` and change the request URL.
The starter binds to loopback; edit its source when you deliberately want a
network-accessible service.

`--http` copies the HTTP package bundled with the selected toolchain into
`vendor/http`, declares the dependency and includes it in the lock. This needs no
network access. The project can be moved without changing its dependency paths. Run it with
the recorded toolchain version. Its HTTP source doesn't
silently change on a toolchain upgrade. The generated manifest includes `vendor`
in its publishing file list.

The starter is a complete editable program. Read the [HTTP API](../reference/http-server.md)
for handlers, request parsing, responses and server lifecycle, and the
[HTTP playbook](HTTP_PLAYBOOK.md) for larger examples.

## Serve an existing folder

A simple file server needs no project at all:

```sh
panack http-server --root .
```

Open `http://127.0.0.1:8000/`. Use `--port`, `--host`, `--no-cache` or `--noindex`
as needed; `panack http-server --help` describes the options. The tool executes
saved bytecode from the selected distribution without compiling or downloading.
The older `panack-http-server` launcher remains supported.

`panack list` includes the bundled server and your installed application commands.
`panack info http-server` explains its ownership. Update it with its Panackelty
runtime: application update, rollback, repair and uninstall commands cannot replace
this distribution-owned tool.

## Share your tool

From the project directory:

```sh
panack pack --output ../hello-tool.tar.gz
```

Give users the archive or a Git repository URL and the
[application installation instructions](APPLICATIONS.md). They install it once
and run `panack hello-tool` from anywhere. They don't create manifests or copy
bundled packages themselves.
