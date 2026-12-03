// SPDX-License-Identifier: MIT
import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import org.kde.kcmutils as KCM
import org.kde.kquickcontrols as KQControls

KCM.SimpleKCM {
    id: page

    property alias cfg_style: styleBox.currentIndex
    property alias cfg_alignment: alignBox.currentIndex
    property alias cfg_horizontalMode: hmode.currentIndex
    property alias cfg_spacing: spacingField.value
    property alias cfg_radius: radiusField.value
    property alias cfg_lineWidth: lineWidth.value
    property alias cfg_blockHeight: blockHeight.value
    property alias cfg_blockGap: blockGap.value
    property alias cfg_smooth: smoothCurve.checked
    property alias cfg_fillOpacity: fillOpacity.value
    property alias cfg_heightScale: heightScale.value
    property alias cfg_minHeight: minHeight.value

    property alias cfg_peaks: peaks.checked
    property alias cfg_peakHeight: peakHeight.value
    property alias cfg_peakFall: peakFall.value
    property alias cfg_peakHold: peakHold.value

    property alias cfg_colorMode: colorMode.currentIndex
    property alias cfg_color1: color1.color
    property alias cfg_color2: color2.color
    property alias cfg_color3: color3.color
    property alias cfg_useColor3: useColor3.checked
    property alias cfg_rainbowStart: rainbowStart.value
    property alias cfg_rainbowSpan: rainbowSpan.value
    property alias cfg_rainbowSaturation: rainbowSaturation.value
    property alias cfg_rainbowBrightness: rainbowBrightness.value
    property alias cfg_hueSpeed: hueSpeed.value

    property alias cfg_opacity: opacityField.value
    property alias cfg_edgeFade: edgeFade.value
    property alias cfg_glow: glow.checked
    property alias cfg_glowSize: glowSize.value
    property alias cfg_glowStrength: glowStrength.value
    property alias cfg_fadeWhenSilent: fadeWhenSilent.checked

    readonly property bool barLike: styleBox.currentIndex <= 1
    readonly property int mode: colorMode.currentIndex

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
        Item {
            Kirigami.FormData.isSection: true
            Kirigami.FormData.label: i18n("Shape")
        }
        QQC2.ComboBox {
            id: styleBox
            Kirigami.FormData.label: i18n("Style:")
            model: [i18n("Bars"), i18n("Blocks (LED meter)"), i18n("Line"), i18n("Filled wave")]
        }
        QQC2.ComboBox {
            id: alignBox
            Kirigami.FormData.label: i18n("Grow from:")
            model: [i18n("Bottom"), i18n("Top"), i18n("Center (mirrored)")]
        }
        QQC2.ComboBox {
            id: hmode
            Kirigami.FormData.label: i18n("Layout:")
            model: [i18n("Bass on the left"), i18n("Bass on the right"), i18n("Bass in the center"), i18n("Bass at both edges")]
        }
        NumField {
            id: spacingField
            Kirigami.FormData.label: i18n("Gap between bars:")
            to: 20
            unit: "px"
            visible: page.barLike
        }
        NumField {
            id: radiusField
            Kirigami.FormData.label: i18n("Corner radius:")
            to: 20
            unit: "px"
            visible: page.barLike
        }
        NumField {
            id: blockHeight
            Kirigami.FormData.label: i18n("Block height:")
            from: 1
            to: 20
            unit: "px"
            visible: styleBox.currentIndex === 1
        }
        NumField {
            id: blockGap
            Kirigami.FormData.label: i18n("Block gap:")
            to: 10
            unit: "px"
            visible: styleBox.currentIndex === 1
        }
        NumField {
            id: lineWidth
            Kirigami.FormData.label: i18n("Line width:")
            from: 1
            to: 12
            unit: "px"
            visible: !page.barLike
        }
        QQC2.CheckBox {
            id: smoothCurve
            text: i18n("Smooth curve")
            visible: !page.barLike
        }
        NumField {
            id: fillOpacity
            Kirigami.FormData.label: i18n("Fill opacity:")
            unit: "%"
            visible: styleBox.currentIndex === 3
        }
        NumField {
            id: heightScale
            Kirigami.FormData.label: i18n("Max height:")
            from: 5
            unit: "%"
        }
        NumField {
            id: minHeight
            Kirigami.FormData.label: i18n("Idle line height:")
            to: 10
            unit: i18n("px (0 = invisible when quiet)")
        }

        Item {
            Kirigami.FormData.isSection: true
            Kirigami.FormData.label: i18n("Peaks")
            visible: page.barLike
        }
        QQC2.CheckBox {
            id: peaks
            text: i18n("Show falling peak caps")
            visible: page.barLike
        }
        NumField {
            id: peakHeight
            Kirigami.FormData.label: i18n("Cap height:")
            from: 1
            to: 10
            unit: "px"
            visible: page.barLike && peaks.checked
        }
        NumField {
            id: peakFall
            Kirigami.FormData.label: i18n("Fall speed:")
            from: 5
            to: 500
            stepSize: 5
            unit: i18n("% of height / s")
            visible: page.barLike && peaks.checked
        }
        NumField {
            id: peakHold
            Kirigami.FormData.label: i18n("Hold before falling:")
            to: 2000
            stepSize: 50
            unit: "ms"
            visible: page.barLike && peaks.checked
        }

        Item {
            Kirigami.FormData.isSection: true
            Kirigami.FormData.label: i18n("Colors")
        }
        QQC2.ComboBox {
            id: colorMode
            Kirigami.FormData.label: i18n("Color mode:")
            model: [i18n("Solid"), i18n("Gradient left → right"), i18n("Gradient bottom → top"), i18n("Rainbow"), i18n("By loudness"), i18n("Theme accent color")]
        }
        KQControls.ColorButton {
            id: color1
            Kirigami.FormData.label: page.mode === 0 ? i18n("Color:") : (page.mode === 2 ? i18n("Low color:") : (page.mode === 4 ? i18n("Quiet color:") : i18n("Start color:")))
            showAlphaChannel: true
            visible: page.mode <= 2 || page.mode === 4
        }
        KQControls.ColorButton {
            id: color2
            Kirigami.FormData.label: useColor3.checked ? i18n("Middle color:") : i18n("End color:")
            showAlphaChannel: true
            visible: page.mode === 1 || page.mode === 2 || page.mode === 4
        }
        KQControls.ColorButton {
            id: color3
            Kirigami.FormData.label: i18n("End color:")
            showAlphaChannel: true
            visible: (page.mode === 1 || page.mode === 2 || page.mode === 4) && useColor3.checked
        }
        QQC2.CheckBox {
            id: useColor3
            text: i18n("Use a third color")
            visible: page.mode === 1 || page.mode === 2 || page.mode === 4
        }
        NumField {
            id: rainbowStart
            Kirigami.FormData.label: i18n("Start hue:")
            to: 359
            unit: "°"
            visible: page.mode === 3
        }
        NumField {
            id: rainbowSpan
            Kirigami.FormData.label: i18n("Hue range:")
            from: -720
            to: 720
            stepSize: 10
            unit: i18n("° across the width (negative = reverse)")
            visible: page.mode === 3
        }
        NumField {
            id: rainbowSaturation
            Kirigami.FormData.label: i18n("Saturation:")
            unit: "%"
            visible: page.mode === 3
        }
        NumField {
            id: rainbowBrightness
            Kirigami.FormData.label: i18n("Brightness:")
            unit: "%"
            visible: page.mode === 3
        }
        NumField {
            id: hueSpeed
            Kirigami.FormData.label: i18n("Color cycling:")
            from: -360
            to: 360
            stepSize: 5
            unit: i18n("°/s (0 = off)")
        }

        Item {
            Kirigami.FormData.isSection: true
            Kirigami.FormData.label: i18n("Effects")
        }
        NumField {
            id: opacityField
            Kirigami.FormData.label: i18n("Opacity:")
            from: 5
            unit: "%"
        }
        NumField {
            id: edgeFade
            Kirigami.FormData.label: i18n("Fade at ends:")
            to: 50
            unit: i18n("% of width")
        }
        QQC2.CheckBox {
            id: glow
            Kirigami.FormData.label: i18n("Glow:")
            text: i18n("Enabled")
        }
        NumField {
            id: glowSize
            Kirigami.FormData.label: i18n("Glow size:")
            from: 1
            to: 30
            unit: "px"
            visible: glow.checked
        }
        NumField {
            id: glowStrength
            Kirigami.FormData.label: i18n("Glow strength:")
            from: 5
            to: 200
            stepSize: 5
            unit: "%"
            visible: glow.checked
        }
        QQC2.CheckBox {
            id: fadeWhenSilent
            text: i18n("Fade out when nothing is playing")
        }
    }
}
