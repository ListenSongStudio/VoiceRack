#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

namespace voicerack
{
    /**
        Small in-editor dialog for naming a preset.

        Deliberately not juce::AlertWindow: that one brings its own chrome, size and
        typography and reads as a different application pasted into the plugin. This
        is a plain child component painted with the same palette as the rest of the
        UI — one label, one field, two buttons.
    */
    class PresetNameDialog : public juce::Component
    {
    public:
        explicit PresetNameDialog (const juce::String& initialName);
        ~PresetNameDialog() override;

        void paint (juce::Graphics&) override;
        void resized() override;
        void mouseUp (const juce::MouseEvent&) override;
        void mouseMove (const juce::MouseEvent&) override;
        void mouseExit (const juce::MouseEvent&) override;

        static constexpr int dialogWidth  = 200;
        static constexpr int dialogHeight = 88;

        /** Called with the trimmed name; the dialog does not close itself. */
        std::function<void (const juce::String&)> onSave;
        std::function<void()> onCancel;

        void focusNameField();

    private:
        enum class Hit { none, save, cancel };

        juce::Rectangle<int> saveArea() const;
        juce::Rectangle<int> cancelArea() const;

        juce::TextEditor nameField;
        Hit hovered = Hit::none;
    };
}