"""Optional external comparison, not Panackelty's crawler or test runner.

Run through PANACK_COMPARE_PYTHON=... tests/crawl_acceptance.sh.
Beautiful Soup compares extraction with three explicit backends; Scrapy and
Panackelty compare complete crawling. Hand-written CSV is the shared oracle.
"""
import csv
import importlib.metadata
import io
import json
from pathlib import Path
import subprocess
import sys
import time
import urllib.request
from urllib.parse import urljoin, urlsplit

from bs4 import BeautifulSoup
import scrapy
from scrapy.crawler import CrawlerProcess
from scrapy.exceptions import IgnoreRequest

ROOT = Path("tests/fixtures/crawl_acceptance")
BASE, PANACK, BYTECODE = sys.argv[1:]
with (ROOT / "products.csv").open(newline="") as stream:
    reader = csv.reader(stream)
    assert next(reader) == ["category", "name", "price"]
    EXPECTED = sorted(tuple(row) for row in reader)


def control(path):
    with urllib.request.urlopen(BASE + path, timeout=5) as response:
        return response.read().decode()


versions = {name: importlib.metadata.version(name) for name in
            ("beautifulsoup4", "soupsieve", "lxml", "html5lib", "Scrapy", "parsel", "Twisted")}
print("versions=" + json.dumps(versions, sort_keys=True), flush=True)
for backend in ("html.parser", "lxml", "html5lib"):
    rows = []
    for name in ("milk", "tea", "coffee", "biscuits"):
        soup = BeautifulSoup((ROOT / "pages" / (name + ".html")).read_text(), backend)
        rows.append(("catalogue", soup.select_one("h1").get_text(),
                     soup.select_one(".price").get_text()))
    if backend == "html.parser":
        # Keep the independent oracle. This backend nests the second omitted-end
        # p inside .price, so it does not produce the required extraction record.
        differing = [row for row in rows if row not in EXPECTED]
        assert differing == [("catalogue", "Milk & cream", "£2.50Delivery extra\n")], differing
        observed = [(category, name, "£2.50Delivery extra\n" if name == "Milk & cream" else price)
                    for category, name, price in EXPECTED]
        assert sorted(rows) == sorted(observed)
        print("Beautiful Soup/html.parser: 3/4 exact records; observed omitted-p-end recovery mismatch=" + repr(differing), flush=True)
        continue
    assert sorted(rows) == EXPECTED, (backend, rows)
    print(f"Beautiful Soup/{backend}: four exact extraction records passed", flush=True)

control("/reset")
started = time.perf_counter()
completed = subprocess.run([PANACK, "run", BYTECODE, "--csv", BASE + "/shop/list/1"],
                           capture_output=True, text=True, timeout=20, check=True)
reader = csv.reader(io.StringIO(completed.stdout))
assert next(reader) == ["category", "name", "price"]
assert sorted(tuple(row) for row in reader) == EXPECTED
assert completed.stderr.strip() == "products=4 duplicates=3 admitted=7 pending=0 skipped=2"
assert control("/stats") == "retries=2 denied=0 overlap=true"
print(f"Panackelty saved v10: exact crawl records and policy controls passed; wall_seconds={time.perf_counter()-started:.3f}", flush=True)

control("/reset")
items = []
errors = []


class Catalogue(scrapy.Spider):
    name = "acceptance"

    async def start(self):
        yield scrapy.Request(BASE + "/shop/list/1", callback=self.parse, errback=self.failed)

    def permitted(self, url):
        return urlsplit(url)[:2] == urlsplit(BASE)[:2]

    def parse(self, response):
        for reference in response.css("a.product[href]::attr(href)").getall():
            url = urljoin(response.url, reference)
            if self.permitted(url):
                yield response.follow(url, callback=self.product, errback=self.failed)
        for reference in response.css("a.next[href]::attr(href)").getall():
            url = urljoin(response.url, reference)
            if self.permitted(url):
                yield response.follow(url, callback=self.parse, errback=self.failed)

    def product(self, response):
        title = [node for node in response.css("h1") if not node.xpath("ancestor::template")]
        price = [node for node in response.css(".price") if not node.xpath("ancestor::template")]
        if not title or not price:
            errors.append("missing fields")
            return
        items.append(("catalogue", title[0].xpath("string(.)").get(),
                      price[0].xpath("string(.)").get()))

    def failed(self, failure):
        # Only this exact robots-denied request is an expected rejection.
        if urlsplit(failure.request.url).path == "/denied" and failure.check(IgnoreRequest):
            return
        errors.append(str(failure.value))


process = CrawlerProcess(settings={
    "LOG_ENABLED": False, "ROBOTSTXT_OBEY": True, "USER_AGENT": "Panackelty",
    "CONCURRENT_REQUESTS": 4, "CONCURRENT_REQUESTS_PER_DOMAIN": 4,
    "DOWNLOAD_DELAY": 0.1, "RANDOMIZE_DOWNLOAD_DELAY": False,
    "DOWNLOAD_TIMEOUT": 3, "DOWNLOAD_MAXSIZE": 65536,
    "RETRY_ENABLED": True, "RETRY_TIMES": 2, "RETRY_HTTP_CODES": [503],
    "REDIRECT_MAX_TIMES": 8, "COOKIES_ENABLED": False,
    "TELNETCONSOLE_ENABLED": False,
})
crawler = process.create_crawler(Catalogue)
process.crawl(crawler)
started = time.perf_counter()
process.start()
assert not errors, errors
assert sorted(items) == EXPECTED, items
assert control("/stats") == "retries=2 denied=0 overlap=true"
assert crawler.stats.get_value("retry/count") == 1
assert crawler.stats.get_value("robotstxt/forbidden") == 1
assert not crawler.stats.get_value("spider_exceptions/count", 0)
print(f"Scrapy/lxml: exact crawl records and policy controls passed; wall_seconds={time.perf_counter()-started:.3f}")
print("Scope: small controlled fixture; wall times include pacing/retries, not a throughput ranking.")
