#!/usr/bin/env bash
set -e
cd "$(dirname "$0")/.."
. "$HOME/.nix-profile/etc/profile.d/nix.sh"
tmp=$(mktemp -d); trap 'rm -rf "$tmp"' EXIT
git archive HEAD | tar -x -C "$tmp"
nix --extra-experimental-features "nix-command flakes" build -L --no-link "path:$tmp"
