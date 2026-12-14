# Panackelty bytecode

The development typed-body writer has an optional mapped-artifact API. It captures
actual lowering PC ranges, keeps nearest child origins and marks generated
function epilogues. Origins are materialised only on request and leave v10 bytes
unchanged. Opt-in source-map compilation and locate use these origins with a
distinct local-replay-v10 sidecar profile and native instruction descriptions.
The compiler writes v10 programs and maps.

Panackelty bytecode is the contract between the compiler and VM. Each program begins
with the `PANACKBC` magic header and a two-byte version, followed by a compact,
typed binary payload containing the function table, purity metadata, and
instruction streams. `main` is the implicit entry point.

The loader verifies structure, operands, jump targets, callees, arities, and
purity before returning executable code. It also enforces the versioned resource
limits in [FORMAT.md](FORMAT.md). The loader rejects legacy versions, truncation,
trailing bytes, invalid UTF-8, unknown codes, non-canonical numeric encodings,
and reserved flags before semantic verification.

The frozen execution contract and exact version-9 byte layout, including every
instruction's stack effect and encoded operand, are specified in
[FORMAT.md](FORMAT.md).

The [VM execution guide](../../docs/guides/VM_GUIDE.md) explains how to read public-CLI
disassembly and follows complete programs through those instructions.

Portable canonical and malformed-artifact vectors live in
[`tests/fixtures/bytecode`](../../tests/fixtures/bytecode). They are stored as
plain hexadecimal text so the native VM and self-hosted tooling
can all validate the exact same artifact bytes.

## Canonical ordering and deterministic artifacts

Within bytecode version 9, serialization is canonical:

- functions are ordered by ascending Unicode function name, independent of the
  insertion order of the in-memory function table;
- every function-table key must exactly equal the function name stored in its
  `Code` record;
- parameters, instructions, record fields, variant payloads, and interpolation
  parts retain their source-defined order;
- compiler-generated temporary names are numbered from zero independently in
  each function and allocated in deterministic AST traversal order;
- opcodes, operator codes, constant tags, and count widths are fixed;
- text is length-prefixed UTF-8, integers use minimal big-endian magnitudes, and
  decimals use their exact sign, coefficient digits, and exponent.

Consequently, compiling identical source and dependency inputs with the same
bytecode version produces byte-identical artifacts. Loading and reserializing a
canonical artifact also preserves every byte. Unit tests enforce repeated-build,
function-order, and load/reserialize identity.

The native loader accepts only v10. Historical v9 data remains isolated in
the reference-codec tests and explicit version-rejection cases.

## Compiler and test readers

[The compiler](decoder.panack) invokes the native VM for verification and
disassembly. Cache replay uses the short verification response. Source maps
use the full listing to match instructions to source positions.

[The v9 reference decoder](../../tests/runner/legacy_bytecode_decoder.panack)
and [serializer](codec.panack) let tests check historical malformed vectors,
compare full listings and reserialise canonical programs byte for byte.

Version 8 preserves the version-7 instruction layout while changing integer
division semantics. Rational values are constructed at runtime; Unit uses the
pure `$unit` call. Old artifacts must be recompiled.

Direct bytecode/verification coverage runs in
`tests/runner/bytecode_unit.panack`, `tests/runner/bytecode_native_unit.panack`
and the native C verifier contracts in `tests/unit/vm/native_modules.c`.
These share fixed version-9 and malformed artifact vectors and compare exact
canonical artifacts and disassemblies. Fixture provenance and wire-format
expectations are documented in
`tests/fixtures/bytecode/contract_cases/README.md`.
