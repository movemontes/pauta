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
#include "playbacktoolbarmodel.h"
#include "playback/internal/pautarefaudio.h"
#include "translation.h"
#include "log.h"

#include "types/translatablestring.h"

#include "ui/view/musicalsymbolcodes.h"
#include "playback/playbacktypes.h"
#include "playback/internal/playbackuiactions.h"

using namespace mu::playback;
using namespace mu::notation;
using namespace muse;
using namespace muse::actions;
using namespace muse::ui;
using namespace muse::uicomponents;
using namespace muse::audio;

static const ActionCode PLAY_ACTION_CODE("play");

PlaybackToolBarModel::PlaybackToolBarModel(QObject* parent)
    : AbstractMenuModel(parent)
{
}

void PlaybackToolBarModel::load()
{
    AbstractMenuModel::load();
    updateActions();

    connect(this, &PlaybackToolBarModel::isToolbarFloatingChanged, this, &PlaybackToolBarModel::updateActions);

    setupConnections();
}

void PlaybackToolBarModel::setupConnections()
{
    connect(PautaRefAudio::instance(), &PautaRefAudio::changed, this, &PlaybackToolBarModel::refAudioChanged);

    playbackController()->isPlayAllowedChanged().onNotify(this, [this]() {
        emit isPlayAllowedChanged();
    });

    playbackController()->isPlayingChanged().onNotify(this, [this]() {
        onActionsStateChanges({ PLAY_ACTION_CODE });
    });

    playbackController()->currentPlaybackPositionChanged().onReceive(this, [this](secs_t secs, midi::tick_t) {
        updatePlayPosition(secs);
    });

    playbackController()->totalPlayTimeChanged().onNotify(this, [this]() {
        emit maxPlayTimeChanged();
        secs_t pos = globalContext()->playbackState()->playbackPosition();
        updatePlayPosition(pos);
    });

    playbackController()->currentTempoChanged().onNotify(this, [this]() {
        emit tempoChanged();
    });

    playbackController()->actionCheckedChanged().onReceive(this, [this](const ActionCode& code) {
        if (code == "loop" || code == "countin") {
            emit studyStateChanged();
        }
    });
}

bool PlaybackToolBarModel::studyLoopOn() const
{
    return playbackController()->actionChecked("loop");
}

bool PlaybackToolBarModel::studyCountInOn() const
{
    return notationConfiguration()->isCountInEnabled();
}

bool PlaybackToolBarModel::hasRangeSelection() const
{
    INotationPtr notation = globalContext()->currentNotation();
    return notation && notation->interaction()->selection()->isRange();
}

void PlaybackToolBarModel::toggleStudyLoop()
{
    dispatcher()->dispatch("loop");
}

void PlaybackToolBarModel::toggleStudyCountIn()
{
    dispatcher()->dispatch("countin");
}

bool PlaybackToolBarModel::studySelection()
{
    if (!hasRangeSelection()) {
        return false;
    }

    if (playbackController()->isPlaying()) {
        dispatcher()->dispatch("stop");
    }

    // turning the repeat on with measures selected makes those measures the passage
    if (studyLoopOn()) {
        dispatcher()->dispatch("loop");
    }
    dispatcher()->dispatch("loop");
    dispatcher()->dispatch("play");
    return true;
}

bool PlaybackToolBarModel::pautaDebugRunStudy() const
{
    return qEnvironmentVariableIsSet("PAUTA_DEBUG_RUN_STUDY");
}

bool PlaybackToolBarModel::pautaDebugOpenStudy() const
{
    return qEnvironmentVariableIsSet("PAUTA_DEBUG_OPEN_STUDY");
}

void PlaybackToolBarModel::updateActions()
{
    MenuItemList result;
    MenuItemList settingsItems;

    for (const UiAction& action : PlaybackUiActions::midiInputActions()) {
        settingsItems << makeMenuItem(action.code);
    }

    settingsItems << makeInputPitchMenu();
    settingsItems << makeSeparator();

    for (const UiAction& action : PlaybackUiActions::settingsActions()) {
        settingsItems << makeMenuItem(action.code);
    }

    if (!m_isToolbarFloating) {
        settingsItems << makeSeparator();
    }

    //! NOTE At the moment no customization ability
    ToolConfig config = PlaybackUiActions::defaultPlaybackToolConfig();
    for (const ToolConfig::Item& item : config.items) {
        if (isAdditionalAction(item.action) && !m_isToolbarFloating) {
            //! NOTE In this case, we want to see the actions' description instead of the title
            settingsItems << makeMenuItem(item.action);
        } else {
            MenuItem* menuItem = makeMenuItem(item.action);

            if (item.action == PLAY_ACTION_CODE) {
                menuItem->setAction(playAction());
            }

            result << menuItem;
        }
    }

    MenuItem* settingsItem = makeMenu(TranslatableString("action", "Playback settings"), settingsItems);

    UiAction action = settingsItem->action();
    action.iconCode = IconCode::Code::SETTINGS_COG;
    settingsItem->setAction(action);

    result << settingsItem;

    setItems(result);
}

