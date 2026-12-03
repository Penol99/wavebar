# Wavebar

A lightweight audio spectrum widget for KDE Plasma 6 panels. It fills the free space in the panel.

![Wavebar styles: bars, blocks, line and filled wave, with glow](screenshots/styles.png)

In a panel, filling the space between the task manager and the system tray:

![Wavebar in a Plasma panel](screenshots/panel.png)

- **Backend:** a small C++ QML plugin runs `cava` (raw ASCII output) and reads only the newest frame, so no lag builds up. There's no Python or websocket server. cava gets `PR_SET_PDEATHSIG`, so it dies if plasmashell does.
- **Renderer:** one vertex-coloured triangle mesh, drawn in a single scene-graph draw call with no custom shaders. It only repaints when the data changes. During silence cava sleeps (`sleep_timer`) and nothing redraws.
- **Glow:** optional. Feathered halo rings drawn into the same mesh with near-additive blending. No offscreen layer and no blur pass.

Measured on this box at 60 fps: cava ~1 % CPU / 15 MB, plasmashell ~3 % of one core while animating.

## Install / update

```sh
./install.sh            # build, install for this user, restart plasmashell
./install.sh --no-restart
```

Installs:
- `~/.local/lib/qt6/qml/Wavebar/` – the C++ QML plugin
- `~/.local/share/plasma/plasmoids/local.wavebar/` – the widget
- `~/.config/systemd/user/plasma-plasmashell.service.d/wavebar.conf` – sets `QML_IMPORT_PATH` so plasmashell can find the plugin

After a big Qt update, if the widget shows an error instead of bars, run `./install.sh` again to rebuild against the new Qt.

Add it with right-click panel → Add Widgets → "Wavebar". So that it gets the empty space, turn off
**Task Manager → Configure → Fill free space on panel**. Otherwise the two widgets split the space.

## Options

- **Appearance:** style (bars / LED blocks / line / filled wave), grow from (bottom / top / center mirrored), bass layout (left / right / center / edges), gaps, corner radius, peak caps (height / fall / hold), colors (solid, horizontal or vertical gradient, rainbow, by loudness, theme accent; 2–3 colors with alpha), color cycling, opacity, end fade, glow, fade when silent.
- **Audio:** bar count, fps, sensitivity, smoothing (noise reduction / monstercat / waves), stereo, frequency range, cava input backend and source.
- **Layout:** fill free space vs fixed length, minimum length, padding.

## Uninstall

Remove the widget from the panel, then run `./uninstall.sh`.
