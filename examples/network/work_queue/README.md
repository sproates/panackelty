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

The [complete guide](https://github.com/sproates/panackelty/blob/next/docs/guides/WORK_QUEUE.md)
explains installation, the API, atomic state updates and failure handling.
Requires native alpha.20 or a matching development checkout. The service binds
only to loopback, retains at most 128 tasks, and loses its data when stopped.
