.PHONY: all browser-runtime-bundle check check-phases check-compiler check-compiler-impl check-bytecode check-bytecode-impl check-vm check-vm-impl test unit unit-impl functional functional-impl native native-check bootstrap bootstrap-check bootstrap-check-impl regenerate-seed install package package-archive package-checksum release-smoke quick-start clean identity-root-audit compiler-integration-probe

CFLAGS ?= -O2
HTTP_CURL_CONFIG ?= curl-config
HTTP_CURL_CFLAGS := $(shell $(HTTP_CURL_CONFIG) --cflags 2>/dev/null)
HTTP_CURL_LIBS := $(shell $(HTTP_CURL_CONFIG) --libs 2>/dev/null)
# Override OPENSSL_PREFIX for a non-system installation. Homebrew locations
# are detected without making Homebrew or pkg-config a build dependency.
OPENSSL_PREFIX ?= $(firstword $(wildcard /opt/homebrew/opt/openssl@3 /usr/local/opt/openssl@3))
ifneq ($(OPENSSL_PREFIX),)
CPPFLAGS += -I$(OPENSSL_PREFIX)/include
CRYPTO_LIBS ?= $(OPENSSL_PREFIX)/lib/libcrypto.a
else
CRYPTO_LIBS ?= -lcrypto
endif
CPPFLAGS += $(HTTP_CURL_CFLAGS) -pthread
LDLIBS += $(HTTP_CURL_LIBS) -pthread -lz $(CRYPTO_LIBS)
export PANACKELTY_STDLIB_PATH := $(abspath src/stdlib)

CHECK_BUDGET_SECONDS ?= 120
INCREMENTAL_BUDGET_SECONDS ?= 15
FUNCTIONAL_BUDGET_SECONDS ?= 75
BOOTSTRAP_BUDGET_SECONDS ?= 60
TIMED := sh tests/run_timed.sh
PROFILE := sh tests/profile_command.sh
PROBE := sh tests/run_probe.sh
PROBES := sh tests/run_probes.sh
export VALIDATION_JOBS ?= 4

.NOTPARALLEL: check-phases ci-compiler ci-runtime-phases ci-bootstrap

BUILD_DIR ?= build
PREFIX ?= /usr/local
DESTDIR ?=
VERSION := $(strip $(shell sed -n '1p' VERSION))
HOST_SYSTEM := $(shell uname -s)
HOST_ARCH ?= $(shell uname -m)
ifeq ($(HOST_SYSTEM),Darwin)
HOST_OS ?= macos
TAR_OWNER_FLAGS := --uid 0 --gid 0 --uname root --gname root
else ifeq ($(HOST_SYSTEM),Linux)
HOST_OS ?= linux
TAR_OWNER_FLAGS := --owner=root --group=root
else
HOST_OS ?= $(HOST_SYSTEM)
TAR_OWNER_FLAGS :=
endif
PACKAGE_NAME ?= panackelty-$(VERSION)-$(HOST_OS)-$(HOST_ARCH)
PACKAGE_ROOT_NAME ?= panackelty
PACKAGE_STAGE := $(abspath $(BUILD_DIR))/package
PACKAGE_ROOT := $(PACKAGE_STAGE)/$(PACKAGE_ROOT_NAME)
PACKAGE_ARCHIVE := $(abspath $(BUILD_DIR))/$(PACKAGE_NAME).tar.gz
PACKAGE_CHECKSUM := $(PACKAGE_ARCHIVE).sha256
BOOTSTRAP_DIR := $(BUILD_DIR)/bootstrap
SEED_COMPILER ?= bootstrap/compiler-v10.bc
SEED_DIGEST ?= $(SEED_COMPILER).sha256
COMPILER_SOURCE := src/compiler/main.panack
STDLIB_CONFORMANCE := tests/functional/cases/stdlib/main.panack
STAGE1_COMPILER := $(BOOTSTRAP_DIR)/stage1/compiler.bc
STAGE2_COMPILER := $(BOOTSTRAP_DIR)/stage2/compiler.bc
STAGE3_COMPILER := $(BOOTSTRAP_DIR)/stage3/compiler.bc
STAGE1_STDLIB := $(BOOTSTRAP_DIR)/stage1/stdlib-conformance.bc
STAGE2_STDLIB := $(BOOTSTRAP_DIR)/stage2/stdlib-conformance.bc
STAGE3_STDLIB := $(BOOTSTRAP_DIR)/stage3/stdlib-conformance.bc
COMPILER_SHARED_SOURCE := tests/runner/compiler_shared_unit.panack
COMPILER_PROCESS_SHARED_SOURCE := tests/runner/compiler_process_shared_unit.panack
COMPILER_INTEGRATION_SOURCE := tests/runner/compiler_integration_unit.panack
COMPILER_INTEGRATION_GROUPS := \
	$(COMPILER_INTEGRATION_SOURCE)::frontend \
	$(COMPILER_INTEGRATION_SOURCE)::namespaces \
	$(COMPILER_INTEGRATION_SOURCE)::driver \
	$(COMPILER_INTEGRATION_SOURCE)::snapshot
export PANACK_PROBE_CACHE := $(abspath $(BUILD_DIR))/probes
export PANACK_PROBE_SEED := $(abspath $(SEED_COMPILER))

all: native package-tool application-runner

.PHONY: compiler compiler-fresh
CANDIDATE_COMPILER := $(BUILD_DIR)/compiler/candidate.bc
# Routine development build; bootstrap proof targets deliberately do not use it.
compiler: native
	@mkdir -p "$(dir $(CANDIDATE_COMPILER))"
	@PANACKELTY_EXPERIMENTAL_TYPED=1 $(PROBE) --incremental --compile $(COMPILER_SOURCE) "$(CANDIDATE_COMPILER)"
	@./panack-vm check "$(CANDIDATE_COMPILER)"

compiler-fresh: native
	@mkdir -p "$(dir $(CANDIDATE_COMPILER))"
	PANACKELTY_EXPERIMENTAL_TYPED=1 PANACKELTY_BOOTSTRAP_ROOT="$(abspath .)" ./panack-vm run "$(SEED_COMPILER)" compile $(COMPILER_SOURCE) -o "$(CANDIDATE_COMPILER)"
	@./panack-vm check "$(CANDIDATE_COMPILER)"

browser-runtime-bundle:
	@sh scripts/browser_runtime_bundle.sh

check:
	@$(TIMED) check $(CHECK_BUDGET_SECONDS) sh tests/check.sh $(MAKE) --no-print-directory check-phases

check-phases:
	@sh tests/fixture_inventory.sh
	@$(MAKE) --no-print-directory policy
	@$(MAKE) --no-print-directory native-registry-check native-contract-proof
	@$(MAKE) --no-print-directory native package-tool native-module-build native-fault-build
	@VALIDATION_JOBS="$(VALIDATION_JOBS)" sh tests/run_check_phases.sh "$(MAKE)"
	@$(MAKE) --no-print-directory functional
	@$(MAKE) --no-print-directory quick-start

test: check

check-compiler: native package-tool
	@$(TIMED) check-compiler $(INCREMENTAL_BUDGET_SECONDS) $(MAKE) --no-print-directory check-compiler-impl

check-compiler-impl: $(STAGE2_COMPILER) compiler-integration-probe compiler-shared-probe
	@$(PROFILE) harness/compiler sh tests/harness.sh compiler
	@$(PROFILE) seed-refresh/failure-contracts sh tests/seed_refresh.sh
	@$(MAKE) --no-print-directory native-oracle-artifacts
	@PANACK_PROBE_SEED="$(abspath $(STAGE2_COMPILER))" PANACK_TEST_COMPILER="$(abspath $(STAGE2_COMPILER))" PANACKELTY_STDLIB_PATH="$(abspath src/stdlib)" $(PROBES) $(COMPILER_INTEGRATION_GROUPS) \
		tests/runner/compiler_contracts_unit.panack \
		$(COMPILER_SHARED_SOURCE)::compiler_checker_unit \
		tests/runner/intrinsic_contracts_unit.panack \
		tests/runner/native_contracts_unit.panack \
		tests/runner/compiler_purity_unit.panack \
		tests/runner/compiler_resolver_unit.panack \
		tests/runner/compiler_parser_unit.panack \
		$(COMPILER_PROCESS_SHARED_SOURCE)::compiler_module_bindings_unit \
		$(COMPILER_PROCESS_SHARED_SOURCE)::compiler_loader_confinement_unit \
		$(COMPILER_PROCESS_SHARED_SOURCE)::compiler_package_source_limits_unit \
		tests/runner/compiler_source_spans_unit.panack \
		$(COMPILER_SHARED_SOURCE)::compiler_instruction_sources_unit \
		$(COMPILER_SHARED_SOURCE)::compiler_source_maps_unit \
		$(COMPILER_SHARED_SOURCE)::compiler_source_inventory_unit \
		tests/runner/compiler_source_inventory_cli.panack \
		tests/runner/compiler_coverage_cli.panack \
		tests/runner/compiler_coverage_session_cli.panack \
		tests/runner/compiler_coverage_session_records_cli.panack \
		tests/runner/compiler_coverage_session_integrity_cli.panack \
		tests/runner/compiler_coverage_session_process_cli.panack \
		$(COMPILER_SHARED_SOURCE)::compiler_coverage_unit \
		tests/runner/compiler_explanations_unit.panack \
		tests/runner/diagnostic_style.panack \
		tests/runner/compiler_source_maps_cli.panack \
		tests/runner/compiler_lexer_unit.panack \
		tests/runner/package_manifest_unit.panack \
		tests/runner/http_release_unit.panack \
		tests/runner/toolchain_versions_unit.panack
	@PANACK_TEST_COMPILER="$(abspath $(STAGE2_COMPILER))" PANACKELTY_STDLIB_PATH="$(abspath src/stdlib)" $(PROFILE) functional/cli-explanations $(PROBE) tests/runner/main.panack --case cli_explanations
	@PANACK_TEST_COMPILER="$(abspath $(STAGE2_COMPILER))" PANACKELTY_STDLIB_PATH="$(abspath src/stdlib)" $(PROFILE) functional/cli-explanations-proofs $(PROBE) tests/runner/main.panack --case cli_explanations_proofs
	@$(PROFILE) functional/case/cli_commands $(PROBE) tests/runner/main.panack --case cli_commands
	@$(PROFILE) functional/failures $(PROBE) tests/runner/main.panack --failures-only

.PHONY: compiler-shared-probe
compiler-shared-probe: native $(STAGE2_COMPILER)
	@PANACK_PROBE_SEED="$(abspath $(STAGE2_COMPILER))" $(PROFILE) probe-prepare/compiler-shared $(PROBE) --compile $(COMPILER_SHARED_SOURCE) "$(BUILD_DIR)/compiler-shared-unit.bc"
	@PANACK_PROBE_SEED="$(abspath $(STAGE2_COMPILER))" $(PROFILE) probe-prepare/compiler-process-shared $(PROBE) --compile $(COMPILER_PROCESS_SHARED_SOURCE) "$(BUILD_DIR)/compiler-process-shared-unit.bc"

compiler-integration-probe: native $(STAGE2_COMPILER)
	@PANACK_PROBE_SEED="$(abspath $(STAGE2_COMPILER))" PANACK_TEST_COMPILER="$(abspath $(STAGE2_COMPILER))" PANACKELTY_STDLIB_PATH="$(abspath src/stdlib)" $(PROFILE) probe-prepare/compiler-integration_unit $(PROBE) --compile $(COMPILER_INTEGRATION_SOURCE) "$(BUILD_DIR)/compiler-integration-unit.bc"

check-bytecode: native native-module-build package-tool
	@$(TIMED) check-bytecode $(INCREMENTAL_BUDGET_SECONDS) $(MAKE) --no-print-directory check-bytecode-impl

check-bytecode-impl:
	@"$(PANACK_NATIVE_MODULE_TEST)"
	@$(PROFILE) probe/bytecode_unit $(PROBE) tests/runner/bytecode_unit.panack
	@$(PROFILE) probe/bytecode_native_unit $(PROBE) tests/runner/bytecode_native_unit.panack
	@$(PROFILE) functional/case/cli_check_disasm $(PROBE) tests/runner/main.panack --case cli_check_disasm
	@$(PROFILE) functional/case/cli_commands $(PROBE) tests/runner/main.panack --case cli_commands
	@$(MAKE) --no-print-directory typed-execution-check

