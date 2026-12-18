#!/usr/bin/env bash
# Install CI prerequisites without consulting unrelated runner package feeds.
set -euo pipefail
if [[ $# == 0 ]]; then echo 'usage: sudo bash scripts/ci_apt.sh PACKAGE...' >&2; exit 2; fi
for package in "$@"; do
    case "$package" in ''|-*|*[!a-z0-9+.-]*) echo "invalid package name: $package" >&2; exit 2 ;; esac
done
[[ $(id -u) == 0 ]] || { echo 'CI dependency installation requires root' >&2; exit 2; }
# Overrides support hermetic setup tests; workflows use the system defaults.
os_release=${CI_APT_OS_RELEASE:-/etc/os-release}
keyring=${CI_APT_KEYRING:-/usr/share/keyrings/ubuntu-archive-keyring.gpg}
[[ -r "$os_release" && -s "$keyring" ]] || { echo 'Ubuntu identity or archive keyring unavailable' >&2; exit 2; }
source "$os_release"
[[ ${ID:-} == ubuntu ]] || { echo 'CI dependency installation requires Ubuntu' >&2; exit 2; }
case ${VERSION_CODENAME:-} in jammy|noble) ;; *) echo 'Unsupported Ubuntu release for CI dependencies' >&2; exit 2 ;; esac
[[ $(dpkg --print-architecture) == amd64 ]] || { echo 'CI dependency installation requires amd64' >&2; exit 2; }
work=$(mktemp -d)
trap 'rm -r "$work"' EXIT
trap 'exit 130' HUP INT TERM
mkdir "$work/lists"
chmod 755 "$work" "$work/lists"
cat > "$work/ubuntu.list" <<SOURCES
deb [signed-by=$keyring] https://archive.ubuntu.com/ubuntu $VERSION_CODENAME main universe
deb [signed-by=$keyring] https://archive.ubuntu.com/ubuntu $VERSION_CODENAME-updates main universe
deb [signed-by=$keyring] https://security.ubuntu.com/ubuntu $VERSION_CODENAME-security main universe
SOURCES
chmod 644 "$work/ubuntu.list"
options=(
    -o "Dir::Etc::sourcelist=$work/ubuntu.list"
    -o 'Dir::Etc::sourceparts=-'
    -o "Dir::State::lists=$work/lists"
    -o 'Acquire::Retries=3'
    -o 'Acquire::http::Timeout=30'
    -o 'Acquire::https::Timeout=30'
    -o 'APT::Update::Error-Mode=any'
)
printf 'Installing CI dependencies from signed Ubuntu %s archives: %s\n' "$VERSION_CODENAME" "$*"
# Fail on any exhausted update error. Install must never use stale or third-party
# indexes, and signature verification remains enabled for both commands.
apt-get "${options[@]}" update
apt-get "${options[@]}" install --yes "$@"
