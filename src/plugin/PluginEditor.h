#pragma once

#include "PluginProcessor.h"
#include "WebUI.h"

namespace ad
{
class PluginEditor final : public juce::AudioProcessorEditor
{
public:
    explicit PluginEditor (PluginProcessor&);
    ~PluginEditor() override;

    void resized() override;

private:
    PluginProcessor& owner;
    std::unique_ptr<WebUI> ui;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PluginEditor)
};
}
