#include "PluginEditorWindow.h"

#include "UiTheme.h"

namespace voicerack
{
    PluginEditorWindow::PluginEditorWindow (const juce::String& pluginName,
                                            juce::AudioProcessor& processorToShow,
                                            std::function<void()> onClosed)
        : juce::DocumentWindow (pluginName,
                                theme::bg,
                                juce::DocumentWindow::closeButton
                                    | juce::DocumentWindow::minimiseButton),
          closedCallback (std::move (onClosed))
    {
        setUsingNativeTitleBar (true);
        setColour (juce::DocumentWindow::backgroundColourId, theme::bg);

        if ((pluginEditor = processorToShow.createEditor()) != nullptr)
        {
            setContentOwned (pluginEditor, true);
            setResizable (pluginEditor->isResizable(), false);
            setResizeLimits (juce::jmax (180, pluginEditor->getWidth() / 2),
                             juce::jmax (120, pluginEditor->getHeight() / 2),
                             4096, 4096);
        }
        else
        {
            setSize (320, 120);
        }

        if (getWidth() < 80 || getHeight() < 60)
            setSize (400, 300);

        centreWithSize (getWidth(), getHeight());
        setVisible (true);
        toFront (true);
    }

    void PluginEditorWindow::closeButtonPressed()
    {
        setVisible (false);

        auto callback = closedCallback;

        if (callback != nullptr)
            callback();
    }
} // namespace voicerack