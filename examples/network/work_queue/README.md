# Work queue

A shared in-memory checklist with a typed HTTP service and command-line client.
Tasks are added and completed by users; the service does not execute them.

From this directory, start the service in one terminal:

```sh
panack run serve 8090
```

In another:

```sh
panack run add http://127.0.0.1:8090 'Review the release notes'
panack run list http://127.0.0.1:8090
panack run complete http://127.0.0.1:8090 1
```

The [complete guide](https://github.com/sproates/panackelty/blob/d2c2eb809434371eb8d28162c98902c92806191b/docs/guides/WORK_QUEUE.md)
explains installation, the API, atomic state updates and failure handling.
Requires native alpha.20 or a matching development checkout. The service binds
only to loopback, retains at most 128 tasks, and loses its data when stopped.

## Get the complete source workspace

The [source workspace ZIP](https://github.com/sproates/panackelty/archive/d2c2eb809434371eb8d28162c98902c92806191b.zip)
contains the examples, task files, sample data, public packages and full guides
used by these links. Extract it into a directory you own and work from its root.
Installing this application only installs its named command and selected files;
it does not create that authoring workspace. In particular, the ledger task
workflow and worker-batch inputs belong to the full workspace.

This snapshot is development source, not a native toolchain download. For the
post-alpha.20 examples, follow its [contributor setup](https://github.com/sproates/panackelty/blob/d2c2eb809434371eb8d28162c98902c92806191b/CONTRIBUTING.md)
and use the compiler, VM and library from that same snapshot. The current
manifest spelling of alpha.20 does not establish compatibility with the published
alpha.20 toolchain. Release-specific downloads and pins will be selected separately.