MenuItem* PlaybackToolBarModel::makeInputPitchMenu()
{
    MenuItemList items;
    items.reserve(PlaybackUiActions::midiInputPitchActions().size());

    for (const UiAction& action : PlaybackUiActions::midiInputPitchActions()) {
        items << makeMenuItem(action.code);
    }

    MenuItem* menu = makeMenu(muse::TranslatableString("notation", "MIDI input pitch"), items);
    UiAction action = menu->action();
    action.iconCode = IconCode::Code::MUSIC_NOTES;
    menu->setAction(action);

    return menu;
}

void PlaybackToolBarModel::onActionsStateChanges(const ActionCodeList& codes)
{
    AbstractMenuModel::onActionsStateChanges(codes);

    if (isPlayAllowed() && containsAction(codes, PLAY_ACTION_CODE)) {
        MenuItem& item = findItem(PLAY_ACTION_CODE);
        item.setAction(playAction());
    }
}

bool PlaybackToolBarModel::isAdditionalAction(const ActionCode& code) const
{
    return muse::contains_if(PlaybackUiActions::loopBoundaryActions(), [code](const UiAction& a) {
        return a.code == code;
    });
}

bool PlaybackToolBarModel::isPlayAllowed() const
{
    return playbackController()->isPlayAllowed();
}

bool PlaybackToolBarModel::isToolbarFloating() const
{
    return m_isToolbarFloating;
}

void PlaybackToolBarModel::setIsToolbarFloating(bool floating)
{
    if (floating == m_isToolbarFloating) {
        return;
    }

    m_isToolbarFloating = floating;
    emit isToolbarFloatingChanged(floating);
}

QTime PlaybackToolBarModel::maxPlayTime() const
{
    return timeFromSeconds(totalPlayTime());
}

QTime PlaybackToolBarModel::playTime() const
{
    return timeFromSeconds(m_playbackPositionSecs);
}

void PlaybackToolBarModel::setPlayTime(const QTime& time)
{
    rewind(timeToSeconds(time));
}

qreal PlaybackToolBarModel::playPosition() const
{
    const secs_t totalSecs = totalPlayTime();
    if (totalSecs.is_zero()) {
        return 0.0;
    }

    const qreal position = static_cast<qreal>(m_playbackPositionSecs) / static_cast<qreal>(totalSecs);
    return position;
}

void PlaybackToolBarModel::setPlayPosition(qreal position)
{
    rewind(totalPlayTime() * position);
}

secs_t PlaybackToolBarModel::totalPlayTime() const
{
    return playbackController()->totalPlayTime();
}

MeasureBeat PlaybackToolBarModel::measureBeat() const
{
    return playbackController()->currentBeat();
}

UiAction PlaybackToolBarModel::playAction() const
{
    UiAction action = uiActionsRegister()->action(PLAY_ACTION_CODE);

    bool isPlaying = playbackController()->isPlaying();
    action.iconCode =  isPlaying ? IconCode::Code::PAUSE : IconCode::Code::PLAY;

    return action;
}

void PlaybackToolBarModel::updatePlayPosition(secs_t secs)
{
    if (m_playbackPositionSecs == secs) {
        return;
    }

    m_playbackPositionSecs = secs;
    emit playPositionChanged();
}

void PlaybackToolBarModel::rewind(secs_t secs)
{
    if (m_playbackPositionSecs == secs || secs > totalPlayTime()) {
        return;
    }

    dispatch("rewind", ActionData::make_arg1<secs_t>(secs));
}

void PlaybackToolBarModel::rewindToBeat(const MeasureBeat& beat)
{
    secs_t secs = playbackController()->beatToSecs(beat.measureIndex, static_cast<int>(beat.beat));
    rewind(secs);
}

int PlaybackToolBarModel::measureNumber() const
{
    return measureBeat().measureIndex + 1;
}

void PlaybackToolBarModel::setMeasureNumber(int measureNumber)
{
    int measureIndex = measureNumber - 1;
    MeasureBeat measureBeat = this->measureBeat();

    if (measureIndex == measureBeat.measureIndex) {
        return;
    }

    measureBeat.measureIndex = measureIndex;
    rewindToBeat(measureBeat);
}

