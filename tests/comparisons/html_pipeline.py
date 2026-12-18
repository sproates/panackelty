"""Optional matched HTML pipeline latency comparison; no network requests.

BACKEND CASE [GENERATED_HTML] [--wrong]. Documents and rows remain alive until
both backends' latency timestamps; release and cyclic collection are outside.
This is not the separate lifecycle/crawler acceptance measurement.
"""
import csv
import gc
import sys
import time
from pathlib import Path
from urllib.parse import urljoin

backend, case, *arguments = sys.argv[1:]
assert backend in ("html.parser", "lxml", "html5lib", "parsel/lxml")
wrong = arguments[-1:] == ["--wrong"]
if wrong:
    arguments.pop()
root = Path("tests/fixtures/html_real_sites")
pages = {
    "python-appetite": ("https://docs.python.org/3/tutorial/appetite.html", "h1", 'link[rel="next"]'),
    "python-interpreter": ("https://docs.python.org/3/tutorial/interpreter.html", "h1", 'link[rel="next"]'),
    "w3c-uri": ("https://www.w3.org/Provider/Style/URI.html", "h1", 'a[href="Structure.html"]'),
    "rfc2606": ("https://www.rfc-editor.org/rfc/rfc2606.html", ".h1", 'a[href="./rfc1034"]'),
}
if case in pages:
    assert not arguments
    source = (root / "pages" / f"{case}.html").read_bytes().decode("utf-8")
    with (root / "expected.tsv").open(newline="") as stream:
        expected = [row[1:] for row in csv.reader(stream, delimiter="\t") if row[0] == case]
    assert len(expected) == 1
else:
    assert case in ("128", "512", "1024", "long") and len(arguments) == 1
    count = 128 if case == "long" else int(case)
    # The Panackelty generator emits exactly one print newline after the fixture.
    source = Path(arguments[0]).read_bytes().decode("utf-8").removesuffix("\n")
    if case == "long":
        assert len(source.encode("utf-8")) == 125785
    expected = [[str(i), f"Café & tea {i}" + ("x" * (861 + (i < 72)) if case == "long" else ""),
                 f"/product/{i}", "£12.50"] for i in range(count)]
if wrong:
    expected.append(["wrong"])

if backend == "parsel/lxml":
    from parsel import Selector

    def extract():
        document = Selector(source)
        if case in pages:
            url, heading, link = pages[case]
            titles = document.css("title")
            title = titles[0].xpath("string(.)").get() if titles else "<absent>"
            href = document.css(link)[0].attrib["href"]
            rows = [[title, document.css(heading)[0].xpath("string(.)").get(), href, urljoin(url, href)]]
        else:
            rows = [[card.attrib["data-id"], card.css("h2")[0].xpath("string(.)").get(),
                     card.css("a[href]")[0].attrib["href"], card.css(".price")[0].xpath("string(.)").get()]
                    for card in document.css("article")]
        return document, rows
else:
    from bs4 import BeautifulSoup

    def extract():
        document = BeautifulSoup(source, backend)
        if case in pages:
            url, heading, link = pages[case]
            title = document.select_one("title")
            href = document.select_one(link)["href"]
            rows = [[title.get_text() if title else "<absent>", document.select_one(heading).get_text(), href, urljoin(url, href)]]
        else:
            rows = [[card["data-id"], card.select_one("h2").get_text(), card.select_one("a[href]")["href"],
                     card.select_one(".price").get_text()] for card in document.select("article")]
        return document, rows

print("backend,case,sample,total_ns")
for sample in range(4):
    gc.collect()
    start = time.perf_counter_ns()
    document, rows = extract()
    elapsed = time.perf_counter_ns() - start
    assert rows == expected, "extraction oracle mismatch"
    print(f"{backend},{case},{sample},{elapsed}")
    del rows, document
    gc.collect()
