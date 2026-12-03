// SPDX-License-Identifier: MIT
import QtQuick
import QtQuick.Layouts
import org.kde.plasma.plasmoid
import org.kde.plasma.core as PlasmaCore
import org.kde.kirigami as Kirigami
import Wavebar

PlasmoidItem {
    id: root

    readonly property var cfg: Plasmoid.configuration
    readonly property bool vertical: Plasmoid.formFactor === PlasmaCore.Types.Vertical
    readonly property bool inPanel: vertical || Plasmoid.formFactor === PlasmaCore.Types.Horizontal
    readonly property bool mirrored: cfg.horizontalMode >= 2
    readonly property bool accent: cfg.colorMode === 5
    readonly property color accentColor: Kirigami.Theme.highlightColor

    preferredRepresentation: fullRepresentation
    Plasmoid.backgroundHints: PlasmaCore.Types.NoBackground
    Plasmoid.constraintHints: (inPanel && cfg.fillSpace) ? Plasmoid.CanFillArea : Plasmoid.NoHint

    // No hover tooltip unless something is wrong with the audio backend.
    toolTipMainText: cava.errorString.length > 0 ? i18n("Wavebar: audio backend problem") : ""
    toolTipSubText: cava.errorString

    CavaSource {
        id: cava
        active: true
        settings: ({
            // Mirrored layouts draw every value twice, so ask cava for half.
            bars: root.mirrored ? Math.max(2, Math.round(root.cfg.bars / 2)) : root.cfg.bars,
            framerate: root.cfg.framerate,
            autosens: root.cfg.autosens,
            sensitivity: root.cfg.sensitivity,
            noiseReduction: root.cfg.noiseReduction,
            lowerCutoff: root.cfg.lowerCutoff,
            higherCutoff: root.cfg.higherCutoff,
            stereo: root.cfg.stereo,
            monstercat: root.cfg.monstercat,
            waves: root.cfg.waves,
            inputMethod: root.cfg.inputMethod,
            source: root.cfg.audioSource,
            sleepTimer: 2
        })
    }

    fullRepresentation: Item {
        id: full

        readonly property int fixedLen: root.cfg.fillSpace ? root.cfg.minimumLength : root.cfg.length

        Layout.fillWidth: root.inPanel && !root.vertical && root.cfg.fillSpace
        Layout.fillHeight: root.vertical && root.cfg.fillSpace
        Layout.minimumWidth: !root.inPanel ? Kirigami.Units.gridUnit * 6 : (root.vertical ? -1 : fixedLen)
        Layout.minimumHeight: !root.inPanel ? Kirigami.Units.gridUnit * 2 : (root.vertical ? fixedLen : -1)
        Layout.preferredWidth: !root.inPanel ? Kirigami.Units.gridUnit * 24 : (root.vertical ? -1 : fixedLen)
        Layout.preferredHeight: !root.inPanel ? Kirigami.Units.gridUnit * 6 : (root.vertical ? fixedLen : -1)
        Layout.maximumWidth: (root.inPanel && !root.vertical && !root.cfg.fillSpace) ? root.cfg.length : Number.POSITIVE_INFINITY
        Layout.maximumHeight: (root.vertical && !root.cfg.fillSpace) ? root.cfg.length : Number.POSITIVE_INFINITY

        Item {
            id: canvas
            anchors.centerIn: parent
            // Vertical panels: draw horizontally, then rotate.
            width: root.vertical ? parent.height : parent.width
            height: root.vertical ? parent.width : parent.height
            rotation: root.vertical ? -90 : 0

            opacity: (root.cfg.fadeWhenSilent && cava.silent) ? 0 : root.cfg.opacity / 100
            Behavior on opacity {
                NumberAnimation { duration: cava.silent ? 600 : 120; easing.type: Easing.OutQuad }
            }

            SpectrumItem {
                id: spectrum
                anchors.fill: parent
                anchors.leftMargin: root.cfg.paddingStart
                anchors.rightMargin: root.cfg.paddingEnd
                anchors.topMargin: root.cfg.paddingEdge
                anchors.bottomMargin: root.cfg.paddingEdge
                source: cava

                settings: ({
                    style: root.cfg.style,
                    alignment: root.cfg.alignment,
                    horizontalMode: root.cfg.horizontalMode,
                    spacing: root.cfg.spacing,
                    radius: root.cfg.radius,
                    lineWidth: root.cfg.lineWidth,
                    blockHeight: root.cfg.blockHeight,
                    blockGap: root.cfg.blockGap,
                    smooth: root.cfg.smooth,
                    fillOpacity: root.cfg.fillOpacity / 100,
                    heightScale: root.cfg.heightScale / 100,
                    minHeight: root.cfg.minHeight,
                    peaks: root.cfg.peaks,
                    peakHeight: root.cfg.peakHeight,
                    peakFall: root.cfg.peakFall / 100,
                    peakHold: root.cfg.peakHold / 1000,
                    colorMode: root.accent ? 2 : root.cfg.colorMode,
                    color1: root.accent ? Qt.darker(root.accentColor, 1.5) : root.cfg.color1,
                    color2: root.accent ? root.accentColor : root.cfg.color2,
                    color3: root.accent ? Qt.lighter(root.accentColor, 1.35) : root.cfg.color3,
                    useColor3: root.accent ? true : root.cfg.useColor3,
                    rainbowStart: root.cfg.rainbowStart,
                    rainbowSpan: root.cfg.rainbowSpan,
                    rainbowSaturation: root.cfg.rainbowSaturation / 100,
                    rainbowBrightness: root.cfg.rainbowBrightness / 100,
                    hueSpeed: root.cfg.hueSpeed,
                    edgeFade: root.cfg.edgeFade / 100,
                    glow: root.cfg.glow,
                    glowSize: root.cfg.glowSize,
                    glowStrength: root.cfg.glowStrength / 100
                })
            }
        }

        Kirigami.Icon {
            // Visible only when cava can't run; hover for the reason.
            anchors.centerIn: parent
            width: Math.min(parent.height, Kirigami.Units.iconSizes.smallMedium)
            height: width
            source: "dialog-warning"
            visible: cava.errorString.length > 0
        }
    }
}
