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

The standalone lifetime checks use handwritten schemas. The nonempty check is a deliberately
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

## Connected saved-artifact experiment

The compiler probe's `export` mode now serialises descriptors for the two concrete
context types, including compiler-selected runtime symbols, field names, generic
arguments and complete nominal identity. Identity carries the package-kind tag,
manifest package name/version where present, module path and declaration name.
Separate identity fixtures distinguish standalone, toolchain, two package versions
and another package with the same module/declaration spelling.
Before export, both factory/handler pairs must exist exactly once as concrete pure
functions with the required arities. The factory's complete checked return type
must equal the handler's input type, including unused generic arguments. All pairs
are validated before any descriptor bytes are printed; the encoded count comes
from the collected entries. Checked-source negative fixtures exercise missing
declarations, wrong kinds/effects/arities, generic functions and phantom-argument
mismatch, with a matching phantom-argument positive control.

`binding.h` decodes that export into the native snapshot schemas. It bounds file
size, node count, recursion, string lengths and field counts; rejects malformed
UTF-8, unknown tags, missing functions and duplicate fields; and requires complete
input consumption. The owner binds each descriptor to one verified Program and
its pure one-argument handler and zero-argument factory. A snapshot call cannot
choose another schema. These are test-only native bindings, not production
WorkerEndpoints or queue sends.

The runner deletes the fixture source before the native process loads the bytecode
and descriptor files. Actual VM execution creates Catalogue and Product values;
each binding rejects the other context, copies its own context using the exported
schema, and passes the copy to the saved handler. Each handler returns a different
tagged wrapper containing the original snapshot. The native probe checks the
expected tag and exact alias, making a swapped dispatch observable. Charges survive
the handler's returned alias and clear after release. Execution has a
10,000-instruction bound.

The native owner receives an independently retained SHA-256 pin over length-framed
artifact and descriptor bytes. Stale pins reject changed code, schema or package
identity before decoding. Pinning malformed inputs still cannot bypass bytecode
verification or descriptor decoding. This pin is an explicit trust assumption,
not authentication supplied by the files themselves.
Negative cases include a decodable v9 program with an invalid stack operation,
which must reach and fail semantic verification, and malformed UTF-8 in identity
text that is independent of runtime symbol lookup.

A negative control changes a standalone identity to a coherent but false toolchain
identity. The old owner pin rejects it, but an owner deliberately pinning the lie
accepts it. This demonstrates that structural verification and matching bytes do
not prove metadata describes the source types. The experiment establishes binding
to trusted-owner-selected bytes, not a production verifier for foreign schemas.

Another regression compiles honestly checked programs with matching factory/handler
contracts using Catalogue[Str] and Catalogue[Product], where the argument is phantom.
Their v9 bytes and output are identical, while exported schemas differ. Both run
through native bindings under their own pins after source removal. V9 bytecode
cannot uniquely recover that source distinction. The [production boundary proposal](../../../docs/roadmap/records/worker-schema-verification-boundary.md)
recommends preserving concrete nominal identities explicitly rather than inferring
them from erased code or stored fields.
The regression also decodes each exported Catalogue identity and asserts its exact
package, module, declaration and concrete Str or Product argument; an unrelated
descriptor difference cannot satisfy it.

A widening baseline keeps Catalogue[Nat] and Catalogue[Int] aliases live together,
checks their existing equality and field access, and executes a factory declared
to return Catalogue[Int] that returns its Catalogue[Nat] local. Its exported input
identity is checked as Catalogue[Int], and saved handlers run after source removal.
This preserves existing v9 behaviour; it does not demonstrate runtime type tags or
typed conversion machinery. The next prototype must accommodate that lawful
conversion without changing the original alias or weakening unrelated-type rejection.

## Native typed-view representation experiment

`typed_view.h` tests immutable typed views over real VM values. A fixed native
fixture defines Catalogue[Nat], Catalogue[Int] and Catalogue[Product], all with
one Str field and no guards. Explicit native construction validates and copies
the stored data. Its only non-identity conversion is phantom Nat-to-Int widening;
that creates a new view sharing the existing immutable value. Both views retain
their original identities and ordinary Value equality remains unchanged.

Admission requires the exact view type and schema-owner identity before copying.
It rejects an unwidened Nat view at an Int boundary, unrelated phantom arguments,
and a different universe with identical declarations. Accepted snapshots retain
the requested identity on their new views. This is a native admission model, not
a production worker endpoint or an implicit conversion at send.

A separately retained owner stores the complete fixed schema, including its names
and field tables. A host-owned ledger charges each owner and view allocation;
payload allocations retain the existing independent snapshot charges. Exact-fit,
one-byte-short, closed-budget and allocation-failure checks cover setup, conversion
and rollback of a copied payload when its view cannot be allocated. Simulated
Program teardown drops the initial owner reference; a surviving view retains the
schema and its charge, preventing a new schema load from evading the budget.
The last view releases both ledgers' remaining charges.

