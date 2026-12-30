#!/bin/sh
# Scope CI authentication to official release discovery; archives stay public.
set -eu
[ "$#" -gt 0 ] || { echo 'usage: ci_published_transport.sh COMMAND [ARGUMENT ...]' >&2; exit 2; }
[ -n "${GH_TOKEN:-}" ] || { echo 'published transport requires the job-scoped GH_TOKEN' >&2; exit 2; }
PANACK_PUBLISHED_CURL=$(command -v curl)
export PANACK_PUBLISHED_CURL
transport=$(mktemp -d "${TMPDIR:-/tmp}/panack-published-transport.XXXXXX")
trap 'rm -rf "$transport"' 0
trap 'exit 1' HUP INT TERM
cat > "$transport/curl" <<'CURL'
#!/bin/sh
set -eu
api=false
urls=0
for argument do
    case "$argument" in
        http://*|https://*) urls=$((urls + 1)) ;;
    esac
    case "$argument" in
        'https://api.github.com/repos/sproates/panackelty/releases?per_page=25&page='*)
            page=${argument##*page=}
            case "$page" in ''|*[!0-9]*) ;; *) api=true ;; esac ;;
    esac
done
if [ "$api" = true ]; then
    [ "$urls" -eq 1 ] || { echo 'refusing mixed authenticated discovery URLs' >&2; exit 2; }
    # Do not forward credentials through API redirects or a user's curl config.
    exec "$PANACK_PUBLISHED_CURL" --disable "$@" --max-redirs 0 --header "Authorization: Bearer $GH_TOKEN"
fi
exec "$PANACK_PUBLISHED_CURL" "$@"
CURL
chmod 700 "$transport/curl"
PATH="$transport:$PATH" "$@"
