#include "PresetDialog.h"

#include "UiTheme.h"

namespace voicerack
{
    namespace
    {
        constexpr float cornerRadius = 6.0f;
        constexpr int buttonWidth = 52;
        constexpr int buttonHeight = 22;
        constexpr int padding = 10;
    }

    PresetNameDialog::PresetNameDialog (const juce::String& initialName)
    {
        setOpaque (false);
        setInterceptsMouseClicks (true, true);

        nameField.setText (initialName, juce::dontSendNotification);
        nameField.setSelectAllWhenFocused (true);
        nameField.setFont (theme::uiFont (12.0f));
        nameField.setColour (juce::TextEditor::backgroundColourId, theme::bg);
        nameField.setColour (juce::TextEditor::outlineColourId, theme::border);
        nameField.setColour (juce::TextEditor::focusedOutlineColourId, theme::accent);
        nameField.setColour (juce::TextEditor::textColourId, theme::text);
        nameField.setColour (juce::TextEditor::highlightColourId, theme::accent.withAlpha (0.35f));
        nameField.setColour (juce::CaretComponent::caretColourId, theme::accent);
        nameField.setBorder (juce::BorderSize<int> (4, 6, 4, 6));

        nameField.onReturnKey = [this]
        {
            if (onSave != nullptr)
                onSave (nameField.getText().trim());
        };

        nameField.onEscapeKey = [this]
        {
            if (onCancel != nullptr)
                onCancel();
        };

        addAndMakeVisible (nameField);
    }

    PresetNameDialog::~PresetNameDialog() = default;

    void PresetNameDialog::focusNameField()
    {
        nameField.grabKeyboardFocus();
    }

    juce::Rectangle<int> PresetNameDialog::saveArea() const
    {
        return { getWidth() - padding - buttonWidth, getHeight() - padding - buttonHeight,
                 buttonWidth, buttonHeight };
    }

    juce::Rectangle<int> PresetNameDialog::cancelArea() const
    {
        auto save = saveArea();
        return save.translated (-(buttonWidth + 6), 0);
    }

    void PresetNameDialog::resized()
    {
        nameField.setBounds (padding, 30, getWidth() - padding * 2, 24);
    }

    void PresetNameDialog::paint (juce::Graphics& g)
    {
        const auto bounds = getLocalBounds().toFloat();

        // Same surface/border as the preset row controls, plus a soft shadow so the
        // card reads as floating over the slot rows it covers.
        g.setColour (juce::Colours::black.withAlpha (0.45f));
        g.fillRoundedRectangle (bounds.translated (0.0f, 2.0f), cornerRadius + 2.0f);

        g.setColour (theme::panel2);
        g.fillRoundedRectangle (bounds, cornerRadius);

        g.setColour (theme::border);
        g.drawRoundedRectangle (bounds.reduced (0.5f), cornerRadius, 1.0f);

        g.setColour (theme::text2);
        g.setFont (theme::uiFont (11.5f));
        g.drawText (juce::String::fromUTF8 ("预设名称"), padding, 8, getWidth() - padding * 2, 18,
                    juce::Justification::centredLeft, false);

        const auto drawButton = [&g] (juce::Rectangle<int> area, const juce::String& text,
                                      bool primary, bool isHovered)
        {
            const auto r = area.toFloat();

            if (primary)
            {
                g.setColour (isHovered ? theme::accentSoft : theme::accent);
                g.fillRoundedRectangle (r, 4.0f);
                g.setColour (juce::Colour (0xffffffff));
            }
            else
            {
                g.setColour (isHovered ? theme::panel3 : juce::Colour (0x00000000));
                g.fillRoundedRectangle (r, 4.0f);
                g.setColour (isHovered ? theme::border2 : theme::border);
                g.drawRoundedRectangle (r.reduced (0.5f), 4.0f, 1.0f);
                g.setColour (isHovered ? theme::text : theme::text2);
            }

            g.setFont (theme::uiFont (12.0f));
            g.drawText (text, area, juce::Justification::centred, false);
        };

        drawButton (saveArea(), juce::String::fromUTF8 ("保存"), true, hovered == Hit::save);
        drawButton (cancelArea(), juce::String::fromUTF8 ("取消"), false, hovered == Hit::cancel);
    }

    void PresetNameDialog::mouseMove (const juce::MouseEvent& e)
    {
        const auto p = e.getPosition();

        Hit next = Hit::none;

        if (saveArea().contains (p))
            next = Hit::save;
        else if (cancelArea().contains (p))
            next = Hit::cancel;

        if (next != hovered)
        {
            hovered = next;
            repaint();
        }
    }

    void PresetNameDialog::mouseExit (const juce::MouseEvent&)
    {
        if (hovered != Hit::none)
        {
            hovered = Hit::none;
            repaint();
        }
    }

    void PresetNameDialog::mouseUp (const juce::MouseEvent& e)
    {
        const auto p = e.getPosition();

        if (saveArea().contains (p))
        {
            if (onSave != nullptr)
                onSave (nameField.getText().trim());

            return;
        }

        if (cancelArea().contains (p) && onCancel != nullptr)
            onCancel();
    }
}