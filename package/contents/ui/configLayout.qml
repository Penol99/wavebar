// SPDX-License-Identifier: MIT
import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import org.kde.kcmutils as KCM

KCM.SimpleKCM {
    id: page

    property alias cfg_fillSpace: fillSpace.checked
    property alias cfg_length: lengthField.value
    property alias cfg_minimumLength: minimumLength.value
    property alias cfg_paddingStart: paddingStart.value
    property alias cfg_paddingEnd: paddingEnd.value
    property alias cfg_paddingEdge: paddingEdge.value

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
        QQC2.CheckBox {
            id: fillSpace
            Kirigami.FormData.label: i18n("Size:")
            text: i18n("Fill the free space in the panel")
        }
        NumField {
            id: minimumLength
            Kirigami.FormData.label: i18n("Never smaller than:")
            from: 16
            to: 2000
            stepSize: 10
            unit: "px"
            visible: fillSpace.checked
        }
        NumField {
            id: lengthField
            Kirigami.FormData.label: i18n("Fixed length:")
            from: 16
            to: 4000
            stepSize: 10
            unit: "px"
            visible: !fillSpace.checked
        }
        QQC2.Label {
            Layout.maximumWidth: Kirigami.Units.gridUnit * 22
            wrapMode: Text.Wrap
            opacity: 0.7
            visible: fillSpace.checked
            text: i18n("Tip: if the task manager is also set to \"Fill free space on panel\", the two split the space. Turn that off in the task manager's settings so Wavebar gets all of it.")
        }

        Item {
            Kirigami.FormData.isSection: true
            Kirigami.FormData.label: i18n("Padding")
        }
        NumField {
            id: paddingStart
            Kirigami.FormData.label: i18n("Start:")
            to: 200
            unit: "px"
        }
        NumField {
            id: paddingEnd
            Kirigami.FormData.label: i18n("End:")
            to: 200
            unit: "px"
        }
        NumField {
            id: paddingEdge
            Kirigami.FormData.label: i18n("Top / bottom:")
            to: 40
            unit: "px"
        }
    }
}
