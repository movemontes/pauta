/*
 * SPDX-License-Identifier: GPL-3.0-only
 * Pauta: reads the reference recording. On the Mac, the system's own decoder (mp3, m4a/aac, wav, aiff, flac...).
 */
#include "pautareferenceaudio.h"

#ifdef __APPLE__
#include <AudioToolbox/AudioToolbox.h>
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
#else
    // TODO Pauta Windows: decode with Media Foundation (see buildscripts/pauta/WINDOWS.md)
    (void)path;
    (void)rate;
    error = "not supported on this system yet";
    return false;
#endif
}