check-vm: native native-module-build native-fault-build package-tool
	@$(TIMED) check-vm $(INCREMENTAL_BUDGET_SECONDS) $(MAKE) --no-print-directory check-vm-impl

check-vm-impl:
	@$(PROFILE) native-contracts $(MAKE) --no-print-directory native-vm-contracts native-oracle-contracts
	@$(PROFILE) probe/host_runtime_unit $(PROBE) tests/runner/host_runtime_unit.panack
	@$(PROFILE) functional/case/cli_commands $(PROBE) tests/runner/main.panack --case cli_commands
	@$(PROFILE) functional/case/cli_environment_files $(PROBE) tests/runner/main.panack --case cli_environment_files

unit: native package-tool-check native-module-build native-fault-build
	@$(TIMED) unit $(INCREMENTAL_BUDGET_SECONDS) $(MAKE) --no-print-directory unit-impl

unit-impl:
	@$(MAKE) --no-print-directory $(STAGE2_COMPILER)
	@sh tests/run_suites.sh $(MAKE) unit-harness unit-compiler
	@$(MAKE) --no-print-directory unit-runtime

.PHONY: unit-harness unit-runtime unit-compiler
unit-harness: native $(STAGE2_COMPILER) package-tool
	@PANACK_TEST_COMPILER="$(abspath $(STAGE2_COMPILER))" $(PROFILE) harness sh tests/harness.sh
	@$(PROFILE) probe/report_capture_unit $(PROBE) tests/runner/report_capture_unit.panack
	@$(PROFILE) seed-refresh/failure-contracts sh tests/seed_refresh.sh

unit-runtime: native native-module-build native-fault-build $(STAGE2_COMPILER) package-tool
	@sh tests/run_suites.sh $(MAKE) unit-runtime-native unit-runtime-probes

.PHONY: unit-runtime-native unit-runtime-probes
unit-runtime-native: disassembly-check $(BUILD_DIR)/experiments/runtime-provenance-vm compiler-watchdog-build typed-execution-check snapshot-check worker-nested-check $(BUILD_DIR)/experiments/process-launch
	@sh tests/experiments/process_launch/check.sh "$(abspath $(BUILD_DIR)/experiments/process-launch)"
	@$(BUILD_DIR)/experiments/runtime-provenance-vm --self-test
	@$(PROFILE) compiler-watchdog sh tests/compiler_watchdog/check.sh
	@$(PROFILE) native-contracts $(MAKE) --no-print-directory native-vm-contracts native-oracle-contracts

unit-runtime-probes:
	@$(PROBES) tests/runner/stdlib_unit.panack \
		tests/runner/json_unit.panack \
		tests/runner/html_tokenizer_unit.panack \
		tests/runner/html_document_unit.panack \
		tests/runner/stdlib_error_contracts_unit.panack \
		tests/runner/stdlib_compatibility_unit.panack \
		tests/runner/host_runtime_unit.panack \
		tests/runner/bytecode_unit.panack \
		tests/runner/bytecode_native_unit.panack
	@PANACK_PROBE_SEED="$(abspath $(STAGE2_COMPILER))" $(PROFILE) probe/package_filesystem_unit $(PROBE) tests/runner/package_filesystem_unit.panack

unit-compiler: native $(STAGE2_COMPILER) compiler-integration-probe compiler-shared-probe
	@$(MAKE) --no-print-directory native-oracle-artifacts
	@PANACK_PROBE_SEED="$(abspath $(STAGE2_COMPILER))" PANACK_TEST_COMPILER="$(abspath $(STAGE2_COMPILER))" PANACKELTY_STDLIB_PATH="$(abspath src/stdlib)" $(PROBES) $(COMPILER_INTEGRATION_GROUPS) \
		tests/runner/compiler_contracts_unit.panack \
		$(COMPILER_SHARED_SOURCE)::compiler_checker_unit \
		tests/runner/intrinsic_contracts_unit.panack \
		tests/runner/native_contracts_unit.panack \
		tests/runner/compiler_purity_unit.panack \
		tests/runner/compiler_resolver_unit.panack \
		tests/runner/compiler_parser_unit.panack \
		$(COMPILER_PROCESS_SHARED_SOURCE)::compiler_module_bindings_unit \
		$(COMPILER_PROCESS_SHARED_SOURCE)::compiler_package_source_limits_unit \
		tests/runner/compiler_source_spans_unit.panack \
		$(COMPILER_SHARED_SOURCE)::compiler_instruction_sources_unit \
		$(COMPILER_SHARED_SOURCE)::compiler_source_maps_unit \
		$(COMPILER_SHARED_SOURCE)::compiler_source_inventory_unit \
		tests/runner/compiler_source_inventory_cli.panack \
		tests/runner/compiler_coverage_cli.panack \
		tests/runner/compiler_coverage_session_cli.panack \
		$(COMPILER_SHARED_SOURCE)::compiler_coverage_unit \
		tests/runner/compiler_explanations_unit.panack \
		tests/runner/diagnostic_style.panack \
		tests/runner/compiler_source_maps_cli.panack \
		tests/runner/compiler_lexer_unit.panack \
		tests/runner/package_manifest_unit.panack \
		tests/runner/http_release_unit.panack \
		tests/runner/toolchain_versions_unit.panack

functional: native package-tool
	@$(TIMED) functional $(FUNCTIONAL_BUDGET_SECONDS) $(MAKE) --no-print-directory functional-impl

.PHONY: functional-groups
RUNTIME_VALIDATION_GROUP ?= all
functional-groups: native-module-build package-tool $(BUILD_DIR)/vm/http_client $(BUILD_DIR)/vm/test_html_handles
	@$(PROFILE) functional/validation-cache sh tests/validation_cache_test.sh
	@$(PROFILE) functional/parallel-groups sh tests/run_validation_groups.sh $(RUNTIME_VALIDATION_GROUP)

$(BUILD_DIR)/vm/tcp_server: tests/tcp_server.c
	@mkdir -p "$(@D)"
	$(CC) $(CPPFLAGS) $(CFLAGS) $(VM_WARNINGS) $< -o $@

$(BUILD_DIR)/vm/tcp_client: tests/tcp_client.c
	@mkdir -p "$(@D)"
	$(CC) $(CPPFLAGS) $(CFLAGS) $(VM_WARNINGS) $< -o $@ $(LDFLAGS) $(LDLIBS)

$(BUILD_DIR)/vm/http_client: tests/http_client.c
	@mkdir -p "$(@D)"
	$(CC) $(CPPFLAGS) $(CFLAGS) $(VM_WARNINGS) $< -o $@ $(LDFLAGS) $(LDLIBS)

$(BUILD_DIR)/vm/static_http_client: tests/static_http_client.c
	@mkdir -p "$(@D)"
	$(CC) $(CPPFLAGS) $(CFLAGS) $(VM_WARNINGS) $< -o $@ $(LDFLAGS) $(LDLIBS)

$(BUILD_DIR)/vm/http_fixture: tests/http_fixture.c
	@mkdir -p "$(@D)"
	$(CC) $(CFLAGS) $(VM_WARNINGS) $< -o $@

functional-impl: native-module-build package-tool $(BUILD_DIR)/vm/static_http_client $(STAGE2_COMPILER) $(BUILD_DIR)/vm/tcp_server $(BUILD_DIR)/vm/tcp_client $(BUILD_DIR)/vm/http_client $(BUILD_DIR)/vm/http_fixture
	@$(PROFILE) functional/json sh tests/json.sh
	@$(PROFILE) functional/html-tokenizer sh tests/html_tokenizer.sh
	+@$(MAKE) --no-print-directory functional-groups
	@$(PROFILE) functional/package-dependencies sh tests/package_dependencies.sh
	@$(PROFILE) functional/application-install sh tests/application_install.sh
	@$(PROFILE) functional/application-https sh tests/application_https.sh
	@$(PROFILE) functional/application-lifecycle sh tests/application_lifecycle.sh
	@$(PROFILE) functional/application-recovery sh tests/application_recovery.sh
	@$(PROFILE) functional/manager-generation sh tests/manager_generation.sh
	@$(PROFILE) functional/toolchains sh tests/toolchains.sh
	@$(PROFILE) functional/package-https sh tests/package_https.sh
	@$(PROFILE) functional/package-git sh tests/package_git.sh
	@$(MAKE) --no-print-directory identity-root-audit
	@$(PROFILE) functional/owned-dispatch-removal sh tests/owned_dispatch_removal.sh
	@$(PROFILE) functional/owned-dot-dispatch sh tests/owned_dot_dispatch.sh
	@PANACK_TCP_CLIENT="$(abspath $(BUILD_DIR)/vm/tcp_client)" $(PROFILE) functional/tcp-serve sh tests/tcp_serve.sh
	@PANACK_TCP_CLIENT="$(abspath $(BUILD_DIR)/vm/tcp_client)" PANACK_TCP_SERVER="$(abspath $(BUILD_DIR)/vm/tcp_server)" $(PROFILE) functional/tcp-canonical sh tests/tcp_canonical.sh
	@PANACK_TCP_CANONICAL_ERRORS=1 PANACK_TCP_SERVER="$(abspath $(BUILD_DIR)/vm/tcp_server)" $(PROFILE) functional/tcp-domain-errors sh tests/tcp.sh
	@PANACK_HTTP_CLIENT="$(abspath $(BUILD_DIR)/vm/http_client)" $(PROFILE) functional/http-package sh tests/http_package.sh
	@PANACK_HTTP_CLIENT="$(abspath $(BUILD_DIR)/vm/http_client)" $(PROFILE) functional/http-closures sh tests/http_closures.sh
	@$(PROFILE) functional/state-cells sh tests/state_cells.sh
	@$(PROFILE) functional/control-flow sh tests/control_flow.sh
	@$(PROFILE) functional/ergonomic-values sh tests/ergonomic_values.sh
	@$(PROFILE) functional/named-arguments sh tests/named_arguments.sh
	@$(PROFILE) functional/map-context sh tests/map_context.sh
	@$(PROFILE) functional/named-callback-inference sh tests/named_callback_inference.sh
	@$(PROFILE) functional/primary-cause-diagnostics sh tests/primary_cause_diagnostics.sh
	@$(PROFILE) functional/http-state-examples node tests/http_state_examples.cjs
	@$(PROFILE) functional/ergonomic-examples node tests/ergonomic_examples.cjs
	@$(PROFILE) functional/worker-endpoints sh tests/worker_endpoints.sh
	@$(PROFILE) functional/async-stdlib sh tests/async_stdlib.sh
	@$(PROFILE) functional/console sh tests/console.sh
	@$(PROFILE) functional/stdlib-support sh tests/stdlib_support.sh
	@$(PROFILE) functional/process-async sh tests/process_async.sh
	@PANACK_HTTP_CLIENT="$(abspath $(BUILD_DIR)/vm/http_client)" $(PROFILE) functional/http-process sh tests/http_process.sh
	@PANACK_HTTP_CLIENT="$(abspath $(BUILD_DIR)/vm/http_client)" $(PROFILE) functional/http-stream-async sh tests/http_stream_async.sh
	@$(PROFILE) functional/cpu-resources sh tests/cpu_resources.sh
	@$(PROFILE) functional/http-stream-errors sh tests/http_stream_errors.sh
	@$(PROFILE) functional/resource-errors sh tests/resource_errors.sh
	@$(PROFILE) functional/encoding-values sh tests/encoding_values.sh
	@$(PROFILE) functional/console-input sh tests/console_input.sh
	@$(PROFILE) functional/domain-errors sh tests/domain_errors.sh
	@$(PROFILE) functional/filesystem-errors sh tests/filesystem_errors.sh
	@$(PROFILE) functional/stdlib-nominal-identity sh tests/stdlib_nominal_identity.sh
	@$(PROFILE) functional/async-filesystem-general sh tests/async_filesystem_general.sh
	@PANACK_HTTP_CLIENT="$(abspath $(BUILD_DIR)/vm/http_client)" $(PROFILE) functional/http-uptime sh tests/http_uptime.sh
	@PANACK_HTTP_CLIENT="$(abspath $(BUILD_DIR)/vm/http_client)" $(PROFILE) functional/async-filesystem sh tests/async_filesystem.sh
	@PANACK_HTTP_CLIENT="$(abspath $(BUILD_DIR)/vm/http_client)" $(PROFILE) functional/continuous-service sh tests/continuous_service.sh
	@PANACK_STATIC_HTTP_CLIENT="$(abspath $(BUILD_DIR)/vm/static_http_client)" PANACK_HTTP_CLIENT="$(abspath $(BUILD_DIR)/vm/http_client)" $(PROFILE) functional/static-http sh tests/static_http.sh
	@PANACK_BIN="$(abspath bin/panack)" PANACK_HTTP_FIXTURE="$(abspath $(BUILD_DIR)/vm/http_fixture)" $(PROFILE) functional/http-client sh tests/http_client_package.sh
	@PANACK_BIN="$(abspath bin/panack)" PANACK_HTTP_FIXTURE="$(abspath $(BUILD_DIR)/vm/http_fixture)" $(PROFILE) functional/http-client-diagnostics sh tests/http_client_diagnostics.sh
	@$(PROFILE) functional/http-disassembly sh tests/http_disassembly.sh
	@PANACK_HTTP_FIXTURE="$(abspath $(BUILD_DIR)/vm/http_fixture)" $(PROFILE) functional/async-stdlib-examples sh tests/async_stdlib_examples.sh
	@PANACK_TCP_SERVER="$(abspath $(BUILD_DIR)/vm/tcp_server)" $(PROFILE) functional/tcp sh tests/tcp.sh
	@PANACK_TEST_COMPILER="$(abspath $(STAGE2_COMPILER))" PANACK_TEST_NAMESPACE_EMISSION=1 $(PROFILE) functional/compiler-driver $(PROBE) tests/runner/compiler_driver.panack
	@mkdir -p "$(BUILD_DIR)"
	@report=$$(mktemp); artifact="$(abspath $(BUILD_DIR))/runner-smoke.bc"; \
		trap 'rm -f "$$report" "$$artifact"' 0; \
		if [ -n "$${PANACK_CHECK_RUNNER_REPORT:-}" ]; then \
			cp "$$PANACK_CHECK_RUNNER_REPORT" "$$report"; \
		else \
			PANACK_TEST_COMPILER="$(abspath $(STAGE2_COMPILER))" \
				$(PROFILE) functional/runner $(PROBE) tests/runner/main.panack > "$$report"; \
		fi && \
		cat "$$report" && \
		env -u PANACKELTY_BOOTSTRAP_ROOT \
			PANACK_TEST_COMPILER="$(abspath $(STAGE2_COMPILER))" \
			PANACK_TEST_RUNNER_REPORT="$$report" \
			./bin/panack run tests/functional/cases/runner_smoke/main.panack && \
		env -u PANACKELTY_BOOTSTRAP_ROOT ./bin/panack compile tests/functional/cases/runner_smoke/main.panack -o "$$artifact" && \
		env -u PANACKELTY_BOOTSTRAP_ROOT \
			PANACK_TEST_COMPILER="$(abspath $(STAGE2_COMPILER))" \
			PANACK_TEST_RUNNER_REPORT="$$report" ./bin/panack run "$$artifact"

