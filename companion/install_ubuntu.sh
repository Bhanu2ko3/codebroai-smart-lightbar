#!/usr/bin/env bash
# Installs CodeBro LightBar Pro Tray App, Autostart, and `lightbar` CLI on Ubuntu.
set -euo pipefail

COMPANION_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
chmod +x "${COMPANION_DIR}/tray_app.py" "${COMPANION_DIR}/lightbar" "${COMPANION_DIR}/hotkey.sh" "${COMPANION_DIR}/notify.sh"

# 1. Install CLI symlink into ~/.local/bin (no sudo required)
mkdir -p "${HOME}/.local/bin"
ln -sf "${COMPANION_DIR}/lightbar" "${HOME}/.local/bin/lightbar"

# 2. Desktop launcher in Ubuntu App Menu
mkdir -p "${HOME}/.local/share/applications"
cat << EOF > "${HOME}/.local/share/applications/codebro-lightbar.desktop"
[Desktop Entry]
Type=Application
Name=CodeBro LightBar Pro
Comment=Top-bar controller for Screen Ambilight, Music Sync, and Presets
Exec=/usr/bin/python3 ${COMPANION_DIR}/tray_app.py
Icon=display-brightness-symbolic
Terminal=false
Categories=Utility;
EOF

# 3. Autostart on Ubuntu login
mkdir -p "${HOME}/.config/autostart"
cp "${HOME}/.local/share/applications/codebro-lightbar.desktop" "${HOME}/.config/autostart/codebro-lightbar.desktop"

echo "Installed successfully!"
echo "- App Menu & Autostart: CodeBro LightBar Pro"
echo "- CLI Command: ${HOME}/.local/bin/lightbar (tray | screen | music | toggle | coding | cinema)"
