"""Optional external extraction comparison on preserved real-site responses.

No network requests. Uses the same hand-checked TSV oracle as Panackelty.
"""
import csv
import importlib.metadata
import json
from pathlib import Path
from urllib.parse import urljoin

from bs4 import BeautifulSoup
from parsel import Selector

root = Path("tests/fixtures/html_real_sites")
cases = [
    ("python-appetite", "https://docs.python.org/3/tutorial/appetite.html", "h1", 'link[rel="next"]'),
    ("python-interpreter", "https://docs.python.org/3/tutorial/interpreter.html", "h1", 'link[rel="next"]'),
    ("w3c-uri", "https://www.w3.org/Provider/Style/URI.html", "h1", 'a[href="Structure.html"]'),
    ("rfc2606", "https://www.rfc-editor.org/rfc/rfc2606.html", ".h1", 'a[href="./rfc1034"]'),
]
with (root / "expected.tsv").open(newline="") as stream:
    expected = list(csv.reader(stream, delimiter="\t"))
print("versions=" + json.dumps({name: importlib.metadata.version(name) for name in
      ("beautifulsoup4", "soupsieve", "lxml", "html5lib", "parsel")}, sort_keys=True))
for backend in ("html.parser", "lxml", "html5lib", "parsel/lxml"):
    rows = []
    for name, url, heading_selector, link_selector in cases:
        source = (root / "pages" / (name + ".html")).read_text(encoding="utf-8")
        if backend == "parsel/lxml":
            document = Selector(source)
            title = document.css("title")
            title_text = title[0].xpath("string(.)").get() if title else "<absent>"
            heading = document.css(heading_selector)[0].xpath("string(.)").get()
            reference = document.css(link_selector)[0].attrib["href"]
        else:
            document = BeautifulSoup(source, backend)
            title = document.select_one("title")
            title_text = title.get_text() if title else "<absent>"
            heading = document.select_one(heading_selector).get_text()
            reference = document.select_one(link_selector)["href"]
        rows.append([name, title_text, heading, reference, urljoin(url, reference)])
    assert rows == expected, (backend, rows)
    print(f"{backend}: 4/4 exact real-site extraction records passed")
print("Scope: selected fields and URL resolution; not full-tree equivalence or live Scrapy crawling.")
