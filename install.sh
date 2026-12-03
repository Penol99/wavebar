#!/usr/bin/env bash
# Build + install Wavebar for the current user (no root needed).
#   ./install.sh            build, install, restart plasmashell
#   ./install.sh --no-restart
set -euo pipefail
cd "$(dirname "$(readlink -f "$0")")"

QML_ROOT="$HOME/.local/lib/qt6/qml"
DROPIN_DIR="$HOME/.config/systemd/user/plasma-plasmashell.service.d"

command -v cava >/dev/null || { echo "cava is not installed (pacman -S cava)"; exit 1; }

cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release >/dev/null
cmake --build build
cmake --install build >/dev/null
echo "QML module  -> $QML_ROOT/Wavebar"

if kpackagetool6 -t Plasma/Applet -s local.wavebar >/dev/null 2>&1; then
    kpackagetool6 -t Plasma/Applet -u package >/dev/null
else
    kpackagetool6 -t Plasma/Applet -i package >/dev/null
fi
echo "Plasmoid    -> ~/.local/share/plasma/plasmoids/local.wavebar"

# plasmashell only searches system QML paths; point it at the user one.
mkdir -p "$DROPIN_DIR"
cat > "$DROPIN_DIR/wavebar.conf" <<EOF
[Service]
Environment=QML_IMPORT_PATH=$QML_ROOT
EOF
systemctl --user daemon-reload
echo "Env drop-in -> $DROPIN_DIR/wavebar.conf"

if [[ "${1:-}" != "--no-restart" ]]; then
    systemctl --user restart plasma-plasmashell.service
    echo "plasmashell restarted"
fi
