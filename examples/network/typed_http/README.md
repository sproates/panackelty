# Typed HTTP services

Two independent Panackelty processes exchange a versioned greeting contract over
HTTP. The gateway validates the caller's JSON, sends a typed request to the
greeting service and validates its typed response. Both use the same explicit
[contract module](src/contract.panack). No reflection or generated bindings are
involved.

Follow the [complete guide](../../../docs/guides/TYPED_HTTP.md) for commands,
message validation, errors and packaging. This example uses the alpha.17 POST
client and language features; use a matching development or released toolchain.

From this directory, in separate terminals:

```sh
panack run greeting 8085
panack run gateway 8086 http://127.0.0.1:8085/greet
```

Then send a request to the gateway:

```sh
curl -H 'Content-Type: application/json' \
  --data-binary '{"version":1,"name":"Ada"}' http://127.0.0.1:8086/welcome
```

Expected body: `{"version":1,"message":"Hello, Ada!"}`.
Stop each service with Ctrl-C. Listeners bind only to loopback.
