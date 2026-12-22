# One focused HTML cycle. Independent groups run concurrently with -j4;
# nested suites belong to their existing parent launcher and run only once.
# Usage: make -f tests/html_check.mk -j4 OUTPUT=build/html-check-NEW
.DEFAULT_GOAL := check
.PHONY: check prepare orchestration coverage documents recovery core

OUTPUT ?= build/html-focused-check

check: orchestration coverage documents recovery core

prepare:
	@test ! -e "$(OUTPUT)" && test ! -L "$(OUTPUT)" || { echo 'OUTPUT must be a new directory' >&2; exit 2; }
	@mkdir -p "$(OUTPUT)"

coverage: | prepare
	sh tests/html_source_coverage.sh "$(OUTPUT)/coverage"

orchestration: | prepare
	sh tests/html_check_runner.sh

documents: | prepare
	RUNTIME_VALIDATION_JOBS=1 sh tests/html_document.sh

recovery: | prepare
	RUNTIME_VALIDATION_JOBS=1 sh tests/html_end_tags.sh

core: | prepare
	@set -e; for suite in tokenizer references text script open attributes page_structure topology tree; do \
		sh "tests/html_$$suite.sh"; \
	done
