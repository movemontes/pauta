/*
 * SPDX-License-Identifier: GPL-3.0-only
 * Pauta: reference audio (see pautareferenceaudio.h)
 */
#include "pautareferenceaudio.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstdio>

#include "log.h"

using namespace muse::audio;
using namespace muse::audio::engine;

namespace {
constexpr int GRAIN = 2048;          // frames per grain (~43 ms at 48 kHz)
constexpr int HOP = GRAIN / 2;       // output hop
constexpr int SEARCH = 384;          // how far (frames) a grain may move to match the previous one
constexpr int SEARCH_STEP = 2;
constexpr int CORR_STEP = 4;         // compare every 4th frame: enough to line up the waves
constexpr double RESYNC_SECS = 0.08; // further than this from the score position: jump
constexpr double PI = 3.14159265358979323846; // M_PI is not defined by default with Visual Studio
}

PautaReferenceAudio& PautaReferenceAudio::instance()
{
    static PautaReferenceAudio s;
    return s;
}

bool PautaReferenceAudio::load(const std::string& path, std::string& error)
{
    unsigned rate = m_outRate.load();
    if (rate == 0) {
        rate = 48000;
    }

    auto pcm = std::make_shared<Pcm>();
    if (!pautaDecodeAudioFile(path, rate, pcm->data, error)) {
        return false;
    }
    pcm->rate = rate;
    pcm->frames = pcm->data.size() / 2;
    pcm->path = path;

    std::lock_guard<std::mutex> lock(m_mutex);
    m_pcm = pcm;
    return true;
}

void PautaReferenceAudio::clear()
{
    std::lock_guard<std::mutex> lock(m_mutex);
    m_pcm.reset();
}

bool PautaReferenceAudio::hasAudio() const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    return m_pcm != nullptr;
}

std::string PautaReferenceAudio::path() const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    return m_pcm ? m_pcm->path : std::string();
}

double PautaReferenceAudio::durationSecs() const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    return m_pcm && m_pcm->rate ? double(m_pcm->frames) / m_pcm->rate : 0.0;
}

bool PautaReferenceAudio::needsReload() const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    const unsigned out = m_outRate.load();
    return m_pcm && out != 0 && m_pcm->rate != out;
}

bool PautaReferenceAudio::wantsToPlay() const
{
    return m_enabled && m_realtime;
}

float PautaReferenceAudio::sampleAt(const Pcm& pcm, long long frame, int ch) const
{
    if (frame < 0 || frame >= (long long)pcm.frames) {
        return 0.0f;
    }
    return pcm.data[size_t(frame) * 2 + ch] * (1.0f / 32768.0f);
}

void PautaReferenceAudio::resetStretch(double srcPos)
{
    m_fifo.clear();
    m_fifoRead = 0;
    m_tail.assign(HOP * 2, 0.0f);
    m_anaPos = srcPos;
    m_havePrev = false;
    m_srcAtOut = srcPos;
    if (m_window.size() != GRAIN) {
        m_window.resize(GRAIN);
        for (int i = 0; i < GRAIN; ++i) {
            m_window[i] = float(0.5 - 0.5 * std::cos(2.0 * PI * i / GRAIN)); // periodic Hann: halves add up to 1
        }
    }
}

void PautaReferenceAudio::makeGrain(const Pcm& pcm)
{
    const long long nominal = (long long)std::llround(m_anaPos);
    long long start = nominal;

    if (m_havePrev) {
        // WSOLA: move the grain a little so its waves line up with what naturally follows the previous one
        const long long natural = (long long)std::llround(m_prevStart) + HOP;
        double best = -1e30;
        for (int k = -SEARCH; k <= SEARCH; k += SEARCH_STEP) {
            double c = 0;
            for (int i = 0; i < HOP; i += CORR_STEP) {
                const float a = sampleAt(pcm, nominal + k + i, 0) + sampleAt(pcm, nominal + k + i, 1);
                const float b = sampleAt(pcm, natural + i, 0) + sampleAt(pcm, natural + i, 1);
                c += a * b;
            }
            if (c > best) {
                best = c;
                start = nominal + k;
            }
        }
    }

    const size_t base = m_fifo.size();
    m_fifo.resize(base + HOP * 2);
    for (int i = 0; i < GRAIN; ++i) {
        const float w = m_window[i];
        const float l = w * sampleAt(pcm, start + i, 0);
        const float r = w * sampleAt(pcm, start + i, 1);
        if (i < HOP) {
            m_fifo[base + i * 2] = m_tail[i * 2] + l;
            m_fifo[base + i * 2 + 1] = m_tail[i * 2 + 1] + r;
        } else {
            m_tail[(i - HOP) * 2] = l;
            m_tail[(i - HOP) * 2 + 1] = r;
        }
    }

    m_prevStart = double(start);
    m_havePrev = true;
    m_anaPos += HOP * m_usedRate;
}

