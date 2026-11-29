/*
 * SPDX-License-Identifier: GPL-3.0-only
 * Pauta: listen while you write. A recording that plays together with the score (same point, same repeat,
 * slower in study mode without changing the pitch), so you can write the music down by ear.
 */
import QtQuick
import QtQuick.Layouts

import Muse.Ui
import Muse.UiComponents

import MuseScore.Playback

StyledPopupView {
    id: root

    property PlaybackToolBarModel playbackModel: null

    contentWidth: 320
    contentHeight: contentColumn.implicitHeight

    NavigationPanel {
        id: navPanel
        name: "PautaRefAudioPopup"
        section: root.navigationSection
        accessible.name: qsTrc("playback", "Listen while you write")
    }

    function secsText(secs) {
        var s = Math.round(secs * 10) / 10
        return s.toLocaleString(Qt.locale(), "f", 1) + " s"
    }

    ColumnLayout {
        id: contentColumn
        width: root.contentWidth
        spacing: 12

        RowLayout {
            Layout.fillWidth: true
            spacing: 8

            Rectangle { // accent strip, like the other Pauta cards
                Layout.preferredWidth: 4
                Layout.preferredHeight: 22
                color: ui.theme.accentColor
            }

            StyledTextLabel {
                Layout.fillWidth: true
                text: qsTrc("playback", "Listen while you write")
                font.family: "Pauta Titulo"
                font.pixelSize: 18
                font.weight: Font.Black
                font.capitalization: Font.AllUppercase
                horizontalAlignment: Text.AlignLeft
            }
        }

        StyledTextLabel {
            Layout.fillWidth: true
            text: qsTrc("playback", "Choose the recording of the song. It plays together with the score, at the same point, so you can write it down by ear.")
            wrapMode: Text.WordWrap
            horizontalAlignment: Text.AlignLeft
            opacity: 0.8
        }

        FlatButton {
            Layout.fillWidth: true
            visible: !root.playbackModel.refAudioHasFile
            accentButton: true
            icon: IconCode.AUDIO
            orientation: Qt.Horizontal
            text: qsTrc("playback", "Choose the recording…")

            navigation.panel: navPanel
            navigation.order: 1

            onClicked: {
                root.playbackModel.chooseRefAudio()
            }
        }

        // with a recording
        ColumnLayout {
            Layout.fillWidth: true
            visible: root.playbackModel.refAudioHasFile
            spacing: 12

            RowLayout {
                Layout.fillWidth: true
                spacing: 8

                StyledTextLabel {
                    Layout.fillWidth: true
                    text: root.playbackModel.refAudioName
                    font: ui.theme.bodyBoldFont
                    horizontalAlignment: Text.AlignLeft
                    elide: Text.ElideMiddle
                }

                FlatButton {
                    text: qsTrc("playback", "Change file")
                    orientation: Qt.Horizontal
                    minWidth: 0
                    navigation.panel: navPanel
                    navigation.order: 2
                    onClicked: root.playbackModel.chooseRefAudio()
                }

                FlatButton {
                    text: qsTrc("playback", "Remove")
                    orientation: Qt.Horizontal
                    minWidth: 0
                    navigation.panel: navPanel
                    navigation.order: 3
                    onClicked: root.playbackModel.removeRefAudio()
                }
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: 8

                StyledTextLabel {
                    Layout.fillWidth: true
                    text: qsTrc("playback", "Hear the recording")
                    horizontalAlignment: Text.AlignLeft
                }

                ToggleButton {
                    checked: root.playbackModel.refAudioOn
                    navigation.panel: navPanel
                    navigation.order: 4
                    onToggled: root.playbackModel.refAudioOn = !checked
                }
            }

            StyledTextLabel {
                Layout.fillWidth: true
                text: qsTrc("playback", "Volume")
                font: ui.theme.bodyBoldFont
                horizontalAlignment: Text.AlignLeft
            }

            StyledSlider {
                Layout.fillWidth: true
                from: 0
                to: 150
                stepSize: 5
                value: Math.round(root.playbackModel.refAudioVolume * 100)
                navigation.panel: navPanel
                navigation.order: 5
                onMoved: root.playbackModel.refAudioVolume = value / 100
            }

            SeparatorLine {
                Layout.fillWidth: true
            }

            StyledTextLabel {
                Layout.fillWidth: true
                text: qsTrc("playback", "Where measure 1 starts in the recording")
                font: ui.theme.bodyBoldFont
                horizontalAlignment: Text.AlignLeft
                wrapMode: Text.WordWrap
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: 4

                Repeater {
                    model: [-1, -0.1]

                    FlatButton {
                        required property var modelData
                        required property int index
                        Layout.fillWidth: true
                        minWidth: 0
                        text: (modelData).toLocaleString(Qt.locale(), "f", Math.abs(modelData) < 1 ? 1 : 0)
                        navigation.panel: navPanel
                        navigation.order: 6 + index
                        onClicked: root.playbackModel.nudgeRefAudioOffset(modelData)
                    }
                }

                StyledTextLabel {
                    Layout.preferredWidth: 70
                    text: root.secsText(root.playbackModel.refAudioOffset)
                    font: ui.theme.bodyBoldFont
                }

                Repeater {
                    model: [0.1, 1]

                    FlatButton {
                        required property var modelData
                        required property int index
                        Layout.fillWidth: true
                        minWidth: 0
                        text: "+" + (modelData).toLocaleString(Qt.locale(), "f", modelData < 1 ? 1 : 0)
                        navigation.panel: navPanel
                        navigation.order: 8 + index
                        onClicked: root.playbackModel.nudgeRefAudioOffset(modelData)
                    }
                }
            }

            StyledTextLabel {
                Layout.fillWidth: true
                text: qsTrc("playback", "If the recording comes in early or late, move it here. Tip: set the score's tempo to the tempo of the recording. In study mode the recording also slows down, without changing the pitch.")
                wrapMode: Text.WordWrap
                horizontalAlignment: Text.AlignLeft
                opacity: 0.7
            }
        }
    }
}
