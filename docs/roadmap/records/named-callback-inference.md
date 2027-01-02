# Named/default callback inference

RM#64 / GI#170, 2 January 2027. First implementation batch following the
[bounded assessment](inference-diagnostics-assessment.md), based on next `15af0cdd`.
Delivery takes effect on validated integration. No release allocation or publication.

## Behaviour

A typed inline callback now supplies generic result evidence when a call uses
labels or omits defaults, just as it does positionally. This includes imported
functions, methods and `workers.scope`. Explicit generic arguments and typed
callback temporaries remain valid but are no longer needed for these cases.

```panackelty
pure apply[T](callback: PureFn[Nat,T], value: Nat = 1): T { callback(value) }
main(): Void {
  print(apply((n: Nat): Nat => n + 1))
  print(apply(callback: (n) => n + 1))
}
```

Both calls print `2`. This uses existing input-based inference; expected receiving
types, later statements and callback bodies do not supply missing callback input
types. Genuine ambiguity still asks for an annotation. Incompatible types, wrong
effects and scoped-capability escapes remain errors.

## Correction and safety boundary

`body_named_call` previously checked a freshly bound callback against an expectation
that still contained generic holes, producing `PureFn[Nat,Nat]` versus
`PureFn[Nat,unresolved type]`. It could also refine away the actual evidence before
its final positional inference pass.

The correction checks and refines a supplied argument early only when that
expectation is complete. Otherwise it retains the bound argument's actual type
for the existing final inference/checking pass. No extra callback-binding pass,
worker-specific rule, new type relation or global solver is added. The final call
still checks every argument against its substituted contract.

Concrete checks remain at the original written evaluation point. This preserves
guard proofs before later arguments mutate their original variables. Supplied
arguments still evaluate once in written order, followed by defaults in declaration
order. Tests cover both accepting a previously captured guard proof and rejecting
a value whose proof was invalidated before its evaluation.

## Focused acceptance

`tests/named_callback_inference.sh` is registered in ordinary functional validation
and in the opt-in `callback-inference` hosted profile on Linux and macOS. It covers:

- Local/imported callbacks, omitted parameter annotations with known context,
  generic forwarding, multiple callbacks, methods, default dependencies, written
  argument order, exactly-once side effects and guard-fact lifetime.
- An inline scoped worker callback which spawns and joins a typed task.
- Existing ordinary/async named arguments and anonymous-function fixtures through
  source and verified saved bytecode: six complete execution fixtures in total.
- Eleven rejected cases: missing input evidence, wrong effect, explicit type
  conflict, conflicting callbacks, receiving-type-only evidence, wrong receiver
  input, mutable capture, duplicate/unknown labels, invalidated guard and scope escape.
- Cold/warm artifact equality and reuse of imported typed bodies after a caller edit.

Local checks also retain `tests/named_arguments.sh`, `tests/ergonomic_values.sh`
and all 21 source/saved cases in `tests/public_worker_nested.cjs`, including
ancestor/sibling boundaries, lifetime, cancellation and retained outcomes.
Workflow, routing and fixture-inventory checks cover the added validation entry.
No compiler-wide or full project verification was run.

## Seed, cache and backend evidence

The candidate built from the prior seed and then rebuilt itself byte-for-byte.
The updated v10 seed SHA-256 is
`d5bafc9e9a8680a1a1622a7456971c0554eff5943c0416811afbe983712f991d`.
The seed still emits v10 or v11 according to the existing capability rules.
No bytecode/VM change is needed. Compiler and module cache keys include compiler
bytes; the changed seed invalidates older compiler results without a cache-schema
change. Fresh, warm and rebound-call tests run against the new seed.

Five alternating direct compilations of the unchanged named-arguments fixture on
this macOS arm64 host observed elapsed seconds of `0.10, 0.10, 0.10, 0.12, 0.10`
for the prior seed and `0.10, 0.10, 0.10, 0.13, 0.10` for the candidate. Both medians
are 0.10 seconds at the timer's 0.01-second resolution. This small smoke comparison
shows no material change in that workload; it is not a general performance claim.

A local WASI replay used the browser checkout's existing adapter/VM asset
`474ba105e35ede0f89cee06885d481e51000492f4fc59a18d6923cc2d2dfb263`
with the new seed. VM SHA-256:
`b0d35e4ef921ba40426783f8c28ba7a1a917bfc8a29c62264d1d736a21a0abb9`.
Named/default callbacks and the scoped worker passed compilation and source-free
saved execution; ambiguous input and wrong effect were rejected. This is Node/WASI
compatibility evidence, not new Chromium/Firefox/WebKit acceptance or an updated
browser release pin. Browser packaging/promotion remains future release work.

## Remaining work and website impact

The separate `Map.put(None())` failure is addressed by the subsequent
[Map insertion correction](map-context-inference.md).
This batch does not expand generic function references, return-context inference,
the numeric model, public diagnostic schemas or the wider inference programme.
Existing diagnostic wording for genuine multi-cause errors can still contain
secondary messages; reducing those is not claimed here.

The spec clarifies the corrected existing calling contract. Current examples
using explicit type arguments remain valid, so no published article or website
change is required now. A future release can describe the removed workaround and
refresh the browser compiler pin through its normal acceptance route. No installer,
package version, website content or release is published by this batch.
