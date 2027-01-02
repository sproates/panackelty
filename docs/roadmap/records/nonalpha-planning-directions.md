# Planning directions for the first non-alpha release

**RM#126: First non-alpha release** ·
[GI#265: First non-alpha release](https://github.com/sproates/panackelty/issues/265).

Owner wishes recorded on 2 January 2027. These are directions to consider while
planning the first non-alpha release, **not agreed implementation scope, release
requirements or acceptance gates**. Recording them does not start implementation
or research, assign priority between them, allocate a numbered release or set a date.

## Owner's desired directions

| Direction | What the owner wants considered |
| --- | --- |
| LSP support | Language Server Protocol support for Panackelty. Its research should also consider how to make the language more accessible to LLMs generally, beyond editor integration alone. |
| Language/compiler and VM separation | Stronger architectural separation between the language/compiler and the virtual machine. The intended boundaries and extent of any restructuring remain to be designed. |
| FFI | A foreign-function interface. Supported interfaces, platforms and guarantees remain open. |
| Networking | More complete networking capabilities. The protocols, APIs and boundaries of a first supported scope remain open. |
| Database connectivity | The ability to connect Panackelty programs to databases. Database choices, drivers and API design remain open. |

The motivation is to make the first non-alpha release a useful, solid language
for real programs. The owner anticipates a few further alpha releases rather
than an immediate non-alpha release, and envisages concurrent LTS and experimental
tracks. Their detailed versioning, support and promotion rules remain undecided.
These wishes do not designate an alpha as LTS or establish a fixed countdown.

## Research prompts, not owner requirements

The discussion also produced assistant suggestions that may help frame later
assessment. They were not individually approved and must not be presented as
owner decisions:

- Structured compiler diagnostics and access to type and symbol information.
- Version-matched API discovery and examples, fast focused validation, and
  reliable compiler-backed editing.
- Evaluating coding agents on real Panackelty tasks to identify invented APIs,
  syntax mistakes, repeated source lookups and misunderstood diagnostics.
- Defining bounded first-stable outcomes for each direction and explicit FFI
  ownership, blocking and cancellation boundaries.

In particular, the owner asked for research into LLM accessibility; the suggested
mechanisms above are possible approaches, not a selected architecture or product
contract. LSP support alone should not be treated as the whole of that research.

## How these directions enter the roadmap

Keep these wishes under the [first non-alpha milestone](first-non-alpha-release--milestone-definition.md)
until bounded assessments or designs are selected. Reuse relevant existing work
and identifiers before creating independent initiatives. Later decisions should
state the concrete user outcome, dependencies, implementation boundary and
acceptance evidence, and distinguish requirements for the first non-alpha release
from later improvements or intentional limitations.

This record does not interrupt the current programme, select the next task or
supersede existing accepted engineering decisions. It adds no claims about current
feature availability or readiness. No website change, release or publication is
required by recording these planning directions.
