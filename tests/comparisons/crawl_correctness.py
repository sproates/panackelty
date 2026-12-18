"""Compare complete CLI output/failure contracts against the local Panackelty fixture."""
import importlib.metadata
import json
import os
from pathlib import Path
import selectors
import subprocess
import sys
import time
import urllib.request

BASE, PANACK, BYTECODE = sys.argv[1:4]
WRONG = sys.argv[4:] == ["--wrong"]
ROOT = Path("tests/fixtures/crawl_acceptance")
products = [json.loads(line) for line in (ROOT / "products.jsonl").read_text(encoding="utf-8").splitlines()]
versions = {name: importlib.metadata.version(name) for name in ("Scrapy", "parsel", "lxml", "Twisted")}
print("versions=" + json.dumps(versions, sort_keys=True), flush=True)


def control(path):
    with urllib.request.urlopen(BASE + path, timeout=5) as response:
        return response.read().decode("utf-8")


def sorted_rows(rows):
    return sorted(rows, key=lambda row: json.dumps(row, ensure_ascii=False, sort_keys=True))


cases = [
    ("shop/list/1", products, 0, None),
    ("start", products, 0, None),
    ("newline", [{"category": "catalogue", "name": "Line\nTwo", "price": "£1"}], 0, None),
    ("failure", [], 1, "product lacks a name or price"),
    ("invalid", [], 1, "invalid product UTF-8"),
    ("partial", [products[0]], 1, "product lacks a name or price"),
]
record_differences = []
for backend in ("panackelty", "scrapy/lxml"):
    for start, expected, status, failure in cases:
        control("/reset")
        command = ([PANACK, "run", BYTECODE, "--jsonl", BASE + "/" + start] if backend == "panackelty"
                   else [sys.executable, "tests/comparisons/catalogue_scrapy.py", BASE, start])
        prefix = b""
        with subprocess.Popen(command, stdout=subprocess.PIPE, stderr=subprocess.PIPE) as process:
            try:
                if start == "partial":
                    # Do not release failure until the application's sink has written a valid row.
                    with selectors.DefaultSelector() as ready:
                        ready.register(process.stdout, selectors.EVENT_READ)
                        deadline = time.monotonic() + 20
                        while b"\n" not in prefix:
                            remaining = deadline - time.monotonic()
                            assert remaining > 0 and ready.select(timeout=remaining), "No acknowledged partial output"
                            chunk = os.read(process.stdout.fileno(), 4096)
                            assert chunk, "Crawl ended before partial output"
                            prefix += chunk
                            assert len(prefix) <= 16384, "Partial record exceeds comparison bound"
                    assert json.loads(prefix.decode("utf-8")) == products[0], (backend, prefix)
                    assert process.poll() is None, "Crawl exited before gated failure"
                    control("/release-failure")
                stdout, stderr = process.communicate(timeout=30)
            except BaseException:
                process.kill()
                process.communicate()
                raise
        stderr = stderr.decode("utf-8")
        actual = [json.loads(line) for line in (prefix + stdout).decode("utf-8").splitlines()]
        oracle = [] if WRONG and start == "shop/list/1" else expected
        assert process.returncode == status, (backend, start, process.returncode, stderr)
        matched = sorted_rows(actual) == sorted_rows(oracle)
        if not matched:
            record_differences.append(backend + "/" + start)
            print("record_mismatch=" + backend + "/" + start, flush=True)
        if failure:
            assert failure in stderr, (backend, start, stderr)
        if backend == "scrapy/lxml":
            summaries = [json.loads(line.removeprefix("summary=")) for line in stderr.splitlines()
                         if line.startswith("summary=")]
            assert len(summaries) == 1
            summary = summaries[0]
            assert summary["items"] == len(expected) and summary["spider_exceptions"] == 0, summary
            assert summary["finish"] == (failure or "finished"), summary
            if start in ("shop/list/1", "start"):
                assert summary["retries"] == 1 and summary["robots_denied"] == 1, summary
        else:
            if status:
                assert "crawl incomplete; printed products remain written" in stderr, stderr
            if start in ("shop/list/1", "start"):
                duplicate, admitted = (3, 7) if start == "shop/list/1" else (7, 8)
                assert f"products=4 duplicates={duplicate} admitted={admitted} pending=0 skipped=2" in stderr
        if start in ("shop/list/1", "start"):
            assert control("/stats") == "retries=2 denied=0 overlap=true"
        print(f"{backend}/{start}: {len(actual)} {'exact' if matched else 'mismatched'} records, exit={status}, failure={failure!r}", flush=True)
assert not record_differences, ("Record oracle mismatch", record_differences)
print("Crawl comparison passed: actual callbacks, item writes, closure and causal partial output; no timing ranking.")
