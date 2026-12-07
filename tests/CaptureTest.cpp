// Verifica che la cattura restituisca esattamente l'audio entrato e che la
// macchina a stati segua il trasporto del DAW. Esce con codice 0 se tutto torna.
#include "../src/plugin/Capture.h"
#include <cstdio>
#include <cstring>

namespace
{
int failures = 0;

void check (bool condition, const char* what)
{
    std::printf ("%s  %s\n", condition ? "ok  " : "FAIL", what);

    if (! condition)
        ++failures;
}

juce::String stateOf (ad::Capture& c)      { return c.status()["state"].toString(); }

// Blocchi con un contatore come segnale: sinistra = indice, destra = -indice.
void feed (ad::Capture& c, int numChannels, int blocks, int blockSize, bool playing, double& songSeconds,
           double sampleRate, juce::int64& counter, bool count)
{
    juce::AudioBuffer<float> buffer (numChannels, blockSize);

    for (int b = 0; b < blocks; ++b)
    {
        for (int i = 0; i < blockSize; ++i)
        {
            const auto v = count ? (float) (counter + i) : 0.5f;
            buffer.setSample (0, i, v);

            if (numChannels > 1)
                buffer.setSample (1, i, -v);
        }

        c.process (buffer, numChannels, playing, songSeconds);

        if (count)
            counter += blockSize;

        if (playing)
            songSeconds += blockSize / sampleRate;

        juce::Thread::sleep (1);
    }
}

std::vector<float> floats (const std::vector<std::byte>& bytes)
{
    std::vector<float> out (bytes.size() / sizeof (float));
    std::memcpy (out.data(), bytes.data(), out.size() * sizeof (float));
    return out;
}
}

int main()
{
    const auto sampleRate = 48000.0;

    {
        ad::Capture c;
        c.prepare (sampleRate, 2);
        double song = 12.0;
        juce::int64 counter = 0;

        c.start (true);
        feed (c, 2, 20, 480, false, song, sampleRate, counter, false);
        check (stateOf (c) == "armed", "con il trasporto fermo resta in attesa");

        feed (c, 2, 100, 480, true, song, sampleRate, counter, true);
        check (stateOf (c) == "recording", "parte quando il DAW va in riproduzione");

        feed (c, 2, 5, 480, false, song, sampleRate, counter, false);
        check (stateOf (c) == "done", "si ferma quando il DAW si ferma");

        const auto data = floats (c.snapshot());
        const size_t frames = 48000;
        check (data.size() == frames * 2, "48000 campioni per due canali");

        auto exact = data.size() == frames * 2;

        for (size_t i = 0; exact && i < frames; ++i)
            exact = juce::exactlyEqual (data[i], (float) i) && juce::exactlyEqual (data[frames + i], -(float) i);

        check (exact, "audio catturato identico a quello entrato, canali nell'ordine giusto");

        const auto st = c.status();
        check (std::abs ((double) st["songStart"] - 12.0) < 1.0e-9, "posizione nel brano all'inizio della cattura");
        check (! (bool) st["discontinuous"], "nessun salto segnalato su una riproduzione lineare");
        check (! (bool) st["overflow"], "nessun campione perso");
    }

    {
        ad::Capture c;
        c.prepare (sampleRate, 2);
        double song = 30.0;
        juce::int64 counter = 0;

        c.start (true);
        feed (c, 2, 50, 512, true, song, sampleRate, counter, true);
        song = 4.0;   // il DAW torna indietro (loop)
        feed (c, 2, 50, 512, true, song, sampleRate, counter, true);
        c.stop();
        check (stateOf (c) == "done", "stop manuale");
        check ((bool) c.status()["discontinuous"], "loop o salto del trasporto segnalato");
        check (floats (c.snapshot()).size() == (size_t) 100 * 512 * 2, "il loop non interrompe la cattura");
    }

    {
        ad::Capture c;
        c.prepare (44100.0, 1);
        double song = -1.0;
        juce::int64 counter = 0;

        c.start (false);
        feed (c, 1, 40, 256, false, song, 44100.0, counter, true);
        check (stateOf (c) == "recording", "senza seguire il trasporto parte subito");
        c.stop();

        const auto data = floats (c.snapshot());
        auto exact = data.size() == (size_t) 40 * 256;

        for (size_t i = 0; exact && i < data.size(); ++i)
            exact = juce::exactlyEqual (data[i], (float) i);

        check (exact, "cattura mono identica all'ingresso");
        check ((double) c.status()["songStart"] < 0.0, "posizione sconosciuta quando il DAW non la comunica");

        c.clear();
        check (stateOf (c) == "idle" && c.snapshot().empty(), "azzeramento");
    }

    std::printf ("%s\n", failures == 0 ? "TUTTO OK" : "ERRORI");
    return failures == 0 ? 0 : 1;
}
