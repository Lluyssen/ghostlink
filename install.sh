#!/usr/bin/env bash
# GhostLink — build and install (default: per-user, in ~/.local, no root needed).
#   ./install.sh                 build + install in ~/.local
#   PREFIX=/usr/local ./install.sh   system-wide install (uses sudo)
set -euo pipefail

cd "$(dirname "$0")"
PREFIX="${PREFIX:-$HOME/.local}"
BUILD_DIR="build"

need_pkgs=()
command -v cmake >/dev/null || need_pkgs+=(cmake)
command -v g++   >/dev/null || need_pkgs+=(build-essential)
command -v unzip >/dev/null || need_pkgs+=(unzip)
command -v nmcli >/dev/null || need_pkgs+=(network-manager)
if command -v dpkg >/dev/null; then
    dpkg -s qt6-base-dev >/dev/null 2>&1 || need_pkgs+=(qt6-base-dev)
    dpkg -s network-manager-openvpn >/dev/null 2>&1 || need_pkgs+=(network-manager-openvpn)
fi

if ((${#need_pkgs[@]})); then
    echo "Paquets manquants : ${need_pkgs[*]}"
    if command -v apt-get >/dev/null; then
        read -r -p "Les installer avec apt (sudo) ? [o/N] " answer
        if [[ "$answer" =~ ^[oOyY]$ ]]; then
            sudo apt-get install -y "${need_pkgs[@]}"
        else
            echo "Installez-les puis relancez ce script." >&2
            exit 1
        fi
    else
        echo "Installez l'équivalent pour votre distribution (Qt 6 Widgets, CMake, compilateur C++, unzip, NetworkManager + plugin OpenVPN)." >&2
        exit 1
    fi
fi

cmake -S . -B "$BUILD_DIR" -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX="$PREFIX"
cmake --build "$BUILD_DIR" -j"$(nproc)"
if [[ -x "$BUILD_DIR/ghostlink_tests" ]]; then
    (cd "$BUILD_DIR" && ctest --output-on-failure)
fi

if [[ -w "$PREFIX" || "$PREFIX" == "$HOME"* ]]; then
    cmake --install "$BUILD_DIR"
else
    sudo cmake --install "$BUILD_DIR"
fi

# Tray icon at every login (grey while the VPN is off). Skip with AUTOSTART=0.
if [[ "${AUTOSTART:-1}" == "1" ]]; then
    "$PREFIX/bin/ghostlink" --enable-autostart || true
fi

command -v update-desktop-database >/dev/null && \
    update-desktop-database "$PREFIX/share/applications" 2>/dev/null || true
command -v gtk-update-icon-cache >/dev/null && \
    gtk-update-icon-cache -q -t "$PREFIX/share/icons/hicolor" 2>/dev/null || true

echo
echo "GhostLink installé dans $PREFIX."
case ":$PATH:" in
    *":$PREFIX/bin:"*) echo "Lancez « ghostlink » ou cherchez GhostLink dans le menu des applications." ;;
    *) echo "Ajoutez $PREFIX/bin à votre PATH, ou lancez $PREFIX/bin/ghostlink." ;;
esac
