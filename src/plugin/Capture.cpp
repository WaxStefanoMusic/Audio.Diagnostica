#include "Capture.h"

namespace ad
{
Capture::Capture() : juce::Thread ("Audio Diagnostica capture")
{
    for (auto& r : ring)
        r.calloc (fifoSize);

    maxFrames = (juce::int64) (maxMinutes * 60.0 * 48000.0);
    startThread (juce::Thread::Priority::low);
}

Capture::~Capture()
{
    stopThread (2000);
}

void Capture::prepare (double newSampleRate, int newNumChannels)
{
    // Se cambia il formato, una cattura esistente non e' piu' coerente: si riparte da zero.
    if (! juce::approximatelyEqual (newSampleRate, sampleRate.load())
        || juce::jlimit (1, 2, newNumChannels) != channels.load())
    {
        reset();
        sampleRate = newSampleRate;
        channels = juce::jlimit (1, 2, newNumChannels);
        maxFrames = (juce::int64) (maxMinutes * 60.0 * newSampleRate);
    }
}

void Capture::process (const juce::AudioBuffer<float>& buffer, int numChannels,
                       bool hostIsPlaying, double songSeconds) noexcept
{
    const auto numSamples = buffer.getNumSamples();

    if (numSamples <= 0 || numChannels <= 0)
        return;

    auto level = 0.0f;

    for (int ch = 0; ch < juce::jmin (2, numChannels); ++ch)
        level = juce::jmax (level, buffer.getMagnitude (ch, 0, numSamples));

    if (level > peak.load (std::memory_order_relaxed))
        peak.store (level, std::memory_order_relaxed);

    playing.store (hostIsPlaying, std::memory_order_relaxed);

    auto current = state.load (std::memory_order_acquire);
    const auto followsTransport = follow.load (std::memory_order_relaxed);

    if (current == armed && (hostIsPlaying || ! followsTransport))
    {
        songStart.store (hostIsPlaying ? songSeconds : -1.0);
        expectedSongSeconds = hostIsPlaying ? songSeconds : -1.0;
        discontinuous.store (false);

        // Un comando arrivato nel frattempo dal thread dei messaggi ha la precedenza.
        if (! state.compare_exchange_strong (current, recording))
            return;

        current = recording;
    }

    if (current != recording)
        return;

    if (followsTransport && ! hostIsPlaying)
    {
        state.compare_exchange_strong (current, done);
        return;
    }

    if (hostIsPlaying && songSeconds >= 0.0)
    {
        if (expectedSongSeconds >= 0.0 && std::abs (songSeconds - expectedSongSeconds) > 0.25)
            discontinuous.store (true);   // loop o salto del trasporto

        expectedSongSeconds = songSeconds + numSamples / sampleRate.load (std::memory_order_relaxed);
    }

    int start1, size1, start2, size2;
    fifo.prepareToWrite (numSamples, start1, size1, start2, size2);

    if (size1 + size2 < numSamples)
        overflow.store (true);

    for (int ch = 0; ch < 2; ++ch)
    {
        const auto* source = buffer.getReadPointer (juce::jmin (ch, numChannels - 1));

        if (size1 > 0)
            juce::FloatVectorOperations::copy (ring[ch] + start1, source, size1);

        if (size2 > 0)
            juce::FloatVectorOperations::copy (ring[ch] + start2, source + size1, size2);
    }

    fifo.finishedWrite (size1 + size2);

    if (written.fetch_add (size1 + size2) + size1 + size2 >= maxFrames.load (std::memory_order_relaxed))
        state.compare_exchange_strong (current, done);
}

void Capture::run()
{
    while (! threadShouldExit())
    {
        drain();
        wait (25);
    }
}

void Capture::drain()
{
    const juce::ScopedLock sl (storageLock);
    const auto ready = fifo.getNumReady();

    if (ready <= 0)
        return;

    int start1, size1, start2, size2;
    fifo.prepareToRead (ready, start1, size1, start2, size2);
    const auto numCh = channels.load();

    for (int ch = 0; ch < numCh; ++ch)
    {
        storage[ch].insert (storage[ch].end(), ring[ch] + start1, ring[ch] + start1 + size1);
        storage[ch].insert (storage[ch].end(), ring[ch] + start2, ring[ch] + start2 + size2);
    }

    fifo.finishedRead (size1 + size2);
}

void Capture::reset()
{
    state.store (idle);
    juce::Thread::sleep (5);   // lascia finire un eventuale blocco audio in corso

    const juce::ScopedLock sl (storageLock);

    int start1, size1, start2, size2;
    fifo.prepareToRead (fifo.getNumReady(), start1, size1, start2, size2);
    fifo.finishedRead (size1 + size2);

    for (auto& s : storage)
        s.clear();

    written.store (0);
    songStart.store (-1.0);
    discontinuous.store (false);
    overflow.store (false);
    ++captureId;
}

void Capture::start (bool followTransport)
{
    reset();

    {
        const juce::ScopedLock sl (storageLock);
        const auto reserve = (size_t) (sampleRate.load() * 60.0 * 5.0);

        for (int ch = 0; ch < channels.load(); ++ch)
            storage[ch].reserve (reserve);
    }

    follow.store (followTransport);
    state.store (armed);
}

void Capture::stop()
{
    auto current = state.load();

    if (current == recording)
        state.compare_exchange_strong (current, done);
    else if (current == armed)
        state.compare_exchange_strong (current, idle);
}

void Capture::clear()
{
    reset();
}

juce::var Capture::status()
{
    static const char* const names[] = { "idle", "armed", "recording", "done" };

    auto* o = new juce::DynamicObject();
    o->setProperty ("state", names[juce::jlimit (0, 3, state.load())]);
    o->setProperty ("id", captureId.load());
    o->setProperty ("frames", (double) written.load());
    o->setProperty ("sampleRate", sampleRate.load());
    o->setProperty ("channels", channels.load());
    o->setProperty ("songStart", songStart.load());
    o->setProperty ("discontinuous", discontinuous.load());
    o->setProperty ("overflow", overflow.load());
    o->setProperty ("playing", playing.load());
    o->setProperty ("follow", follow.load());
    o->setProperty ("maxSeconds", maxMinutes * 60.0);
    o->setProperty ("peak", (double) peak.exchange (0.0f));
    return juce::var (o);
}

std::vector<std::byte> Capture::snapshot()
{
    drain();

    const juce::ScopedLock sl (storageLock);
    const auto numCh = channels.load();
    const auto frames = storage[0].size();
    std::vector<std::byte> bytes (frames * sizeof (float) * (size_t) numCh);

    // Formato: tutti i campioni del canale sinistro, poi tutti quelli del destro (float32).
    for (int ch = 0; ch < numCh; ++ch)
    {
        const auto count = juce::jmin (frames, storage[ch].size());

        if (count > 0)
            std::memcpy (bytes.data() + (size_t) ch * frames * sizeof (float),
                         storage[ch].data(), count * sizeof (float));
    }

    return bytes;
}
}
