#pragma once

#include <juce_core/juce_core.h>

namespace ad
{
/** Controlla l'ultima release su GitHub e, se richiesto, scarica l'installer.

    Stati: idle, checking, current, available, downloading, ready, error.
    L'installer viene accettato solo se arriva dalla pagina delle release della
    repository configurata e se dimensione e impronta SHA-256 coincidono con
    quelle dichiarate da GitHub.
*/
class Updater final : private juce::Thread
{
public:
    Updater();
    ~Updater() override;

    /** Avvia il controllo (una sola volta). Con download = true scarica anche l'installer. */
    void check (bool download);

    /** Stato corrente per l'interfaccia: { state, current, version, progress, error }. */
    juce::var status() const;

    /** Avvia l'installer scaricato in modalita' silenziosa. Chi chiama deve poi chiudere l'app. */
    bool install();

    static bool isNewer (const juce::String& candidate, const juce::String& current);

private:
    void run() override;
    void set (const juce::String& newState, const juce::String& newError = {});
    bool downloadInstaller (const juce::String& url, juce::int64 expectedSize, const juce::String& sha256);

    mutable juce::CriticalSection lock;
    juce::String state { "idle" }, version, error;
    double progress = 0.0;
    juce::File installer;
    bool wantDownload = false;
    std::atomic<bool> started { false };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Updater)
};
}
