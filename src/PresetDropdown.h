#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

namespace voicerack
{
    /**
        Preset dropdown panel, drawn inside the editor.

        JUCE's ComboBox shows its list through PopupMenu, which is a separate OS
        window with fixed chrome — it always reads as a context menu, never as a
        dropdown that belongs to the control. This panel is a normal child
        component instead: same width as the selector, rounded, v6 colours, ticked
        current item, hover highlight, and it scrolls when the list is long.

        The command rows (save / import / delete) live at the bottom of the same
        panel, separated from the presets by a hairline.
    */
    class PresetDropdown : public juce::Component
    {
    public:
        enum class Action { none, save, importPreset, deletePreset };

        PresetDropdown();

        /** Builds the row list: the presets, then save / import / delete. */
        void setPresets (const juce::StringArray& presetNames, int selectedIndex);

        /** Number of rows the panel will show for `presetCount` presets. */
        static int rowCountFor (int presetCount)   { return presetCount + commandCount; }

        void paint (juce::Graphics&) override;
        void mouseMove (const juce::MouseEvent&) override;
        void mouseExit (const juce::MouseEvent&) override;
        void mouseUp (const juce::MouseEvent&) override;
        void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;

        /** `presetIndex` is -1 for a command row, otherwise the preset that was clicked. */
        std::function<void (int presetIndex, Action)> onChosen;

        static constexpr int itemHeight = 28;
        static constexpr int padding = 6;
        static constexpr int commandCount = 3;

        /** Height needed for a list of `rows` entries, capped by the editor. */
        static int heightForRows (int rows, int maxHeight);

    private:
        struct Row
        {
            int presetIndex = -1;
            Action action = Action::none;
        };

        juce::String rowText (const Row&) const;
        int rowAt (juce::Point<int>) const;
        int visibleRowCount() const;
        void clampFirstVisible();

        juce::StringArray presets;
        juce::Array<Row> rows;
        int selectedIndex = -1;
        int hoveredRow = -1;
        int firstVisible = 0;
    };
} // namespace voicerack