native: panack-vm

identity-root-audit:
	@bash tests/identity_root_audit.sh

# Compile each VM component separately. Dependency files track header edits.
VM_SOURCES := $(sort $(wildcard src/vm/*.c))
VM_OBJECTS := $(patsubst src/vm/%.c,$(BUILD_DIR)/vm/%.o,$(VM_SOURCES))
# Keep schema implementation growth after the other VM components at link time.
VM_LINK_OBJECTS := $(filter-out $(BUILD_DIR)/vm/schema.o,$(VM_OBJECTS)) $(BUILD_DIR)/vm/schema.o
VM_LIBRARY_OBJECTS := $(filter-out $(BUILD_DIR)/vm/main.o,$(VM_OBJECTS))
export PANACK_NATIVE_MODULE_TEST := $(abspath $(BUILD_DIR)/vm/test_modules)
VM_WARNINGS := -std=c11 -Wall -Wextra -Werror -pedantic

panack-vm: $(VM_OBJECTS) Makefile
	$(PROFILE) "native-build/$@" $(CC) $(CFLAGS) $(LDFLAGS) $(VM_LINK_OBJECTS) -o $@ $(LDLIBS)

$(BUILD_DIR)/vm/%.o: src/vm/%.c
	@mkdir -p "$(@D)"
	$(PROFILE) "native-build/$@" $(CC) $(CPPFLAGS) $(CFLAGS) $(VM_WARNINGS) -MMD -MP -c $< -o $@

# Test-only compiler observation; neither helper is installed or packaged.
export PANACK_COMPILER_WATCHDOG_BINARY := $(abspath $(BUILD_DIR))/vm/compiler-watchdog
export PANACK_COMPILER_WATCHDOG_VM := $(abspath $(BUILD_DIR))/vm/compiler-observer-vm
export PANACK_COMPILER_WATCHDOG_DIR := $(abspath $(BUILD_DIR))/validation/compiler-watchdog
.PHONY: compiler-watchdog-build compiler-watchdog-check disassembly-check
compiler-watchdog-build: $(BUILD_DIR)/vm/compiler-watchdog $(BUILD_DIR)/vm/compiler-observer-vm

$(BUILD_DIR)/vm/compiler-watchdog: tests/compiler_watchdog/main.c tests/compiler_watchdog/budget.h tests/compiler_watchdog/phases.h src/vm/platform.h
	@mkdir -p "$(@D)"
	$(CC) $(CPPFLAGS) $(CFLAGS) $(VM_WARNINGS) -Isrc/vm $(LDFLAGS) $< -o $@

$(BUILD_DIR)/vm/compiler-observer.o: src/vm/execute.c tests/compiler_watchdog/observer.h tests/compiler_watchdog/phases.h
	@mkdir -p "$(@D)"
	$(CC) $(CPPFLAGS) $(CFLAGS) $(VM_WARNINGS) -DPANACK_VM_TEST_OBSERVER='"../../tests/compiler_watchdog/observer.h"' -MMD -MP -c $< -o $@

$(BUILD_DIR)/vm/compiler-observer-vm: $(BUILD_DIR)/vm/compiler-observer.o $(filter-out $(BUILD_DIR)/vm/execute.o,$(VM_OBJECTS))
	$(CC) $(CFLAGS) $(LDFLAGS) $^ -o $@ $(LDLIBS)

compiler-watchdog-check: compiler-watchdog-build
	@sh tests/compiler_watchdog/check.sh

-include $(BUILD_DIR)/vm/compiler-observer.d

$(BUILD_DIR)/vm/tcp-server-observer.o: src/vm/tcp_server.c tests/unit/vm/tcp_server_observer.h
	@mkdir -p "$(@D)"
	$(CC) $(CPPFLAGS) $(CFLAGS) $(VM_WARNINGS) -DPANACK_TCP_TEST_OBSERVER='"../../tests/unit/vm/tcp_server_observer.h"' -MMD -MP -c $< -o $@

VM_MODULE_OBJECTS := $(filter-out $(BUILD_DIR)/vm/tcp_server.o,$(VM_LIBRARY_OBJECTS)) $(BUILD_DIR)/vm/tcp-server-observer.o
-include $(BUILD_DIR)/vm/tcp-server-observer.d

$(BUILD_DIR)/vm/test_modules: tests/unit/vm/native_modules.c tests/unit/vm/scoped_worker_fixture.h tests/unit/vm/worker_application_file.h tests/unit/vm/schema.c tests/unit/vm/schema_variants.c tests/unit/vm/decimal_format.c tests/unit/vm/checked_numeric.c tests/unit/vm/value_depth.c tests/unit/vm/resumable.c tests/unit/vm/coverage.c tests/unit/vm/coverage_session.c tests/unit/vm/tasks.c tests/unit/vm/worker_scope.c tests/unit/vm/worker_execution.c tests/unit/vm/worker_service.c tests/unit/vm/worker_callable.c tests/unit/vm/worker_source.c tests/unit/vm/worker_application.c tests/unit/vm/async.c tests/unit/vm/tcp.c tests/unit/vm/http.c tests/unit/vm/http_state.c tests/unit/vm/root_read.c tests/unit/vm/console_read.c tests/unit/vm/console_write.c tests/unit/vm/process_async.c tests/unit/vm/tcp_server.c tests/unit/vm/state.c $(VM_MODULE_OBJECTS) tests/unit/vm/typed_worker_fixture.h tests/unit/vm/schema_bytes.h tests/unit/vm/schema_variant_bytes.h
	$(PROFILE) "native-build/$@" $(CC) $(CPPFLAGS) $(CFLAGS) $(VM_WARNINGS) -Isrc/vm $(LDFLAGS) $< tests/unit/vm/schema.c tests/unit/vm/schema_variants.c tests/unit/vm/decimal_format.c tests/unit/vm/checked_numeric.c tests/unit/vm/value_depth.c tests/unit/vm/resumable.c tests/unit/vm/coverage.c tests/unit/vm/coverage_session.c tests/unit/vm/tasks.c tests/unit/vm/worker_scope.c tests/unit/vm/worker_execution.c tests/unit/vm/worker_service.c tests/unit/vm/worker_callable.c tests/unit/vm/worker_source.c tests/unit/vm/worker_application.c tests/unit/vm/async.c tests/unit/vm/tcp.c tests/unit/vm/http.c tests/unit/vm/http_state.c tests/unit/vm/root_read.c tests/unit/vm/console_read.c tests/unit/vm/console_write.c tests/unit/vm/process_async.c tests/unit/vm/tcp_server.c tests/unit/vm/state.c $(VM_MODULE_OBJECTS) -o $@ $(LDLIBS)

FAULT_OBJECTS := $(patsubst src/vm/%.c,$(BUILD_DIR)/fault/%.o,$(filter-out src/vm/main.c,$(VM_SOURCES)))
export PANACK_NATIVE_FAULT_TEST := $(abspath $(BUILD_DIR)/fault/test_faults)

$(BUILD_DIR)/fault/%.o: src/vm/%.c tests/unit/vm/fault_injection.h
	@mkdir -p "$(@D)"
	$(PROFILE) "native-build/$@" $(CC) $(CPPFLAGS) $(CFLAGS) $(VM_WARNINGS) -Isrc/vm -DPANACK_TEST_INJECT -include tests/unit/vm/fault_injection.h -MMD -MP -c $< -o $@

$(BUILD_DIR)/fault/injection.o: tests/unit/vm/fault_injection.c tests/unit/vm/fault_injection.h
	@mkdir -p "$(@D)"
	$(PROFILE) "native-build/$@" $(CC) $(CPPFLAGS) $(CFLAGS) $(VM_WARNINGS) -Isrc/vm -c $< -o $@

$(BUILD_DIR)/fault/test_faults: tests/unit/vm/native_faults.c tests/unit/vm/scoped_worker_fixture.h tests/unit/vm/root_read_faults.c tests/unit/vm/console_read_faults.c tests/unit/vm/console_write_faults.c tests/unit/vm/process_async.c $(BUILD_DIR)/fault/injection.o $(FAULT_OBJECTS) tests/unit/vm/typed_worker_fixture.h tests/unit/vm/typed_callable_fixture.h tests/unit/vm/typed_closure_fixture.h tests/unit/vm/typed_state_fixture.h tests/unit/vm/typed_guard_fixture.h tests/unit/vm/typed_domain_guard_fixture.h tests/unit/vm/typed_arithmetic_guard_fixture.h tests/unit/vm/typed_tcp_fixture.h tests/unit/vm/typed_http_fixture.h tests/unit/vm/typed_http_transport_fixture.h tests/unit/vm/typed_filesystem_fixture.h tests/unit/vm/typed_console_process_fixture.h tests/unit/vm/typed_cpu_resources_fixture.h tests/unit/vm/typed_filesystem_staging_fixture.h tests/unit/vm/typed_invocation_services_fixture.h tests/unit/vm/typed_void_fixture.h tests/unit/vm/typed_compiler_helpers_fixture.h tests/unit/vm/typed_nested_fixture.h tests/unit/vm/typed_nested_artifacts.h tests/unit/vm/schema_bytes.h tests/unit/vm/schema_variant_bytes.h
	$(PROFILE) "native-build/$@" $(CC) $(CPPFLAGS) $(CFLAGS) $(VM_WARNINGS) -Isrc/vm -DPANACK_TEST_INJECT -include tests/unit/vm/fault_injection.h $(LDFLAGS) $< tests/unit/vm/root_read_faults.c tests/unit/vm/console_read_faults.c tests/unit/vm/console_write_faults.c tests/unit/vm/process_async.c $(FAULT_OBJECTS) $(BUILD_DIR)/fault/injection.o -o $@ $(LDLIBS)

.PHONY: native-fault-build native-fault
$(BUILD_DIR)/vm/test_worker_channels: tests/unit/vm/worker_channels.c tests/unit/vm/scoped_worker_fixture.h $(VM_LIBRARY_OBJECTS)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(VM_WARNINGS) -Isrc/vm $(LDFLAGS) $< $(VM_LIBRARY_OBJECTS) -o $@ $(LDLIBS)

$(BUILD_DIR)/fault/test_worker_channels: tests/unit/vm/worker_channels.c tests/unit/vm/scoped_worker_fixture.h $(BUILD_DIR)/fault/injection.o $(FAULT_OBJECTS)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(VM_WARNINGS) -Isrc/vm -DPANACK_TEST_INJECT -include tests/unit/vm/fault_injection.h $(LDFLAGS) $< $(FAULT_OBJECTS) $(BUILD_DIR)/fault/injection.o -o $@ $(LDLIBS)

$(BUILD_DIR)/fault/pw1_acceptance: tests/unit/vm/pw1_acceptance.c tests/unit/vm/scoped_worker_fixture.h $(BUILD_DIR)/fault/injection.o $(FAULT_OBJECTS)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(VM_WARNINGS) -Isrc/vm -DPANACK_TEST_INJECT -include tests/unit/vm/fault_injection.h $(LDFLAGS) $< $(FAULT_OBJECTS) $(BUILD_DIR)/fault/injection.o -o $@ $(LDLIBS)

$(BUILD_DIR)/vm/pw1_measure: tests/unit/vm/pw1_acceptance.c $(BUILD_DIR)/fault/injection.o $(filter-out $(BUILD_DIR)/vm/main.o,$(VM_OBJECTS))
	$(CC) $(CPPFLAGS) $(CFLAGS) $(VM_WARNINGS) -Isrc/vm -Itests/unit/vm $(LDFLAGS) $< $(filter-out $(BUILD_DIR)/vm/main.o,$(VM_OBJECTS)) $(BUILD_DIR)/fault/injection.o -o $@ $(LDLIBS)

$(BUILD_DIR)/vm/pw2_measure: tests/unit/vm/pw2_measure.c $(BUILD_DIR)/fault/injection.o $(VM_LIBRARY_OBJECTS)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(VM_WARNINGS) -Isrc/vm -Itests/unit/vm $(LDFLAGS) $< $(VM_LIBRARY_OBJECTS) $(BUILD_DIR)/fault/injection.o -o $@ $(LDLIBS)

$(BUILD_DIR)/fault/pw2_measure: tests/unit/vm/pw2_measure.c $(BUILD_DIR)/fault/injection.o $(FAULT_OBJECTS)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(VM_WARNINGS) -Isrc/vm -DPANACK_TEST_INJECT -include tests/unit/vm/fault_injection.h $(LDFLAGS) $< $(FAULT_OBJECTS) $(BUILD_DIR)/fault/injection.o -o $@ $(LDLIBS)

$(BUILD_DIR)/vm/test_worker_nested: tests/unit/vm/worker_nested.c tests/unit/vm/scoped_worker_fixture.h $(VM_LIBRARY_OBJECTS)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(VM_WARNINGS) -Isrc/vm $(LDFLAGS) $< $(VM_LIBRARY_OBJECTS) -o $@ $(LDLIBS)

$(BUILD_DIR)/fault/test_worker_nested: tests/unit/vm/worker_nested.c tests/unit/vm/scoped_worker_fixture.h $(BUILD_DIR)/fault/injection.o $(FAULT_OBJECTS)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(VM_WARNINGS) -Isrc/vm -DPANACK_TEST_INJECT -include tests/unit/vm/fault_injection.h $(LDFLAGS) $< $(FAULT_OBJECTS) $(BUILD_DIR)/fault/injection.o -o $@ $(LDLIBS)

.PHONY: worker-nested-check
worker-nested-check: $(BUILD_DIR)/vm/test_worker_nested $(BUILD_DIR)/fault/test_worker_nested
	$(BUILD_DIR)/vm/test_worker_nested
	$(BUILD_DIR)/fault/test_worker_nested

native-fault-build: $(BUILD_DIR)/fault/test_faults
native-fault: native-fault-build
	UBSAN_OPTIONS=halt_on_error=1 "$(abspath $(BUILD_DIR)/fault/test_faults)"

$(BUILD_DIR)/fault/html-injection.c: tests/unit/vm/fault_injection.c
	@mkdir -p "$(@D)"
	@sed 's/allocations\[32768\]/allocations[262144]/' $< > $@

$(BUILD_DIR)/fault/html-injection.o: $(BUILD_DIR)/fault/html-injection.c tests/unit/vm/fault_injection.h
	$(CC) $(CPPFLAGS) $(CFLAGS) $(VM_WARNINGS) -Isrc/vm -Itests/unit/vm -c $< -o $@

$(BUILD_DIR)/vm/test_html_handles: tests/html_handle_ownership.c $(FAULT_OBJECTS) $(BUILD_DIR)/fault/html-injection.o
	$(CC) $(CPPFLAGS) $(CFLAGS) $(VM_WARNINGS) -Isrc/vm -DPANACK_TEST_INJECT -include tests/unit/vm/fault_injection.h $(LDFLAGS) $< $(FAULT_OBJECTS) $(BUILD_DIR)/fault/html-injection.o -o $@ $(LDLIBS)

-include $(FAULT_OBJECTS:.o=.d)

.PHONY: native-unit native-module-build native-sanitize native-instrumented-check
native-module-build: $(BUILD_DIR)/vm/test_modules

$(BUILD_DIR)/vm/panack-vm: $(VM_OBJECTS) Makefile
	$(PROFILE) "native-build/$@" $(CC) $(CFLAGS) $(LDFLAGS) $(VM_LINK_OBJECTS) -o $@ $(LDLIBS)

native-unit: $(BUILD_DIR)/vm/test_modules
	UBSAN_OPTIONS=halt_on_error=1 "$(abspath $(BUILD_DIR)/vm/test_modules)"

export PANACK_NATIVE_BIGINT_TEST := $(abspath $(BUILD_DIR)/vm/test_bigint)
$(BUILD_DIR)/vm/test_bigint: tests/unit/vm/native_bigint.c $(BUILD_DIR)/vm/bigint.o
	$(PROFILE) "native-build/$@" $(CC) $(CPPFLAGS) $(CFLAGS) $(VM_WARNINGS) -Isrc/vm $(LDFLAGS) $< $(BUILD_DIR)/vm/bigint.o -o $@ $(LDLIBS)

.PHONY: native-vm-contracts
native-vm-contracts: $(BUILD_DIR)/vm/panack-vm native-module-build native-fault-build $(BUILD_DIR)/vm/test_bigint
	@CC="$(CC)" $(PROFILE) native-headers sh tests/native_headers.sh
	@PANACK_NATIVE_BINARY="$(abspath $(BUILD_DIR)/vm/panack-vm)" $(PROFILE) probe/vm_unit env PANACK_PROBE_VM="$(abspath $(BUILD_DIR)/vm/panack-vm)" $(PROBE) tests/runner/vm_unit.panack

.PHONY: native-oracle-contracts native-oracle-contracts-impl native-oracle-artifacts
native-oracle-artifacts: $(BUILD_DIR)/vm/panack-vm
	@PANACK_NATIVE_BINARY="$(abspath $(BUILD_DIR)/vm/panack-vm)" SEED_COMPILER="$(SEED_COMPILER)" $(PROFILE) native-oracle sh tests/native_oracle_contracts.sh artifacts

native-oracle-contracts: native package-tool
	@$(MAKE) --no-print-directory native-oracle-contracts-impl

native-oracle-contracts-impl: $(BUILD_DIR)/vm/panack-vm native-module-build $(STAGE2_COMPILER)
	@PANACK_NATIVE_BINARY="$(abspath $(BUILD_DIR)/vm/panack-vm)" SEED_COMPILER="$(SEED_COMPILER)" PANACK_TEST_COMPILER="$(abspath $(STAGE2_COMPILER))" $(PROFILE) native-oracle sh tests/native_oracle_contracts.sh

# Keep instrumentation isolated from ordinary build artifacts and the CLI binary.
# Corpus programs call the public CLI too. Build that ordinary binary before
# recursing with instrumentation, without replacing it with an instrumented VM.
# The public CLI also needs the ordinary build/tools package tool, even when
# instrumented artifacts use a different BUILD_DIR.
SANITIZE_SUITE ?= all

# Reject unknown suites before performing any build.
native-sanitize: export PANACK_COMPILER_WATCHDOG_PROFILE := sanitizer
native-sanitize:
	@case "$(SANITIZE_SUITE)" in all|vm|oracle|runner) ;; *) echo "unknown sanitizer suite" >&2; exit 2 ;; esac
	@$(MAKE) --no-print-directory native package-tool
	$(MAKE) BUILD_DIR=build/sanitize CFLAGS="-O1 -g -fno-omit-frame-pointer -fsanitize=address,undefined" LDFLAGS="-fsanitize=address,undefined" native-instrumented-$(SANITIZE_SUITE)

# The serial standalone/coverage target and CI shards share implementations.
.PHONY: native-instrumented-all native-instrumented-vm native-instrumented-oracle native-instrumented-runner
native-instrumented-check: native-instrumented-all

native-instrumented-all:
	@$(MAKE) --no-print-directory native-instrumented-vm
	@$(MAKE) --no-print-directory native-instrumented-oracle
	@$(MAKE) --no-print-directory native-instrumented-runner

native-instrumented-vm: $(BUILD_DIR)/vm/panack-vm
	@PANACK_NATIVE_BINARY="$(abspath $(BUILD_DIR)/vm/panack-vm)" UBSAN_OPTIONS=halt_on_error=1 $(MAKE) --no-print-directory native-vm-contracts
	@UBSAN_OPTIONS=halt_on_error=1 $(MAKE) --no-print-directory worker-application-check

native-instrumented-oracle: $(BUILD_DIR)/vm/panack-vm native-module-build $(STAGE2_COMPILER)
	@PANACK_NATIVE_BINARY="$(abspath $(BUILD_DIR)/vm/panack-vm)" SEED_COMPILER="$(SEED_COMPILER)" PANACK_TEST_COMPILER="$(abspath $(STAGE2_COMPILER))" UBSAN_OPTIONS=halt_on_error=1 $(PROFILE) native-oracle sh tests/native_oracle_contracts.sh without-runner

native-instrumented-runner: $(BUILD_DIR)/vm/panack-vm $(STAGE2_COMPILER)
	@PANACK_NATIVE_BINARY="$(abspath $(BUILD_DIR)/vm/panack-vm)" SEED_COMPILER="$(SEED_COMPILER)" PANACK_TEST_COMPILER="$(abspath $(STAGE2_COMPILER))" UBSAN_OPTIONS=halt_on_error=1 $(PROFILE) native-oracle-runner sh tests/native_oracle_contracts.sh runner

# LLVM branch coverage uses the same native corpus in a separate build tree.
LLVM_CC ?= clang
LLVM_COV ?= $(shell command -v llvm-cov 2>/dev/null || xcrun --find llvm-cov 2>/dev/null)
LLVM_PROFDATA ?= $(shell command -v llvm-profdata 2>/dev/null || xcrun --find llvm-profdata 2>/dev/null)
.PHONY: native-coverage
native-coverage: native package-tool
	@test -n "$(LLVM_COV)" -a -n "$(LLVM_PROFDATA)" || { echo "LLVM coverage tools are required" >&2; exit 1; }
	@mkdir -p build/coverage
	@rm -f build/coverage/*.profraw
	LLVM_PROFILE_FILE="$(abspath build/coverage)/%p.profraw" $(MAKE) CC="$(LLVM_CC)" BUILD_DIR=build/coverage CFLAGS="-O1 -g -fprofile-instr-generate -fcoverage-mapping" LDFLAGS="-fprofile-instr-generate" native-instrumented-check
	"$(LLVM_PROFDATA)" merge -sparse build/coverage/*.profraw -o build/coverage/coverage.profdata
	"$(LLVM_COV)" report build/coverage/vm/panack-vm -object build/coverage/vm/test_modules -object build/coverage/fault/test_faults -object build/coverage/vm/test_bigint -instr-profile=build/coverage/coverage.profdata src/vm > build/coverage/summary.txt
	@cat build/coverage/summary.txt
	"$(LLVM_COV)" show build/coverage/vm/panack-vm -object build/coverage/vm/test_modules -object build/coverage/fault/test_faults -object build/coverage/vm/test_bigint -instr-profile=build/coverage/coverage.profdata -show-branches=count -format=html -output-dir=build/coverage/html src/vm

# Source coverage is opt-in SC4 collection, not LLVM instrumentation of .panack files.
.PHONY: source-coverage-baseline source-coverage-report-tests
source-coverage-report-tests: native $(STAGE2_COMPILER)
	node --test tests/source_coverage/stdlib.test.cjs tests/source_coverage/reader.test.cjs tests/source_coverage/cache.test.cjs tests/source_coverage/hosted.test.cjs tests/source_coverage/manifest.test.cjs tests/source_coverage/policy.test.cjs tests/source_coverage/release_gate.test.cjs
	PANACK_TEST_COMPILER="$(abspath $(STAGE2_COMPILER))" PANACKELTY_STDLIB_PATH="$(abspath src/stdlib)" node tests/source_coverage/parity.cjs

source-coverage-baseline: native
	node scripts/source_coverage_baseline.cjs

-include $(VM_OBJECTS:.o=.d)

$(STAGE1_COMPILER): $(SEED_COMPILER) probe-inputs
	@mkdir -p "$(dir $@)"
	@cmp -s "$(SEED_COMPILER)" "$@" || cp "$(SEED_COMPILER)" "$@"
	@./panack-vm check "$@"

.PHONY: probe-inputs
probe-inputs:

# The helper checks content, including imports, even when timestamps are restored.
$(STAGE2_COMPILER): $(STAGE1_COMPILER) probe-inputs
	@mkdir -p "$(dir $@)"
	@PANACKELTY_BOOTSTRAP_ROOT="$(abspath .)" PANACK_PROBE_SEED="$(abspath $(STAGE1_COMPILER))" PANACKELTY_EXPERIMENTAL_TYPED=1 $(PROFILE) "bootstrap-build/$@" $(PROBE) --compile $(COMPILER_SOURCE) "$@"
	@./panack-vm check "$@"

$(STAGE3_COMPILER): $(STAGE2_COMPILER) $(COMPILER_SOURCE)
	mkdir -p $(dir $@)
	PANACKELTY_BOOTSTRAP_ROOT="$(abspath .)" PANACKELTY_EXPERIMENTAL_TYPED=1 $(PROFILE) "bootstrap-build/$@" ./panack-vm run $(STAGE2_COMPILER) compile $(COMPILER_SOURCE) -o $@
	./panack-vm check $@

$(STAGE1_STDLIB): $(STAGE1_COMPILER) $(STDLIB_CONFORMANCE)
	PANACKELTY_EXPERIMENTAL_TYPED=1 $(PROFILE) "bootstrap-build/$@" ./panack-vm run $(STAGE1_COMPILER) compile $(STDLIB_CONFORMANCE) -o $@

$(STAGE2_STDLIB): $(STAGE2_COMPILER) $(STDLIB_CONFORMANCE)
	PANACKELTY_EXPERIMENTAL_TYPED=1 $(PROFILE) "bootstrap-build/$@" ./panack-vm run $(STAGE2_COMPILER) compile $(STDLIB_CONFORMANCE) -o $@

$(STAGE3_STDLIB): $(STAGE3_COMPILER) $(STDLIB_CONFORMANCE)
	PANACKELTY_EXPERIMENTAL_TYPED=1 $(PROFILE) "bootstrap-build/$@" ./panack-vm run $(STAGE3_COMPILER) compile $(STDLIB_CONFORMANCE) -o $@

bootstrap: native $(STAGE3_COMPILER) $(STAGE1_STDLIB) $(STAGE2_STDLIB) $(STAGE3_STDLIB)

bootstrap-check: native
	@$(TIMED) bootstrap $(BOOTSTRAP_BUDGET_SECONDS) $(MAKE) --no-print-directory bootstrap-check-impl

bootstrap-check-impl:
	@sh tests/run_suites.sh $(MAKE) bootstrap-fixed-point bootstrap-seed-refresh
	@sh tests/namespace_seed.sh

.PHONY: bootstrap-fixed-point bootstrap-seed-refresh
bootstrap-fixed-point: $(STAGE3_COMPILER) $(STAGE1_STDLIB) $(STAGE2_STDLIB) $(STAGE3_STDLIB)
	cmp $(STAGE2_COMPILER) $(STAGE3_COMPILER)
	cmp $(STAGE1_STDLIB) $(STAGE2_STDLIB)
	cmp $(STAGE2_STDLIB) $(STAGE3_STDLIB)

bootstrap-seed-refresh:
	$(PROFILE) seed-refresh/native-staging sh tests/seed_refresh.sh --native

native-check: bootstrap-check package-tool
	sh tests/native_conformance.sh

PACKAGE_TOOL_ARTIFACT := $(BUILD_DIR)/tools/panack-packages.bc
STDLIB_SOURCES := $(shell find src/stdlib -type f -name '*.panack')
PACKAGE_TOOL_SOURCES := $(wildcard src/packages/*.panack src/project_model/*.panack packages/http/src/*.panack) $(STDLIB_SOURCES)

.PHONY: package-tool package-tool-check
.PHONY: application-check
.PHONY: install-run-acceptance
install-run-acceptance: package-tool application-runner explain-tool $(BUILD_DIR)/tools/http-server.bc
	sh tests/install_run_acceptance.sh

application-check: package-tool application-runner
	sh tests/application_install.sh
	sh tests/application_https.sh
	sh tests/application_lifecycle.sh
	sh tests/application_recovery.sh
package-tool: $(PACKAGE_TOOL_ARTIFACT) application-runner

.PHONY: project-dependencies-check
project-dependencies-check: package-tool application-runner
	sh tests/project_dependencies.sh

.PHONY: application-runner
.PHONY: protected-entry-check
protected-entry-check: application-runner $(BUILD_DIR)/tools/invocation-recovery-test
	@sh tests/protected_entry.sh
	@$(BUILD_DIR)/tools/invocation-recovery-test

$(BUILD_DIR)/tools/invocation-recovery-test: tests/invocation_recovery.c src/packages/application_runner.c src/packages/invocation_lease.h
	@mkdir -p "$(@D)"
	$(CC) $(CFLAGS) -std=c11 -Wall -Wextra -Werror "$<" -o "$@"

application-runner: $(BUILD_DIR)/tools/application-runner
$(BUILD_DIR)/tools/application-runner: src/packages/application_runner.c src/packages/invocation_lease.h src/packages/runtime_diagnostics.h
	@mkdir -p "$(@D)"
	$(CC) $(CFLAGS) -std=c11 -Wall -Wextra -Werror "$<" -o "$@"

functional-impl: application-runner
functional-impl: explain-tool $(BUILD_DIR)/tools/http-server.bc
install: application-runner

.PHONY: manager-check
manager-check: package-tool application-runner explain-tool $(BUILD_DIR)/tools/http-server.bc
	sh tests/manager_permissions.sh
	sh tests/application_admission.sh
	sh tests/manager_generation.sh

.PHONY: toolchain-check
toolchain-check: package-tool application-runner explain-tool $(BUILD_DIR)/tools/http-server.bc
	sh tests/toolchains.sh

.PHONY: protected-installation-check
protected-installation-check: package-tool application-runner explain-tool $(BUILD_DIR)/tools/http-server.bc
	sh tests/protected_installation.sh
	sh tests/protected_migration.sh
	sh tests/http_command_ownership.sh
	sh tests/http_release_transport.sh

.PHONY: http-command-ownership-check
http-command-ownership-check: package-tool application-runner explain-tool $(BUILD_DIR)/tools/http-server.bc
	sh tests/http_command_ownership.sh
	sh tests/http_release_transport.sh

$(PACKAGE_TOOL_ARTIFACT): panack-vm $(SEED_COMPILER) $(PACKAGE_TOOL_SOURCES)
	@mkdir -p "$(@D)"
	PANACKELTY_BOOTSTRAP_ROOT="$(abspath .)" PANACKELTY_EXPERIMENTAL_TYPED=1 $(PROFILE) package-tool-build ./panack-vm run "$(SEED_COMPILER)" compile src/packages/main.panack -o "$@"
	./panack-vm check "$@"

package-tool-check: package-tool native-io-check
	@PANACK_PROBE_SEED="$(abspath $(SEED_COMPILER))" PANACKELTY_STDLIB_PATH="$(abspath src/stdlib)" $(PROBE) tests/runner/package_sha256_unit.panack
	@PANACK_PROBE_SEED="$(abspath $(SEED_COMPILER))" PANACKELTY_STDLIB_PATH="$(abspath src/stdlib)" $(PROBE) tests/runner/resolved_project_unit.panack
	@PANACK_PROBE_SEED="$(abspath $(SEED_COMPILER))" $(PROBES) tests/runner/package_lock_unit.panack tests/runner/package_tar_unit.panack tests/runner/package_case_fold_unit.panack tests/runner/package_git_unit.panack tests/runner/package_diagnostic_unit.panack
	@PANACK_PROBE_SEED="$(abspath $(SEED_COMPILER))" sh tests/package_archive_stream.sh
	@sh tests/package_tool_handoff.sh

$(BUILD_DIR)/tools/http-server.bc: $(PACKAGE_TOOL_ARTIFACT) panack-vm $(SEED_COMPILER) tools/http-server/panack.json tools/http-server/panack.lock.json tools/http-server/src/main.panack $(wildcard packages/static_http/src/*.panack) packages/static_http/panack.json $(wildcard packages/http/src/*.panack) packages/http/panack.json $(STDLIB_SOURCES)
	@mkdir -p "$(@D)"
	./bin/panack compile --project tools/http-server/panack.json -o "$@"

explain-tool: native
	$(MAKE) -f tools/explain/build.mk

.PHONY: explain-tool
$(BUILD_DIR)/tools/command-driver.sh: bin/panack scripts/build-command-driver.sh
	@mkdir -p "$(@D)"
	@sh scripts/build-command-driver.sh bin/panack "$@"

install: native package-tool explain-tool $(BUILD_DIR)/tools/http-server.bc $(BUILD_DIR)/tools/command-driver.sh
	install -d "$(DESTDIR)$(PREFIX)/bin"
	install -d "$(DESTDIR)$(PREFIX)/libexec/panackelty"
	install -d "$(DESTDIR)$(PREFIX)/share/panackelty"
	install -d "$(DESTDIR)$(PREFIX)/share/panackelty/stdlib"
	install -d "$(DESTDIR)$(PREFIX)/packages/http"
	install -d "$(DESTDIR)$(PREFIX)/packages/static_http"
	install -d "$(DESTDIR)$(PREFIX)/packages/html"
	install -d "$(DESTDIR)$(PREFIX)/packages/crawl"
	install -d "$(DESTDIR)$(PREFIX)/tools/http-server/src"
	install -d "$(DESTDIR)$(PREFIX)/share/doc/panackelty"
	install -m 755 scripts/installed-launch.sh "$(DESTDIR)$(PREFIX)/bin/panack"
	install -m 644 $(BUILD_DIR)/tools/command-driver.sh "$(DESTDIR)$(PREFIX)/libexec/panackelty/command-driver.sh"
	sed '$$d' scripts/applications.sh > "$(DESTDIR)$(PREFIX)/libexec/panackelty/application-driver.sh"
	chmod 644 "$(DESTDIR)$(PREFIX)/libexec/panackelty/application-driver.sh"
	install -m 644 scripts/managed-driver.sh "$(DESTDIR)$(PREFIX)/libexec/panackelty/driver.sh"
	install -m 644 scripts/entry-library.sh scripts/retirement.sh scripts/protected-migration.sh "$(DESTDIR)$(PREFIX)/libexec/panackelty/"
	install -m 755 scripts/protected-entry.sh "$(DESTDIR)$(PREFIX)/libexec/panackelty/protected-entry.sh"
	install -m 755 scripts/applications.sh "$(DESTDIR)$(PREFIX)/libexec/panackelty/applications.sh"
	install -m 644 scripts/manager.sh "$(DESTDIR)$(PREFIX)/libexec/panackelty/manager.sh"
	install -m 644 scripts/runtime-records.sh "$(DESTDIR)$(PREFIX)/libexec/panackelty/runtime-records.sh"
	install -m 644 scripts/http-ownership.sh "$(DESTDIR)$(PREFIX)/libexec/panackelty/http-ownership.sh"
	install -m 644 scripts/http-command-ownership "$(DESTDIR)$(PREFIX)/share/panackelty/http-command-ownership"
	install -m 755 scripts/toolchains.sh "$(DESTDIR)$(PREFIX)/libexec/panackelty/toolchains.sh"
	install -m 755 scripts/install.sh "$(DESTDIR)$(PREFIX)/libexec/panackelty/install.sh"
	install -m 644 scripts/manager-install.sh "$(DESTDIR)$(PREFIX)/libexec/panackelty/manager-install.sh"
	install -m 755 scripts/dispatch.sh "$(DESTDIR)$(PREFIX)/libexec/panackelty/dispatch.sh"
	install -m 755 scripts/bootstrap-dispatch.sh "$(DESTDIR)$(PREFIX)/libexec/panackelty/bootstrap-dispatch.sh"
	install -m 644 scripts/management-protocol "$(DESTDIR)$(PREFIX)/share/panackelty/management-protocol"
	install -m 644 scripts/runtime-entry "$(DESTDIR)$(PREFIX)/share/panackelty/runtime-entry"
	install -m 644 scripts/invocation-lifetime "$(DESTDIR)$(PREFIX)/share/panackelty/invocation-lifetime"
	install -m 644 scripts/toolchain-protocol "$(DESTDIR)$(PREFIX)/share/panackelty/toolchain-protocol"
	install -m 755 $(BUILD_DIR)/tools/application-runner "$(DESTDIR)$(PREFIX)/libexec/panackelty/application-runner"
	install -m 755 tools/http-server/launch.sh "$(DESTDIR)$(PREFIX)/bin/panack-http-server"
	install -m 755 panack-vm "$(DESTDIR)$(PREFIX)/libexec/panackelty/panack-vm"
	install -m 755 build/explain/terminal "$(DESTDIR)$(PREFIX)/libexec/panackelty/panack-terminal"
	install -m 644 build/explain/explorer.bc "$(DESTDIR)$(PREFIX)/share/panackelty/panack-explain.bc"
	install -m 644 VERSION "$(DESTDIR)$(PREFIX)/share/panackelty/VERSION"
	install -m 644 $(SEED_COMPILER) "$(DESTDIR)$(PREFIX)/share/panackelty/compiler-v10.bc"
	install -m 644 "$(PACKAGE_TOOL_ARTIFACT)" "$(DESTDIR)$(PREFIX)/share/panackelty/panack-packages-v1.bc"
	install -m 644 "$(BUILD_DIR)/tools/http-server.bc" "$(DESTDIR)$(PREFIX)/share/panackelty/http-server-v1.bc"
	@set -e; find src/stdlib -type f -name '*.panack' | while IFS= read -r source; do \
	  relative=$${source#src/stdlib/}; \
	  install -d "$(DESTDIR)$(PREFIX)/share/panackelty/stdlib/$$(dirname "$$relative")"; \
	  install -m 644 "$$source" "$(DESTDIR)$(PREFIX)/share/panackelty/stdlib/$$relative"; \
	done
	@for package in http static_http static_http/tests html crawl; do \
	  test ! -e "packages/$$package/.panack-project-transaction" && test ! -L "packages/$$package/.panack-project-transaction" || \
	    { echo "Recover the interrupted packages/$$package project before installation" >&2; exit 1; }; \
	done
	cp -R packages/http/. "$(DESTDIR)$(PREFIX)/packages/http/"
	cp -R packages/static_http/. "$(DESTDIR)$(PREFIX)/packages/static_http/"
	cp -R packages/html/. "$(DESTDIR)$(PREFIX)/packages/html/"
	cp -R packages/crawl/. "$(DESTDIR)$(PREFIX)/packages/crawl/"
	rm -f "$(DESTDIR)$(PREFIX)/packages/http/.panack-project.lock" "$(DESTDIR)$(PREFIX)/packages/static_http/.panack-project.lock" "$(DESTDIR)$(PREFIX)/packages/static_http/tests/.panack-project.lock" "$(DESTDIR)$(PREFIX)/packages/html/.panack-project.lock" "$(DESTDIR)$(PREFIX)/packages/crawl/.panack-project.lock"
	install -m 644 docs/reference/html.md "$(DESTDIR)$(PREFIX)/packages/html/API.md"
	install -m 644 tools/http-server/panack.json tools/http-server/panack.lock.json tools/http-server/README.md "$(DESTDIR)$(PREFIX)/tools/http-server/"
	install -m 644 tools/http-server/src/*.panack "$(DESTDIR)$(PREFIX)/tools/http-server/src/"
	install -m 644 docs/licenses/Unicode-License.txt docs/licenses/OpenSSL-Apache-2.0.txt "$(DESTDIR)$(PREFIX)/share/doc/panackelty/"
	install -m 644 LICENSE CHANGELOG.md docs/releases/RELEASE_POLICY.md SECURITY.md docs/reference/SPEC.md "$(DESTDIR)$(PREFIX)/share/doc/panackelty/"

package: native-check
	$(MAKE) quick-start

# Release-only wrapper around the already validated native package tree.
# For an unsigned local inspection artifact, invoke build-package.sh explicitly.
.PHONY: package-macos-pkg installer-check
package-macos-pkg: package
	sh scripts/macos/build-package.sh --runtime "$(PACKAGE_ROOT)" \
	  --output "$(abspath $(BUILD_DIR))/panackelty-$(VERSION)-macos-arm64.pkg" \
	  --application-identity "$(MACOS_APPLICATION_IDENTITY)" \
	  --installer-identity "$(MACOS_INSTALLER_IDENTITY)" \
	  --notary-profile "$(MACOS_NOTARY_PROFILE)"

installer-check:
	sh tests/unit/harness/installer.sh
	sh tests/macos_installer.sh

package-archive: native $(BUILD_DIR)/vm/http_client
	rm -rf "$(PACKAGE_STAGE)"
	$(MAKE) install DESTDIR="$(PACKAGE_STAGE)" PREFIX="/$(PACKAGE_ROOT_NAME)"
	install -d "$(PACKAGE_ROOT)/examples"
	cp -R examples/. "$(PACKAGE_ROOT)/examples/"
	install -m 644 README.md LICENSE "$(PACKAGE_ROOT)/"
	install -d "$(PACKAGE_ROOT)/docs/guides"
	install -m 644 docs/guides/INSTALLATION.md "$(PACKAGE_ROOT)/docs/guides/"
	COPYFILE_DISABLE=1 tar $(TAR_OWNER_FLAGS) -C "$(PACKAGE_STAGE)" -czf "$(PACKAGE_ARCHIVE)" "$(PACKAGE_ROOT_NAME)"

release-smoke: package-archive
	@PANACK_HTTP_CLIENT="$(abspath $(BUILD_DIR)/vm/http_client)" $(TIMED) release-smoke $(INCREMENTAL_BUDGET_SECONDS) sh tests/release_archive_smoke.sh "$(PACKAGE_ARCHIVE)" "$(VERSION)"

package-checksum: release-smoke
	@archive="$(PACKAGE_ARCHIVE)" && \
	cd "$${archive%/*}" && \
	archive=$${archive##*/} && \
	if command -v sha256sum >/dev/null 2>&1; then \
		sha256sum "$$archive"; \
	elif command -v shasum >/dev/null 2>&1; then \
		shasum -a 256 "$$archive"; \
	else \
		echo "package: no SHA-256 utility found" >&2; \
		exit 1; \
	fi >"$(PACKAGE_CHECKSUM)"

quick-start: package-checksum
	@$(TIMED) quick-start $(INCREMENTAL_BUDGET_SECONDS) sh tests/quick_start.sh "$(PACKAGE_ARCHIVE)" "$(VERSION)"

regenerate-seed: native
	sh bootstrap/regenerate-seed.sh ./panack-vm "$(SEED_COMPILER)" "$(SEED_DIGEST)" "$(COMPILER_SOURCE)" "$(STDLIB_CONFORMANCE)"

clean:
	rm -f panack-vm
	rm -rf build

.PHONY: harness
harness: native $(STAGE2_COMPILER) package-tool
	@PANACK_TEST_COMPILER="$(abspath $(STAGE2_COMPILER))" $(TIMED) harness $(INCREMENTAL_BUDGET_SECONDS) sh tests/harness.sh

.PHONY: docs ci-check policy check-no-interpreter
docs:
	@git diff --check HEAD
	@bash scripts/check_docs.sh

ci-check:
	@bash tests/ci_scope.sh

policy: application-runner
	@sh tests/fixture_inventory_test.sh
	@sh tests/build_baseline.sh
	@bash tests/ci_scope.sh
	@sh tests/no_python.sh
	@sh tests/no_python_test.sh
	@sh tests/crawl_harness_diagnostics.sh
	@sh tests/project_stdin.sh

check-no-interpreter:
	@sh tests/without_interpreter.sh "$(CI_SUITE)"

# CI partitions use the same targets as the canonical check. Each runs in a
# fresh checkout; only runtime + functional share a session-local observation.
.PHONY: ci-compiler ci-runtime ci-runtime-phases ci-bootstrap ci-conformance-source ci-conformance-bytecode ci-conformance-bytecode-check ci-next-smoke
ci-compiler: policy native native-registry-check native-contract-proof package-tool
	@$(MAKE) --no-print-directory $(STAGE2_COMPILER)
	@sh tests/run_suites.sh $(MAKE) unit-harness unit-compiler

ci-runtime: package-tool
	@sh tests/check.sh $(MAKE) --no-print-directory ci-runtime-phases

ci-runtime-phases: unit-runtime functional

.PHONY: ci-runtime-groups
ci-runtime-groups: functional-groups

# One bounded Linux gate for next PRs; the full compiler/runtime suites and
# cross-platform matrix run in nightly validation.
ci-next-smoke: native-registry-check native-contract-proof native $(STAGE2_COMPILER) package-tool $(BUILD_DIR)/vm/http_fixture $(BUILD_DIR)/vm/test_typed_execution $(BUILD_DIR)/experiments/process-launch
	@sh tests/experiments/process_launch/check.sh "$(abspath $(BUILD_DIR)/experiments/process-launch)"
	@sh tests/ci_next_smoke.sh "$(abspath $(STAGE2_COMPILER))"

ifeq ($(CI_SKIP_PACKAGE),true)
CI_PACKAGE_SMOKE_TARGETS :=
else
CI_PACKAGE_SMOKE_TARGETS := quick-start
endif

ci-bootstrap: bootstrap-check $(CI_PACKAGE_SMOKE_TARGETS)

ci-conformance-source: native $(STAGE2_COMPILER) package-tool
	@PANACK_TEST_COMPILER="$(abspath $(STAGE2_COMPILER))" $(PROFILE) native-conformance/source sh tests/native_conformance.sh source

ci-conformance-bytecode-check: native $(STAGE2_COMPILER) package-tool
	@PANACK_TEST_COMPILER="$(abspath $(STAGE2_COMPILER))" $(PROFILE) native-conformance/bytecode sh tests/native_conformance.sh bytecode

ci-conformance-bytecode: ci-conformance-bytecode-check $(CI_PACKAGE_SMOKE_TARGETS)

# Bounded source-coverage counters; no production instrumentation or report ABI.
.PHONY: source-coverage-experiment
source-coverage-experiment: native $(BUILD_DIR)/experiments/source-coverage-vm
	@node tests/experiments/source_coverage/run.cjs "$(BUILD_DIR)/experiments/source-coverage-vm"

$(BUILD_DIR)/experiments/source-coverage-vm: tests/experiments/source_coverage/probe.c src/vm/execute.c $(VM_LIBRARY_OBJECTS)
	@mkdir -p "$(@D)"
	$(CC) $(CPPFLAGS) $(CFLAGS) $(VM_WARNINGS) -Isrc/vm $(LDFLAGS) $< $(filter-out $(BUILD_DIR)/vm/execute.o,$(VM_LIBRARY_OBJECTS)) -o "$@" $(LDLIBS)

# Native-PC evidence against the production source-map CLI; no production trace ABI.
.PHONY: source-mapping-experiment
source-mapping-experiment: native $(BUILD_DIR)/experiments/source-mapping-vm
	@node tests/experiments/source_mapping/run.cjs "$(BUILD_DIR)/experiments/source-mapping-vm"

$(BUILD_DIR)/experiments/source-mapping-vm: tests/experiments/source_mapping/trap_probe.c src/vm/execute.c $(VM_LIBRARY_OBJECTS)
	@mkdir -p "$(@D)"
	$(CC) $(CPPFLAGS) $(CFLAGS) $(VM_WARNINGS) -Isrc/vm $(LDFLAGS) $< $(filter-out $(BUILD_DIR)/vm/execute.o,$(VM_LIBRARY_OBJECTS)) -o "$@" $(LDLIBS)

# Bounded test-only semantic evidence; no public prediction interface.
.PHONY: semantic-impact-experiment
semantic-impact-experiment: native
	@mkdir -p "$(BUILD_DIR)/experiments"
	@$(PROBE) --compile tests/experiments/semantic_impact/evidence.panack "$(BUILD_DIR)/experiments/semantic-impact.bc"
	@node tests/experiments/semantic_impact/run.cjs "$(BUILD_DIR)/experiments/semantic-impact.bc"

# Bounded test-only derivation retention; no production trace interface.
.PHONY: runtime-provenance-experiment
runtime-provenance-experiment: native $(BUILD_DIR)/experiments/runtime-provenance-vm
	@node tests/experiments/runtime_provenance/run.cjs "$(BUILD_DIR)/experiments/runtime-provenance-vm"

$(BUILD_DIR)/experiments/runtime-provenance-vm: tests/experiments/runtime_provenance/probe.c src/vm/execute.c $(VM_LIBRARY_OBJECTS)
	@mkdir -p "$(@D)"
	$(CC) $(CPPFLAGS) $(CFLAGS) $(VM_WARNINGS) -Isrc/vm $(LDFLAGS) $< $(filter-out $(BUILD_DIR)/vm/execute.o,$(VM_LIBRARY_OBJECTS)) -o "$@" $(LDLIBS)

# Larger opt-in acceptance fixture; compiler/library suite publication is SC5.
.PHONY: source-coverage-session-smoke
source-coverage-session-smoke: native
	@sh tests/coverage_compiler_session.sh

.PHONY: native-io-check
native-io-check: $(BUILD_DIR)/vm/filesystem_stage_native $(BUILD_DIR)/vm/digest_native
	./$(BUILD_DIR)/vm/filesystem_stage_native
	./$(BUILD_DIR)/vm/digest_native

$(BUILD_DIR)/vm/filesystem_stage_native: tests/filesystem_stage_native.c $(VM_LIBRARY_OBJECTS)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(VM_WARNINGS) -Isrc/vm $(LDFLAGS) $< $(VM_LIBRARY_OBJECTS) -o $@ $(LDLIBS)

$(BUILD_DIR)/vm/digest_native: tests/digest_native.c $(VM_LIBRARY_OBJECTS)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(VM_WARNINGS) -Isrc/vm $(LDFLAGS) $< $(VM_LIBRARY_OBJECTS) -o $@ $(LDLIBS)

# Focused safety regression; builds native modules only, never the compiler.
.PHONY: native-value-depth
native-value-depth: native-module-build native-fault-build
	UBSAN_OPTIONS=halt_on_error=1 "$(abspath $(BUILD_DIR)/vm/test_modules)" value-depth
	UBSAN_OPTIONS=halt_on_error=1 "$(abspath $(BUILD_DIR)/fault/test_faults)" value-depth

# Optional decoder/verifier fuzzing. No compiler rebuild or bytecode execution.
FUZZ_CC ?= clang
FUZZ_FLAGS := -O1 -g -fno-omit-frame-pointer -fsanitize=fuzzer-no-link,address,undefined
.PHONY: native-fuzz-build native-fuzz-build-impl native-fuzz-replay fuzz-bytecode-smoke fuzz-bytecode-campaign
native-fuzz-build:
	$(MAKE) BUILD_DIR=build/fuzz CC="$(FUZZ_CC)" CFLAGS="$(FUZZ_FLAGS)" LDFLAGS="-fsanitize=fuzzer,address,undefined" native-fuzz-build-impl
native-fuzz-build-impl: $(BUILD_DIR)/vm/fuzz_bytecode
$(BUILD_DIR)/vm/fuzz_bytecode: tests/fuzz/bytecode.c $(VM_LIBRARY_OBJECTS)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(VM_WARNINGS) -Isrc/vm $(LDFLAGS) $< $(VM_LIBRARY_OBJECTS) -o $@ $(LDLIBS)
$(BUILD_DIR)/vm/fuzz_replay: tests/fuzz/bytecode.c tests/fuzz/replay.c $(VM_LIBRARY_OBJECTS)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(VM_WARNINGS) -Isrc/vm $(LDFLAGS) tests/fuzz/bytecode.c tests/fuzz/replay.c $(VM_LIBRARY_OBJECTS) -o $@ $(LDLIBS)
native-fuzz-replay: $(BUILD_DIR)/vm/fuzz_replay
	@work=$$(mktemp -d "$(BUILD_DIR)/fuzz-replay.XXXXXX"); trap 'rm -rf "$$work"' 0; sh tests/fuzz/corpus.sh "$$work" && "$(abspath $(BUILD_DIR)/vm/fuzz_replay)" "$$work"/*
fuzz-bytecode-smoke: native-fuzz-build
	FUZZ_CC="$(FUZZ_CC)" sh tests/fuzz/run.sh build/fuzz/vm/fuzz_bytecode 10
fuzz-bytecode-campaign: native-fuzz-build
	FUZZ_CC="$(FUZZ_CC)" sh tests/fuzz/run.sh build/fuzz/vm/fuzz_bytecode 600

.PHONY: native-registry-check native-registry-write
native-registry-check: native
	sh scripts/native_registry.sh --check
	sh tests/native_registry_contracts.sh

native-registry-write: native
	sh scripts/native_registry.sh --write
	$(RM) "$(BUILD_DIR)/vm/builtins.o" panack-vm
	@$(MAKE) --no-print-directory native

.PHONY: native-contract-proof
native-contract-proof: native
	sh tests/native_contract_extension.sh

# Exercise the default v10 profile and its native contracts.
.PHONY: typed-execution-check
$(BUILD_DIR)/vm/test_typed_execution: tests/unit/vm/typed_execution.c $(VM_LIBRARY_OBJECTS) tests/unit/vm/typed_worker_fixture.h tests/unit/vm/typed_callable_fixture.h tests/unit/vm/typed_closure_fixture.h tests/unit/vm/typed_state_fixture.h tests/unit/vm/typed_guard_fixture.h tests/unit/vm/typed_domain_guard_fixture.h tests/unit/vm/typed_arithmetic_guard_fixture.h tests/unit/vm/typed_tcp_fixture.h tests/unit/vm/typed_http_fixture.h tests/unit/vm/typed_http_transport_fixture.h tests/unit/vm/typed_filesystem_fixture.h tests/unit/vm/typed_console_process_fixture.h tests/unit/vm/typed_cpu_resources_fixture.h tests/unit/vm/typed_filesystem_staging_fixture.h tests/unit/vm/typed_invocation_services_fixture.h tests/unit/vm/typed_void_fixture.h tests/unit/vm/typed_compiler_helpers_fixture.h tests/unit/vm/typed_nested_fixture.h tests/unit/vm/typed_nested_artifacts.h
	$(CC) $(CPPFLAGS) $(CFLAGS) $(VM_WARNINGS) -Isrc/vm $(LDFLAGS) $< $(VM_LIBRARY_OBJECTS) -o $@ $(LDLIBS)

typed-execution-check: panack-vm $(BUILD_DIR)/vm/test_typed_execution $(BUILD_DIR)/fault/test_faults $(BUILD_DIR)/vm/test_modules
	node tests/fixtures/generate_host_tcp_v10.cjs
	node tests/fixtures/nested_invocation/generate.cjs
	$(PROBE) --compile tests/runner/typed_source_origins.panack "$(BUILD_DIR)/probes/typed-source-origins.bc"
	node tests/typed_source_origins.cjs "$(BUILD_DIR)/probes/typed-source-origins.bc"
	$(PROBE) --compile tests/runner/typed_execution.panack "$(BUILD_DIR)/probes/typed-execution.bc"
	node tests/typed_execution.cjs "$(BUILD_DIR)/probes/typed-execution.bc" "$(BUILD_DIR)/vm/test_typed_execution" "$(BUILD_DIR)/fault/test_faults"
	node tests/typed_generic_execution.cjs "$(BUILD_DIR)/vm/test_typed_execution" "$(BUILD_DIR)/fault/test_faults"
	node tests/typed_native_await.cjs
	node tests/typed_tcp_contracts.cjs
	node tests/typed_http_contracts.cjs
	node tests/typed_http_transport_contracts.cjs
	node tests/typed_filesystem_contracts.cjs
	node tests/typed_console_process_contracts.cjs
	node tests/typed_cpu_resources_contracts.cjs
	node tests/typed_filesystem_staging_contracts.cjs
	node tests/typed_invocation_services_contracts.cjs
	node tests/typed_void_contracts.cjs
	node tests/typed_compiler_helpers_contracts.cjs
	node tests/typed_nested_invocation_contracts.cjs
	node tests/typed_callable_contracts.cjs
	node tests/typed_closure_contracts.cjs
	node tests/typed_state_contracts.cjs
	node tests/typed_guard_contracts.cjs
	node tests/typed_domain_guard_contracts.cjs
	node tests/typed_decimal_guard_contracts.cjs
	node tests/typed_arithmetic_guard_contracts.cjs
	"$(BUILD_DIR)/vm/test_typed_execution" callable-contracts
	"$(BUILD_DIR)/vm/test_typed_execution" closure-contracts
	"$(BUILD_DIR)/vm/test_typed_execution" state-contracts
	"$(BUILD_DIR)/vm/test_typed_execution" guard-contracts
	"$(BUILD_DIR)/vm/test_typed_execution" domain-guard-contracts
	"$(BUILD_DIR)/vm/test_typed_execution" decimal-guard-contracts
	"$(BUILD_DIR)/vm/test_typed_execution" arithmetic-guard-contracts
	"$(BUILD_DIR)/vm/test_typed_execution" tcp-contracts
	"$(BUILD_DIR)/vm/test_typed_execution" http-contracts
	"$(BUILD_DIR)/vm/test_typed_execution" http-transport-contracts
	"$(BUILD_DIR)/vm/test_typed_execution" filesystem-contracts
	"$(BUILD_DIR)/vm/test_typed_execution" console-process-contracts
	"$(BUILD_DIR)/vm/test_typed_execution" cpu-resources-contracts
	"$(BUILD_DIR)/vm/test_typed_execution" filesystem-staging-contracts
	"$(BUILD_DIR)/vm/test_typed_execution" invocation-services-contracts
	"$(BUILD_DIR)/vm/test_typed_execution" void-contracts
	"$(BUILD_DIR)/vm/test_typed_execution" compiler-helpers-contracts
	"$(BUILD_DIR)/vm/test_typed_execution" nested-invocation-contracts
	node tests/typed_callables.cjs "$(BUILD_DIR)/probes/typed-execution.bc" "$(BUILD_DIR)/vm/test_typed_execution" "$(BUILD_DIR)/fault/test_faults"
	node tests/typed_closures.cjs "$(BUILD_DIR)/probes/typed-execution.bc" "$(BUILD_DIR)/vm/test_typed_execution" "$(BUILD_DIR)/fault/test_faults"
	node tests/typed_collection_callbacks.cjs "$(BUILD_DIR)/probes/typed-execution.bc" "$(BUILD_DIR)/vm/test_typed_execution" "$(BUILD_DIR)/fault/test_faults"
	node tests/typed_state.cjs "$(BUILD_DIR)/probes/typed-execution.bc" "$(BUILD_DIR)/vm/test_typed_execution" "$(BUILD_DIR)/fault/test_faults"
	node tests/typed_guards.cjs "$(BUILD_DIR)/probes/typed-execution.bc" "$(BUILD_DIR)/vm/test_typed_execution" "$(BUILD_DIR)/fault/test_faults"
	node tests/typed_domain_guards.cjs "$(BUILD_DIR)/probes/typed-execution.bc" "$(BUILD_DIR)/vm/test_typed_execution" "$(BUILD_DIR)/fault/test_faults"
	node tests/typed_decimal_guards.cjs "$(BUILD_DIR)/probes/typed-execution.bc" "$(BUILD_DIR)/vm/test_typed_execution" "$(BUILD_DIR)/fault/test_faults"
	node tests/typed_arithmetic_guards.cjs "$(BUILD_DIR)/probes/typed-execution.bc" "$(BUILD_DIR)/vm/test_typed_execution" "$(BUILD_DIR)/fault/test_faults"
	node tests/typed_tcp.cjs "$(BUILD_DIR)/probes/typed-execution.bc" "$(BUILD_DIR)/vm/test_typed_execution" "$(BUILD_DIR)/fault/test_faults"
	node tests/typed_http.cjs "$(BUILD_DIR)/probes/typed-execution.bc" "$(BUILD_DIR)/vm/test_typed_execution" "$(BUILD_DIR)/fault/test_faults"
	node tests/typed_http_transport.cjs "$(BUILD_DIR)/probes/typed-execution.bc" "$(BUILD_DIR)/vm/test_typed_execution" "$(BUILD_DIR)/fault/test_faults"
	node tests/typed_filesystem.cjs "$(BUILD_DIR)/probes/typed-execution.bc" "$(BUILD_DIR)/vm/test_typed_execution" "$(BUILD_DIR)/fault/test_faults"
	node tests/typed_console_process.cjs "$(BUILD_DIR)/probes/typed-execution.bc" "$(BUILD_DIR)/vm/test_typed_execution"
	node tests/typed_cpu_resources.cjs "$(BUILD_DIR)/probes/typed-execution.bc" "$(BUILD_DIR)/vm/test_typed_execution"
	node tests/typed_compiler_digest.cjs "$(BUILD_DIR)/probes/typed-execution.bc"
	node tests/typed_cache_intrinsics.cjs "$(BUILD_DIR)/probes/typed-execution.bc"
	node tests/typed_retention.cjs "$(BUILD_DIR)/probes/typed-execution.bc"
	node tests/typed_large_arrays.cjs "$(BUILD_DIR)/probes/typed-execution.bc"
	node tests/typed_filesystem_staging.cjs "$(BUILD_DIR)/probes/typed-execution.bc" "$(BUILD_DIR)/vm/test_typed_execution"
	node tests/typed_invocation_services.cjs "$(BUILD_DIR)/probes/typed-execution.bc" "$(BUILD_DIR)/vm/test_typed_execution"
	node tests/typed_void.cjs "$(BUILD_DIR)/probes/typed-execution.bc" "$(BUILD_DIR)/vm/test_typed_execution"
	node tests/typed_compiler_helpers.cjs "$(BUILD_DIR)/probes/typed-execution.bc" "$(BUILD_DIR)/vm/test_typed_execution"
	node tests/typed_nested_invocation.cjs "$(BUILD_DIR)/probes/typed-execution.bc"
	node tests/typed_destructuring.cjs "$(BUILD_DIR)/probes/typed-execution.bc" "$(BUILD_DIR)/vm/test_typed_execution" "$(BUILD_DIR)/fault/test_faults"
	node tests/typed_source_generics.cjs "$(BUILD_DIR)/probes/typed-execution.bc" "$(BUILD_DIR)/vm/test_typed_execution" "$(BUILD_DIR)/fault/test_faults"
	node tests/typed_conversions.cjs "$(BUILD_DIR)/probes/typed-execution.bc" "$(BUILD_DIR)/vm/test_typed_execution" "$(BUILD_DIR)/fault/test_faults"
	node tests/typed_collections.cjs "$(BUILD_DIR)/probes/typed-execution.bc" "$(BUILD_DIR)/vm/test_typed_execution" "$(BUILD_DIR)/fault/test_faults"
	node tests/typed_map_set.cjs "$(BUILD_DIR)/probes/typed-execution.bc" "$(BUILD_DIR)/vm/test_typed_execution" "$(BUILD_DIR)/fault/test_faults"
	node tests/typed_variants.cjs "$(BUILD_DIR)/probes/typed-execution.bc" "$(BUILD_DIR)/vm/test_typed_execution" "$(BUILD_DIR)/fault/test_faults"
	node tests/typed_core_enums.cjs "$(BUILD_DIR)/probes/typed-execution.bc" "$(BUILD_DIR)/vm/test_typed_execution" "$(BUILD_DIR)/fault/test_faults"
	node tests/typed_boolean_chains.cjs "$(BUILD_DIR)/probes/typed-execution.bc"
	node tests/typed_operators.cjs "$(BUILD_DIR)/probes/typed-execution.bc" "$(BUILD_DIR)/vm/test_typed_execution" "$(BUILD_DIR)/fault/test_faults"
	node tests/typed_loops.cjs "$(BUILD_DIR)/probes/typed-execution.bc" "$(BUILD_DIR)/vm/test_typed_execution" "$(BUILD_DIR)/fault/test_faults"
	node tests/typed_pattern_loops.cjs "$(BUILD_DIR)/probes/typed-execution.bc" "$(BUILD_DIR)/vm/test_typed_execution" "$(BUILD_DIR)/fault/test_faults"
	node tests/typed_interpolation.cjs "$(BUILD_DIR)/probes/typed-execution.bc" "$(BUILD_DIR)/vm/test_typed_execution" "$(BUILD_DIR)/fault/test_faults"
	node tests/typed_core_methods.cjs "$(BUILD_DIR)/probes/typed-execution.bc" "$(BUILD_DIR)/vm/test_typed_execution" "$(BUILD_DIR)/fault/test_faults"
	node tests/typed_core_source.cjs "$(BUILD_DIR)/probes/typed-execution.bc" "$(BUILD_DIR)/vm/test_typed_execution" "$(BUILD_DIR)/fault/test_faults"
	node tests/typed_native_results.cjs "$(BUILD_DIR)/probes/typed-execution.bc" "$(BUILD_DIR)/vm/test_typed_execution" "$(BUILD_DIR)/fault/test_faults"
	node tests/typed_modules.cjs "$(BUILD_DIR)/probes/typed-execution.bc" "$(BUILD_DIR)/vm/test_typed_execution" "$(BUILD_DIR)/fault/test_faults"
	node tests/typed_constructors.cjs "$(BUILD_DIR)/probes/typed-execution.bc" "$(BUILD_DIR)/vm/test_typed_execution" "$(BUILD_DIR)/fault/test_faults"
	node tests/typed_snapshots.cjs "$(BUILD_DIR)/probes/typed-execution.bc" "$(BUILD_DIR)/vm/test_typed_execution" "$(BUILD_DIR)/fault/test_faults"
	node tests/typed_worker_source.cjs "$(BUILD_DIR)/probes/typed-execution.bc" "$(BUILD_DIR)/vm/test_typed_execution" "$(BUILD_DIR)/fault/test_faults"
	node tests/worker_application.cjs "$(BUILD_DIR)/probes/typed-execution.bc" "$(BUILD_DIR)/vm/test_modules" ./panack-vm

$(BUILD_DIR)/vm/test_snapshot: tests/unit/vm/snapshot.c $(VM_LIBRARY_OBJECTS)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(VM_WARNINGS) -Isrc/vm $(LDFLAGS) $< $(VM_LIBRARY_OBJECTS) -o $@ $(LDLIBS)

$(BUILD_DIR)/fault/test_snapshot: tests/unit/vm/snapshot.c $(BUILD_DIR)/fault/injection.o $(FAULT_OBJECTS)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(VM_WARNINGS) -Isrc/vm -DPANACK_TEST_INJECT -include tests/unit/vm/fault_injection.h $(LDFLAGS) $< $(FAULT_OBJECTS) $(BUILD_DIR)/fault/injection.o -o $@ $(LDLIBS)

.PHONY: snapshot-check
snapshot-check: $(BUILD_DIR)/vm/test_snapshot $(BUILD_DIR)/fault/test_snapshot
	$(BUILD_DIR)/vm/test_snapshot
	$(BUILD_DIR)/fault/test_snapshot

# Saved typed application fixture, also exercised by the isolated sanitizer VM shard.
.PHONY: worker-application-check
worker-application-check: $(BUILD_DIR)/vm/panack-vm $(BUILD_DIR)/vm/test_modules
	PANACK_PROBE_VM="$(abspath $(BUILD_DIR)/vm/panack-vm)" $(PROBE) --compile tests/runner/typed_execution.panack "$(BUILD_DIR)/probes/typed-execution.bc"
	node tests/worker_application.cjs "$(BUILD_DIR)/probes/typed-execution.bc" "$(BUILD_DIR)/vm/test_modules" "$(BUILD_DIR)/vm/panack-vm"

$(BUILD_DIR)/vm/test_disassemble: tests/unit/vm/disassemble.c $(VM_LIBRARY_OBJECTS)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(VM_WARNINGS) -Isrc/vm $(LDFLAGS) $< $(VM_LIBRARY_OBJECTS) -o $@ $(LDLIBS)

disassembly-check: $(BUILD_DIR)/vm/test_disassemble
	$(BUILD_DIR)/vm/test_disassemble

# Optional stage-specific process-launch diagnosis; never retries a failed launch.
$(BUILD_DIR)/experiments/process-launch: tests/experiments/process_launch/probe.c src/vm/host_capabilities.c $(VM_LIBRARY_OBJECTS)
	@mkdir -p "$(@D)"
	$(CC) $(CPPFLAGS) $(CFLAGS) $(VM_WARNINGS) -Isrc/vm $(LDFLAGS) $< $(filter-out $(BUILD_DIR)/vm/host_capabilities.o,$(VM_LIBRARY_OBJECTS)) -o "$@" $(LDLIBS)

.PHONY: html-source-coverage
html-source-coverage: native
	sh tests/html_source_coverage.sh "$(BUILD_DIR)/html-focused-coverage"

.PHONY: runtime-diagnostics-native-check
$(BUILD_DIR)/vm/test_failure_report: tests/unit/vm/failure_report.c $(VM_LIBRARY_OBJECTS)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(VM_WARNINGS) -Isrc/vm $(LDFLAGS) $< $(VM_LIBRARY_OBJECTS) -o $@ $(LDLIBS)
runtime-diagnostics-native-check: native $(BUILD_DIR)/vm/test_failure_report application-runner
	$(BUILD_DIR)/vm/test_failure_report

$(BUILD_DIR)/vm/test_failure_runner: $(VM_OBJECTS)
	$(CC) $(CFLAGS) $(LDFLAGS) $^ -o $@ $(LDLIBS)