These three handwritten identities and their conversion rule are deliberately
bounded fixture policy. They do not parse arbitrary schemas, run source guards,
carry hidden generic arguments or specialise source functions. The views are
native wrappers, not production Value fields, and cannot yet travel through
ordinary source collections or function calls. The following checked-body experiment
addresses generic construction and conversion separately for a bounded subset.
This experiment supports the feasibility of shared immutable storage with distinct
typed views; it does not select that representation for production.

## Checked-body hidden-argument experiment

`tests/runner/worker_typed_lowering.panack` loads the fixture with the real compiler
frontend and lowers its checked bodies to ordinary v9 instructions. Generic calls
carry their resolved type arguments as additional runtime parameters, including
inferred arguments and a nested Catalogue[T] argument. One saved generic factory
constructs the three phantom instantiations; generic identity functions preserve
the resulting view. No source text is needed when the native probe executes it.

The experimental view is an ordinary `$Typed` record containing an identity string
and payload. Checked construction supplies the identity; local binding, argument
and return widening call an explicit helper that checks Catalogue[Nat] and creates
a Catalogue[Int] wrapper over the same payload. Catalogue equality compares the
payloads, preserving equality between the original and widened aliases. The native
probe checks all six factory paths, hidden parameter arities, identity-function
alias preservation, unchanged original identity, rejection of a wrong widening
input, exact native admission and snapshot lifetime after actual Program release.

The lowerer accepts only pure entry-module functions, immutable locals, Str literals,
the fixed single-Str-field Catalogue constructor, supported generic calls, Catalogue
equality and the single phantom widening. Other bodies, effects, layouts and
conversions reject. It substitutes checked call signatures to determine argument
conversions; optional diagnostic evidence is not required. The fixture's main is
replaced by an empty entry point; the native harness invokes the saved factories.
Negative controls distinguish frontend rejection from unsupported lowering forms.

This demonstrates a compiler-facing hidden-argument path, not a production ABI or
verifier. Ordinary v9 strings and records can be forged. The native owner selects
this experiment's output, checks the expected fixture identities and explicitly
constructs native views; it does not recover trustworthy types from arbitrary v9
artifacts. The same identity strings in another Program confer no compatibility.
General stored generic fields, collections, callbacks, guards, recursive schemas,
source endpoints and production equality/key handling remain outside the subset.
Hidden arguments are now an executable representation option; no production
specialisation-versus-hidden-arguments choice or bytecode version is selected.

## Limits and next decision

The probes are now connected for an acyclic record/Str subset under the explicit
owner-pin assumption. The experiment encoding is not a selected production schema
wire format. It leaves bytecode v9 unchanged and does not add a public source API.
The readable projection handles regular recursive references; binary export does
not yet encode back-references and rejects recursion at its depth limit. Neither
mode implements the full data whitelist or arbitrary guarded types.

The native model has fixed limits of 128 physical nodes, 256 node/schema pairs,
512 traversed edges and 32 children per container. Its fixed working storage and
external attachment table are experiment overhead, not payload charges. It assumes
valid native fixture layouts. The connected decoder accepts at most 64 KiB of
descriptor bytes, 128 nodes, 16 descriptor levels, 32 identity levels, 4 KiB per
identity, 255 UTF-8 bytes per name and 32 fields/arguments per node. Its fixed
descriptor storage has a separate setup cost, outside payload charges. It does
not make arbitrary native memory safe to inspect. It does not cover the full data whitelist,
lookup-cache suppression, generic provenance, arbitrary source refinements, real
queue leases, scheduler fairness or cancellation. Allocation injection covers this
probe's reservation and Value constructors, not every VM allocation path.

The results support keeping snapshot ownership independent of queue lifetime and
validating node/schema pairs separately from copy identity. Compiler exports can
drive that validation after source removal, provided their provenance is trusted.
The production boundary proposal records the required explicit artifact identities;
the native view experiment covers a bounded part of their representation and lifetime.
The checked-body experiment demonstrates generic construction and conversions in
saved execution for the fixed phantom subset. Next, connect a versioned artifact
contract to verifier-enforced construction and conversion rather than treating
ordinary v9 wrappers or a native fixture as type proof.
Define guarded types and legacy callable
handling, bind production endpoints and establish the source adapter's input
ownership before the complete transport batch can be accepted. Choose production
Value attachment and cache suppression alongside that binding; the external table
here is an observation technique, not a recommended production representation.

## Validation and performance

The experiment target checks both probes. The allocator-byte oracle is independent
of the planner's charge formula; failed admissions must leave the ledger unchanged.
The native executable and connected artifact cases also pass an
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
