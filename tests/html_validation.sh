#!/bin/sh
# Sourced by HTML suites. Standalone invocations keep their original entry points.
# The group runner supplies one freshly compiled bundle for immutable test modules.
html_bundled() {
    [ -n "${PANACK_HTML_VALIDATION_BYTECODE:-}" ] || return 1
    case "$1" in
        html_text_corpus|html_pipeline|html_script_corpus|html_open_corpus|\
        html_structure|html_tree_corpus|html_extended_corpus|html_additional_corpus|\
        html_attributes|html_attribute_corpus|html_topology_slots|html_topology_tree|\
        html_tree_repair_profile|html_topology_profile|html_page_structure|\
        html_references_generate|generate_html_entities|\
        html_doctype_corpus|html_instruction_corpus|html_foreign_corpus|html_template_corpus|\
        html_frameset_corpus|html_fragment_corpus|html_noscript_corpus|html_select_profile|\
        html_foster_profile|html_table_profile|html_formatting_profile|html_identifiers|\
        html_noscript|html_end_tags|html_formatting|html_adoption|\
        html_markers|html_tables|html_foster|html_forms|\
        html_select|html_body|html_generic|html_head_recovery|\
        html_wrappers|html_doctypes|html_instructions|html_foreign|\
        html_templates|html_framesets|html_fragments|html_input|\
        html_queries|html_handles|html_recovered_preparation|html_document) return 0 ;;
        *) return 1 ;;
    esac
}
html_test_source() (
    if html_bundled "$1"; then
        "$panack" tests/html_validation.panack "$@"
    elif [ "$1" = generate_html_entities ]; then
        shift
        "$panack" scripts/generate_html_entities.panack "$@"
    elif [ "$1" = html_document ]; then
        "$panack" packages/html/src/document_test.panack
    else
        html_entry=tests/$1.panack
        shift
        "$panack" "$html_entry" "$@"
    fi
)
html_test_compile() {
    if html_bundled "$1"; then
        cp "$PANACK_HTML_VALIDATION_BYTECODE" "$2"
    elif [ "$1" = generate_html_entities ]; then
        "$panack" compile scripts/generate_html_entities.panack -o "$2"
    elif [ "$1" = html_document ]; then
        "$panack" compile packages/html/src/document_test.panack -o "$2"
    else
        "$panack" compile "tests/$1.panack" -o "$2"
    fi
}
html_test_saved() (
    html_case=$1
    html_artifact=$2
    shift 2
    if html_bundled "$html_case"; then
        "$panack" run "$html_artifact" "$html_case" "$@"
    else
        "$panack" run "$html_artifact" "$@"
    fi
)
html_test() (
    html_mode=$1
    shift
    case "$html_mode" in
        source) html_test_source "$@" ;;
        saved) html_test_saved "$@" ;;
        *) echo 'unknown HTML execution mode' >&2; exit 2 ;;
    esac
)
