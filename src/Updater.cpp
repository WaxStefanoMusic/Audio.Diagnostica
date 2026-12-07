#include "Updater.h"
#include <juce_cryptography/juce_cryptography.h>

namespace ad
{
static const char* const installerAssetName = "AudioDiagnostica-Setup.exe";

static juce::String repo()            { return AD_REPO_STRING; }
static juce::String releasePrefix()   { return "https://github.com/" + repo() + "/releases/download/"; }

static juce::URL::InputStreamOptions requestOptions (int* statusCode)
{
    return juce::URL::InputStreamOptions (juce::URL::ParameterHandling::inAddress)
        .withConnectionTimeoutMs (10000)
        .withNumRedirectsToFollow (5)
        .withExtraHeaders ("Accept: application/vnd.github+json\r\nUser-Agent: AudioDiagnostica/" AD_VERSION_STRING)
        .withStatusCode (statusCode);
}

Updater::Updater() : juce::Thread ("Audio Diagnostica updater") {}

Updater::~Updater()
{
    stopThread (4000);
}

void Updater::check (bool download)
{
    if (started.exchange (true))
        return;

    wantDownload = download;
    set ("checking");
    startThread (juce::Thread::Priority::low);
}

juce::var Updater::status() const
{
    const juce::ScopedLock sl (lock);
    auto* o = new juce::DynamicObject();
    o->setProperty ("state", state);
    o->setProperty ("current", AD_VERSION_STRING);
    o->setProperty ("version", version);
    o->setProperty ("progress", progress);
    o->setProperty ("error", error);
    return juce::var (o);
}

void Updater::set (const juce::String& newState, const juce::String& newError)
{
    const juce::ScopedLock sl (lock);
    state = newState;
    error = newError;
}

bool Updater::isNewer (const juce::String& candidate, const juce::String& current)
{
    const auto parse = [] (const juce::String& s)
    {
        juce::Array<int> parts;
        for (const auto& p : juce::StringArray::fromTokens (s.trimCharactersAtStart ("vV"), ".", {}))
            parts.add (p.getIntValue());
        while (parts.size() < 3)
            parts.add (0);
        return parts;
    };

    const auto a = parse (candidate), b = parse (current);

    for (int i = 0; i < 3; ++i)
        if (a[i] != b[i])
            return a[i] > b[i];

    return false;
}

void Updater::run()
{
    int statusCode = 0;
    auto stream = juce::URL ("https://api.github.com/repos/" + repo() + "/releases/latest")
                      .createInputStream (requestOptions (&statusCode));

    if (stream == nullptr)             { set ("error", "Nessuna connessione a GitHub"); return; }
    if (statusCode == 404)             { set ("current"); return; }   // nessuna release pubblicata
    if (statusCode != 200)             { set ("error", "GitHub ha risposto " + juce::String (statusCode)); return; }

    const auto json = juce::JSON::parse (stream->readEntireStreamAsString());
    const auto tag = json["tag_name"].toString();

    if (tag.isEmpty() || ! isNewer (tag, AD_VERSION_STRING))
    {
        set ("current");
        return;
    }

    juce::String url, sha256;
    juce::int64 size = 0;

    if (const auto* assets = json["assets"].getArray())
    {
        for (const auto& asset : *assets)
        {
            if (asset["name"].toString() == installerAssetName)
            {
                url = asset["browser_download_url"].toString();
                size = (juce::int64) asset["size"];
                sha256 = asset["digest"].toString().fromFirstOccurrenceOf ("sha256:", false, true);
            }
        }
    }

    {
        const juce::ScopedLock sl (lock);
        version = tag.trimCharactersAtStart ("vV");
    }

    // L'installer deve provenire dalle release di questa repository, via HTTPS.
    if (! url.startsWith (releasePrefix()))
    {
        set ("error", "La release non contiene un installer valido");
        return;
    }

    set ("available");

    if (! wantDownload || threadShouldExit())
        return;

    set ("downloading");

    if (downloadInstaller (url, size, sha256))
        set ("ready");
}

bool Updater::downloadInstaller (const juce::String& url, juce::int64 expectedSize, const juce::String& sha256)
{
    auto dir = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("AudioDiagnostica-Update");
    dir.deleteRecursively();
    dir.createDirectory();
    const auto target = dir.getChildFile (installerAssetName);

    int statusCode = 0;
    auto in = juce::URL (url).createInputStream (requestOptions (&statusCode));

    if (in == nullptr || statusCode != 200)
    {
        set ("error", "Download dell'aggiornamento non riuscito");
        return false;
    }

    {
        juce::FileOutputStream out (target);

        if (! out.openedOk())
        {
            set ("error", "Impossibile scrivere il file di aggiornamento");
            return false;
        }

        juce::HeapBlock<char> buffer (1 << 16);
        juce::int64 total = 0;

        for (;;)
        {
            if (threadShouldExit())
                return false;

            const auto n = in->read (buffer, 1 << 16);

            if (n <= 0)
                break;

            out.write (buffer, (size_t) n);
            total += n;

            const juce::ScopedLock sl (lock);
            progress = expectedSize > 0 ? juce::jlimit (0.0, 1.0, (double) total / (double) expectedSize) : 0.0;
        }

        out.flush();
    }

    if (expectedSize > 0 && target.getSize() != expectedSize)
    {
        target.deleteFile();
        set ("error", "Aggiornamento scaricato in modo incompleto");
        return false;
    }

    if (sha256.isNotEmpty() && ! juce::SHA256 (target).toHexString().equalsIgnoreCase (sha256))
    {
        target.deleteFile();
        set ("error", "L'aggiornamento scaricato non corrisponde a quello pubblicato");
        return false;
    }

    const juce::ScopedLock sl (lock);
    installer = target;
    progress = 1.0;
    return true;
}

/** Vero se questa copia dell'app e' stata installata con /CURRENTUSER (registrata sotto HKCU). */
static bool installedForCurrentUserOnly()
{
   #if JUCE_WINDOWS
    const auto location = juce::WindowsRegistry::getValue (
        R"(HKEY_CURRENT_USER\Software\Microsoft\Windows\CurrentVersion\Uninstall\)"
        R"({8D1F6C0A-5B7E-4E0B-9C55-A1D10A6D1A57}_is1\InstallLocation)").unquoted().trim();

    if (location.isEmpty() || ! juce::File::isAbsolutePath (location))
        return false;

    return juce::File (location)
           == juce::File::getSpecialLocation (juce::File::currentExecutableFile).getParentDirectory();
   #else
    return false;
   #endif
}

bool Updater::install()
{
    juce::File file;

    {
        const juce::ScopedLock sl (lock);

        if (state != "ready")
            return false;

        file = installer;
    }

    // /NOCLOSEAPPLICATIONS: l'installer non deve mai chiudere un DAW aperto.
    juce::String arguments ("/SILENT /SUPPRESSMSGBOXES /NOCLOSEAPPLICATIONS /NORESTART /AUTOUPDATE");

    // Una copia installata per il solo utente resta tale: senza questo l'installer
    // chiederebbe i privilegi di amministratore e farebbe una seconda installazione.
    if (installedForCurrentUserOnly())
        arguments << " /CURRENTUSER";

    return file.existsAsFile() && file.startAsProcess (arguments);
}
}
