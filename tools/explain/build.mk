dir := build/explain
sources := $(wildcard tools/explain/*.panack src/compiler/*.panack src/bytecode/*.panack src/project_model/*.panack) $(shell find src/stdlib -type f -name '*.panack')
.PHONY: review
review: $(dir)/explorer.bc $(dir)/terminal
# The parent normally builds the VM first. Keep standalone and recursive
# dry runs valid when no generated executable exists yet.
panack-vm:
	$(MAKE) -f Makefile native
$(dir):
	mkdir -p "$@"
$(dir)/explorer.bc: tools/explain/main.panack $(sources) bootstrap/compiler-v10.bc panack-vm tools/explain/build.mk | $(dir)
	@tmp=$$(mktemp "$@.XXXXXX"); trap 'rm -f "$$tmp"' EXIT; \
	  PANACKELTY_BOOTSTRAP_ROOT="$(CURDIR)" ./bin/panack compile "$<" -o "$$tmp" && mv "$$tmp" "$@"
$(dir)/terminal: tools/explain/terminal.c | $(dir)
	@tmp=$$(mktemp "$@.XXXXXX"); trap 'rm -f "$$tmp"' EXIT; \
	  $(CC) -std=c11 -O2 -Wall -Wextra -Werror "$<" -o "$$tmp" && chmod +x "$$tmp" && mv "$$tmp" "$@"
.DELETE_ON_ERROR:
