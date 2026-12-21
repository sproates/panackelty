"""Optional external comparison; inputs come from html_extraction_profile.panack.

Run BACKEND COUNT FILE [--wrong]. No network and no generated HTML replacement.
"""
import gc
import sys
import time
from pathlib import Path

backend, count_text, path, *options = sys.argv[1:]
assert backend in ("html.parser", "lxml", "html5lib", "parsel/lxml")
assert options in ([], ["--wrong"])
count = int(count_text)
assert count in (128, 512, 1024)
source = Path(path).read_text(encoding="utf-8").removesuffix("\n")
expected = [[str(i), f"Café & tea {i}", f"/product/{i}", "£12.50"] for i in range(count)]
if options:
    expected.append(["wrong"])

if backend == "parsel/lxml":
    from parsel import Selector

    def extract():
        document = Selector(source)
        return [[card.attrib["data-id"], card.css("h2")[0].xpath("string(.)").get(),
                 card.css("a[href]")[0].attrib["href"],
                 card.css(".price")[0].xpath("string(.)").get()]
                for card in document.css("article")]
else:
    from bs4 import BeautifulSoup

    def extract():
        document = BeautifulSoup(source, backend)
        return [[card["data-id"], card.select_one("h2").get_text(),
                 card.select_one("a[href]")["href"], card.select_one(".price").get_text()]
                for card in document.select("article")]

print("backend,cards,sample,extract_ns")
for sample in range(4):
    # Drop the previous result and collect cyclic trees before each sample.
    # Normal GC remains enabled during extraction.
    gc.collect()
    start = time.perf_counter_ns()
    rows = extract()
    elapsed = time.perf_counter_ns() - start
    assert rows == expected, "extraction oracle mismatch"
    print(f"{backend},{count},{sample},{elapsed}")
    del rows
