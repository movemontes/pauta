/*
 * SPDX-License-Identifier: GPL-3.0-only
 * Pauta: reads the reference recording with the system's own decoder (mp3, m4a/aac, wav, aiff, flac...):
 * AudioToolbox on the Mac, Media Foundation on Windows.
 */
#include "pautareferenceaudio.h"

#ifdef __APPLE__
#include <AudioToolbox/AudioToolbox.h>
#elif defined(_WIN32)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <mfapi.h>
#include <mfidl.h>
#include <mfreadwrite.h>
#include <mferror.h>
#include <algorithm>
#include <cmath>
#endif

#ifdef _WIN32
namespace {
template<class T> void pautaRelease(T*& p)
{
    if (p) {
        p->Release();
        p = nullptr;
    }
}

// Media Foundation gives float samples at the file's own rate and channels; make them 16-bit stereo at `rate`
bool pautaDecodeWithMediaFoundation(const std::string& path, unsigned rate, std::vector<int16_t>& stereo, std::string& error)
{
    const int wlen = MultiByteToWideChar(CP_UTF8, 0, path.c_str(), -1, nullptr, 0);
    if (wlen <= 0) {
        error = "bad path";
        return false;
    }
    std::wstring wpath(size_t(wlen), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, path.c_str(), -1, wpath.data(), wlen);

    // COM may already be set up on this thread (Qt does it on the main thread); then this just fails harmlessly
    const HRESULT comHr = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    const bool comMine = SUCCEEDED(comHr);
    if (FAILED(MFStartup(MF_VERSION, MFSTARTUP_LITE))) {
        if (comMine) {
            CoUninitialize();
        }
        error = "Media Foundation is not available";
        return false;
    }

    IMFSourceReader* reader = nullptr;
    IMFMediaType* want = nullptr;
    IMFMediaType* got = nullptr;
    std::vector<float> src; // interleaved, file channels
    UINT32 channels = 0;
    UINT32 srcRate = 0;
    bool ok = false;
    const size_t maxFrames = size_t(48000) * 60 * 30; // 30 minutes is plenty for one song

    do {
        if (FAILED(MFCreateSourceReaderFromURL(wpath.c_str(), nullptr, &reader))) {
            error = "cannot open";
            break;
        }
        reader->SetStreamSelection(DWORD(MF_SOURCE_READER_ALL_STREAMS), FALSE);
        reader->SetStreamSelection(DWORD(MF_SOURCE_READER_FIRST_AUDIO_STREAM), TRUE);

        if (FAILED(MFCreateMediaType(&want))) {
            error = "cannot convert";
            break;
        }
        want->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Audio);
        want->SetGUID(MF_MT_SUBTYPE, MFAudioFormat_Float);
        if (FAILED(reader->SetCurrentMediaType(DWORD(MF_SOURCE_READER_FIRST_AUDIO_STREAM), nullptr, want))
            || FAILED(reader->GetCurrentMediaType(DWORD(MF_SOURCE_READER_FIRST_AUDIO_STREAM), &got))) {
            error = "cannot convert";
            break;
        }
        got->GetUINT32(MF_MT_AUDIO_NUM_CHANNELS, &channels);
        got->GetUINT32(MF_MT_AUDIO_SAMPLES_PER_SECOND, &srcRate);
        if (channels == 0 || srcRate == 0) {
            error = "unknown format";
            break;
        }

        bool readFailed = false;
        for (;;) {
            DWORD flags = 0;
            IMFSample* sample = nullptr;
            if (FAILED(reader->ReadSample(DWORD(MF_SOURCE_READER_FIRST_AUDIO_STREAM), 0, nullptr, &flags, nullptr, &sample))) {
                readFailed = true;
                break;
            }
            if (sample) {
                IMFMediaBuffer* buffer = nullptr;
                if (SUCCEEDED(sample->ConvertToContiguousBuffer(&buffer))) {
                    BYTE* data = nullptr;
                    DWORD bytes = 0;
                    if (SUCCEEDED(buffer->Lock(&data, nullptr, &bytes))) {
                        const float* f = reinterpret_cast<const float*>(data);
                        src.insert(src.end(), f, f + bytes / sizeof(float));
                        buffer->Unlock();
                    }
                    pautaRelease(buffer);
                }
                pautaRelease(sample);
            }
            if ((flags & MF_SOURCE_READERF_ENDOFSTREAM) || src.size() / channels > maxFrames * 2) {
                break;
            }
        }
        if (readFailed && src.empty()) {
            error = "cannot read";
            break;
        }
        ok = true;
    } while (false);

