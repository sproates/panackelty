"""Matched complete handbook extraction; explicit backend differences, no timings."""
import importlib.metadata
import json
from pathlib import Path
import subprocess
import sys

GENERATED, PANACK, BYTECODE = sys.argv[1:4]
WRONG = sys.argv[4:] == ["--wrong"]
generated = Path(GENERATED)
fixed = Path("tests/fixtures/html_sections")
positive = ["handbook", "recovered", "ruby", "root-decoys", "ignored-introduction", "sections-64",
            "levels-16", "field-4096", "unicode-field", "record-16384", "output-65536", "input-65536"]
negative = {
    "missing-root": "Expected one HTML main#handbook container",
    "wrong-root": "Expected one HTML main#handbook container",
    "duplicate-root": "Expected one HTML main#handbook container",
    "inert-root": "Expected one HTML main#handbook container",
    "empty": "Handbook has no sections",
    "missing-title": "Section 1: expected one owned heading",
    "ambiguous-title": "Section 1: expected one owned heading",
    "blank-title": "Section 1: heading is blank",
    "late-error": "Section 2: expected one owned heading",
    "nested-heading": "heading or paragraph nested inside a field",
    "nested-paragraph": "heading or paragraph nested inside a field",
    "field-section": "section inside a heading or paragraph",
    "sections-65": "Handbook exceeds 64 sections",
    "levels-17": "Handbook exceeds 16 section levels",
    "field-4097": "heading or paragraph exceeds 4096 UTF-8 bytes",
    "unicode-over": "heading or paragraph exceeds 4096 UTF-8 bytes",
    "output-65537": "JSON Lines output exceeds 65536 bytes",
    "invalid-utf8": "Input must be UTF-8",
}
# Each entry must preserve a reviewed exact observed difference, not replace the oracle.
DIFFERENCES = {
    # html.parser nests the second omitted-end p inside the first. The matched
    # field policy therefore rejects it; the independent two-paragraph oracle stays.
    "html.parser/recovered": {"error": "heading or paragraph nested inside a field"},
}
versions = {name: importlib.metadata.version(name) for name in
            ("beautifulsoup4", "soupsieve", "lxml", "html5lib")}
print("versions=" + json.dumps(versions, sort_keys=True), flush=True)
unknown = []
seen = set()
for backend in ("panackelty", "html.parser", "lxml", "html5lib"):
    passed = 0
    differing = 0
    for name in positive + list(negative):
        directory = fixed if name in ("handbook", "recovered", "ruby") else generated
        path = directory / (name + ".html")
        if name in positive:
            expected = {"rows": [json.loads(line) for line in (directory / (name + ".jsonl")).read_text().splitlines()]}
            if WRONG and name == "handbook":
                expected["rows"][0]["path"][0] = "deliberately wrong title"
        else:
            expected = {"error": negative[name]}
        command = ([PANACK, "run", BYTECODE, str(path)] if backend == "panackelty"
                   else [sys.executable, "tests/comparisons/sections_bs.py", backend, str(path)])
        result = subprocess.run(command, capture_output=True, text=True, encoding="utf-8", timeout=20)
        if result.returncode == 0:
            assert not result.stderr, result.stderr
            actual = {"rows": [json.loads(line) for line in result.stdout.splitlines()]}
        else:
            assert result.returncode == 1 and not result.stdout, (name, result)
            actual = {"error": result.stderr.strip()}
        key = backend + "/" + name
        if actual == expected:
            assert key not in DIFFERENCES, "Previously classified difference changed: " + key
            passed += 1
        elif key in DIFFERENCES and actual == DIFFERENCES[key]:
            differing += 1
            seen.add(key)
            print("classified_difference=" + json.dumps({"case": key, "expected": expected, "observed": actual}, ensure_ascii=False), flush=True)
        else:
            unknown.append(key)
            print("unclassified_difference=" + json.dumps({"case": key, "expected": expected, "observed": actual}, ensure_ascii=False), flush=True)
    print(f"{backend}: {passed}/{len(positive)+len(negative)} exact application outcomes; {differing} classified differences", flush=True)
assert not unknown, "Unclassified application differences: " + ", ".join(unknown)
assert seen == set(DIFFERENCES), "Unexercised backend classifications"
print("Nested comparison passed; parser resource budgets and JSON byte encodings are not equivalent.")
