#pragma once

#include <juce_gui_extra/juce_gui_extra.h>

namespace ad
{
using Resource = juce::WebBrowserComponent::Resource;

/** Cio' che distingue app e plugin: il resto dell'interfaccia e' identico. */
struct WebUIHost
{
    juce::String mode;   // "app" oppure "plugin"

    /** Chiamate dalla pagina (window.__JUCE__ -> adCall). Eseguita sul thread dei messaggi. */
    std::function<juce::var (const juce::String& command, const juce::var& argument)> call;

    /** Risorse dinamiche servite alla pagina, ad esempio l'audio catturato. */
    std::function<std::optional<Resource> (const juce::String& path)> resource;
};

/** Mostra ui/index.html in una WebView2 e la collega al codice nativo. */
class WebUI final : public juce::Component
{
public:
    explicit WebUI (WebUIHost hostToUse);
    ~WebUI() override;

    void resized() override;
    void paint (juce::Graphics&) override;

private:
    class Browser;

    std::optional<Resource> provide (const juce::String& url) const;

    WebUIHost host;
    std::unique_ptr<Browser> browser;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (WebUI)
};
}