    pautaRelease(got);
    pautaRelease(want);
    pautaRelease(reader);
    MFShutdown();
    if (comMine) {
        CoUninitialize();
    }
    if (!ok) {
        return false;
    }

    // to stereo at the app's rate (linear interpolation is fine for listening along)
    const size_t inFrames = src.size() / channels;
    const double step = double(srcRate) / double(rate);
    const size_t outFrames = std::min(size_t(double(inFrames) / step), maxFrames);
    stereo.resize(outFrames * 2);
    auto at = [&](size_t frame, unsigned ch) -> float {
        if (frame >= inFrames) {
            return 0.0f;
        }
        return src[frame * channels + (channels == 1 ? 0 : std::min<unsigned>(ch, channels - 1))];
    };
    for (size_t i = 0; i < outFrames; ++i) {
        const double pos = i * step;
        const size_t i0 = size_t(pos);
        const float t = float(pos - double(i0));
        for (unsigned ch = 0; ch < 2; ++ch) {
            const float v = at(i0, ch) * (1.0f - t) + at(i0 + 1, ch) * t;
            stereo[i * 2 + ch] = int16_t(std::lround(std::clamp(v, -1.0f, 1.0f) * 32767.0f));
        }
    }
    if (stereo.empty()) {
        error = "empty";
        return false;
    }
    return true;
}
}
#endif

bool muse::audio::engine::pautaDecodeAudioFile(const std::string& path, unsigned rate, std::vector<int16_t>& stereo,
                                               std::string& error)
{
    stereo.clear();
#ifdef __APPLE__
    CFURLRef url = CFURLCreateFromFileSystemRepresentation(nullptr, reinterpret_cast<const UInt8*>(path.c_str()),
                                                           CFIndex(path.size()), false);
    if (!url) {
        error = "bad path";
        return false;
    }

    ExtAudioFileRef file = nullptr;
    OSStatus st = ExtAudioFileOpenURL(url, &file);
    CFRelease(url);
    if (st != noErr || !file) {
        error = "cannot open (" + std::to_string(int(st)) + ")";
        return false;
    }

    // ask the system for 16-bit stereo at the app's sample rate: it converts and resamples for us
    AudioStreamBasicDescription fmt = {};
    fmt.mSampleRate = rate;
    fmt.mFormatID = kAudioFormatLinearPCM;
    fmt.mFormatFlags = kAudioFormatFlagIsSignedInteger | kAudioFormatFlagIsPacked;
    fmt.mChannelsPerFrame = 2;
    fmt.mBitsPerChannel = 16;
    fmt.mBytesPerFrame = 4;
    fmt.mFramesPerPacket = 1;
    fmt.mBytesPerPacket = 4;
    st = ExtAudioFileSetProperty(file, kExtAudioFileProperty_ClientDataFormat, sizeof(fmt), &fmt);
    if (st != noErr) {
        ExtAudioFileDispose(file);
        error = "cannot convert (" + std::to_string(int(st)) + ")";
        return false;
    }

    constexpr UInt32 CHUNK = 32768;
    constexpr size_t MAX_FRAMES = size_t(48000) * 60 * 30; // 30 minutes is plenty for one song
    std::vector<int16_t> buf(CHUNK * 2);
    for (;;) {
        AudioBufferList list;
        list.mNumberBuffers = 1;
        list.mBuffers[0].mNumberChannels = 2;
        list.mBuffers[0].mDataByteSize = CHUNK * 4;
        list.mBuffers[0].mData = buf.data();
        UInt32 frames = CHUNK;
        st = ExtAudioFileRead(file, &frames, &list);
        if (st != noErr) {
            ExtAudioFileDispose(file);
            error = "cannot read (" + std::to_string(int(st)) + ")";
            stereo.clear();
            return false;
        }
        if (frames == 0) {
            break;
        }
        stereo.insert(stereo.end(), buf.begin(), buf.begin() + frames * 2);
        if (stereo.size() / 2 > MAX_FRAMES) {
            break;
        }
    }
    ExtAudioFileDispose(file);

    if (stereo.empty()) {
        error = "empty";
        return false;
    }
    return true;
#elif defined(_WIN32)
    return pautaDecodeWithMediaFoundation(path, rate, stereo, error);
#else
    (void)path;
    (void)rate;
    error = "not supported on this system yet";
    return false;
#endif
}
