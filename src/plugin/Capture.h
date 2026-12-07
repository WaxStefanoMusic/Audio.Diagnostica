#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_core/juce_core.h>

namespace ad
{
/** Registra l'audio che attraversa il plugin, per analizzarlo poi nell'interfaccia.

    Il thread audio scrive solo in una coda senza blocchi e senza allocazioni;
    un thread a bassa priorita' la svuota nella memoria di cattura.
*/
class Capture final : private juce::Thread
{
public:
    enum State { idle = 0, armed = 1, recording = 2, done = 3 };

    Capture();
    ~Capture() override;

    void prepare (double newSampleRate, int newNumChannels);

    /** Thread audio. songSeconds < 0 se l'host non comunica la posizione. */
    void process (const juce::AudioBuffer<float>& buffer, int numChannels,
                  bool hostIsPlaying, double songSeconds) noexcept;

    /** Thread dei messaggi. */
    void start (bool followTransport);
    void stop();
    void clear();

    juce::var status();
    std::vector<std::byte> snapshot();

    static constexpr double maxMinutes = 15.0;

private:
    void run() override;
    void drain();
    void reset();

    static constexpr int fifoSize = 1 << 17;

    juce::AbstractFifo fifo { fifoSize };
    juce::HeapBlock<float> ring[2];

    juce::CriticalSection storageLock;
    std::vector<float> storage[2];

    std::atomic<int> state { idle };
    std::atomic<bool> follow { true }, playing { false }, discontinuous { false }, overflow { false };
    std::atomic<double> sampleRate { 48000.0 }, songStart { -1.0 };
    std::atomic<int> channels { 2 }, captureId { 0 };
    std::atomic<juce::int64> written { 0 }, maxFrames { 0 };
    std::atomic<float> peak { 0.0f };

    double expectedSongSeconds = -1.0;   // solo thread audio

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Capture)
};
}
