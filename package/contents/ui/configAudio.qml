// SPDX-License-Identifier: MIT
import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import org.kde.kcmutils as KCM

KCM.SimpleKCM {
    id: page

    property alias cfg_bars: bars.value
    property alias cfg_framerate: framerate.value
    property alias cfg_autosens: autosens.checked
    property alias cfg_sensitivity: sensitivity.value
    property alias cfg_noiseReduction: noiseReduction.value
    property alias cfg_lowerCutoff: lowerCutoff.value
    property alias cfg_higherCutoff: higherCutoff.value
    property alias cfg_stereo: stereo.checked
    property alias cfg_monstercat: monstercat.checked
    property alias cfg_waves: waves.checked
    property string cfg_inputMethod
    property alias cfg_audioSource: audioSource.text

    component NumField: RowLayout {
        id: nf
        property int value
        property int from: 0
        property int to: 100
        property int stepSize: 1
        property string unit
        QQC2.SpinBox {
            editable: true
            from: nf.from
            to: nf.to
            stepSize: nf.stepSize
            value: nf.value
            onValueModified: nf.value = value
        }
        QQC2.Label {
            text: nf.unit
            visible: nf.unit.length > 0
            opacity: 0.7
        }
    }

    Kirigami.FormLayout {
        NumField {
            id: bars
            Kirigami.FormData.label: i18n("Bars:")
            from: 4
            to: 512
            unit: i18n("total across the widget")
        }
        NumField {
            id: framerate
            Kirigami.FormData.label: i18n("Frame rate:")
            from: 10
            to: 240
            unit: "fps"
        }
        QQC2.CheckBox {
            id: autosens
            Kirigami.FormData.label: i18n("Sensitivity:")
            text: i18n("Automatic")
        }
        NumField {
            id: sensitivity
            Kirigami.FormData.label: autosens.checked ? i18n("Starting sensitivity:") : i18n("Fixed sensitivity:")
            from: 10
            to: 1000
            stepSize: 10
            unit: "%"
        }
        NumField {
            id: noiseReduction
            Kirigami.FormData.label: i18n("Smoothing:")
            unit: i18n("(low = fast & jumpy, high = slow & smooth)")
        }
        QQC2.CheckBox {
            id: monstercat
            text: i18n("Monstercat-style smoothing")
        }
        QQC2.CheckBox {
            id: waves
            text: i18n("Wave smoothing")
        }
        QQC2.CheckBox {
            id: stereo
            text: i18n("Stereo (left channel | right channel)")
        }

        Item {
            Kirigami.FormData.isSection: true
            Kirigami.FormData.label: i18n("Frequency range")
        }
        NumField {
            id: lowerCutoff
            Kirigami.FormData.label: i18n("Lowest:")
            from: 20
            to: 1000
            stepSize: 10
            unit: "Hz"
        }
        NumField {
            id: higherCutoff
            Kirigami.FormData.label: i18n("Highest:")
            from: 1000
            to: 22000
            stepSize: 500
            unit: "Hz"
        }

        Item {
            Kirigami.FormData.isSection: true
            Kirigami.FormData.label: i18n("Input")
        }
        QQC2.ComboBox {
            id: method
            readonly property var methods: ["pipewire", "pulse", "alsa", "jack", "fifo"]
            Kirigami.FormData.label: i18n("Backend:")
            model: ["PipeWire", "PulseAudio", "ALSA", "JACK", "FIFO"]
            currentIndex: Math.max(0, methods.indexOf(page.cfg_inputMethod))
            onActivated: page.cfg_inputMethod = methods[currentIndex]
        }
        QQC2.TextField {
            id: audioSource
            Kirigami.FormData.label: i18n("Source:")
            placeholderText: "auto"
        }
        QQC2.Label {
            Layout.maximumWidth: Kirigami.Units.gridUnit * 22
            wrapMode: Text.Wrap
            opacity: 0.7
            text: i18n("\"auto\" follows whatever your default output device is. Everything here is passed straight to cava.")
        }
    }
}
