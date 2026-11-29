/*
 * SPDX-License-Identifier: GPL-3.0-only
 * MuseScore-Studio-CLA-applies
 *
 * MuseScore Studio
 * Music Composition & Notation
 *
 * Copyright (C) 2021 MuseScore Limited and others
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 3 as
 * published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <https://www.gnu.org/licenses/>.
 */

pragma ComponentBehavior: Bound

import QtQuick

import Muse.UiComponents
import Muse.Ui

import MuseScore.NotationScene
import MuseScore.Playback

Item {
    id: root

    property PlaybackToolBarModel playbackModel: null

    property NavigationPanel navPanel: null
    readonly property int navigationOrderEnd: refAudioButton.navigation.order

    property bool floating: false

    // Not `+ endSeparator.width`: this way, the separator itself is outside the view,
    // which means that it will be exactly at the position of the KDDockWidgets separator
    // between this toolbar and the undo/redo toolbar.
    width: endSeparator.visible ? endSeparator.x
                                : refAudioButton.x + refAudioButton.width
    height: 40 // Pauta: bigger, bolder playback buttons

    ListView {
        id: buttonsListView

        anchors.left: parent.left

        width: contentWidth
        height: contentHeight

        contentHeight: root.height
        spacing: 4

        model: root.playbackModel

        orientation: Qt.Horizontal
        interactive: false

        readonly property int navigationOrderEnd: count

        delegate: FlatButton {
            id: btn

            required property MenuItem item
            required property int index

            width: 40
            height: width

            icon: Boolean(item) ? item.icon : IconCode.NONE

            toolTipTitle: Boolean(item) ? item.title : ""
            toolTipDescription: Boolean(item) ? item.description : ""
            toolTipShortcut: Boolean(item) ? item.shortcuts : ""

            iconFont: Qt.font({ family: ui.theme.toolbarIconsFont.family, pixelSize: 26 }) // Pauta: bolder

            accentButton: (Boolean(item) && item.checked) || menuLoader.isMenuOpened
            transparent: !accentButton

            navigation.panel: root.navPanel
            navigation.name: toolTipTitle
            navigation.order: index
            accessible.name: (item.checkable ? (item.checked ? item.title + "  " + qsTrc("global", "On") :
                                                               item.title + "  " + qsTrc("global", "Off")) : item.title)

            onClicked: {
                if (menuLoader.isMenuOpened || item.subitems.length) {
                    menuLoader.toggleOpened(item.subitems)
                    return
                }

                Qt.callLater(root.playbackModel.handleMenuItem, item.id)
            }

            StyledMenuLoader {
                id: menuLoader

                onHandleMenuItem: function(itemId) {
                    root.playbackModel.handleMenuItem(itemId)
                }
            }
        }
    }

    SeparatorLine {
        id: buttonsSeparator

        anchors.left: buttonsListView.right
        anchors.leftMargin: 6
        anchors.topMargin: 2
        anchors.bottomMargin: 2

        orientation: Qt.Vertical
        visible: !root.floating
    }

    TimeInputField {
        id: timeField

        anchors.left: buttonsSeparator.right
        anchors.leftMargin: 12
        anchors.verticalCenter: parent.verticalCenter
        anchors.verticalCenterOffset: 1 // for nicer visual alignment

        //! NOTE: explicit width prevents the content from jumping around
        // when a score is being played
        // See: https://github.com/musescore/MuseScore/issues/9633
        width: 64

        maxTime: root.playbackModel.maxPlayTime
        maxMillisecondsNumber: 9
        time: root.playbackModel.playTime

        navigationPanel: root.navPanel
        navigationOrderStart: buttonsListView.navigationOrderEnd + 1

        onTimeEdited: function(newTime) {
            root.playbackModel.playTime = newTime
        }
    }

    MeasureAndBeatFields {
        id: measureAndBeatFields

        anchors.left: timeField.right
        anchors.leftMargin: 6
        anchors.verticalCenter: parent.verticalCenter
        anchors.verticalCenterOffset: 1 // for nicer visual alignment

        measureNumber: root.playbackModel.measureNumber
        maxMeasureNumber: root.playbackModel.maxMeasureNumber
        beatNumber: root.playbackModel.beatNumber
        maxBeatNumber: root.playbackModel.maxBeatNumber

        font: timeField.font

        navigationPanel: root.navPanel
        navigationOrderStart: timeField.navigationOrderEnd + 1

        onMeasureNumberEdited: function(newValue) {
            root.playbackModel.measureNumber = newValue
        }

        onBeatNumberEdited: function(newValue) {
            root.playbackModel.beatNumber = newValue
        }
    }

    Loader {
        id: tempoLoader

        anchors.left: measureAndBeatFields.right
        anchors.leftMargin: 6

        readonly property int navigationOrderEnd: item?.navigation?.order ?? measureAndBeatFields.navigationOrderEnd

        // Fixed width prevents items from jumping around; but we
        // scale it according to the font size to prevent clipping
        readonly property real tempoViewWidth: 60 * (ui.theme.bodyFont.pixelSize / ui.theme.defaultFont.pixelSize)

        sourceComponent: root.floating ? tempoViewComponent : tempoButtonComponent

        Component {
            id: tempoViewComponent

            Item {
                implicitWidth: tempoLoader.tempoViewWidth
                implicitHeight: root.height

                TempoView {
                    id: tempoView
                    anchors.right: parent.right
                    anchors.verticalCenter: parent.verticalCenter
                    anchors.verticalCenterOffset: 1 // for nicer visual alignment

                    noteSymbol: root.playbackModel.tempo.noteSymbol
                    tempoValue: root.playbackModel.tempo.value

                    noteSymbolFont.pixelSize: ui.theme.iconsFont.pixelSize
                    tempoValueFont: timeField.font
                }
            }
        }

        Component {
            id: tempoButtonComponent

            FlatButton {
                implicitWidth: tempoLoader.tempoViewWidth
                implicitHeight: root.height

                accentButton: playbackSpeedPopup.isOpened
                transparent: !accentButton

                toolTipTitle: qsTrc("playback", "Speed")

                navigation.panel: root.navPanel
                navigation.order: measureAndBeatFields.navigationOrderEnd + 1

                contentItem: TempoView {
                    anchors.centerIn: parent
                    anchors.verticalCenterOffset: 1 // for nicer visual alignment

                    noteSymbol: root.playbackModel.tempo.noteSymbol
                    tempoValue: root.playbackModel.tempo.value

                    noteSymbolFont.pixelSize: ui.theme.iconsFont.pixelSize
                    tempoValueFont: timeField.font
                }

                onClicked: {
                    playbackSpeedPopup.toggleOpened()
                }

                PlaybackSpeedPopup {
                    id: playbackSpeedPopup

                    playbackModel: root.playbackModel
                }
            }
        }
    }

    // Pauta: study mode (repeat a passage, slower, count-in)
    FlatButton {
        id: studyButton

        anchors.left: tempoLoader.right
        anchors.leftMargin: 6
        anchors.verticalCenter: parent.verticalCenter

        height: 32
        orientation: Qt.Horizontal
        minWidth: 0
        icon: IconCode.LOOP
        text: qsTrc("playback", "Study")

        accentButton: studyPopup.isOpened
        transparent: !accentButton

        toolTipTitle: qsTrc("playback", "Study mode")
        toolTipDescription: qsTrc("playback", "Repeat a passage, slower, with a count before starting")

        navigation.panel: root.navPanel
        navigation.order: tempoLoader.navigationOrderEnd + 1

        onClicked: {
            studyPopup.toggleOpened()
        }

        PautaStudyPopup {
            id: studyPopup
            playbackModel: root.playbackModel
        }

        Component.onCompleted: {
            if (root.playbackModel && root.playbackModel.pautaDebugOpenStudy()) {
                openTimer.start()
            }
        }

        Timer {
            id: openTimer
            interval: 6000
            // test hook only: open like a click does, and only on the toolbar that is on screen
            onTriggered: {
                if (studyButton.visible && studyButton.Window.window && studyButton.Window.window.visible) {
                    if (root.playbackModel.pautaDebugRunStudy()) {
                        root.playbackModel.tempoMultiplier = 0.75
                        root.playbackModel.toggleStudyCountIn()
                        root.playbackModel.studySelection()
                    }
                    studyPopup.toggleOpened()
                }
            }
        }
    }

    // Pauta: a recording that plays along while you write (to transcribe by ear)
    FlatButton {
        id: refAudioButton

        anchors.left: studyButton.right
        anchors.leftMargin: 6
        anchors.verticalCenter: parent.verticalCenter

        height: 32
        orientation: Qt.Horizontal
        minWidth: 0
        icon: IconCode.AUDIO
        text: qsTrc("playback", "Recording")

        accentButton: refAudioPopup.isOpened || (root.playbackModel && root.playbackModel.refAudioOn)
        transparent: !accentButton

        toolTipTitle: qsTrc("playback", "Listen while you write")
        toolTipDescription: qsTrc("playback", "A recording that plays together with the score, to write it down by ear")

        navigation.panel: root.navPanel
        navigation.order: studyButton.navigation.order + 1

        onClicked: {
            refAudioPopup.toggleOpened()
        }

        PautaRefAudioPopup {
            id: refAudioPopup
            playbackModel: root.playbackModel
        }

        Component.onCompleted: {
            if (root.playbackModel && root.playbackModel.pautaDebugOpenRefAudio()) {
                refOpenTimer.start()
            }
        }

        Timer {
            id: refOpenTimer
            interval: 6000
            // test hook only: open like a click does, on the toolbar that is on screen
            onTriggered: {
                if (refAudioButton.visible && refAudioButton.Window.window && refAudioButton.Window.window.visible) {
                    refAudioPopup.toggleOpened()
                }
            }
        }
    }

    SeparatorLine {
        id: endSeparator
        anchors.left: refAudioButton.right
        anchors.leftMargin: 6
        anchors.topMargin: 2
        anchors.bottomMargin: 2

        orientation: Qt.Vertical
        visible: !root.floating
    }
}
