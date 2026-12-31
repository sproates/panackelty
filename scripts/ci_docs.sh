# Explicitly informational files. README.md is eligible only when its changes
# are confined to a marked positioning or coverage-publication block; other
# README edits retain package validation unless the narrow link-only comparison passes.
ci_informational_doc() {
    case "$1" in
        # Teaching indexes are prose, not executable fixtures or package manifests.
        docs/guides/EXAMPLES.md|docs/guides/API_RECIPES.md|src/stdlib/README.md|\
        examples/README.md|examples/network/README.md|examples/state/README.md|\
        examples/tools/developer_tools/README.md|\
        examples/network/http_server/README.md|examples/network/http_contextual_server/README.md|\
        examples/network/http_server_lifecycle/README.md|examples/network/http_uptime/README.md|\
        examples/network/http_diagnostic_client/README.md|examples/network/http_state_closure/README.md|\
        examples/network/http_state_contextual/README.md|examples/html/crawl_site/README.md|\
        examples/html/crawl_catalogue/README.md|examples/html/extract_by_id/README.md|\
        examples/html/extract_products/README.md|examples/html/extract_sections/README.md|\
        examples/html/extract_url/README.md) return 0 ;;
        docs/reference/README.md|docs/guides/README.md|docs/design/README.md) return 0 ;;
        docs/reference/*.md|docs/guides/*.md|docs/design/*.md) return 1 ;;
        LICENSE|README.md|CHANGELOG.md|editors/vscode/RELEASE.md|ROADMAP.md|ARCHITECTURE.md|SELF_HOSTING.md|RELEASE_POLICY.md|docs/internals/ARCHITECTURE.md|docs/internals/SELF_HOSTING.md|docs/releases/RELEASE_POLICY.md|docs/README.md|docs/NEXT_RELEASE_STATUS.md|docs/CONTRIBUTOR_CODING_STANDARD.md|docs/MODULE_PACKAGE_DESIGN.md|docs/SOURCE_COVERAGE_BASELINE.md|docs/ROADMAP_PROCESS.md|docs/internals/*.md|docs/history/*.md|docs/roadmap/*.md|docs/releases/*.md|docs/assets/README.md|tests/README.md|tests/COVERAGE.md|tests/VALIDATION_PROFILE.md|CONTRIBUTING.md|SECURITY.md|docs/roadmap/ROADMAP_PROCESS.md|.github/pull_request_template.md) return 0 ;;
        *) return 1 ;;
    esac
}

# Strip only the explicitly bounded informational blocks. Historical/unmarked
# versions use the first executable README section as the positioning boundary.
ci_readme_without_informational_copy() {
    awk '
        BEGIN {
            begin = "<!-- validation:positioning-copy-begin -->"
            end = "<!-- validation:positioning-copy-end -->"
            coverage_begin = "<!-- validation:coverage-publication-copy-begin -->"
            coverage_end = "<!-- validation:coverage-publication-copy-end -->"
            coverage_legacy_begin = "Browse the [public native VM coverage report]"
            coverage_legacy_end = "Direct bytecode/verification coverage runs in"
            boundary = "## Exact fractions and Unit"
        }
        {
            lines[NR] = $0
            if ($0 == begin) { begins++; begin_line = NR }
            if ($0 == end) { ends++; end_line = NR }
            if ($0 == coverage_begin) { coverage_begins++; coverage_begin_line = NR }
            if ($0 == coverage_end) { coverage_ends++; coverage_end_line = NR }
            if (index($0, coverage_legacy_begin) == 1) { legacy_coverage_begins++; legacy_coverage_begin_line = NR }
            if (index($0, coverage_legacy_end) == 1) { legacy_coverage_ends++; legacy_coverage_end_line = NR }
            if ($0 == boundary || $0 == "## Get started") { boundaries++; boundary_line = NR }
        }
        END {
            if (boundaries != 1) exit 2
            if (coverage_begins > 1 || coverage_ends > 1 || coverage_begins != coverage_ends ||
                (coverage_begins == 1 && coverage_begin_line >= coverage_end_line)) exit 2
            if (coverage_begins == 0 && (legacy_coverage_begins != legacy_coverage_ends ||
                legacy_coverage_begins > 1 ||
                (legacy_coverage_begins == 1 && legacy_coverage_begin_line >= legacy_coverage_end_line))) exit 2
            if (coverage_begins == 0 && legacy_coverage_begins == 1) {
                coverage_begin_line = legacy_coverage_begin_line - 1
                coverage_end_line = legacy_coverage_end_line - 1
            }
            if (begins == 1 && ends == 1 && begin_line < end_line && end_line < boundary_line) {
                for (i = 1; i <= NR; i++)
                    if ((i < begin_line || i > end_line) &&
                        !((coverage_begins == 1 || legacy_coverage_begins == 1) &&
                          i >= coverage_begin_line && i <= coverage_end_line)) print lines[i]
                exit 0
            }
            if (begins == 0 && ends == 0) {
                for (i = boundary_line; i <= NR; i++)
                    if (!((coverage_begins == 1 || legacy_coverage_begins == 1) &&
                          i >= coverage_begin_line && i <= coverage_end_line)) print lines[i]
                exit 0
            }
            exit 2
        }
    '
}

# Arguments: base revision, head revision, and optional `worktree` mode. For
# local selection compare the base with both the index and working-tree file so
# an unsafe staged edit cannot be hidden by a later unstaged reversal.
ci_readme_informational_only() {
    local base=$1 head=$2 mode=${3-commit} temporary current
    temporary=$(mktemp -d) || return 1
    if ! git show "$base:README.md" > "$temporary/base" 2>/dev/null ||
       ! ci_readme_without_informational_copy < "$temporary/base" > "$temporary/base.rest"; then
        rm -rf "$temporary"
        return 1
    fi
    if [[ "$mode" == worktree ]]; then
        if ! git show :README.md > "$temporary/index" 2>/dev/null ||
           ! cp README.md "$temporary/worktree"; then
            rm -rf "$temporary"
            return 1
        fi
        for current in index worktree; do
            if ! ci_readme_without_informational_copy < "$temporary/$current" > "$temporary/$current.rest" ||
               ! cmp -s "$temporary/base.rest" "$temporary/$current.rest"; then
                rm -rf "$temporary"
                return 1
            fi
        done
    else
        if ! git show "$head:README.md" > "$temporary/head" 2>/dev/null ||
           ! ci_readme_without_informational_copy < "$temporary/head" > "$temporary/head.rest" ||
           ! cmp -s "$temporary/base.rest" "$temporary/head.rest"; then
            rm -rf "$temporary"
            return 1
        fi
    fi
    rm -rf "$temporary"
    return 0
}

# Existing docs may change local Markdown destinations without changing their
# prose or examples. Existing benchmark headers may update their document path.
# New files, inline/fenced code, unknown inputs and staged reversals fail closed.
ci_doc_links_only() {
    local base=$1 head=$2 path=$3 mode=${4-commit} kind temporary current revision
    if [[ "$path" != README.md ]] && ci_informational_doc "$path"; then return 1; fi
    case "$path" in
        README.md|bootstrap/README.md|docs/guides/*.md|docs/reference/*.md|docs/design/*.md|docs/internals/*.md|src/compiler/README.md|src/stdlib/README.md|src/vm/README.md|src/vm/VALUE_MODEL.md) kind=markdown ;;
        tests/benchmarks/vm_concat.c|tests/benchmarks/vm_collection_lookup.c) kind=comment ;;
        *) return 1 ;;
    esac
    temporary=$(mktemp -d) || return 1
    if ! git show "$base:$path" > "$temporary/base" 2>/dev/null; then
        rm -rf "$temporary"; return 1
    fi
    if [[ "$mode" == worktree ]]; then
        if ! git show ":$path" > "$temporary/index" 2>/dev/null ||
           ! cp "$path" "$temporary/worktree"; then
            rm -rf "$temporary"; return 1
        fi
        current='base index worktree'
    else
        if ! git show "$head:$path" > "$temporary/head" 2>/dev/null; then
            rm -rf "$temporary"; return 1
        fi
        current='base head'
    fi
    for current in $current; do
        # Do not normalise binary data or silently repair a missing final newline.
        LC_ALL=C tr -d '\000' < "$temporary/$current" > "$temporary/text"
        if ! cmp -s "$temporary/text" "$temporary/$current" ||
           [[ $(tail -c 1 "$temporary/$current" | od -An -tu1 | tr -d ' ') != 10 ]] ||
           ! awk -v kind="$kind" -f "$script_dir/ci_doc_links.awk" "$temporary/$current" > "$temporary/$current.normal"; then
            rm -rf "$temporary"; return 1
        fi
        if [[ "$current" != base ]] && ! cmp -s "$temporary/base" "$temporary/$current"; then
            revision=$current
            [[ "$current" == head ]] && revision=$head
            if ! ci_doc_link_targets_valid "$temporary/$current" "$path" "$revision" "$kind"; then
                rm -rf "$temporary"; return 1
            fi
        fi
        if ! cmp -s "$temporary/base.normal" "$temporary/$current.normal"; then
            rm -rf "$temporary"; return 1
        fi
    done
    rm -rf "$temporary"
    return 0
}

ci_doc_link_targets_valid() {
    local text=$1 path=$2 revision=$3 kind=$4 target resolved entry
    local links
    links=$(mktemp) || return 1
    if [[ "$kind" == comment ]]; then
        sed -n '1s@^.*see \(docs/[A-Za-z0-9_/-]*\.md\)\. \*/$@\1@p' "$text" > "$links"
    else
        awk -f "$script_dir/doc_links.awk" "$text" > "$links" || { rm -f "$links"; return 1; }
    fi
    while IFS= read -r target; do
        case "$target" in \#*|https://*|http://*|mailto:*) continue ;; esac
        target=${target%%#*}
        [[ -n "$target" ]] || continue
        [[ "$path" == */* && "$kind" != comment ]] && target="${path%/*}/$target"
        if ! resolved=$(printf '%s\n' "$target" | awk '
            { n=split($0,a,"/"); top=0;
              for(i=1;i<=n;i++) {
                if(a[i]=="" || a[i]==".") continue;
                if(a[i]=="..") { if(!top) exit 1; top--; }
                else stack[++top]=a[i];
              }
              for(i=1;i<=top;i++) printf "%s%s",(i==1?"":"/"),stack[i]; print "";
            }'); then rm -f "$links"; return 1; fi
        if [[ "$revision" == worktree ]]; then
            [[ -f "$resolved" && ! -L "$resolved" ]] || { rm -f "$links"; return 1; }
        elif [[ "$revision" == index ]]; then
            entry=$(git --literal-pathspecs ls-files --stage -- "$resolved")
            [[ "$entry" == '100644 '* ]] || { rm -f "$links"; return 1; }
        else
            entry=$(git --literal-pathspecs ls-tree "$revision" -- "$resolved")
            [[ "$entry" == '100644 '* ]] || { rm -f "$links"; return 1; }
        fi
    done < "$links"
    rm -f "$links"
}

# Link validation is broader than permission to skip product validation.
ci_link_checked_doc() {
    case "$1" in docs/*.md) return 0 ;; *) ci_informational_doc "$1" ;; esac
}
