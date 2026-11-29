/*
 * SPDX-License-Identifier: GPL-3.0-only
 * Pauta: reference recording (see pautarefaudio.h)
 */
#include "pautarefaudio.h"

#include <algorithm>

#include <QCryptographicHash>
#include <QFileInfo>
#include <QSettings>
#include <QVariantMap>

#include "audio/engine/internal/pautareferenceaudio.h"
#include "log.h"

using namespace mu::playback;
using muse::audio::engine::PautaReferenceAudio;

PautaRefAudio* PautaRefAudio::instance()
{
    static PautaRefAudio* s = new PautaRefAudio();
    return s;
}

QString PautaRefAudio::settingsKey() const
{
    const QByteArray hash = QCryptographicHash::hash(m_scorePath.toUtf8(), QCryptographicHash::Md5).toHex();
    return QStringLiteral("pauta/refAudio/") + QString::fromLatin1(hash);
}

void PautaRefAudio::projectChanged(const QString& scorePath)
{
    LOGI() << "[Pauta refaudio] score: " << scorePath.toStdString();
    PautaReferenceAudio& engine = PautaReferenceAudio::instance();
    if (scorePath == m_scorePath && !m_file.isEmpty()) {
        return;
    }

    m_scorePath = scorePath;
    m_file.clear();
    engine.setEnabled(false);
    engine.clear();
    engine.setOffsetSecs(0);
    engine.setVolume(1.0f);

    if (!scorePath.isEmpty()) {
        const QVariantMap saved = QSettings().value(settingsKey()).toMap();
        const QString file = saved.value("file").toString();
        QString error;
        if (!file.isEmpty() && QFileInfo::exists(file) && loadFile(file, error)) {
            engine.setOffsetSecs(saved.value("offset", 0.0).toDouble());
            engine.setVolume(float(saved.value("volume", 1.0).toDouble()));
            engine.setEnabled(saved.value("on", true).toBool());
        }
    }

    // test hook: PAUTA_DEBUG_REFAUDIO=<file> uses this recording for the score that opens
    if (!scorePath.isEmpty() && qEnvironmentVariableIsSet("PAUTA_DEBUG_REFAUDIO")) {
        QString error;
        chooseFile(qEnvironmentVariable("PAUTA_DEBUG_REFAUDIO"), error);
        setOffsetSecs(qEnvironmentVariable("PAUTA_DEBUG_REFAUDIO_OFFSET", "0").toDouble());
    }

    emit changed();
}

bool PautaRefAudio::loadFile(const QString& file, QString& error)
{
    std::string err;
    if (!PautaReferenceAudio::instance().load(file.toStdString(), err)) {
        error = QString::fromStdString(err);
        return false;
    }
    m_file = file;
    return true;
}

bool PautaRefAudio::chooseFile(const QString& file, QString& error)
{
    if (!loadFile(file, error)) {
        return false;
    }
    PautaReferenceAudio& engine = PautaReferenceAudio::instance();
    engine.setOffsetSecs(0);
    engine.setEnabled(true);
    save();
    emit changed();
    return true;
}

void PautaRefAudio::remove()
{
    PautaReferenceAudio& engine = PautaReferenceAudio::instance();
    engine.setEnabled(false);
    engine.clear();
    m_file.clear();
    if (!m_scorePath.isEmpty()) {
        QSettings().remove(settingsKey());
    }
    emit changed();
}

void PautaRefAudio::save()
{
    if (m_scorePath.isEmpty() || m_file.isEmpty()) {
        return; // a score that was never saved keeps its recording only while it is open
    }
    const PautaReferenceAudio& engine = PautaReferenceAudio::instance();
    QVariantMap map;
    map["file"] = m_file;
    map["offset"] = engine.offsetSecs();
    map["volume"] = double(engine.volume());
    map["on"] = engine.enabled();
    QSettings().setValue(settingsKey(), map);
}

bool PautaRefAudio::hasFile() const
{
    return !m_file.isEmpty();
}

QString PautaRefAudio::fileName() const
{
    return QFileInfo(m_file).fileName();
}

double PautaRefAudio::durationSecs() const
{
    return PautaReferenceAudio::instance().durationSecs();
}

bool PautaRefAudio::on() const
{
    return hasFile() && PautaReferenceAudio::instance().enabled();
}

void PautaRefAudio::setOn(bool on)
{
    PautaReferenceAudio::instance().setEnabled(on && hasFile());
    save();
    emit changed();
}

double PautaRefAudio::offsetSecs() const
{
    return PautaReferenceAudio::instance().offsetSecs();
}

void PautaRefAudio::setOffsetSecs(double secs)
{
    PautaReferenceAudio::instance().setOffsetSecs(secs);
    save();
    emit changed();
}

double PautaRefAudio::volume() const
{
    return PautaReferenceAudio::instance().volume();
}

void PautaRefAudio::setVolume(double v)
{
    PautaReferenceAudio::instance().setVolume(float(std::clamp(v, 0.0, 1.5)));
    save();
    emit changed();
}

void PautaRefAudio::setRate(double rate)
{
    PautaReferenceAudio& engine = PautaReferenceAudio::instance();
    engine.setRate(rate);
    if (engine.needsReload() && !m_file.isEmpty()) { // the sound output changed its sample rate
        QString error;
        loadFile(m_file, error);
    }
}