void PautaReferenceAudio::mix(float* out, samples_t frames, unsigned channels, msecs_t clockBefore, msecs_t clockAfter)
{
    {
        std::unique_lock<std::mutex> lock(m_mutex, std::try_to_lock);
        if (lock.owns_lock()) {
            m_playing = m_pcm;
        }
    }

    const unsigned outRate = m_outRate.load();
    if (!m_playing || outRate == 0 || m_playing->rate != outRate || channels == 0 || clockAfter == clockBefore) {
        // nothing to play, wrong sample rate (reloaded by the app), or the score is not moving (stopped, count-in)
        m_needReset = true;
        return;
    }

    const Pcm& pcm = *m_playing;
    const double rate = std::clamp(m_rate.load(), 0.1, 4.0);
    const float vol = m_volume.load();

    // where the recording should be at the start of this block
    const double expected = m_offsetSecs.load() * outRate + (double(clockBefore) / 1000000.0) * rate * outRate;

    if (rate != m_usedRate) {
        m_usedRate = rate;
        m_needReset = true;
    }
    if (m_needReset || std::abs(m_srcAtOut - expected) > RESYNC_SECS * outRate) {
        resetStretch(expected);
        m_needReset = false;
    }

    const bool stretch = std::abs(rate - 1.0) > 0.001;
    static const bool debugLog = std::getenv("PAUTA_DEBUG_REFAUDIO") != nullptr;
    double energy = 0;
    for (samples_t f = 0; f < frames; ++f) {
        float l, r;
        if (stretch) {
            if (m_fifoRead >= m_fifo.size() / 2) {
                m_fifo.clear();
                m_fifoRead = 0;
                makeGrain(pcm);
            }
            l = m_fifo[m_fifoRead * 2];
            r = m_fifo[m_fifoRead * 2 + 1];
            ++m_fifoRead;
        } else {
            const long long src = (long long)std::llround(m_srcAtOut);
            l = sampleAt(pcm, src, 0);
            r = sampleAt(pcm, src, 1);
        }
        m_srcAtOut += rate;

        energy += double(l) * l + double(r) * r;
        static FILE* dump = std::getenv("PAUTA_DEBUG_REFAUDIO_DUMP") ? std::fopen(std::getenv("PAUTA_DEBUG_REFAUDIO_DUMP"), "wb") : nullptr;
        if (dump) { // test hook: raw float stereo of what the recording adds to the output
            const float lr[2] = { l * vol, r * vol };
            std::fwrite(lr, sizeof(float), 2, dump);
            std::fflush(dump);
        }
        if (channels == 1) {
            out[f] += 0.5f * (l + r) * vol;
        } else {
            out[f * channels] += l * vol;
            out[f * channels + 1] += r * vol;
        }
    }

    if (debugLog) {
        static samples_t counted = 0;
        static double sum = 0;
        counted += frames;
        sum += energy;
        if (counted >= outRate) {
            LOGI() << "[Pauta refaudio] clock " << (clockBefore / 1000) << " ms, recording at " << (m_srcAtOut / outRate)
                   << " s, offset " << m_offsetSecs.load() << " s, rate " << rate << ", rms " << std::sqrt(sum / (2.0 * counted));
            counted = 0;
            sum = 0;
        }
    }
}
