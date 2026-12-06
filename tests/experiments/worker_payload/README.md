# Composite payload prototype

Run `make worker-payload-experiment` with the native toolchain and Node. This
opt-in experiment follows the [payload contract](../../../docs/roadmap/records/composite-worker-payload-contract.md).
It does not change production Value layouts, compiler emission, bytecode version,
source endpoints or the default validation targets.

## What the probes establish

`probe.c` includes the actual VM value implementation and observes its allocation
and destruction calls. It copies Str, arrays and records through the production
constructors. A fixed external node table models reservation attachment without
adding a production field to Value. The existing iterative release path remains
responsible for dropping children. The probe demonstrates:

- A physical node shared by plain and nonempty-string fields is checked against
  both schemas, in either field order, but copied and charged once.
- The ledger's increase equals the independently observed sum of successful
  allocation requests. Exact-fit admission and one-byte-short rejection are
  checked both with an empty ledger and with another snapshot still live.
- Dropping the snapshot root leaves the whole reservation charged while a field,
  derived array or native State payload retains a child.
  Both container constructions are asserted, and both release orders are checked
  so that State and the derived array each become the final owner.
- An independently retained ledger survives simulated owner teardown and rejects
  new admissions after closing. Its charge clears when the last snapshot node dies.
- Copying seven logical array elements excludes a 1 MiB hidden suffix in the
  original shared backing allocation. The copied graph's charge is below 4 KiB.
- Nominal name mismatch, byte limits, excessive array width and physical cycles
  reject before publication. Failure at each of the nine allocations needed for
  the representative shared-record snapshot returns the charge and references.

The native schemas are handwritten fixtures. The nonempty check is a deliberately
small example of a refinement obligation, not an implementation of source guards.
The input is borrowed synchronously; this probe does not exercise the task adapter's
pre-poll ownership or completion-ring pressure.

`tests/runner/worker_payload_schema.panack` loads a complete fixture through the
real compiler frontend and reads checked module signatures. It substitutes the
concrete Str argument into Box[T], preserves separate Catalogue and Product
identities, accepts finite Box[Box[Str]] nesting and emits a back-reference for
regular recursion. Changing instantiations, including expanding Nest[T]/Nest[[T]],
are bounded by a 16-level traversal limit with an explicit depth-limit diagnostic.
This also limits deeper finite nesting; it is not a general recursion classifier.
Callable slots are rejected. `run.cjs` checks literal
expectations, compiles the ordinary fixture and confirms its catalogue/product
output still runs after source removal. The artifact remains bytecode v9.

## Limits and next decision

These are two probes, not a connected typed transport implementation. The compiler
projection is readable fixture evidence, not a schema wire format: it omits package
identity, handles only selected records/Str, and has no artifact authentication or
endpoint binding. The native probe does not consume that projection. Running the
ordinary saved artifact without source does not prove saved-schema binding.

The native model has fixed limits of 128 physical nodes, 256 node/schema pairs,
512 traversed edges and 32 children per container. Its fixed working storage and
external attachment table are experiment overhead, not payload charges. It assumes
valid native fixture layouts and trusted schemas. This is not a decoder for foreign
descriptors or arbitrary native memory. It does not cover the full data whitelist,
lookup-cache suppression, generic provenance, arbitrary source refinements, real
queue leases, scheduler fairness or cancellation. Allocation injection covers this
probe's reservation and Value constructors, not every VM allocation path.

The results support keeping snapshot ownership independent of queue lifetime and
validating node/schema pairs separately from copy identity. Next, connect compiler
schema export to a verified artifact representation and an endpoint-bound native
descriptor. That work must retain complete nominal/package identity, define guarded
types and legacy callable handling, and establish the source adapter's input
ownership before the complete transport batch can be accepted. Choose production
Value attachment and cache suppression alongside that binding; the external table
here is an observation technique, not a recommended production representation.

## Validation and performance

The experiment target checks both probes. The allocator-byte oracle is independent
of the planner's charge formula; failed admissions must leave the ledger unchanged.
The native executable also passes an
AddressSanitizer/UndefinedBehaviorSanitizer build; allocation failures and final
ledger/table assertions check the demonstrated rollback paths. No whole-runtime
leak proof is claimed.

Only opt-in experiment code and its new Make target are added. Existing build,
runtime and shared test-runner behaviour are unchanged, so validation is the
experiment, its sanitizer build, documentation/link checks and diff review.
The full product suite is not repeated for this isolated experiment. Production
schema/transport changes will require the contract's complete validation cycle.
There is no production performance impact; these small fixtures do not establish
snapshot throughput or a whole-process memory bound.
