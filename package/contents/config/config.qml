import QtQuick
import org.kde.plasma.configuration

ConfigModel {
    ConfigCategory {
        name: i18n("Appearance")
        icon: "preferences-desktop-color"
        source: "configAppearance.qml"
    }
    ConfigCategory {
        name: i18n("Audio")
        icon: "audio-volume-high"
        source: "configAudio.qml"
    }
    ConfigCategory {
        name: i18n("Layout")
        icon: "transform-scale"
        source: "configLayout.qml"
    }
}
