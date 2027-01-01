# B5: independent discovery and adaptation

GI#310, 1 January 2027. Three independent agent participants started from the
public [task catalogue](../../guides/EXAMPLES.md) at `7d8f8fc9` with installed
native alpha.20 (bytecode 10). They received tasks and execution constraints,
not answer paths. They could follow public guides, references and example source;
private records, implementation tests and other participants' evidence were
excluded. Each used its own temporary directory. No live sites were crawled.

This is **agent replay**, not a human study or first non-alpha acceptance. It
extends the implementer's B1/B3 checks with independent discovery and adaptation.
The [replay artifacts](idiomatic-b5-artifacts.md) preserve the adapted programs,
inputs and commands. They are evidence snapshots, not additional curriculum units
or supported applications. The count remains 67 named units and six applications.

## Tasks and observed results

| Task | Actual discovery path | Observed result |
| --- | --- | --- |
| Report hotel minibar stock with exact prices | Catalogue → language/data → JSON configuration, bounded stdin, exact prices → ledger report → configured port | First compile succeeded. Source and saved bytecode produced exact total `0.7375 GBP`. Eight malformed/domain cases exited 2 with no stdout; empty stock succeeded. Quantity had to use an explicitly different text schema |
| Extract room names, links and optional prices from local HTML | Catalogue → extraction guide → nested sections/products → projects → product source and HTML reference | Project creation and local dependency addition worked. First source run succeeded. Source/saved runs preserved a missing middle-room price; a missing middle-room link exited 1 with no partial stdout or borrowing from neighbours |
| Configure an ordered developer task sequence, recover from a failure, package it | Catalogue → developer tasks → shipped config/source → sharing/application guides | Prepare succeeded, check child exited 7, runner exited 1 and package did not run. Changing the check argument to `pass` completed all steps with exit 0. Source/saved streams and statuses matched. Temporary packing succeeded |

Each participant explained its failure outcome, rather than treating successful
compilation as acceptance. The task application kept earlier filesystem effects
when a later step failed. The extractor buffered records until validation
completed. The stock report preserved exact arithmetic rather than rounding the
total for display. None needed compiler repairs or private implementation APIs.

## Repairs and decisions

- **Version guidance:** the HTML setup and decimal-formatting reference still
  contrasted an unreleased development API with alpha.16. Both now name the
  working alpha.20 baseline. The HTML acquisition command selects its release
  tag; the current HTML package is unchanged from that tag. Git acquisition was
  not rerun: the replay used the documented local dependency alternative.
- **Count input:** the stock task reconfirmed GAP-006. Checking nonnegative JSON
  numbers does not make `.nat()` safe for fractions. The guide now links a bounded
  digit-text alternative and states clearly that it changes the schema. This
  does not resolve safe conversion of conventional numeric quantity fields.
- **Exact reporting:** the price lesson now links the ledger's exact decimal
  encoder, distinguishing it from rounded display and retaining encoding failure.
- **Project invocation:** the catalogue now gives the project compile/saved-run
  form and points to top-level `panack --help`. `panack compile --help` was refused;
  subcommand-help consistency remains a CLI follow-up, not a repaired capability.
- **Trial runs:** the developer-task guide starts with a non-installing project
  invocation, followed by optional named installation. A literal `\n` in the
  stderr explanation is repaired. The participant did not find a documented
  isolated application store and therefore did not install into the owner's
  real store. Packing passed; independent installed dispatch remains untested.
- **Optional extraction:** the public API reference was sufficient to implement
  `Option[Str]` price extraction on the first attempt. The guide now shows the
  scoped optional-field idiom beside its required-field explanation.
- **Catalogue drift:** the iteration row still described `break`/`continue`
  teaching as absent despite the delivered pattern-search lesson. It now links
  that source. This was a primary-author navigation review finding.

The primary author made the repairs after the independent runs. Follow-up checks
of the repaired prose are labelled as such; they do not erase initial friction
or count as fresh unaided discovery. All three participants checked the repairs\nagainst their retained evidence. That follow-up caught and corrected one\nconstructor spelling (`json.Value.Number`); it did not require rerunning unchanged\nprograms. No public API or application implementation
changed. GAP-001 workers and GAP-007 collections keep their separate decisions.

## Validation and limits

Reuse the accepted application and curriculum checks in the
[current ledger](idiomatic-coverage-current.md). New execution is limited to the
three task adaptations above on this Mac. The full fixture matrices, compiler,
VM, crawler and installer suites were not rerun. The manual `application=documents`
profile checks documentation, links and workflow contracts only; its routing
contract prevents selection of product suites. There is no full verification.

The stock replay did not exercise invalid UTF-8, all resource bounds, output
failure or cancellation. The HTML replay did not separately test nested-section
rejection or the missing-name branch; it makes no claim about arbitrary hotel
markup. The task replay did not test installed named dispatch or all configuration
errors. No cross-platform or timing claim follows from these local adaptations.

## Remaining acceptance

The independent **agent discovery/adaptation batch is delivered**. Human task
replay, independent installed-use acceptance and release-specific guide/website
handover remain explicit. Existing installed application checks are still valid,
but are not relabelled as independent usability evidence. The owner must select
representative first non-alpha scenarios; this record does not create a release
gate requiring every lesson or claim that GI#310 is entirely accepted.

The subsequent [installed-user replay](idiomatic-b5-installed.md) completes the
representative agent installed-use batch and records its publisher-lock correction.
The limitations above describe this initial batch; human acceptance remains.

GAP-006 is subsequently addressed by [checked Rat-to-Nat conversion](checked-numeric-conversion.md).
The stock replay now has a numeric-quantity adaptation; its original text-schema
snapshot above remains historical evidence.
