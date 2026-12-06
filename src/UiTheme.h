#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

namespace voicerack
{
    /** Colours and fonts copied verbatim from 聆歌通用界面设计规范 v6 `:root`. */
    namespace theme
    {
        inline const juce::Colour bg      { 0xff161616 };
        inline const juce::Colour panel1  { 0xff0f0f11 };
        inline const juce::Colour panel2  { 0xff1c1c22 };
        inline const juce::Colour panel3  { 0xff26262e };
        inline const juce::Colour panel4  { 0xff303038 };
        inline const juce::Colour border   { 0xff2a2a30 };
        inline const juce::Colour border2  { 0xff3a3a42 };
        inline const juce::Colour text     { 0xffe2e2ea };
        inline const juce::Colour text2    { 0xffa8a8b2 };
        inline const juce::Colour text3    { 0xff7c7c86 };
        inline const juce::Colour dim      { 0xff5e5e68 };
        inline const juce::Colour accent   { 0xff4a8fd8 };
        inline const juce::Colour accentSoft { 0xff7fb6ee };
        inline const juce::Colour success  { 0xff3fb950 };
        inline const juce::Colour error    { 0xffef4444 };
        inline const juce::Colour danger   { 0xffef4444 };
        inline const juce::Colour purple     { 0xff9b7fd4 };
        inline const juce::Colour purpleSoft { 0xffb49be8 };

        /** v6 --font starts with Segoe UI, then the CJK face. JUCE needs the CJK
            face named explicitly or Chinese glyphs drop out. */
        inline juce::Font uiFont (float height, bool bold = false)
        {
            return juce::Font (juce::FontOptions ("Microsoft YaHei UI",
                                                  height,
                                                  bold ? juce::Font::bold : juce::Font::plain));
        }

        inline juce::Font monoFont (float height)
        {
            return juce::Font (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(),
                                                  height, juce::Font::plain));
        }

        inline float textWidth (const juce::Font& font, const juce::String& text)
        {
            juce::GlyphArrangement glyphs;
            glyphs.addLineOfText (font, text, 0.0f, 0.0f);
            return glyphs.getBoundingBox (0, -1, true).getWidth();
        }

        /** Rounded panel fill + 1px border, the `.slot` look. */
        inline void drawPanel (juce::Graphics& g, juce::Rectangle<float> area,
                               juce::Colour fill, juce::Colour stroke, float radius = 6.0f)
        {
            g.setColour (fill);
            g.fillRoundedRectangle (area, radius);
            g.setColour (stroke);
            g.drawRoundedRectangle (area.reduced (0.5f), radius, 1.0f);
        }

        /**
            The "adjust" glyph: three slider rails with one knob each, no frame.
            Geometry follows 调节控制2.svg (knobs at 0.30 / 0.74 / 0.44 of the width),
            with the knobs scaled up so they stay legible at a 14 px button.
        */
        inline juce::Path sliderIcon (juce::Rectangle<float> area)
        {
            juce::Path path;

            const auto left = area.getX();
            const auto right = area.getRight();
            const auto height = area.getHeight();
            const auto knobRadius = juce::jlimit (1.4f, 1.9f, height * 0.13f);
            const auto knobPositions = { 0.30f, 0.74f, 0.44f };

            for (int i = 0; i < 3; ++i)
            {
                const auto y = area.getY() + height * ((float) i + 0.5f) / 3.0f;
                const auto x = left + (right - left) * knobPositions.begin()[i];

                // Rails stop at the knob so the ring stays clean at 1 px.
                path.startNewSubPath (left, y);
                path.lineTo (x - knobRadius, y);
                path.startNewSubPath (x + knobRadius, y);
                path.lineTo (right, y);

                path.addEllipse (x - knobRadius, y - knobRadius, knobRadius * 2.0f, knobRadius * 2.0f);
            }

            return path;
        }

        /** Power dot: filled accent when on, hollow grey when off. */
        inline void drawPowerDot (juce::Graphics& g, juce::Rectangle<float> area,
                                  bool on, juce::Colour accentColour)
        {
            const auto circle = area.withSizeKeepingCentre (11.0f, 11.0f);

            if (on)
            {
                g.setColour (accentColour.withAlpha (0.16f));
                g.fillEllipse (circle.expanded (3.0f));
                g.setColour (accentColour);
                g.fillEllipse (circle);
                g.setColour (juce::Colours::white);
                g.fillEllipse (circle.withSizeKeepingCentre (3.0f, 3.0f));
            }
            else
            {
                g.setColour (juce::Colour (0xff34343d));
                g.fillEllipse (circle);
                g.setColour (juce::Colour (0xff44444e));
                g.drawEllipse (circle.reduced (0.5f), 1.0f);
                g.setColour (juce::Colour (0xff6b6b75));
                g.fillEllipse (circle.withSizeKeepingCentre (3.0f, 3.0f));
            }
        }
    }
} // namespace voicerack