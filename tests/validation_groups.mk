# Each original assertion belongs to exactly one leaf suite. No build recipes:
# the caller must prepare the compiler, VM, package tool and native fixtures.
.DEFAULT_GOAL := all

handles := html_handle_values html_handle_privacy html_handle_products \
           html_recovered_preparation html_sections

documents := $(handles) html_document_cases html_doctypes html_instructions html_foreign \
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
foundations := html_references html_text html_script html_open html_tree \
               html_topology html_attributes html_page_structure
suites := $(documents) $(recovery) $(workers) $(foundations)

.PHONY: all html foundations handles documents recovery workers $(suites)
all: workers documents recovery foundations
html: documents recovery foundations
foundations: $(foundations)
handles: $(handles)
documents: $(documents)
recovery: $(recovery)
workers: $(workers)

$(filter-out recovery-%,$(suites)):
	@sh tests/validation_suite.sh "$@"

$(addprefix recovery-,$(recovery_programs)): recovery-%:
	@sh tests/validation_suite.sh "$@" sh tests/html_end_tags_cases.sh "$*"
