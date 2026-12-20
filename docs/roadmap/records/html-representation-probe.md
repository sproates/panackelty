# HTML representation and options probe

<!-- reconciliation-note:start -->
> **Historical design/evidence, preserved 20 December 2026 from PR #790 at
> `7daba5eef0f976699e53cdc9c4b6c23929de0c11`.** The original checkpoint below is retained, including
> proposed APIs, old measurements and unfinished-work statements. It is not the
> current public contract, a new execution result or an active implementation plan.
> See the [reconciliation and decision map](alpha17-planning-reconciliation.md),
> [accepted first version](html-functional-completion.md#first-version-acceptance),
> [HTML reference](../../reference/html.md), [crawl reference](../../reference/crawl.md)
> and [current conformance evidence](html-supported-conformance.md).
<!-- reconciliation-note:end -->


14 December 2026, RM#191 / GI#789. This is executable capability evidence for
the [parser proposal](html-parser-profile.md), not an HTML parser implementation.
The probe ran on development revision
[`789aeb48`](https://github.com/sproates/panackelty/tree/789aeb4877d81228f2fea69139c5ea16169247b9).
Source execution, explicit compilation, saved-v10 verification and saved-v10
execution produced the same expected output on this Mac.

## Findings

| Question | Observed result |
| --- | --- |
| Do named defaults work across modules? | Yes. Omitting options and overriding only the mode both work. |
| Can a returned handle retain document data from a finished pure helper? | Yes. The returned element still reads `milk` after its creating function returns. |
| Do record updates leave the original unchanged? | Yes. Replacing the node array in a new record leaves the original two nodes intact. |
| Is document equality structural rather than allocation identity? | Yes for the tested record/array shape: two separately constructed equal documents compare equal. |
| Do exported records provide opaque handles? | No. A caller can construct `Element(document, 99)` and read the backing fields. The probe's explicit lookup check returns an error, but construction itself is accepted. |
| Can a private backing type hide inside a public record? | No. Public reachability checking rejects a public field containing the private type. |

The simple public-record representation therefore fails the proposed opacity
contract. This isn't an indexing safety defect: the probe checks bounds and
reports invalid input. It is an abstraction gap between a library-owned handle
and a publicly constructible data record. Adding checks to every method doesn't
make the representation opaque.

Next recommendation: assess module-private record construction and fields as a
bounded language-design item before freezing `Document` and `Element`. Define
visibility through public signatures, record literals/updates, patterns,
reflection/validation and generic calls, rather than adding only a parser special
case. Compare that with an explicit validated public-data API and a closure-backed
interface. The latter alternatives change the API or equality/transport properties;
neither has been selected or proved by this probe. No compiler change is included.

The subsequent [representation comparison](html-representation-choice.md)
executes the closure alternative and recommends private representation for the
eventual public value types, while allowing internal tokenizer work to proceed.
It bounds the required visibility decisions without selecting syntax or changing
the compiler.

The [native value implementation](https://github.com/sproates/panackelty/blob/789aeb4877d81228f2fea69139c5ea16169247b9/src/vm/value.c#L728)
retains record field values instead of recursively copying them. That inspection
supports the shared-arena direction, but the source tests establish semantic
retention only. They do not measure allocator release, retained-memory bounds,
large-tree construction or query scaling. Those remain explicit acceptance work;
no memory/performance success is inferred from seven output lines.

## Reproducing the positive probe

Save these two files together outside the checkout, then run the development
launcher from the stated revision. The constants are fixture values, not proposed
parser defaults. This model is deliberately transparent to expose the boundary.

`model.panack`:

```panack
pub enum Mode { Permissive, Strict }
pub record Options { mode: Mode, max_nodes: Nat }
pub pure options(mode: Mode = Permissive(), max_nodes: Nat = 1000): Options {
  Options(mode, max_nodes)
}
pub record Node { text: Str, parent: Option[Nat], children: [Nat] }
pub record Document { nodes: [Node] }
pub record Element { document: Document, index: Nat }
pub pure sample(): Document {
  Document([Node("", None(), [1]), Node("milk", Some(0), [])])
}
pub pure retained(): Element {
  document = sample()
  Element(document, 1)
}
pub pure text(element: Element): Result[Str,Str] {
  if element.index < element.document.nodes.len() {
    Ok(element.document.nodes[element.index].text)
  } else { Error("invalid node index") }
}
```

`main.panack`:

```panack
import "model.panack" as model
main(): Unit {
  defaults = model.options()
  strict = model.options(mode: model.Mode.Strict())
  print(defaults.max_nodes == 1000)
  print(strict.mode == model.Mode.Strict())
  element = model.retained()
  match model.text(element) {
    Ok(value) => print(value),
    Error(problem) => print(problem)
  }
  original = model.sample()
  updated = { ..original, nodes: [] }
  print(original.nodes.len())
  print(updated.nodes.len())
  print(original == model.sample())
  forged = model.Element(original, 99)
  match model.text(forged) {
    Ok(value) => print(value),
    Error(problem) => print(problem)
  }
  ()
}
```

Run `./bin/panack /path/to/main.panack`, then
`./bin/panack compile /path/to/main.panack -o /path/to/main.bc`.
`./panack-vm check /path/to/main.bc` returns `ok`;
`./panack-vm run /path/to/main.bc` produces the same output as source execution:

```text
true
true
milk
2
0
true
invalid node index
```

The initial attempt used `model.Strict()` and was rejected because the module
has no such binding. The working enum constructor is `model.Mode.Strict()`.
The current proposed parser examples use that established qualification rather
than assuming an extra convenience export.

## Private representation check

In a separate `private.panack`:

```panack
record HiddenNode { text: Str }
pub record Document { nodes: [HiddenNode] }
pub pure sample(): Document { Document([HiddenNode("milk")]) }
```

Import that module from an entry point and call `sample`. `panack check` rejects
the public declaration with:

```text
signature Document.nodes: public signature exposes inaccessible type HiddenNode from private.panack
```

This is the intended public-signature check, not evidence that it should be
weakened. A new visibility design must preserve that check while defining an
explicit opaque public surface.

## Evidence and remaining work

Tool hashes used for the run:

- Bootstrap compiler v10: `19acde9db389b00e3f4c2223271e1e5884055bb1dcbcad62e34df08fad65466d`.
- Native VM: `7d83d83e2958cfd63f450e2a70b7a3641c5c120e06eeb35e2bbabf7b36bc679c`.

The [corpus inventory](html-parser-corpus-inventory.md) records all selected
fixture files and explicitly unresolved classifications. No parser or selector
case has passed merely because it is inventoried. Fragment construction,
encapsulation, allocator release and large-tree scaling remain unverified.
This is a design/probe checkpoint with no runtime change, release allocation or
website impact. The provisional programme weights and 0/100 accepted delivery
remain unchanged until design acceptance; the probe is completed evidence,
not completion of the offline toolkit.