int PlaybackToolBarModel::maxMeasureNumber() const
{
    return measureBeat().maxMeasureIndex + 1;
}

int PlaybackToolBarModel::beatNumber() const
{
    return static_cast<int>(measureBeat().beat) + 1;
}

void PlaybackToolBarModel::setBeatNumber(int beatNumber)
{
    int beatIndex = beatNumber - 1;
    MeasureBeat measureBeat = this->measureBeat();

    if (beatIndex == static_cast<int>(measureBeat.beat)) {
        return;
    }

    measureBeat.beat = beatIndex;
    rewindToBeat(measureBeat);
}

void PlaybackToolBarModel::setTempoMultiplier(qreal multiplier)
{
    if (muse::RealIsEqual(multiplier, tempoMultiplier())) {
        return;
    }

    playbackController()->setTempoMultiplier(multiplier);
    emit tempoChanged();
}

int PlaybackToolBarModel::maxBeatNumber() const
{
    return measureBeat().maxBeatIndex + 1;
}

QVariant PlaybackToolBarModel::tempo() const
{
    static const std::unordered_map<DurationType, MusicalSymbolCodes::Code> DURATION_TO_ICON {
        { DurationType::V_WHOLE, MusicalSymbolCodes::Code::SEMIBREVE },
        { DurationType::V_HALF, MusicalSymbolCodes::Code::MINIM },
        { DurationType::V_QUARTER, MusicalSymbolCodes::Code::CROTCHET },
        { DurationType::V_EIGHTH, MusicalSymbolCodes::Code::QUAVER },
        { DurationType::V_16TH, MusicalSymbolCodes::Code::SEMIQUAVER },
    };

    const Tempo& tempo = playbackController()->currentTempo();
    const MusicalSymbolCodes::Code noteIcon = muse::value(DURATION_TO_ICON, tempo.duration,
                                                          MusicalSymbolCodes::Code::CROTCHET);

    QVariantMap obj;
    obj["noteSymbol"] = musicalSymbolToString(noteIcon, tempo.withDot);
    obj["value"] = tempo.valueBpm;

    return obj;
}

qreal PlaybackToolBarModel::tempoMultiplier() const
{
    return playbackController()->tempoMultiplier();
}

// Pauta: reference recording (listen while you write)
bool PlaybackToolBarModel::refAudioHasFile() const
{
    return PautaRefAudio::instance()->hasFile();
}

bool PlaybackToolBarModel::refAudioOn() const
{
    return PautaRefAudio::instance()->on();
}

void PlaybackToolBarModel::setRefAudioOn(bool on)
{
    PautaRefAudio::instance()->setOn(on);
}

QString PlaybackToolBarModel::refAudioName() const
{
    return PautaRefAudio::instance()->fileName();
}

double PlaybackToolBarModel::refAudioOffset() const
{
    return PautaRefAudio::instance()->offsetSecs();
}

double PlaybackToolBarModel::refAudioVolume() const
{
    return PautaRefAudio::instance()->volume();
}

void PlaybackToolBarModel::setRefAudioVolume(double v)
{
    PautaRefAudio::instance()->setVolume(v);
}

void PlaybackToolBarModel::chooseRefAudio()
{
    const std::vector<std::string> filter {
        muse::trc("playback", "Audio files") + " (*.mp3 *.m4a *.aac *.wav *.aiff *.aif *.flac *.caf)"
    };
    const muse::io::path_t file = interactive()->selectOpeningFileSync(muse::trc("playback", "Choose the recording"), "", filter);
    if (file.empty()) {
        return;
    }
    QString error;
    if (!PautaRefAudio::instance()->chooseFile(file.toQString(), error)) {
        LOGE() << "[Pauta] reference audio: " << error.toStdString();
        interactive()->info(muse::trc("playback", "Could not open this recording"),
                            muse::trc("playback", "Pauta opens MP3, M4A, WAV, AIFF and FLAC files. Try another file."));
    }
}

void PlaybackToolBarModel::nudgeRefAudioOffset(double secs)
{
    PautaRefAudio* ref = PautaRefAudio::instance();
    ref->setOffsetSecs(std::max(-30.0, ref->offsetSecs() + secs));
}

void PlaybackToolBarModel::removeRefAudio()
{
    PautaRefAudio::instance()->remove();
}

bool PlaybackToolBarModel::pautaDebugOpenRefAudio() const
{
    return qEnvironmentVariableIsSet("PAUTA_DEBUG_OPEN_REFAUDIO");
}
