/*
 * SPDX-License-Identifier: GPL-3.0-only
 * Pauta: reference recording for the open score (listen while you write). Remembers, for each score,
 * which recording goes with it, where measure 1 starts in it, its volume and whether it is on.
 */
#pragma once

#include <QObject>
#include <QString>

namespace mu::playback {
class PautaRefAudio : public QObject
{
    Q_OBJECT

public:
    static PautaRefAudio* instance();

    void projectChanged(const QString& scorePath);
    bool chooseFile(const QString& file, QString& error);
    void remove();

    bool hasFile() const;
    QString fileName() const;
    double durationSecs() const;

    bool on() const;
    void setOn(bool on);
    double offsetSecs() const;
    void setOffsetSecs(double secs);
    double volume() const;
    void setVolume(double v);

    void setRate(double rate);

signals:
    void changed();

private:
    PautaRefAudio() = default;
    void save();
    bool loadFile(const QString& file, QString& error);
    QString settingsKey() const;

    QString m_scorePath;
    QString m_file;
};
}
