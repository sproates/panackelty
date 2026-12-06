#!/bin/sh
set -eu
work=$(mktemp -d tests/worker-endpoints.XXXXXX)
trap 'rm -rf "$work"' 0
trap 'exit 1' HUP INT TERM
panack() {
    if [ -n "${PANACK_TEST_COMPILER:-}" ]; then
        PANACKELTY_STDLIB_PATH="$PWD/src/stdlib" ./panack-vm run "$PANACK_TEST_COMPILER" "$@"
    else
        ./bin/panack "$@"
    fi
}
cp tests/fixtures/workers/endpoint_dispatch.panack "$work/main.panack"
panack check "$work/main.panack" > /dev/null
panack run "$work/main.panack" > "$work/output"
test ! -s "$work/output"
panack compile "$work/main.panack" -o "$work/main.bc" > /dev/null
./panack-vm run "$work/main.bc" > "$work/output"
test ! -s "$work/output"
reject() {
    name=$1
    expected=$2
    if panack check "$work/$name.panack" > "$work/stdout" 2> "$work/stderr"; then
        echo "worker endpoint negative case accepted: $name" >&2
        exit 1
    fi
    grep -F "$expected" "$work/stderr" > /dev/null || { cat "$work/stderr" >&2; exit 1; }
}
sed 's/ProductContext("drinks", "tea")/CatalogueContext("wrong")/' "$work/main.panack" > "$work/wrong.panack"
reject wrong 'argument 2 to bind'
cat > "$work/capture.panack" <<'SOURCE'
pure capture(endpoint: WorkerEndpoint): PureFn[WorkerEndpoint] {
  pure (): WorkerEndpoint => endpoint
}
pure main(): Unit { () }
SOURCE
reject capture 'capture'
cat > "$work/nested_capture.panack" <<'SOURCE'
record Box { values: [WorkerEndpoint] }
pure capture(box: Box): PureFn[Box] { pure (): Box => box }
pure main(): Unit { () }
SOURCE
reject nested_capture 'capture'
cat > "$work/state.panack" <<'SOURCE'
record Box { endpoint: WorkerEndpoint }
make(value: Box): State[Box] { State(value) }
pure main(): Unit { () }
SOURCE
reject state 'State'
cat > "$work/direct_state.panack" <<'SOURCE'
make(value: WorkerEndpoint): State[WorkerEndpoint] { State(value) }
pure main(): Unit { () }
SOURCE
reject direct_state 'State'
cat > "$work/equality.panack" <<'SOURCE'
record Box { endpoint: WorkerEndpoint }
pure compare(left: Box, right: Box): Bool { left == right }
pure main(): Unit { () }
SOURCE
reject equality 'operator'
cat > "$work/generic_capture.panack" <<'SOURCE'
record Box[T] { value: T }
pure capture(value: Box[Box[WorkerEndpoint]]): PureFn[Box[Box[WorkerEndpoint]]] {
  pure (): Box[Box[WorkerEndpoint]] => value
}
pure main(): Unit { () }
SOURCE
reject generic_capture 'capture'
cat > "$work/generic_equality.panack" <<'SOURCE'
record Box[T] { value: T }
pure compare(left: Box[Box[Box[WorkerEndpoint]]], right: Box[Box[Box[WorkerEndpoint]]]): Bool {
  left == right
}
pure main(): Unit { () }
SOURCE
reject generic_equality 'operator'
cat > "$work/recursive_capture.panack" <<'SOURCE'
enum Chain[T] { End, Link(T, Chain[T]) }
pure capture(value: Chain[Chain[WorkerEndpoint]]): PureFn[Chain[Chain[WorkerEndpoint]]] {
  pure (): Chain[Chain[WorkerEndpoint]] => value
}
pure main(): Unit { () }
SOURCE
reject recursive_capture 'capture'
cat > "$work/recursive_argument.panack" <<'SOURCE'
record Recursive[T] { next: Option[Recursive[WorkerEndpoint]], value: T }
pure capture(value: Recursive[Nat]): PureFn[Recursive[Nat]] {
  pure (): Recursive[Nat] => value
}
pure main(): Unit { () }
SOURCE
reject recursive_argument 'capture'
cat > "$work/generic_resources.panack" <<'SOURCE'
record Box[T] { value: T }
pure capture(value: Box[Box[HttpStream]]): PureFn[Box[Box[HttpStream]]] {
  pure (): Box[Box[HttpStream]] => value
}
pure main(): Unit { () }
SOURCE
reject generic_resources 'capture'
cat > "$work/generic_allowed.panack" <<'SOURCE'
record Box[T] { value: T }
enum Chain[T] { End, Link(T, Chain[T]) }
// Expanding recursion must terminate; an unused parameter stores no endpoint.
record Ghost[T] { next: Option[Ghost[[T]]] }
record Callback[T] { invoke: PureFn[T] }
pure capture(value: Box[Box[Nat]]): PureFn[Box[Box[Nat]]] {
  pure (): Box[Box[Nat]] => value
}
pure chain(value: Chain[Nat]): PureFn[Chain[Nat]] { pure (): Chain[Nat] => value }
pure ghost(value: Ghost[WorkerEndpoint]): PureFn[Ghost[WorkerEndpoint]] {
  pure (): Ghost[WorkerEndpoint] => value
}
pure compare(left: Ghost[WorkerEndpoint], right: Ghost[WorkerEndpoint]): Bool { left == right }
pure callback(value: Callback[WorkerEndpoint]): PureFn[Callback[WorkerEndpoint]] {
  pure (): Callback[WorkerEndpoint] => value
}
pure main(): Unit { () }
SOURCE
panack check "$work/generic_allowed.panack" > /dev/null
cat > "$work/key.panack" <<'SOURCE'
pure keys(endpoint: WorkerEndpoint): Set[WorkerEndpoint] { set([endpoint]) }
pure main(): Unit { () }
SOURCE
reject key 'key'
cat > "$work/construct.panack" <<'SOURCE'
pure make(): WorkerEndpoint { WorkerEndpoint(1) }
pure main(): Unit { () }
SOURCE
reject construct 'WorkerEndpoint'
cat > "$work/primitive.panack" <<'SOURCE'
async send(endpoint: WorkerEndpoint): Result[Unit, Str] {
  await worker_send_async(endpoint, "data".encode_utf8())
}
pure main(): Unit { () }
SOURCE
reject primitive 'worker_send_async'
cat > "$work/payload.panack" <<'SOURCE'
import stdlib/internal/worker/async as worker
async send(endpoint: WorkerEndpoint): Result[Unit, Str] {
  await worker.send(endpoint, endpoint)
}
pure main(): Unit { () }
SOURCE
reject payload 'expected Bytes'
rm "$work/"*.panack
"${PANACK_NATIVE_MODULE_TEST:-build/vm/test_modules}" worker-source "$work/main.bc" > "$work/output"
printf 'compiled source worker send/receive: ok\n' > "$work/expected"
cmp "$work/expected" "$work/output"
printf 'source worker endpoint execution and restrictions: ok\n'
