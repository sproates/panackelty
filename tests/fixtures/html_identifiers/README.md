# CSS identifier reference cases

`wpt-escape.html` is retained unchanged from web-platform-tests at commit
`03f14d4780c4d981bc84c65679b18e9327a1affe`, path `css/cssom/escape.html`:
[upstream source](https://github.com/web-platform-tests/wpt/blob/03f14d4780c4d981bc84c65679b18e9327a1affe/css/cssom/escape.html).
SHA-256: `c9b59f27795c4ffe4a665a83df3ff6e3e108a1c26dfc4fd567add7490d3b60ff`.
The upstream licence is retained in `WPT-LICENSE.md`.

`tests/html_identifiers.panack` ports its 30 digit-position cases and 14 other
representable cases: replacement characters, ordinary names, controls, slash,
lone/double hyphens, supplementary text and punctuation. This is a selected
independent oracle, not execution of a browser's JavaScript test harness.

Explicit differences/exclusions:

- JavaScript arity/coercion cases are inapplicable to a typed Str parameter.
- Empty strings and all four NUL cases intentionally return errors, covered by
  local error/precedence tests.
- Two lone-surrogate cases cannot be represented by Panackelty Str.
- Three older non-ASCII cases preserve characters outside the newer restricted
  identifier set. The implementation follows the CSS Syntax draft dated
  29 November 2026; independent boundary tables cover accepted ranges and gaps.

The serialization rules were checked against
[CSSOM, 31 July 2026](https://drafts.csswg.org/cssom/#serialize-an-identifier),
and decoding against [CSS Syntax, 29 November 2026](https://drafts.csswg.org/css-syntax-3/#consume-escaped-code-point).
Local golden cases pin zero/surrogate/out-of-range replacement, one-to-six hex
digits, simple escapes, CRLF terminators and strict malformed-escape errors.
Generated round trips complement these independent expected outputs; they are
not used as the only correctness oracle.
