# Create and run a project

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

Run verifies the existing lock and prepared dependencies without downloading or
changing pins. Generated projects are already prepared. After manually editing
dependencies, use the existing [dependency commands](TOOLCHAIN.md) to update or
restore them explicitly. Automatic first-run acquisition and general `deps add`
remain separate work. `check`, `compile`, source-file and bytecode commands retain
their existing behaviour.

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
