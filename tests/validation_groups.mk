# Each original assertion belongs to exactly one leaf suite. No build recipes:
# the caller must prepare the compiler, VM, package tool and native fixtures.
.DEFAULT_GOAL := all

documents := html_handles html_recovered_preparation html_sections \
             html_document_cases html_doctypes html_instructions html_foreign \
             html_templates html_framesets html_fragments html_input \
             html_queries html_identifiers
recovery_programs := html_end_tags html_formatting html_adoption html_markers \
                     html_tables html_foster html_forms html_select html_body \
                     html_generic html_head_recovery html_wrappers \
                     html_select_profile html_foster_profile html_table_profile \
                     html_formatting_profile
recovery := $(addprefix recovery-,$(recovery_programs)) html_noscript
workers := worker_dispatch_cases crawl_worker_http crawl_frontier crawl_batch \
           crawl_acceptance crawl_lifetime
suites := $(documents) $(recovery) $(workers)

.PHONY: all documents recovery workers $(suites)
# Start the long independent application suites before the short HTML selectors.
all: html_handles crawl_worker_http crawl_batch crawl_acceptance workers documents recovery
documents: $(documents)
recovery: $(recovery)
workers: $(workers)

$(filter-out recovery-% html_handles,$(suites)):
	@sh tests/validation_suite.sh "$@"

html_handles:
	@sh tests/validation_suite.sh "$@" sh tests/html_handles.sh facade

$(addprefix recovery-,$(recovery_programs)): recovery-%:
	@sh tests/validation_suite.sh "$@" sh tests/html_end_tags_cases.sh "$*"
