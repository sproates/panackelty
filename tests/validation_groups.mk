# Each original assertion belongs to exactly one leaf suite. No build recipes:
# the caller must prepare the compiler, VM, package tool and native fixtures.
.DEFAULT_GOAL := all

documents := html_document_cases html_doctypes html_instructions html_foreign \
             html_templates html_framesets html_fragments html_input \
             html_queries html_handles html_identifiers
recovery := html_end_tags_cases html_noscript
workers := worker_dispatch_cases crawl_worker_http crawl_frontier crawl_batch \
           crawl_acceptance crawl_lifetime
suites := $(documents) $(recovery) $(workers)

.PHONY: all documents recovery workers $(suites)
all: documents recovery workers
documents: $(documents)
recovery: $(recovery)
workers: $(workers)

$(suites):
	@sh tests/validation_suite.sh "$@"
