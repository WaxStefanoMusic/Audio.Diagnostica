#include "PluginEditor.h"

namespace ad
{
PluginEditor::PluginEditor (PluginProcessor& p)
    : juce::AudioProcessorEditor (p), owner (p)
{
    WebUIHost host;
    host.mode = "plugin";

    host.call = [this] (const juce::String& command, const juce::var& argument) -> juce::var
    {
        auto& capture = owner.capture;

        if (command == "status")    return capture.status();
        if (command == "start")     { capture.start ((bool) argument); return capture.status(); }
        if (command == "stop")      { capture.stop();  return capture.status(); }
        if (command == "clear")     { capture.clear(); return capture.status(); }
        if (command == "update")    return owner.updater->status();

        return {};
    };

    host.resource = [this] (const juce::String& path) -> std::optional<Resource>
    {
        if (path.startsWith ("/capture/"))
            return Resource { owner.capture.snapshot(), "application/octet-stream" };

        return std::nullopt;
    };

    ui = std::make_unique<WebUI> (std::move (host));
    addAndMakeVisible (*ui);

    // Il plugin segnala soltanto che esiste una versione nuova: a installarla e' l'app.
    owner.updater->check (false);

    setResizable (true, true);
    setResizeLimits (620, 440, 7680, 4320);
    setSize (owner.editorWidth.load(), owner.editorHeight.load());
}

PluginEditor::~PluginEditor() = default;

void PluginEditor::resized()
{
    if (ui != nullptr)
        ui->setBounds (getLocalBounds());

    owner.editorWidth = getWidth();
    owner.editorHeight = getHeight();
}
}
