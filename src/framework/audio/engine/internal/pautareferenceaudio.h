/*
 * SPDX-License-Identifier: GPL-3.0-only
 * Pauta: reference audio. A recording (mp3, wav, m4a...) that plays together with the score while you write,
 * so you can transcribe by ear. It follows the score's playback position, repeat and speed (slower keeps the pitch).
 *
 * The main thread loads the file and changes the settings; the audio engine thread mixes it into the output.
 */
#pragma once

#include <atomic>
#include <memory>
#include <mutex>
#include <string>
#include <vector>

#include "audio/common/audiotypes.h"

namespace muse::audio::engine {
class PautaReferenceAudio
{
public:
    static PautaReferenceAudio& instance();

    // main thread
    bool load(const std::string& path, std::string& error);
    void clear();
    bool hasAudio() const;
    std::string path() const;
    double durationSecs() const;
    bool needsReload() const; // the output sample rate changed since the file was loaded

    void setEnabled(bool on) { m_enabled = on; }
    bool enabled() const { return m_enabled; }
    void setVolume(float v) { m_volume = v; }
    float volume() const { return m_volume; }
    void setOffsetSecs(double s) { m_offsetSecs = s; } // where measure 1 starts in the recording
    double offsetSecs() const { return m_offsetSecs; }
    void setRate(double r) { m_rate = r; } // the score's playback speed (1 = normal)

    // audio engine thread
    void setRealtime(bool realtime) { m_realtime = realtime; }
    void setOutputSampleRate(unsigned rate) { m_outRate = rate; }
    bool wantsToPlay() const;
    //! mixes the recording into out; clockBefore/clockAfter: playback position (microseconds) before and after this block
    void mix(float* out, samples_t frames, unsigned channels, msecs_t clockBefore, msecs_t clockAfter);

private:
    PautaReferenceAudio() = default;

    struct Pcm {
        std::vector<int16_t> data; // stereo, interleaved
        unsigned rate = 0;
        size_t frames = 0;
        std::string path;
    };

    float sampleAt(const Pcm& pcm, long long frame, int ch) const;
    void resetStretch(double srcPos);
    void makeGrain(const Pcm& pcm);

    mutable std::mutex m_mutex;
    std::shared_ptr<const Pcm> m_pcm;

    std::atomic<bool> m_enabled = false;
    std::atomic<bool> m_realtime = false;
    std::atomic<float> m_volume = 1.0f;
    std::atomic<double> m_offsetSecs = 0.0;
    std::atomic<double> m_rate = 1.0;
    std::atomic<unsigned> m_outRate = 0;

    // engine thread only
    std::shared_ptr<const Pcm> m_playing;
    bool m_needReset = true;
    double m_srcAtOut = 0; // recording frame that matches the next output frame
    double m_usedRate = 1.0;
    // time stretch (WSOLA): keeps the pitch when the score plays slower
    std::vector<float> m_fifo; // stereo interleaved, ready to output
    size_t m_fifoRead = 0;
    std::vector<float> m_tail; // second half of the last grain
    std::vector<float> m_window;
    double m_anaPos = 0;
    double m_prevStart = 0;
    bool m_havePrev = false;
};

//! decodes an audio file into 16-bit stereo at the given sample rate (platform code)
bool pautaDecodeAudioFile(const std::string& path, unsigned rate, std::vector<int16_t>& stereo, std::string& error);
}
