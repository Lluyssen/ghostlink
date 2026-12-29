#!/usr/bin/env bash
# Removes the GhostLink program files. Your VPN profiles stay in
# NetworkManager; pass --purge to also delete GhostLink's settings and
# its copies of the profile files (~/.local/share/ghostlink).
set -euo pipefail
PREFIX="${PREFIX:-$HOME/.local}"
SUDO=""
[[ -w "$PREFIX" || "$PREFIX" == "$HOME"* ]] || SUDO="sudo"

$SUDO rm -f "$PREFIX/bin/ghostlink" \
    "$PREFIX/share/applications/io.github.lluyssen.GhostLink.desktop" \
    "$PREFIX/share/icons/hicolor/scalable/apps/ghostlink.svg"
rm -f "$HOME/.config/autostart/io.github.lluyssen.GhostLink.desktop"

if [[ "${1:-}" == "--purge" ]]; then
    rm -rf "$HOME/.config/ghostlink" "$HOME/.local/share/ghostlink"
    echo "Réglages et copies des profils supprimés."
    echo "Les connexions restent dans NetworkManager (nmcli connection delete <nom> pour les retirer)."
fi
echo "GhostLink désinstallé."
