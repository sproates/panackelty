# Create a tool and share it

This journey uses the installation and application commands in alpha.17.
Start with an installed `panack`; no compiler checkout is needed. See the
[installation guide](INSTALLATION.md) for the released distribution.

## As the author

Create a project in your normal projects directory:

```sh
panack init hello-tool
cd hello-tool
panack run
```

It prints `Hello from Panackelty!`. Edit `src/main.panack` to make it your program.
The generated manifest already declares `hello-tool` as its installable command.
To prepare an archive for somebody else:

```sh
panack pack --output ../hello-tool.tar.gz
```

Send that archive, or host it and share its URL and generated SHA-256 sidecar.
The recipient does not need your working directory or a new manifest.
Use [the publishing guide](APPLICATIONS.md#publish-your-application) for assets,
locked dependencies and Git distribution.

## As the recipient

After installing Panackelty, open a new terminal. From the folder containing the
archive:

```sh
panack install ./hello-tool.tar.gz --offline
panack hello-tool
```

The offline form works when the exact required runtime and dependencies are
available. Omit `--offline` to permit acquisition when needed. Once installed,
`panack hello-tool` works from any directory. Moving or deleting the downloaded
archive does not remove the installed tool.

Authors changing the version in `panack.json` must also validate any existing
lock before packing the new archive. Follow the
[publisher lock instructions](APPLICATIONS.md#publish-your-application), including
the alpha.20 caveat. Recipients install the supplied lock; they should not need
to repair it themselves.

When the author supplies a new archive:

```sh
panack update hello-tool --source ./hello-tool-v2.tar.gz --offline
panack hello-tool
panack rollback hello-tool
panack hello-tool
```

Update compiles and checks every command before switching the installation.
Rollback restores the previous version. `panack repair hello-tool` uses a verified
local recovery copy if installation files are damaged; it does not fetch a newer
version. See [application management](APPLICATIONS.md) for HTTPS/Git sources,
retention, cleanup and explicit offline pins.

## Create a stateful HTTP service

```sh
panack init status-tool --http
cd status-tool
```

Replace `src/main.panack` with this complete program:

```panack
import http/server as http
import stdlib/time/async as time
import stdlib/state/async as state
import stdlib/host/async as host
import stdlib/format as format

async main(): Unit {
  arguments = await host.arguments()
  port = (arguments.first() ?? "8082").parse_nat()
  started <- await time.now() or problem {
    reported = await host.stderr("Cannot start: the monotonic clock is unavailable.")
    await host.exit(1)
  }

  requests = await state.create[Nat](0)
  server = http.create_bound_server("127.0.0.1", port)
  server.get("/status", async (request, response): Result[Unit,Str] => {
    total = await state.update(requests, (current) => current + 1)
    now <- await time.now() or problem {
      response.status(503)
      response.send("Requests counted: ${total}; uptime unavailable: the clock could not be read.")
      return Ok(())
    }
    response.send("Requests counted: ${total}; uptime: ${format.decimal(now.difference(started).as_seconds(), places: 3)} seconds")
    Ok(())
  })

  await server.listen() or problem {
    reported = await host.stderr(problem.message)
    await host.exit(1)
  }
  ()
}
```

Start it with `panack run`. In another terminal, request
`curl http://127.0.0.1:8082/status` twice. The count increases from 1 to 2, and
uptime is shown in seconds with three decimal places. Stop it with Ctrl-C.
Choose another port with `panack run -- 8083` if 8082 is occupied.

The generated project contains its HTTP dependency and publishing settings.
`panack pack --output ../status-tool.tar.gz` prepares it for the same installation
workflow. A recipient runs it with `panack status-tool`, or
`panack status-tool 8083` to choose a port. No paths inside the Panackelty
installation appear in either person's commands.

For a static folder, no project is needed: use `panack http-server --root .`.
The default address is `http://127.0.0.1:8000/`.
