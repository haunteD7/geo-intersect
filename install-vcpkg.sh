#!/usr/bin/env bash
#
# install-vcpkg.sh
# Installs vcpkg, runs "bootstrap-vcpkg.sh -disableMetrics", sets VCPKG_ROOT
# and adds vcpkg to PATH through the shell profile file.
#
# Usage:
#   ./install-vcpkg.sh
#   ./install-vcpkg.sh --dir "$HOME/tools/vcpkg"
#   ./install-vcpkg.sh --rc-file ~/.profile
#
set -euo pipefail

VCPKG_REPO="${VCPKG_REPO:-https://github.com/microsoft/vcpkg.git}"
VCPKG_DIR="${VCPKG_DIR:-$HOME/vcpkg}"
RC_FILE=""

BEGIN_MARK="# >>> vcpkg >>>"
END_MARK="# <<< vcpkg <<<"

info() { printf '\033[1;34m==>\033[0m %s\n' "$*"; }
warn() { printf '\033[1;33m!!!\033[0m %s\n' "$*" >&2; }
die()  { printf '\033[1;31mERR\033[0m %s\n' "$*" >&2; exit 1; }

usage() {
  cat <<'USAGE'
install-vcpkg.sh - install vcpkg and register VCPKG_ROOT / PATH

Usage:
  ./install-vcpkg.sh                    # install into ~/vcpkg
  ./install-vcpkg.sh --dir PATH         # custom install directory
  ./install-vcpkg.sh --rc-file FILE     # custom shell profile file
  ./install-vcpkg.sh --repo URL         # custom vcpkg git repository

Environment variables:
  VCPKG_DIR   install directory (default: ~/vcpkg)
  VCPKG_REPO  vcpkg repository URL
USAGE
  exit 0
}

while [ $# -gt 0 ]; do
  case "$1" in
    --dir|-d)   VCPKG_DIR="$2"; shift 2 ;;
    --rc-file)  RC_FILE="$2"; shift 2 ;;
    --repo)     VCPKG_REPO="$2"; shift 2 ;;
    -h|--help)  usage ;;
    *)          die "Unknown argument: $1 (see --help)" ;;
  esac
done

# --- dependency checks -------------------------------------------------------
[ -n "${HOME:-}" ] || die "HOME is not set."

# normalize the path (strip trailing slashes, keep the "/" root intact)
[ "$VCPKG_DIR" = "/" ] || VCPKG_DIR="${VCPKG_DIR%/}"

command -v git >/dev/null 2>&1 || die "git not found. Install git and try again."

for tool in curl tar; do
  command -v "$tool" >/dev/null 2>&1 || warn "'$tool' not found - bootstrap may fail."
done

# --- clone / update ----------------------------------------------------------
if [ -d "$VCPKG_DIR/.git" ]; then
  info "Existing repository found at $VCPKG_DIR - updating"
  git -C "$VCPKG_DIR" pull --ff-only
elif [ -e "$VCPKG_DIR" ]; then
  die "$VCPKG_DIR exists but is not a git repository. Remove it or pass --dir."
else
  info "Cloning vcpkg into $VCPKG_DIR"
  mkdir -p "$(dirname "$VCPKG_DIR")"
  git clone --depth 1 "$VCPKG_REPO" "$VCPKG_DIR"
fi

# --- bootstrap ---------------------------------------------------------------
chmod +x "$VCPKG_DIR/bootstrap-vcpkg.sh"
info "Running bootstrap-vcpkg.sh -disableMetrics"
"$VCPKG_DIR/bootstrap-vcpkg.sh" -disableMetrics

[ -x "$VCPKG_DIR/vcpkg" ] || die "Bootstrap finished but $VCPKG_DIR/vcpkg is missing."

# --- pick the profile file ---------------------------------------------------
if [ -z "$RC_FILE" ]; then
  case "$(basename "${SHELL:-/bin/bash}")" in
    zsh)  RC_FILE="$HOME/.zshrc" ;;
    bash) if [ -f "$HOME/.bashrc" ]; then RC_FILE="$HOME/.bashrc"; else RC_FILE="$HOME/.bash_profile"; fi ;;
    *)    RC_FILE="$HOME/.profile" ;;
  esac
fi

# --- write the profile block (idempotent) ------------------------------------
touch "$RC_FILE"

if grep -qF "$BEGIN_MARK" "$RC_FILE"; then
  info "Updating the existing vcpkg block in $RC_FILE"
  tmp="$(mktemp)"
  awk -v b="$BEGIN_MARK" -v e="$END_MARK" '
    $0 == b { skip = 1 }
    skip != 1 { print }
    $0 == e { skip = 0 }
  ' "$RC_FILE" > "$tmp"
  mv "$tmp" "$RC_FILE"
else
  info "Adding the vcpkg block to $RC_FILE"
fi

quoted_dir="$(printf '%q' "$VCPKG_DIR")"
{
  printf '\n%s\n' "$BEGIN_MARK"
  printf 'export VCPKG_ROOT=%s\n' "$quoted_dir"
  printf 'case ":$PATH:" in\n'
  printf '  *":$VCPKG_ROOT:"*) ;;\n'
  printf '  *) export PATH="$VCPKG_ROOT:$PATH" ;;\n'
  printf 'esac\n'
  printf '%s\n' "$END_MARK"
} >> "$RC_FILE"

# --- apply to the current process (for verification) -------------------------
export VCPKG_ROOT="$VCPKG_DIR"
case ":$PATH:" in
  *":$VCPKG_ROOT:"*) ;;
  *) export PATH="$VCPKG_ROOT:$PATH" ;;
esac

# --- verify ------------------------------------------------------------------
info "Verifying the installation"
"$VCPKG_DIR/vcpkg" version

cat <<EOF

Done.

  VCPKG_ROOT = $VCPKG_DIR
  PATH       += $VCPKG_DIR
  Profile    : $RC_FILE

To apply the settings in the current terminal, run:

  source "$RC_FILE"

(or just open a new terminal)
EOF
