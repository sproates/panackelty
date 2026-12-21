# HTTP URL reference

```panack
import http/url as urls
```

The HTML parser returns attribute text, not resolved URLs. Use these pure helpers
to resolve links and compare origins. `crawl/run` and `crawl/frontier` also
re-export this module as `urls`. `Url` is opaque: use `parse` or `resolve` to
construct one, and accessors to inspect it.

This is an ASCII URI-reference profile, not browser URL repair. Input and rendered
output are bounded to 8,192 bytes. Percent escapes must be valid; encode non-ASCII
path/query text before supplying a URL. Hosts support ASCII DNS names and dotted
IPv4; IPv6 literals, userinfo/credentials and percent-encoded hostnames are
refused. Percent-encoding Unicode does not make it a supported hostname.
HTTP and HTTPS are the only supported schemes. Scheme/host casing
and default ports are normalised; dot segments are removed. Paths/queries are
not generally percent-decoded or treated as equivalent by fetch identity.

## parse

```panack
pure parse(value: Str): Result[Url,Str]
```

**Parameter:** an absolute HTTP(S) URL.
**Returns:** a validated, normalised URL, preserving query and fragment.
**Errors:** relative input, malformed/unsupported URL or byte limits. No network
request is made.

```panack
base <- urls.parse("https://example.org/catalogue/index.html")
```

## resolve

```panack
pure resolve(base: Url, value: Str): Result[Url,Str]
```

**Parameters:** `base` is an already parsed URL; `value` is a relative or absolute
URI reference. Use the response's final URL after redirects.
**Returns:** the resolved URL. Empty references retain base path/query; fragment
and query references follow URI-reference resolution rules.
**Errors:** malformed/unsupported reference, authority or resolved-output limit.

```panack
product <- urls.resolve(base, "../products/pen#details")
```

## origin

```panack
pure origin(url: Url): Str
```

**Parameter:** parsed URL. **Returns:** canonical `scheme://host[:port]`, with
default ports omitted. Paths do not affect same-origin comparisons.
**Errors:** none. Example: `same = urls.origin(base) == urls.origin(product)`.

## fetch_address

```panack
pure fetch_address(url: Url): Str
```

**Parameter:** parsed URL. **Returns:** origin, path and optional query, without
the fragment. Suitable for an HTTP request or fetch deduplication key.
**Errors:** none. Example: `address = urls.fetch_address(product)`.

## render

```panack
pure render(url: Url): Str
```

**Parameter:** parsed URL. **Returns:** complete normalised URL including an
optional fragment. **Errors:** none. Example: `link = urls.render(product)`.

## fragment

```panack
pure fragment(url: Url): Option[Str]
```

**Parameter:** parsed URL. **Returns:** fragment text without `#`, or `None`.
An explicitly empty fragment is `Some("")`. **Errors:** none.
Example: `section = urls.fragment(product)`.
