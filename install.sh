#!/usr/bin/env bash
# Zrud Code Installer
# One-liner install script

set -e

VERSION="${ZRUD_VERSION:-v1.0.0}"
OS="$(uname -s | tr '[:upper:]' '[:lower:]')"
ARCH="$(uname -m)"

case "$ARCH" in
    x86_64) ARCH="x86_64" ;;
    aarch64|arm64) ARCH="aarch64" ;;
    *) echo "Unsupported architecture: $ARCH"; exit 1 ;;
esac

case "$OS" in
    linux) PLATFORM="linux" ;;
    darwin) PLATFORM="macos" ;;
    *) echo "Unsupported OS: $OS"; exit 1 ;;
esac

ASSET="zrudc-${PLATFORM}-${ARCH}"
if [ "$OS" = "linux" ] || [ "$OS" = "macos" ]; then
    ASSET="zrudc-${PLATFORM}-x86_64"
fi

INSTALL_DIR="${ZRUD_INSTALL_DIR:-$HOME/.local/bin}"
mkdir -p "$INSTALL_DIR"

URL="https://github.com/Zrud-Code/zrud-code/releases/download/${VERSION}/${ASSET}"

echo "Downloading Zrud Code ${VERSION} for ${PLATFORM}-${ARCH}..."
curl -fsSL "$URL" -o "$INSTALL_DIR/zrudc"
chmod +x "$INSTALL_DIR/zrudc"

echo "Zrud Code installed to $INSTALL_DIR/zrudc"
echo "Add $INSTALL_DIR to your PATH if not already there."
echo "Run: zrudc --help"
