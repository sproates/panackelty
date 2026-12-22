#!/bin/sh
# Network acceptance of the optional installer against the actual published release.
set -eu
root=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
node --test "$root/tests/installer_retry.test.cjs"
work=$(mktemp -d "${TMPDIR:-/tmp}/panack-installer-release.XXXXXX")
trap 'rm -rf "$work"' 0
trap 'exit 1' HUP INT TERM
extract() {
    awk -v marker="$1" '
      $0 == "<!-- " marker "-begin -->" { capture=1; starts++; next }
      $0 == "<!-- " marker "-end -->" { capture=0; ends++; next }
      capture && !/^```/ { print }
      END { if (starts != 1 || ends != 1 || capture) exit 1 }
    ' "$root/docs/guides/INSTALLATION.md" > "$2"
}
HOME="$work/home with spaces"
export HOME
unset SUDO_USER
sh "$root/scripts/install.sh" --no-configure-path
sh "$root/scripts/install.sh" --no-configure-path --version 0.1.0-alpha.17
extract quick-start-program "$work/hello.panack"
extract quick-start-output "$work/expected"
extract release-install-commands "$work/commands"
# Run the identical README program/workflow through the installer-owned command.
sed 's|\./panackelty/bin/panack|"$HOME/.local/bin/panack"|g' "$work/commands" > "$work/installed-commands"
cd "$work"
sh -eu installed-commands > actual 2> errors
test ! -s errors
cmp expected actual
cat actual
# Verify public discovery and official acquisition without changing selection.
"$HOME/.local/bin/panack" toolchain list --available --channel alpha > available
grep -F '0.1.0-alpha.17' available
"$HOME/.local/bin/panack" toolchain install 0.1.0-alpha.17
"$HOME/.local/bin/panack" toolchain install 0.1.0-alpha.17 --offline
"$HOME/.local/bin/panack" toolchain update 0.1.0-alpha.17 --offline
# A pre-manager release must not replace an active protected installation.
if sh "$root/scripts/install.sh" --no-configure-path --version 0.1.0-alpha.11 > downgrade.log 2>&1; then
    echo 'incompatible downgrade unexpectedly succeeded' >&2
    exit 1
fi
grep -F 'runtime lacks the active management protocol; nothing selected' downgrade.log
"$HOME/.local/bin/panack" --version > retained-version
head -n 1 expected > expected-version
cmp expected-version retained-version
if sh "$root/scripts/install.sh" --uninstall > uninstall.log 2>&1; then
    echo 'managed whole-install removal unexpectedly succeeded' >&2
    exit 1
fi
grep -F 'managed generations require reference-aware removal' uninstall.log
"$HOME/.local/bin/panack" --version > retained-version
cmp expected-version retained-version
# Exercise the public alpha.16-to-alpha.17 migration from a fresh legacy home.
HOME="$work/legacy home with spaces"
export HOME
sh "$root/scripts/install.sh" --no-configure-path --version 0.1.0-alpha.16
sh "$root/scripts/install.sh" --no-configure-path --migrate-managed-state
sh -eu installed-commands > migrated-actual 2> migrated-errors
test ! -s migrated-errors
cmp expected migrated-actual
if sh "$root/scripts/install.sh" --uninstall > uninstall.log 2>&1; then
    echo 'managed whole-install removal unexpectedly succeeded' >&2
    exit 1
fi
grep -F 'managed generations require reference-aware removal' uninstall.log
"$HOME/.local/bin/panack" --version > retained-version
cmp expected-version retained-version
printf '%s\n' 'Published-release installer acceptance: ok'
