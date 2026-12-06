#pragma once

#include <juce_core/juce_core.h>
#include <juce_gui_basics/juce_gui_basics.h>

#include <memory>
#include <vector>

namespace voicerack
{
    /** Rendering adapter for the verbatim tpl-author QR SVG (V17 9.3). */
    namespace qr
    {
        /**
         * Returns a COPY of `source` in which every shape element (rect, path,
         * circle, ellipse, polygon, polyline) that has no fill of its own and
         * sits inside a <g fill="..."> receives that inherited fill attribute.
         *
         * Why: juce::Drawable::createFromSVG does not inherit a <g fill> the way
         * browsers do, so the 535 data modules of the canonical QR (which rely on
         * <g fill="#224596">) were painted in the default colour and vanished on
         * the dark card. This only materialises an attribute the document already
         * implies: no coordinate, size, corner radius, colour value or element
         * order is touched, and nothing is generated or resampled.
         *
         * The same pass also makes the viewport explicit for JUCE: a nested
         * <svg x y width height viewBox> becomes a <g transform="matrix(...)">
         * (JUCE drops x / y of nested svg elements) and the root <svg> receives
         * width/height equal to its viewBox.
         */
        std::unique_ptr<juce::XmlElement> inheritGroupFills (const juce::XmlElement& source);

        /** One filled primitive of the code, already in root viewBox user units. */
        struct QrShape
        {
            juce::Path path;
            juce::Colour colour;
        };

        /** Every primitive of the canonical SVG in document order + its root viewBox. */
        struct QrScene
        {
            std::vector<QrShape> shapes;
            juce::Rectangle<float> viewBox;
        };

        /**
         * Flattens the adapted canonical SVG into plain filled paths ("draw each
         * primitive"): rects (with their rx/ry corner radius), the <path d> strings
         * via juce::Drawable::parseSVGPath and the nested-svg viewport transform.
         * Used for painting because juce::Drawable's own transform handling does
         * not render this document faithfully inside a plugin paint() call.
         */
        QrScene buildAuthorQrScene();

        /** Draws `scene` into `targetArea` (uniform scale, centred). */
        void drawQrScene (juce::Graphics& g, const QrScene& scene, juce::Rectangle<float> targetArea);

        /**
         * Parses the verbatim authorQr::kSvg string, applies inheritGroupFills and
         * builds the Drawable tree. Kept as the "JUCE can parse the adapted
         * document" proof; the card paints through buildAuthorQrScene instead.
         */
        std::unique_ptr<juce::Drawable> loadAuthorQrDrawable();
    }
}
