#include "PresetDropdown.h"

#include "UiTheme.h"

namespace voicerack
{
    namespace
    {
        constexpr float cornerRadius = 6.0f;
    }

    PresetDropdown::PresetDropdown()
    {
        setInterceptsMouseClicks (true, false);
        setMouseCursor (juce::MouseCursor::PointingHandCursor);
    }

    int PresetDropdown::heightForRows (int rows, int maxHeight)
    {
        return juce::jmin (padding * 2 + rows * itemHeight, maxHeight);
    }

    void PresetDropdown::setPresets (const juce::StringArray& presetNames, int selected)
    {
        presets = presetNames;
        rows.clearQuick();

        for (int i = 0; i < presets.size(); ++i)
            rows.add ({ i, Action::none });

        rows.add ({ -1, Action::save });
        rows.add ({ -1, Action::importPreset });
        rows.add ({ -1, Action::deletePreset });

        selectedIndex = selected;
        firstVisible = 0;
        hoveredRow = -1;
        repaint();
    }

    juce::String PresetDropdown::rowText (const Row& row) const
    {
        if (row.presetIndex >= 0 && row.presetIndex < presets.size())
            return presets[row.presetIndex];

        switch (row.action)
        {
            case Action::save:         return juce::String::fromUTF8 ("保存预设…");
            case Action::importPreset: return juce::String::fromUTF8 ("导入预设…");
            case Action::deletePreset: return juce::String::fromUTF8 ("删除当前预设");
            case Action::none:         break;
        }

        return {};
    }

    int PresetDropdown::visibleRowCount() const
    {
        return juce::jmax (1, (getHeight() - padding * 2) / itemHeight);
    }

    void PresetDropdown::clampFirstVisible()
    {
        const auto maxFirst = juce::jmax (0, rows.size() - visibleRowCount());
        firstVisible = juce::jlimit (0, maxFirst, firstVisible);
    }

    int PresetDropdown::rowAt (juce::Point<int> p) const
    {
        if (p.x < 1 || p.x > getWidth() - 1)
            return -1;

        const auto local = p.y - padding;

        if (local < 0)
            return -1;

        const auto row = firstVisible + local / itemHeight;

        return row < rows.size() ? row : -1;
    }

    void PresetDropdown::paint (juce::Graphics& g)
    {
        const auto area = getLocalBounds().toFloat();

        // Same surface as the selector: one fill, one border. A soft shadow
        // separates the panel from the rows it floats over.
        g.setColour (juce::Colours::black.withAlpha (0.45f));
        g.fillRoundedRectangle (area.translated (0.0f, 2.0f), cornerRadius + 2.0f);

        g.setColour (theme::panel2);
        g.fillRoundedRectangle (area, cornerRadius);
        g.setColour (theme::border);
        g.drawRoundedRectangle (area.reduced (0.5f), cornerRadius, 1.0f);

        const auto lastVisible = juce::jmin (rows.size(), firstVisible + visibleRowCount());
        const auto firstCommandRow = juce::jmax (0, rows.size() - commandCount);

        g.setFont (theme::uiFont (12.0f));

        for (int row = firstVisible; row < lastVisible; ++row)
        {
            const auto& entry = rows[row];
            const auto y = (float) (padding + (row - firstVisible) * itemHeight);

            juce::Rectangle<float> rowArea (4.0f, y, (float) getWidth() - 8.0f, (float) itemHeight);

            if (row == hoveredRow)
            {
                g.setColour (theme::panel3);
                g.fillRoundedRectangle (rowArea.reduced (0.0f, 2.0f), 5.0f);
            }

            // Commands are separated from the presets above them.
            if (row == firstCommandRow && firstCommandRow > 0)
            {
                g.setColour (theme::border);
                g.fillRect (juce::Rectangle<float> (10.0f, y + 0.5f, (float) getWidth() - 20.0f, 1.0f));
            }

            const auto isPreset = (entry.presetIndex >= 0);
            const auto isCurrent = isPreset && (entry.presetIndex == selectedIndex);
            const auto isCommand = ! isPreset;

            g.setColour (row == hoveredRow ? juce::Colours::white
                                           : (isCommand ? theme::text2
                                                        : (isCurrent ? theme::accentSoft : theme::text)));

            g.drawFittedText (rowText (entry),
                              juce::Rectangle<int> (11, (int) y, getWidth() - 11 - 22, itemHeight),
                              juce::Justification::centredLeft, 1);

            // Tick drawn as vector strokes, never as a glyph.
            if (isCurrent)
            {
                const auto cx = (float) getWidth() - 14.0f;
                const auto cy = y + (float) itemHeight * 0.5f;

                juce::Path tick;
                tick.startNewSubPath (cx - 4.0f, cy);
                tick.lineTo (cx - 1.0f, cy + 3.0f);
                tick.lineTo (cx + 4.5f, cy - 3.5f);

                g.setColour (theme::accentSoft);
                g.strokePath (tick, juce::PathStrokeType (1.6f, juce::PathStrokeType::curved,
                                                          juce::PathStrokeType::rounded));
            }
        }

        // Thin scrollbar when the list does not fit.
        if (rows.size() > visibleRowCount())
        {
            const auto trackH = (float) getHeight() - (float) padding * 2.0f;
            const auto thumbH = juce::jmax (18.0f, trackH * (float) visibleRowCount() / (float) rows.size());
            const auto maxFirst = juce::jmax (1, rows.size() - visibleRowCount());
            const auto thumbY = (float) padding + (trackH - thumbH) * (float) firstVisible / (float) maxFirst;

            g.setColour (juce::Colours::white.withAlpha (0.22f));
            g.fillRoundedRectangle (juce::Rectangle<float> ((float) getWidth() - 4.0f, thumbY, 2.0f, thumbH), 1.0f);
        }
    }

    void PresetDropdown::mouseMove (const juce::MouseEvent& e)
    {
        if (const auto row = rowAt (e.getPosition()); row != hoveredRow)
        {
            hoveredRow = row;
            repaint();
        }
    }

    void PresetDropdown::mouseExit (const juce::MouseEvent&)
    {
        if (hoveredRow != -1)
        {
            hoveredRow = -1;
            repaint();
        }
    }

    void PresetDropdown::mouseUp (const juce::MouseEvent& e)
    {
        const auto row = rowAt (e.getPosition());

        if (row < 0 || row >= rows.size())
            return;

        const auto entry = rows[row];

        if (onChosen != nullptr)
            onChosen (entry.presetIndex, entry.action);
    }

    void PresetDropdown::mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& wheel)
    {
        if (rows.size() <= visibleRowCount())
            return;

        firstVisible -= juce::roundToInt (wheel.deltaY > 0 ? 1.0f : -1.0f);
        clampFirstVisible();
        repaint();
    }
} // namespace voicerack