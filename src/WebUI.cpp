#include "WebUI.h"
#include "BinaryData.h"

namespace ad
{
static const juce::Colour pageBackground { 0xff0e1013 };

class WebUI::Browser final : public juce::WebBrowserComponent
{
public:
    using juce::WebBrowserComponent::WebBrowserComponent;

    // La pagina resta sempre quella interna: i link esterni si aprono nel browser di sistema.
    bool pageAboutToLoad (const juce::String& newURL) override
    {
        if (newURL.startsWith (getResourceProviderRoot()))
            return true;

        if (newURL.startsWithIgnoreCase ("https://"))
            juce::URL (newURL).launchInDefaultBrowser();

        return false;
    }

    void newWindowAttemptingToLoad (const juce::String& newURL) override
    {
        if (newURL.startsWithIgnoreCase ("https://"))
            juce::URL (newURL).launchInDefaultBrowser();
    }
};

static juce::File webViewDataFolder (const juce::String& mode)
{
    // Cartella scrivibile per i dati della WebView2: quella predefinita sta accanto
    // all'eseguibile dell'host (Program Files) e li' la WebView non parte.
    // Una cartella per ogni programma ospite: due processi che usano la stessa
    // cartella con opzioni del browser diverse (per esempio una DAW con una sua
    // policy WebView2) si escludono a vicenda e il secondo resta senza pagina.
    auto exe = juce::File::getSpecialLocation (juce::File::hostApplicationPath)
                   .getFileNameWithoutExtension();
    auto name = juce::File::createLegalFileName (mode + "-" + exe).replaceCharacter (' ', '_');

    auto dir = juce::File::getSpecialLocation (juce::File::windowsLocalAppData)
                   .getChildFile ("AudioDiagnostica")
                   .getChildFile ("WebView2")
                   .getChildFile (name.isNotEmpty() ? name : juce::String ("host"));
    dir.createDirectory();
    return dir;
}

WebUI::WebUI (WebUIHost hostToUse) : host (std::move (hostToUse))
{
    auto* info = new juce::DynamicObject();
    info->setProperty ("mode", host.mode);
    info->setProperty ("version", AD_VERSION_STRING);

    using Options = juce::WebBrowserComponent::Options;

    auto options = Options {}
        .withBackend (Options::Backend::webview2)
        .withWinWebView2Options (Options::WinWebView2 {}
                                     .withUserDataFolder (webViewDataFolder (host.mode))
                                     .withStatusBarDisabled()
                                     .withBackgroundColour (pageBackground))
        .withNativeIntegrationEnabled()
        .withKeepPageLoadedWhenBrowserIsHidden()
        .withInitialisationData ("adHost", juce::var (info))
        .withNativeFunction ("adCall",
                             [this] (const juce::Array<juce::var>& args,
                                     juce::WebBrowserComponent::NativeFunctionCompletion complete)
                             {
                                 juce::var result;

                                 if (host.call != nullptr && args.size() > 0)
                                     result = host.call (args[0].toString(),
                                                         args.size() > 1 ? args[1] : juce::var());

                                 complete (result);
                             })
        .withResourceProvider ([this] (const juce::String& url) { return provide (url); });

    browser = std::make_unique<Browser> (options);
    addAndMakeVisible (*browser);
    browser->goToURL (juce::WebBrowserComponent::getResourceProviderRoot());
}

WebUI::~WebUI() = default;

void WebUI::resized()
{
    browser->setBounds (getLocalBounds());
}

void WebUI::paint (juce::Graphics& g)
{
    g.fillAll (pageBackground);
}

std::optional<Resource> WebUI::provide (const juce::String& url) const
{
    const auto path = url.upToFirstOccurrenceOf ("?", false, false);

    if (path == "/" || path == "/index.html")
    {
        const auto* begin = reinterpret_cast<const std::byte*> (BinaryData::index_html);
        return Resource { std::vector<std::byte> (begin, begin + BinaryData::index_htmlSize),
                          "text/html" };
    }

    if (host.resource != nullptr)
        return host.resource (path);

    return std::nullopt;
}
}
