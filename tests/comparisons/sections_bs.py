"""External Beautiful Soup implementation of the handbook application policy.

This is comparison code, not Panackelty tooling or a replacement parser.
The selected backend constructs the tree before application validation begins.
"""
import json
from bs4 import BeautifulSoup, Comment, Declaration, Doctype, NavigableString, ProcessingInstruction, Tag

HTML = "http://www.w3.org/1999/xhtml"
IGNORED = {"template", "script", "style", "noscript", "svg", "math"}
HEADINGS = {f"h{rank}" for rank in range(1, 7)}


def ignored(node):
    return isinstance(node, Tag) and (
        node.name in IGNORED or node.namespace not in (None, HTML))


def active(node):
    return not any(ignored(parent) for parent in [node, *node.parents])


def field_text(element):
    pending = list(reversed(list(element.children)))
    parts = []
    size = 0
    while pending:
        node = pending.pop()
        # Ruby annotation/parenthesis strings are text too. Only explicit
        # non-text subclasses are excluded; ignored elements were pruned above.
        if isinstance(node, NavigableString) and not isinstance(node, (Comment, Declaration, Doctype, ProcessingInstruction)):
            text = str(node)
            size += len(text.encode("utf-8"))
            if size > 4096:
                raise ValueError("heading or paragraph exceeds 4096 UTF-8 bytes")
            parts.append(text)
        elif isinstance(node, Tag) and not ignored(node):
            if node.name == "section":
                raise ValueError("section inside a heading or paragraph")
            if node.name in HEADINGS or node.name == "p":
                raise ValueError("heading or paragraph nested inside a field")
            pending.extend(reversed(list(node.children)))
    return "".join(parts)


def owned_content(element, fields=True):
    headings, paragraphs, sections = [], [], []
    pending = list(reversed(list(element.children)))
    while pending:
        child = pending.pop()
        if not isinstance(child, Tag) or ignored(child):
            continue
        if child.name == "section":
            sections.append(child)
        elif fields and (child.name in HEADINGS or child.name == "p"):
            text = field_text(child)
            (headings if child.name in HEADINGS else paragraphs).append(text)
        else:
            pending.extend(reversed(list(child.children)))
    return headings, paragraphs, sections


def extract(data, backend):
    if len(data) > 65536:
        raise ValueError("input exceeds 65536 bytes")
    try:
        source = data.decode("utf-8", errors="strict")
    except UnicodeDecodeError:
        raise ValueError("Input must be UTF-8") from None
    soup = BeautifulSoup(source, backend)
    roots = [node for node in soup.select("#handbook") if active(node)]
    if len(roots) != 1 or roots[0].name != "main":
        raise ValueError("Expected one HTML main#handbook container")
    sections = owned_content(roots[0], fields=False)[2]
    if not sections:
        raise ValueError("Handbook has no sections")
    pending = [(section, []) for section in reversed(sections)]
    rows = []
    while pending:
        element, parents = pending.pop()
        if len(rows) >= 64:
            raise ValueError("Handbook exceeds 64 sections")
        if len(parents) >= 16:
            raise ValueError("Handbook exceeds 16 section levels")
        headings, paragraphs, children = owned_content(element)
        if len(headings) != 1:
            raise ValueError(f"Section {len(rows)+1}: expected one owned heading")
        if not headings[0].strip("\t\n\f\r "):
            raise ValueError(f"Section {len(rows)+1}: heading is blank")
        path = parents + headings
        rows.append({"id": element.get("id"), "path": path, "paragraphs": paragraphs})
        pending.extend((child, path) for child in reversed(children))
    # Like the Panackelty application, validate all records before returning output.
    encoded = [json.dumps(row, ensure_ascii=False, separators=(",", ":")) for row in rows]
    if any(len(line.encode("utf-8")) > 16384 for line in encoded):
        raise ValueError("JSON record exceeds 16384 bytes")
    if sum(len(line.encode("utf-8")) + 1 for line in encoded) > 65536:
        raise ValueError("JSON Lines output exceeds 65536 bytes")
    return rows


def main():
    import sys
    from pathlib import Path
    if len(sys.argv) != 3 or sys.argv[1] not in ("html.parser", "lxml", "html5lib"):
        print("Usage: sections_bs.py BACKEND FILE", file=sys.stderr)
        return 2
    try:
        with Path(sys.argv[2]).open("rb") as stream:
            data = stream.read(65537)
        rows = extract(data, sys.argv[1])
        lines = [json.dumps(row, ensure_ascii=False, separators=(",", ":")) for row in rows]
        sys.stdout.write("\n".join(lines) + "\n")
    except (ValueError, OSError) as problem:
        print(str(problem), file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
