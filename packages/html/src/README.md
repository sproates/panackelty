# HTML implementation and limits

This component implements the development `panackelty.html` package for RM#191 /
GI#789. The [package guide](../README.md) and [public API](../../../docs/reference/html.md)
describe its opaque document/fragment values, selectors and navigation. The
records and scanners described here are implementation details, not package exports.
Parsing has no crawler or network dependency. Development packaging is complete;
release publication and comparative acceptance remain separate work. The
[conformance audit](../../../docs/roadmap/records/html-supported-conformance.md)
defines the evidence and its limits.

## Focused validation

With the native compiler and VM already built and current, choose the focused
launcher for the changed behaviour from the sections below. Reuse valid evidence
for unchanged code. When a complete HTML cycle is justified, run from the repository root:

```sh
make -f tests/html_check.mk -j4 OUTPUT=build/html-check-NEW
```

Choose a new output directory each time. This runs native coverage and the existing
HTML suites in independent groups. Document/recovery launchers own their nested
suites, so do not also run those separately as part of the same final cycle.
Individual launchers remain useful during development or when checking a fix.
The runner does not rebuild compiler or VM prerequisites.

Each suite uses a fresh private compilation cache, removed by its existing cleanup
trap. Reuse validates source/import contents, compiler, VM and compilation context;
every program invocation and assertion still executes. Fixture changes, different
arguments, source/bytecode comparisons, error paths and wrong-oracle checks remain
active. Existing cache confinement may disable reuse for generated temporary
projects; ordinary compilation remains the fallback. No test result is cached.
The optional topology benchmark and coverage collector retain their existing
compilation policy. See the [validation record](https://github.com/sproates/panackelty/blob/next/docs/roadmap/records/html-validation-reuse.md).

## Comment scanner

`comment.panack` scans one comment beginning exactly with `<!--`. It returns
the comment token, original-input span, bounded diagnostics and work used. Its
end offset identifies the unconsumed suffix. Non-comment starts are rejected;
trailing input isn't tokenised or validated by this entry point. The document
parser below adds tags, text, recovery and extraction. A comment-scanner result
alone says nothing about whole-document conformance.

The cursor reads valid UTF-8 from `Str`, normalises CRLF and lone CR to LF, and
keeps original byte offsets plus one-based scalar line/columns. Recovery follows
the pinned comment states. Strict mode returns the first diagnostic; permissive
mode counts every diagnostic while retaining only the configured detail.
Input-stream control/noncharacter errors precede comment-state diagnostics for
the same newly consumed character. Reconsumption doesn't duplicate input errors.

All limits are explicit internal configuration, not published defaults. Input
bytes bound the entire supplied string, including any suffix. Output bytes bound
normalised token data, including replacement characters. Zero output bytes and
zero retained diagnostics are valid; zero input/work limits are invalid.
Input encoding uses the existing `Str.encode_utf8` operation before checking the
byte limit; this is not an allocation-before-validation guarantee for that input
conversion. No wall-clock or whole-process memory bound is claimed.

Work units charge four opening bytes, each subsequently read original byte,
each state transition including reconsumption/EOF, each appended byte, each
builder-slot visit, and bytes copied by concatenation/final assembly. Charge
precedes each state step and output concatenation. The builder stores chunk
lengths and uses binary carry, avoiding repeated whole-comment concatenation.
Each call owns fresh counters. Exhaustion returns a structured error with no
partial successful token; diagnostics may be truncated only with a visible count.

Run `sh tests/html_tokenizer.sh` for source and saved-v10 checks, including the
pinned corpus and an intentionally incorrect oracle. The unit runner is
`tests/runner/html_tokenizer_unit.panack`; both paths are registered in `make check`.

## Small-document extraction

`document.panack` now joins tokenisation, an immutable indexed tree and bounded
extraction. Run the [saved-page example](https://github.com/sproates/panackelty/blob/next/examples/html/extract_saved_page/README.md)
or `sh tests/html_document.sh`. `Document`/`Node` in this internal module are
value records. The public facade described below supplies opaque handles;
applications should use the package API rather than these internal records.

Doctype tokenisation supports names, PUBLIC/SYSTEM identifiers, malformed and
truncated declarations, with literal identifier text and ASCII name folding.
The initial declaration selects no-quirks, limited-quirks or quirks mode; missing
doctypes diagnose and select quirks. Later declarations diagnose and are ignored.
`Document.doctype` retains the initial `Declaration` (name, optional public/system
IDs and force-quirks flag); absent and explicitly empty identifiers stay distinct.
The doctype node retains its original position, with identifiers in the document
metadata rather than fabricated element attributes. Document wrappers (`html`, `head`, `body`) and their end tags may be
omitted. The tree inserts wrappers with an `implied` flag and the triggering byte
offset. Simple `p` and `li` endings may also be omitted, retaining pending
formatting entries for later reconstruction. The head supports `title`,
`meta`, `link`, `style`, `script` and `noframes`; body flow supports `div`, `p`, `h1`–`h6`, `ul`, `ol`, `li`, `xmp`, and
phrasing elements `span`, `a`, `em`, `strong`, `b`, `i`, `code`, `br`, `img`, `textarea`, `style` and `script`.
Scripts are also accepted directly under list parents.
The [page-structure slice](https://github.com/sproates/panackelty/blob/next/docs/roadmap/records/html-page-structure.md)
adds address, article, aside, blockquote, center, details, dialog, fieldset,
figcaption, figure, footer, header, hgroup, main, nav, search, section and summary
as flow containers. Area, embed, input, param, source, track, wbr and hr are void
nodes. Pre/listing ignore one initial LF token and otherwise preserve whitespace
while parsing markup and references. Container and hr starts close an open paragraph
through ordinary and formatting descendants; later eligible tokens reconstruct
pending formatting.
Implemented body rules accept content independently of authoring content models;
unimplemented element families still fail explicitly. Quoted/unquoted/boolean attributes retain source order, with
ASCII-lowercase names. Non-ASCII name scalars and state-appropriate punctuation
are retained. Duplicate attributes diagnose and preserve the first value;
discarded values still decode references and consume work/temporary limits.
Missing whitespace, missing values, unexpected attribute characters and misplaced
solidus characters follow their tokenizer recovery states with diagnostics.
NUL in names and values becomes U+FFFD. End-tag attributes and trailing solidus
flags diagnose at emission and are ignored by supported tree-closing rules.
Supported non-void start tags with a self-closing flag diagnose and remain open;
the flag does not make them void elements.

The per-tag attribute limit counts encountered attributes, including duplicates;
the document-wide count covers retained attributes. The temporary tag byte budget
includes retained names/values and the current attribute, even when that attribute
will be discarded. The [attribute matrix](https://github.com/sproates/panackelty/blob/next/tests/fixtures/html_attributes/README.md)
and `sh tests/html_attributes.sh` cover these states, strict/capped ordering and
original positions in source and verified saved bytecode.

Text and attributes decode all 2,231 entries in the pinned WHATWG named-reference
table, with longest matching, legacy semicolonless names and the attribute
alphanumeric/equals exception. Decimal and hexadecimal numeric references
recover invalid scalars as U+FFFD, retain noncharacters and map legacy Windows-1252
controls. Missing semicolons, unknown names and numeric errors have diagnostics;
strict mode stops at the first error. Unknown names remain literal in permissive
mode. Numeric accumulation saturates above Unicode range. `title` and `textarea` use
RCDATA; `style`, `xmp`, `iframe`, `noembed` and `noframes` use RAWTEXT, retaining references literally. Markup-like
text stays text until the appropriate end tag. Textarea drops one initial LF
token; the other text elements retain it. NUL recovers to U+FFFD with a diagnostic;
EOF in a text element diagnoses and closes it in permissive mode, while strict
mode fails. CRLF and CR
normalise to LF. The existing comment scanner supplies permissive recovery,
strict failures and globally relocated byte/scalar diagnostics. Input controls and noncharacters are recovered as described below. Strict mode is not
an XML mode, and these development restrictions are not the eventual HTML rules.

Title, style, script or noframes between a closed head and the body reports a diagnostic and attaches to that retained
head in permissive mode; strict mode rejects it. Closing the text element or recovering
at EOF restores the enclosing insertion phase. An explicit body can follow late
text elements without an earlier implied body being introduced.

Scripts use their own data/escaped/double-escaped states and retain references
literally. They are inert text: neither inline code nor external sources execute.
Escaped EOF adds `EofInScriptHtmlCommentLikeText` before the tree EOF diagnostic.
The [script corpus](https://github.com/sproates/panackelty/blob/next/tests/fixtures/html_script/README.md) records its subset
and oracle checks. Script boundary scanning has a bounded charge per step and
precedes decoding; an exhausted scan budget can precede a text syntax diagnostic.

Malformed tag openings now recover with diagnostics: invalid start characters
retain literal text, stray `<`/`</` at EOF remain text, and `</>` is ignored.
Invalid end-tag openings and unknown declarations become
comment nodes ending at the first `>` or EOF. References stay literal; newlines
normalise and NUL is replaced. EOF adds no ordinary-comment EOF diagnostic. HTML
CDATA is case-sensitive and becomes a comment with a distinct diagnostic. Strict
mode reports the opening error before scanning comment data, even with no retained
diagnostics. The [opening corpus](https://github.com/sproates/panackelty/blob/next/tests/fixtures/html_open/README.md) records
the selected upstream cases. Text-element modes bypass this recovery path.
Processing instructions (`<?...>`) use the separate states described below.
Input-stream diagnostics at
the consumed tag-name character precede opening syntax errors in both modes.

EOF in a recognised tag name, attribute or self-closing state reports `EofInTag`
and discards the unfinished tag. If a text element remains open, its EOF diagnostic
follows. Strict mode stops at the first diagnostic. No unfinished tag creates an
element or attribute.

Nodes record kind, ordered attributes, text, byte start, depth and parent index.
Indices are document-local and parent links define the tree. Arena order records
creation, which need not be tree order after trailing text is merged into the
body. Adjacent text is coalesced. There are no recursively copied subtrees.
Extraction returns the first title and `a[href]` values with descendant text;
it preserves whitespace, excludes comments and never resolves or fetches URLs.
It has a separate positive work limit and returns no successful partial result.

Parser options explicitly bound input bytes, total nodes (including the document
root), depth, total attributes, retained UTF-8 bytes, work and diagnostic detail.
Zero input/nodes/depth/work is invalid; zero attributes/output/diagnostic detail
is permitted. Output includes tag/attribute names, values, text, comment data
and retained doctype public/system IDs. Declaration names are charged once as
node names; ignored declarations still obey transient output and work limits.
Work counts initial input bytes, the generated table cost (25,292 units), reads, name comparisons, string copies, builder
slots, tree visits and stack/arena rebuilding. Text and attribute values use
binary-carry assembly. Normal body/title runs include references in that builder
before storing a text node, avoiding repeated prefix copying for each reference.
Other insertion phases and list-parent text retain their existing individual-token
boundaries and diagnostic ordering. Their fallback coalescing can still copy
accumulated text. See the [scaling record](https://github.com/sproates/panackelty/blob/next/docs/roadmap/records/html-text-assembly.md).
When coalescing text, the sibling search stops just after the parent, because
children are allocated later than their parent. This avoids scanning unrelated
earlier sections for every first text child. Element barriers and late body text
across outer comments retain their existing behaviour; actual scans and copies
remain charged. See the [early optimisation record](https://github.com/sproates/panackelty/blob/next/docs/roadmap/records/html-early-optimisation.md).
The comment adapter currently copies the remaining suffix
and scans the prefix for positions; that cost is charged. Numeric reference
arithmetic and VM allocation are not promises of constant-time operations.
Input encoding and some temporary tokens precede final retention checks; these
bounds do not promise validation before every allocation or bound process RSS.
Grouped text is decoded before node allocation. With insufficient resources, a
strict syntax error can therefore precede a node/depth/retained-output limit error;
permissive recovery still fails at allocation when that limit is exceeded.

The 148 document checks, twenty attribute, six page-structure and 60 end-tag
groups plus functional examples cover source and saved-v10 execution,
limits, diagnostics, Unicode, document structure, extraction and explicit failure.
The reference corpus checks every table entry in text and attribute contexts
through source and saved v10, with an intentionally wrong oracle. These are not
a general tree-construction conformance result. A separate [text-mode corpus](https://github.com/sproates/panackelty/blob/next/tests/fixtures/html_text/README.md)
records accepted and inapplicable states. Selectors and public handles are
implemented below; broader conformance and comparative acceptance are bounded
by the current audit and completion plan.

Structural end tags for the supported containers, pre/listing and ul/ol now
search HTML scope. An absent target diagnoses without changing the stack; a
present target closes intervening ordinary elements with the required diagnostic,
including clean implied p/li endings. Popped formatting stays on its separate
active list until reconstruction or a matching formatting end. At EOF during in-body processing, retain the
tree and diagnose once if non-optional elements remain open. See the
[end-tag record](https://github.com/sproates/panackelty/blob/next/docs/roadmap/records/html-scoped-end-tags.md) for exact scope.

Attribute duplicate detection uses a private normalised-name index while retaining
source-order values separately. Prefix name-byte totals preserve the prior
conservative work charge through the first matching name. Native map insertion
still scans/copies; this does not promise linear-time attribute construction.

Coalesced text uses internal `text_edits` support: sorted earlier edits plus a
cached current edit. Internal text readers consult those updates; metadata
remains current. Edit state stays in the parse loop, outside ordinary allocation
helpers. A forward final pass materialises the document with linear work charges;
finalisation can fail its work budget at EOF. Earlier-index updates remain
supported through charged binary search and reconstruction.

The [paragraph/list recovery slice](https://github.com/sproates/panackelty/blob/next/docs/roadmap/records/html-paragraph-list-recovery.md)
adds scoped p/li endings and implied endings on block/item starts. A stray `</p>`
diagnoses and inserts an empty paragraph at the current parent; its attributes
are empty, `implied` is true and its offset identifies the end tag. An unmatched
`</li>` diagnoses and leaves the stack unchanged. Item end tags stop at ul/ol
boundaries; new-item searches also stop at intervening special elements except
address, div and p. Items outside lists are retained. UnexpectedStartTag reports
intervening ordinary descendants on implicit closure. All scans and allocations
consume the existing limits, with strict errors preceding synthetic allocation.
The no-paragraph shortcut relies on the current admitted child types and must be
revisited when those types expand. Later slices below add pre-body p/li end
recovery, formatting repair and body-ending support.

The [body-ending slice](https://github.com/sproates/panackelty/blob/next/docs/roadmap/records/html-body-end-recovery.md)
retains open elements across body/html ends. Whitespace stays under the current
node; substantive trailing content diagnoses and resumes in-body processing.
Comments remain under html after body, and under the document after html.
Ordinary end recovery respects special-element barriers; subsequent slices below
extend its element families and add formatting reconstruction. Early ends now
recover; repeated html/body starts retain existing values and add missing attributes. Repeated end
tokens can produce both phase-transition and tree diagnostics; caps preserve totals.

The [heading and definition-list slice](https://github.com/sproates/panackelty/blob/next/docs/roadmap/records/html-heading-definition-recovery.md)
adds dl/dt/dd and heading-family recovery. A heading start closes a current
heading; a heading end closes the nearest heading in scope, diagnosing a rank
mismatch. Definition starts implicitly end the nearest dd/dt unless a special
element intervenes (except address, div and p). Explicit dd/dt ends require the
same name and use HTML scope, so they can cross dl. Optional dd/dt endings are
generated alongside p/li endings and need no EOF/body-end diagnostic by themselves.
Definition elements also form barriers for new li and ordinary end searches.
Later head/document recovery below handles early ends. Templates and foreign
content use the specialised recovery described below. Later body-element
recovery removes content-model
restrictions for supported names, including block insertion beneath ordinary
phrasing elements.

The [ordinary-inline slice](https://github.com/sproates/panackelty/blob/next/docs/roadmap/records/html-inline-elements.md)
adds abbr, bdi, bdo, cite, data, dfn, kbd, mark, q, samp, sub, sup, time, var,
ins, del, label, output, meter and progress. These names use generic insertion
and ordinary end recovery, retaining attributes and nested content. Paragraph
and item recovery can close through them, retaining pending formatting. Dialog
retains its container start/end rules while no longer acting
as a special search barrier for new li/dd/dt. A separate block-start predicate
avoids repeated inline-family classification on block starts.

Extraction validates parent/depth metadata and follows tree order even when late
content follows an outer comment in creation order. Its reordered node view is
private to extraction. Fallback indexes have conservative work charges for
persistent-map copies and lookups; sufficiently large non-contiguous documents
can exhaust extraction work even when parsing succeeds. See the
[extraction checkpoint](https://github.com/sproates/panackelty/blob/next/docs/roadmap/records/html-extraction-tree-order.md)
for retained performance evidence and limits. A guarded Nat decrement avoids
general numeric conversion in the validation loop; topology and work checks remain.

`topology_slots.panack` stores ordered repair state after adoption activation.
Ordinary parsing avoids it; extraction reads the final projected nodes.
It assigns dense stable IDs, retains old
snapshots and copies bounded 32-entry pages/branches on updates. Its node limit
counts logical slots; its work limit charges traversal and structural copies.
Tables must originate from its constructors and successful operations. It does
not validate the Links payload as a tree. The
[backend record](https://github.com/sproates/panackelty/blob/next/docs/roadmap/records/html-topology-backend.md) retains the
large-update advantage, slower reads and small-workload regressions.

`topology.panack` builds an ordered forest on that store. `activate` accepts a
nonempty creation-order parent array with root zero; parent subtrees need not be
contiguous. `allocate` retains detached slots, `insert` attaches or moves a
subtree before a child (or appends with None), `detach` removes its external edge,
and `move_children` appends all children in order. Root zero cannot be moved.
Inserting immediately before itself is a validated no-op; moving a node into
itself or a descendant fails. Moving children to their own parent is rejected.
Depth is checked across the entire moved subtree. Detached roots have depth zero
and still consume allocation capacity. Failed compound operations return no
partially changed table; earlier persistent snapshots remain usable.

Mutation inputs must originate from these constructors and successful tree
operations. Raw slot writes are not a graph-editing interface. `check_forest`
checks all allocated components, reciprocal edges and reachability, including
detached components. `materialise` checks the forest and returns root-reachable
IDs in canonical preorder with parents remapped to output positions and depths
recomputed. IDs select the unchanged payloads, including source positions and
implied flags; detached payloads are omitted. `walk` instead retains stable parent
IDs within a selected subtree. Neither API merges adjacent text nodes.

Work charges precede traversal, record-array copies and map updates. Empty
activation is invalid; an exhausted incoming work budget takes precedence there.
Other invalid-input checks can precede resource checks, as the tests specify.
Traversal arrays and the final position map retain potentially quadratic work.
The parser activates these operations on the first adoption subtree move.
Ordinary pages retain the append-only arena. After activation, ordered links
govern insertion and text coalescing; final output projects unchanged payloads
into canonical preorder after applying pending text edits. See the
[ordered repair record](https://github.com/sproates/panackelty/blob/next/docs/roadmap/records/html-tree-repair.md).

Active formatting supports `a`, `b`, `big`, `code`, `em`, `font`, `i`, `nobr`,
`s`, `small`, `strike`, `strong`, `tt` and `u`, including adoption subtree moves.
An ordinary/structural closure can leave entries pending; text, ordinary inline
starts, formatting starts, applet/marquee/object/button, area/br/embed/img/input/wbr
and xmp reconstruct them.
Comments, EOF, param/source/track/hr and textarea/style/script starts do not.
Raw-text contents never reconstruct. Trailing-body whitespace uses the body rule.
Generated clones preserve normalised names and attributes, use the triggering
byte offset with `implied=true`, and consume node, attribute, output and work
budgets. At most three equivalent active entries remain per name/attribute set;
attribute order does not affect equivalence. The original nodes remain allocated.

Adoption uses up to eight outer iterations, removes inner active entries after
the third intervening node, and updates the stack, list and bookmark by stable
identity. Nested anchors search the active list before reconstruction; nobr
reconstructs and then checks stack scope. Blocks beneath formatting and ordinary
inline elements reach their applicable body rules. Applet, marquee and object
create active-formatting markers after reconstruction. A matching in-scope end
generates implied endings, closes the element and clears through its last marker.
Unmatched or blocked ends preserve the marker and its entries. These three names
also bound general scope, list-item scope and paragraph/button scope. Button
starts recover an in-scope earlier button before reconstruction; buttons create
no markers and bound only paragraph/button scope, not general scope. Body/html
ends outside general scope diagnose and leave the insertion phase unchanged.
Templates create their own formatting markers and scope barriers. Active
formatting entries are HTML elements; foreign integration points contribute
namespace-aware scope and special-element boundaries. Stored arena depth is only a positive stack-position
hint: form removal can shift the stack even before adoption. A miss searches the
actual stack with charged work; ordered paths govern depth limits. Moves preserve
text identities, and later character insertion alone coalesces with a last text
child. See the [adoption delivery record](https://github.com/sproates/panackelty/blob/next/docs/roadmap/records/html-adoption-recovery.md).
The [marker/button record](https://github.com/sproates/panackelty/blob/next/docs/roadmap/records/html-formatting-markers.md)
covers nested scope, strict error precedence and reconstruction after closure.

Structured tables now support captions, columns, sections, rows and cells,
including omitted wrappers and endings and nested tables inside cells/captions.
Cell/caption markers isolate formatting; table scope differs from general scope.
Whitespace, comments and inert scripts/styles preserve table parentage without
reconstructing outer formatting. Templates retain independent insertion modes
and content fragments even when nested inside tables.
See the [table delivery record](https://github.com/sproates/panackelty/blob/next/docs/roadmap/records/html-table-structure.md)
for limits, complete-tree tests and performance controls.

Misplaced table text and admitted body elements now use foster insertion before
the innermost table in its live parent. Ordered topology preserves preceding-text
coalescing, formatting reconstruction/adoption and canonical extraction order.
Pending character runs retain token boundaries, lexical diagnostic order and
source offsets, including transitions out of colgroups. See the
[foster-recovery record](https://github.com/sproates/panackelty/blob/next/docs/roadmap/records/html-foster-recovery.md).

Forms retain a stable element pointer independently of the open stack. Nested
starts are ignored; a form end clears the pointer, checks that exact element's
scope, generates implied ends and removes only the form from the stack. Open
descendants keep their original tree parents. In table contexts a form is
inserted without remaining open; its pointer persists until a form end. Hidden
inputs stay at the current table target without formatting reconstruction;
other inputs use foster recovery. The first decoded `type` value must match
`hidden` exactly apart from ASCII case. Input end tags diagnose and are ignored.
Pre-body form/input ends now diagnose and are ignored without advancing the
insertion mode. No DOM form-owner association or submission API
is exposed. See the [form/input record](https://github.com/sproates/panackelty/blob/next/docs/roadmap/records/html-form-input-recovery.md).

Selects follow the current HTML body rules and retain ordinary element children.
Select bounds general scope but creates no formatting marker. Option/optgroup
are ordinary implied-end elements. Nested select starts close the in-scope select
and are ignored; in-body input starts close it before insertion. Option/group
and hr starts generate the applicable implied endings, preserving optgroup for
an option start. Outside selects, option/group starts only pop a current option.
Ordinary ends, form ends and cell/caption closures share the expanded implied-end
set. Table fallback still fosters content, with hidden inputs using the direct
table rule. Templates isolate their insertion modes and form handling. Foreign
content follows namespace-aware dispatch.
See the [select/option record](https://github.com/sproates/panackelty/blob/next/docs/roadmap/records/html-select-option-recovery.md)
for current-versus-historical semantics, complete-tree tests and measured controls.

The [body-element batch](https://github.com/sproates/panackelty/blob/next/docs/roadmap/records/html-body-element-recovery.md)
adds audio, video, canvas, picture, datalist, legend, slot and ruby as ordinary
body elements, plus menu/dir container recovery. Ruby annotation children
rb/rp/rt/rtc use scope-dependent implied endings without reconstructing formatting
on their starts. All admitted body parents accept supported body elements and
text under tree-construction rules, including lists, headings and pre/listing.
The later generic-element slice below removes the unknown/custom-name gate. Media
fallback and pronunciation text are retained; no media is fetched or played.

The [generic-element/text-mode batch](https://github.com/sproates/panackelty/blob/next/docs/roadmap/records/html-generic-elements-text-modes.md)
admits unknown HTML names under ordinary insertion and end rules, while recognised
special families retain their own routing or explicit gates. Custom elements are
tree nodes only; no constructors execute. Iframe/noembed/noframes use inert raw
text. Noframes and title restore the retained head when encountered after head
closure. Plaintext consumes the entire remaining input literally, while body
formatting and table insertion still operate; its tokenizer state persists even
when reconstruction changes the current node. Input-character recovery is
described below.

The [head/document batch](https://github.com/sproates/panackelty/blob/next/docs/roadmap/records/html-head-special-tag-recovery.md)
adds early-end recovery, base/basefont/bgsound metadata, late metadata restoration,
image/br aliases and keygen void insertion. Stray head/frame starts and supported
void ends diagnose and are ignored. Stray template ends preserve table context. Misplaced canonical doctypes do not alter document
mode. Later wrapper recovery below adds duplicate attributes and non-void
self-closing recovery. Metadata is inert: no encoding changes, URL resolution or
network access occurs during parsing.

The [wrapper recovery batch](https://github.com/sproates/panackelty/blob/next/docs/roadmap/records/html-wrapper-attribute-recovery.md)
merges missing attributes from repeated html/body starts without replacing
existing values or changing node identity, source provenance or tree position.
Every comparison and copy is charged; only retained additions consume document
attribute/output limits. Token-level limits still apply to discarded values.
Self-closing flags on non-void and ignored starts diagnose after tree processing;
they do not close the element. Successfully inserted void elements acknowledge
the flag. Raw-text state and formatting reconstruction retain their normal rules.

`Options.scripting` explicitly controls the HTML noscript parsing policy. The
saved-page example and existing test/profile defaults use `false`, which parses
body fallback content as markup and applies the restricted head-noscript mode.
Use `{ ..options, scripting: true }` for the enabled-policy tree: noscript contents
are raw text in both head and body. This option does not execute scripts or fetch
resources. Strictness remains the independent `strict` option. Both policies
retain the existing input-character boundaries, resource budgets and original
positions. Disabled data-state nulls reach tree recovery before being ignored; enabled raw
text replaces nulls with diagnostics. See the [noscript record](https://github.com/sproates/panackelty/blob/next/docs/roadmap/records/html-noscript-recovery.md).

Processing instructions have a distinct `Kind.ProcessingInstruction`: `name`
retains the case-sensitive target and `text` retains literal data. Malformed or
disallowed targets recover as comments; unfinished instructions at EOF diagnose
and emit no node. Nodes follow the supported document/table placement rules and
do not contribute link or title text. They do not execute, load resources or
interpret pseudo-attributes. Valid instruction data retains NUL and diagnoses input controls/noncharacters;
malformed-comment nulls use existing comment recovery. See the [processing-instruction record](https://github.com/sproates/panackelty/blob/next/docs/roadmap/records/html-processing-instructions.md).

## Embedded SVG and MathML

The parser accepts foreign elements with explicit `Node.namespace` values:
`Html`, `Svg` and `MathMl`; non-elements use `NoNamespace`. Attributes expose
`namespace`, `prefix`, local `name` and `value`. Recognised XLink, XML and XMLNS
attributes are adjusted only on foreign elements. `attribute(node, name)` looks
up unqualified attributes, so it never treats `xlink:href` as `href`.

SVG/MathML integration points admit HTML children; ordinary foreign children keep
their namespace even when named like HTML elements. Foreign self-closing tags,
SVG case adjustments, MathML attributes, CDATA and malformed boundary recovery are
supported. NUL becomes U+FFFD in ordinary foreign content and is ignored with a
diagnostic under HTML integration rules. Invalid namespace declarations diagnose
without changing the element namespace; strict mode rejects the first error.
Scripts and processing instructions remain inert. Retained-byte limits include
attribute prefixes. Source positions and all existing limits still apply.

Extraction selects HTML titles and anchors only, including HTML descendants inside
foreign content. Run `sh tests/html_foreign.sh` or the saved-page example with
`tests/fixtures/html_document/foreign.html`. Context-aware fragments and input
recovery are described below. See the
[delivery record](https://github.com/sproates/panackelty/blob/next/docs/roadmap/records/html-foreign-content.md) for evidence.

## Template contents

HTML templates own a separate `Kind.TemplateContent` fragment. Its `parent` is
the owning template and its children are the template contents. This ownership
edge is represented in the same bounded arena; it is not an ordinary DOM child
edge. Content fragments have no namespace, have an implied origin at the opening
tag, and consume a node and a depth level. Template contents remain available
for inspection, while ordinary title/link extraction skips the entire fragment,
including text inside a visible ancestor anchor.

Nested templates retain independent insertion modes, formatting markers and form
behaviour. Table, column, section and row contexts inside templates use the
corresponding recovery rules; foster insertion targets a later template before
an earlier table. Template closure restores the enclosing context, including at
EOF. HTML wrapper starts cannot alter the outer document from inside a template.
Foreign elements merely named `template` remain ordinary SVG/MathML elements.

Scripts remain inert. `shadowrootmode` is retained as an ordinary attribute; this
parser does not create declarative shadow roots. The newer `template for` DOM
patching feature returns `Unsupported` explicitly. Context-aware fragment parsing
is described below. Run `sh tests/html_templates.sh`; see the
[delivery record](https://github.com/sproates/panackelty/blob/next/docs/roadmap/records/html-template-content.md).

## Frameset documents

Full-document parsing supports nested `frameset` elements, void `frame` nodes,
raw-text `noframes` fallback and the three frameset insertion modes. Frame URLs
are retained as attributes; parsing never fetches them or executes fallback code.
An eligible implied body is removed when replaced by a frameset. Explicit bodies
and body content that clears the frameset-ok flag prevent that replacement.
Hidden inputs, empty foreign elements and pending formatting follow the HTML rules.

Removed bodies retain stable internal arena identities until final tree projection,
then disappear with their descendants. Remaining parent indices are remapped.
Discarded allocations still consume node, attribute, retained-byte and work budgets;
limits describe cumulative parsing effort rather than only the final visible tree.
The filtering pass is charged before allocation and is skipped for ordinary pages.

Strict mode rejects malformed frameset content; permissive mode diagnoses and
ignores disallowed tokens. Non-whitespace text uses `UnexpectedFramesetContent`;
EOF with an open frameset uses `EofWithOpenElements`. Trailing comments and
processing instructions retain document-versus-element placement.

Run `sh tests/html_framesets.sh` for the focused checks, or use the combined
HTML validation command above. The [delivery record](https://github.com/sproates/panackelty/blob/next/docs/roadmap/records/html-frameset-documents.md)
records the corpus selection, review and acceptance limits.

## Context-aware fragments

Use `parse_fragment(source, context, options)` for HTML snippets. A
`FragmentContext` supplies the element namespace, canonical local name,
attributes, inherited document mode and whether a form ancestor exists. HTML
names must be lowercase; foreign names retain their canonical case. The context
is metadata, never an element inserted into the returned tree.

The result is a `Fragment` with `FragmentRoot` at index zero, ordered nodes,
diagnostics, work and inherited mode. Top-level children have parent zero and
depth one. Text modes, table insertion, templates, form pointers, SVG/MathML
integration and scripting policy use the supplied context. A closing tag matching
a text context is literal text: there was no opening tag in this input. Scripts
remain inert. Source offsets refer to the snippet, without fabricated wrappers.

The same strict/recovering policy and resource limits apply as for documents.
Context name/attribute UTF-8 bytes and attributes consume cumulative quotas;
the internal HTML root also consumes node, depth and output limits. Returned
node counts can therefore be smaller than the allocation charged to the budget.
Fragment projection is charged to the work limit. `extract_fragment` applies
ordinary ordered title/link extraction while excluding inert template contents.

Run the complete example from the checkout:

```sh
PANACKELTY_BOOTSTRAP_ROOT="$PWD" ./bin/panack examples/html/extract_fragment/main.panack tests/fixtures/html_document/fragment.html tr
```

The public package exposes `html/document.parse_fragment`; the context and
records in this section describe its internal implementation.
Run `sh tests/html_fragments.sh` for focused checks. See the
[delivery record](https://github.com/sproates/panackelty/blob/next/docs/roadmap/records/html-context-fragments.md).

## Input characters

Literal control characters other than ASCII whitespace/NUL, and all Unicode
noncharacters, are retained with input-stream diagnostics in permissive mode.
Strict mode stops at the first relevant error. This applies to names, values,
text, doctypes, processing instructions and discarded incomplete tokens, as well
as comments. A bounded original-input cursor preserves byte/scalar coordinates
and reports reconsumed characters once. Numeric-reference diagnostics remain
separate from raw input diagnostics. UTF-8 `Str` cannot contain lone surrogates.

NUL follows the tokenizer and insertion mode. HTML data emits a NUL token before
tree construction ignores it; this still triggers head/body/frameset transitions
and consumes the initial-newline opportunity. Tokenizer and tree errors are
counted separately. Text modes replace NUL, ordinary body text omits it, and valid
processing-instruction data retains it. Malformed instruction/comment recovery
continues to replace NUL. No instruction or script is executed.

Run `sh tests/html_input.sh`; the complete extraction example also accepts
`tests/fixtures/html_document/input-recovery.html`. See the
[delivery record](https://github.com/sproates/panackelty/blob/next/docs/roadmap/records/html-input-character-recovery.md).

## Navigation and queries

`query.panack` is an internal engine over parser node arrays and subtree indices.
It provides literal tag lookup (`find`, `find_all`), selectors (`select_first`,
`select`), children, parent/sibling navigation, exact descendant text and explicit
`template_content` access. Results retain original indices in tree order,
including parser recovery paths whose arena is not contiguous preorder.
Ordinary traversal excludes template contents and searches exclude the receiver.

Selectors support tags, `*`, IDs, classes, attribute presence/quoted equality,
child/descendant combinators and comma groups. Unsupported syntax is a positioned
error, even when an earlier selector group matches. Independent deterministic
limits bound parsing, matching, storage, results and text. The
[contract and delivery record](https://github.com/sproates/panackelty/blob/next/docs/roadmap/records/html-navigation-selectors.md)
defines grammar, case rules, scopes and costs. These indexed development records
remain editable internal values. The opaque facade below validates them once
and is exported by the development package.

```sh
PANACKELTY_BOOTSTRAP_ROOT="$PWD" ./bin/panack examples/html/query_saved_page/main.panack tests/fixtures/html_document/query.html 'nav > a[href], .notice'
```

Run `sh tests/html_queries.sh` for source/saved-v10 assertions and the complete
saved-page example, including its input and selector error paths.

## Opaque HTML facade

`html.panack` exposes opaque `Document`, `Fragment`, `Node` and `Element` values.
Parsing prepares canonical order and paged navigation within the remaining parse
budget. Handles share their immutable tree, and queries avoid repeated whole-tree
validation. Templates expose explicit fragment views with isolated navigation.
The facade uses `select` and `select_first`; it does not expose internal `find`.

See the [API reference](https://github.com/sproates/panackelty/blob/next/docs/reference/html.md) and
[product extraction example](https://github.com/sproates/panackelty/blob/next/examples/html/extract_products/README.md).
This is a checkout API, not a published package. `identifier` escapes a literal
name for interpolation into selectors; `selector_names.panack` owns bounded
serialization and Unicode/escape decoding. Decoded bytes and copying consume
query storage/compile-work limits. Recovered arenas above 1,024 nodes use paged ordering/remapping and balanced
assembly; smaller arenas retain their bounded fast path. The
[capacity record](https://github.com/sproates/panackelty/blob/next/docs/roadmap/records/html-recovered-preparation.md)
covers complete 512/1,024-row extraction. Larger trees can still exhaust work;
the [delivery record](https://github.com/sproates/panackelty/blob/next/docs/roadmap/records/html-public-handles.md) records
measurements and ownership evidence.

`tests/html_handles.sh` covers source/saved execution, privacy, native ownership
and complete example outputs/error paths. The document launcher owns this suite
within the focused HTML cycle; do not run it a second time alongside that cycle.

`tests/html_identifiers.sh` adds pinned CSSOM cases, generated round trips,
Unicode boundaries, exact limits and complete dynamic-ID extraction. The document
launcher owns this suite too. Identifier assembly is bounded O(B log B), with
small-cap rejection independent of the unprocessed input suffix.

### Fostered-table materialisation budget

Canonical parent remapping follows the previous output node's ancestor chain
in validated preorder, avoiding a growing original-ID map. Forest validation and
output-copy charges remain intact. The recorded 512-row foster fixture now uses
13,511,606 work units, within its unchanged 16,777,216 allowance. This closes that
specific breach without claiming generally linear parsing. See the
[bounded fix](../../../docs/roadmap/records/html-foster-budget.md).

Stray `</image>` and `</plaintext>` use ordinary in-body end-tag recovery; their
special start-tag behaviour does not apply to closing tags. The pinned document
corpus now selects 109 trees with three explicitly historical instruction
exclusions. See the [conformance audit](../../../docs/roadmap/records/html-tree-conformance.md).
