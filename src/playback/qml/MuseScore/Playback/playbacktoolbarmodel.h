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

#pragma once

#include "uicomponents/qml/Muse/UiComponents/abstractmenumodel.h"

#include "modularity/ioc.h"
#include "iplaybackcontroller.h"
#include "notation/inotationconfiguration.h"
#include "context/iglobalcontext.h"
#include "iinteractive.h"

namespace mu::playback {
class PlaybackToolBarModel : public muse::uicomponents::AbstractMenuModel
{
    Q_OBJECT

    Q_PROPERTY(bool isToolbarFloating READ isToolbarFloating WRITE setIsToolbarFloating NOTIFY isToolbarFloatingChanged)
    Q_PROPERTY(bool isPlayAllowed READ isPlayAllowed NOTIFY isPlayAllowedChanged)

    Q_PROPERTY(QTime maxPlayTime READ maxPlayTime NOTIFY maxPlayTimeChanged)

    Q_PROPERTY(QTime playTime READ playTime WRITE setPlayTime NOTIFY playPositionChanged)
    Q_PROPERTY(qreal playPosition READ playPosition WRITE setPlayPosition NOTIFY playPositionChanged)
    Q_PROPERTY(int measureNumber READ measureNumber WRITE setMeasureNumber NOTIFY playPositionChanged)
    Q_PROPERTY(int maxMeasureNumber READ maxMeasureNumber NOTIFY playPositionChanged)
    Q_PROPERTY(int beatNumber READ beatNumber WRITE setBeatNumber NOTIFY playPositionChanged)
    Q_PROPERTY(int maxBeatNumber READ maxBeatNumber NOTIFY playPositionChanged)

    Q_PROPERTY(QVariant tempo READ tempo NOTIFY tempoChanged)
    Q_PROPERTY(qreal tempoMultiplier READ tempoMultiplier WRITE setTempoMultiplier NOTIFY tempoChanged)

    // Pauta: study mode (repeat a passage, slower, count-in) in one card
    Q_PROPERTY(bool studyLoopOn READ studyLoopOn NOTIFY studyStateChanged)
    Q_PROPERTY(bool studyCountInOn READ studyCountInOn NOTIFY studyStateChanged)

    // Pauta: reference recording (listen while you write)
    Q_PROPERTY(bool refAudioHasFile READ refAudioHasFile NOTIFY refAudioChanged)
    Q_PROPERTY(bool refAudioOn READ refAudioOn WRITE setRefAudioOn NOTIFY refAudioChanged)
    Q_PROPERTY(QString refAudioName READ refAudioName NOTIFY refAudioChanged)
    Q_PROPERTY(double refAudioOffset READ refAudioOffset NOTIFY refAudioChanged)
    Q_PROPERTY(double refAudioVolume READ refAudioVolume WRITE setRefAudioVolume NOTIFY refAudioChanged)

    QML_ELEMENT

    muse::GlobalInject<notation::INotationConfiguration> notationConfiguration;
    muse::ContextInject<IPlaybackController> playbackController = { this };
    muse::ContextInject<context::IGlobalContext> globalContext = { this };
    muse::ContextInject<muse::IInteractive> interactive = { this };

public:
    explicit PlaybackToolBarModel(QObject* parent = nullptr);

    bool isToolbarFloating() const;
    bool isPlayAllowed() const;

    QTime maxPlayTime() const;
    QTime playTime() const;
    qreal playPosition() const;

    int measureNumber() const;
    int maxMeasureNumber() const;
    int beatNumber() const;
    int maxBeatNumber() const;

    QVariant tempo() const;
    qreal tempoMultiplier() const;

    Q_INVOKABLE void load() override;

    bool studyLoopOn() const;
    bool studyCountInOn() const;
    Q_INVOKABLE bool hasRangeSelection() const;
    Q_INVOKABLE void toggleStudyLoop();
    Q_INVOKABLE void toggleStudyCountIn();
    // repeat the selected measures from the start; returns false when nothing is selected
    Q_INVOKABLE bool studySelection();
    Q_INVOKABLE bool pautaDebugOpenStudy() const;
    Q_INVOKABLE bool pautaDebugRunStudy() const;

    bool refAudioHasFile() const;
    bool refAudioOn() const;
    void setRefAudioOn(bool on);
    QString refAudioName() const;
    double refAudioOffset() const;
    double refAudioVolume() const;
    void setRefAudioVolume(double v);
    Q_INVOKABLE void chooseRefAudio();
    Q_INVOKABLE void nudgeRefAudioOffset(double secs);
    Q_INVOKABLE void removeRefAudio();
    Q_INVOKABLE bool pautaDebugOpenRefAudio() const;

public slots:
    void setIsToolbarFloating(bool floating);
    void setPlayPosition(qreal position);
    void setPlayTime(const QTime& time);
    void setMeasureNumber(int measureNumber);
    void setBeatNumber(int beatNumber);
    void setTempoMultiplier(qreal multiplier);

signals:
    void isToolbarFloatingChanged(bool floating);
    void isPlayAllowedChanged();
    void maxPlayTimeChanged();
    void playPositionChanged();
    void tempoChanged();
    void studyStateChanged();
    void refAudioChanged();

private:
    void setupConnections();
    muse::uicomponents::MenuItem* makeInputPitchMenu();

    void updateActions();
    void onActionsStateChanges(const muse::actions::ActionCodeList& codes) override;

    bool isAdditionalAction(const muse::actions::ActionCode& actionCode) const;

    muse::secs_t totalPlayTime() const;
    notation::MeasureBeat measureBeat() const;

    muse::ui::UiAction playAction() const;

    void updatePlayPosition(muse::audio::secs_t secs);

    void rewind(muse::audio::secs_t secs);
    void rewindToBeat(const notation::MeasureBeat& beat);

    bool m_isToolbarFloating = false;
    muse::secs_t m_playbackPositionSecs = 0.0;
};
}
