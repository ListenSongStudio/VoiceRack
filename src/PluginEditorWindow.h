#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

namespace voicerack
{
    /**
        A floating window hosting one child plugin's own editor.

        The container must open this itself: Wave Link only ever sees VoiceRack, so
        it has no handle to the hosted plugin and cannot show its panel. Nothing is
        embedded in the rack — the child editor keeps its native pixel size here,
        and resizing the rack never touches it.
    */
    class PluginEditorWindow : public juce::DocumentWindow
    {
    public:
        PluginEditorWindow (const juce::String& pluginName,
                            juce::AudioProcessor& processorToShow,
                            std::function<void()> onClosed);

        void closeButtonPressed() override;

        /** False when the hosted plugin exposes no editor of its own. */
        bool hasPluginEditor() const noexcept { return pluginEditor != nullptr; }

    private:
        juce::AudioProcessorEditor* pluginEditor = nullptr;
        std::function<void()> closedCallback;

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PluginEditorWindow)
    };
} // namespace voicerack