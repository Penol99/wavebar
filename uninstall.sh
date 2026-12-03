#!/usr/bin/env bash
# Remove Wavebar. Take the widget off your panel first (right-click > Remove).
set -euo pipefail
kpackagetool6 -t Plasma/Applet -r local.wavebar || true
rm -rf "$HOME/.local/lib/qt6/qml/Wavebar"
rm -f "$HOME/.config/systemd/user/plasma-plasmashell.service.d/wavebar.conf"
systemctl --user daemon-reload
echo "Wavebar removed. Restart plasmashell: systemctl --user restart plasma-plasmashell.service"
