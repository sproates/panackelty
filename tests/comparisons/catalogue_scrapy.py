"""Complete external Scrapy application for the controlled catalogue comparison."""
import json
import sys
from urllib.parse import urljoin, urlsplit

import scrapy
from scrapy.crawler import CrawlerProcess
from scrapy.exceptions import CloseSpider, IgnoreRequest

BASE, START = sys.argv[1:]
failures = []


class JsonLines:
    def process_item(self, item):
        print(json.dumps(dict(item), ensure_ascii=False, separators=(",", ":")), flush=True)
        return item


class Catalogue(scrapy.Spider):
    name = "comparative_catalogue"

    async def start(self):
        yield scrapy.Request(BASE + "/" + START, callback=self.parse, errback=self.failed)

    def reject(self, response, reason):
        failures.append(reason)
        print(f"page failed: {response.url}: {reason}", file=sys.stderr, flush=True)
        raise CloseSpider(reason, error=True)

    def checked_utf8(self, response):
        try:
            response.body.decode("utf-8", errors="strict")
        except UnicodeDecodeError:
            self.reject(response, "invalid product UTF-8")

    def parse(self, response):
        self.checked_utf8(response)
        for selector, callback in (("a.product[href]::attr(href)", self.product),
                                   ("a.next[href]::attr(href)", self.parse)):
            for reference in response.css(selector).getall():
                url = urljoin(response.url, reference)
                if urlsplit(url)[:2] == urlsplit(BASE)[:2]:
                    yield response.follow(url, callback=callback, errback=self.failed)

    def product(self, response):
        self.checked_utf8(response)
        # Match the catalogue's inert-template policy rather than accepting a decoy.
        title = [node for node in response.css("h1") if not node.xpath("ancestor::template")]
        price = [node for node in response.css(".price") if not node.xpath("ancestor::template")]
        if not title or not price:
            self.reject(response, "product lacks a name or price")
        yield {"category": "catalogue", "name": title[0].xpath("string(.)").get(),
               "price": price[0].xpath("string(.)").get()}

    def failed(self, failure):
        if urlsplit(failure.request.url).path == "/denied" and failure.check(IgnoreRequest):
            return
        failures.append(str(failure.value))
        print(f"request failed: {failure.request.url}: {failure.value}", file=sys.stderr, flush=True)
        raise CloseSpider("request failure", error=True)


process = CrawlerProcess(settings={
    "LOG_ENABLED": False, "ROBOTSTXT_OBEY": True, "USER_AGENT": "Panackelty",
    "CONCURRENT_REQUESTS": 4, "CONCURRENT_REQUESTS_PER_DOMAIN": 4,
    "DOWNLOAD_DELAY": 0.1, "RANDOMIZE_DOWNLOAD_DELAY": False,
    "DOWNLOAD_TIMEOUT": 3, "DOWNLOAD_MAXSIZE": 65536,
    "RETRY_ENABLED": True, "RETRY_TIMES": 2, "RETRY_HTTP_CODES": [503],
    "REDIRECT_MAX_TIMES": 8, "COOKIES_ENABLED": False,
    "TELNETCONSOLE_ENABLED": False, "ITEM_PIPELINES": {"__main__.JsonLines": 100},
})
crawler = process.create_crawler(Catalogue)
process.crawl(crawler)
process.start()
summary = {"items": crawler.stats.get_value("item_scraped_count", 0),
           "finish": crawler.stats.get_value("finish_reason"),
           "retries": crawler.stats.get_value("retry/count", 0),
           "robots_denied": crawler.stats.get_value("robotstxt/forbidden", 0),
           "spider_exceptions": crawler.stats.get_value("spider_exceptions/count", 0)}
print("summary=" + json.dumps(summary, sort_keys=True), file=sys.stderr, flush=True)
# CrawlerProcess is an embedding API: explicitly expose application failure to callers.
sys.exit(1 if failures or summary["spider_exceptions"] else 0)
