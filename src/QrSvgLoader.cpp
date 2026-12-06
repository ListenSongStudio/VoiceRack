#include "QrSvgLoader.h"

#include "res/QRResource.h"

namespace voicerack
{
    namespace qr
    {
        namespace
        {
            bool isShapeElement (const juce::XmlElement& element) noexcept
            {
                return element.hasTagNameIgnoringNamespace ("rect")
                    || element.hasTagNameIgnoringNamespace ("path")
                    || element.hasTagNameIgnoringNamespace ("circle")
                    || element.hasTagNameIgnoringNamespace ("ellipse")
                    || element.hasTagNameIgnoringNamespace ("polygon")
                    || element.hasTagNameIgnoringNamespace ("polyline");
            }

            bool isSvgElement (const juce::XmlElement& element) noexcept
            {
                return element.hasTagNameIgnoringNamespace ("svg");
            }

            /** Minimal "minx miny w h" reader; valid only when w and h are positive. */
            struct ViewBox
            {
                float x = 0.0f, y = 0.0f, w = 0.0f, h = 0.0f;
                bool valid = false;
            };

            ViewBox parseViewBox (const juce::XmlElement& element)
            {
                ViewBox box;
                if (! element.hasAttribute ("viewBox"))
                    return box;

                const auto tokens = juce::StringArray::fromTokens (element.getStringAttribute ("viewBox"), " ,", "");
                if (tokens.size() < 4)
                    return box;

                box.x = tokens[0].getFloatValue();
                box.y = tokens[1].getFloatValue();
                box.w = tokens[2].getFloatValue();
                box.h = tokens[3].getFloatValue();
                box.valid = box.w > 0.0f && box.h > 0.0f;
                return box;
            }

            /**
             * Depth-first walk that materialises what a browser implies but
             * juce::Drawable::createFromSVG does not do:
             *
             *  1. <g fill="..."> is inherited by descendant shapes without fill.
             *  2. A NESTED <svg x y width height viewBox> becomes a <g transform>:
             *     JUCE applies the nested viewBox but ignores x / y, so the centre
             *     WeChat icon landed at the top-left corner of the code. The
             *     transform is the standard SVG viewport mapping (uniform scale =
             *     min(w/vbw, h/vbh), centred, then offset by x / y).
             *  3. The ROOT <svg> gets width/height equal to its viewBox so the
             *     drawable's user space is exactly the viewBox (41 x 41 here)
             *     instead of the 900 x 900 the spec page uses on screen.
             *
             * Module coordinates, sizes, corner radii, colours and element order
             * are never touched; nothing is generated or resampled.
             */
            void inheritRecursively (juce::XmlElement& element, const juce::String& inheritedFill, bool isRoot)
            {
                juce::String fill = inheritedFill;
                if (element.hasTagNameIgnoringNamespace ("g"))
                {
                    if (element.hasAttribute ("fill"))
                        fill = element.getStringAttribute ("fill");
                }
                else if (isShapeElement (element) && ! element.hasAttribute ("fill")
                         && fill.isNotEmpty())
                {
                    element.setAttribute ("fill", fill);
                }

                if (isSvgElement (element))
                {
                    const auto viewBox = parseViewBox (element);

                    if (isRoot)
                    {
                        if (viewBox.valid)
                        {
                            element.setAttribute ("width", juce::String (viewBox.w));
                            element.setAttribute ("height", juce::String (viewBox.h));
                        }
                    }
                    else
                    {
                        const float x = element.getStringAttribute ("x", "0").getFloatValue();
                        const float y = element.getStringAttribute ("y", "0").getFloatValue();
                        const float w = element.getStringAttribute ("width", "0").getFloatValue();
                        const float h = element.getStringAttribute ("height", "0").getFloatValue();

                        juce::String transform;
                        if (viewBox.valid && w > 0.0f && h > 0.0f)
                        {
                            const float s = juce::jmin (w / viewBox.w, h / viewBox.h);
                            const float tx = x + (w - viewBox.w * s) * 0.5f - viewBox.x * s;
                            const float ty = y + (h - viewBox.h * s) * 0.5f - viewBox.y * s;
                            transform = "matrix(" + juce::String (s) + " 0 0 " + juce::String (s) + " "
                                      + juce::String (tx) + " " + juce::String (ty) + ")";
                        }
                        else
                        {
                            transform = "translate(" + juce::String (x) + " " + juce::String (y) + ")";
                        }

                        element.setTagName ("g");
                        element.setAttribute ("transform", transform);
                    }
                }

                // Nested <svg>/<g> keeps the surrounding inherited fill (CSS cascade).
                for (int i = 0; i < element.getNumChildElements(); ++i)
                    if (auto* child = element.getChildElement (i))
                        inheritRecursively (*child, fill, false);
            }
        }

        std::unique_ptr<juce::XmlElement> inheritGroupFills (const juce::XmlElement& source)
        {
            // XmlElement copy constructor clones the whole subtree; the original
            // (parsed from the verbatim string) is left untouched.
            auto copy = std::make_unique<juce::XmlElement> (source);
            inheritRecursively (*copy, juce::String(), true);
            return copy;
        }

        namespace
        {
            /** "#rgb" / "#rrggbb" / CSS colour name, exactly the two forms the document uses. */
            juce::Colour parseSvgColour (const juce::String& text, juce::Colour fallback)
            {
                const auto name = text.trim().unquoted();
                if (name.startsWith ("#"))
                {
                    auto hex = name.substring (1).toLowerCase();
                    if (hex.length() == 3)
                        hex = hex.substring (0, 1) + hex.substring (0, 1) + hex.substring (1, 2)
                            + hex.substring (1, 2) + hex.substring (2, 3) + hex.substring (2, 3);
                    if (hex.length() == 6)
                        return juce::Colour::fromRGB ((juce::uint8) hex.substring (0, 2).getHexValue32(),
                                                      (juce::uint8) hex.substring (2, 4).getHexValue32(),
                                                      (juce::uint8) hex.substring (4, 6).getHexValue32());
                    return fallback;
                }
                return juce::Colours::findColourForName (name, fallback);
            }

            /** Only the two forms inheritRecursively writes: matrix(a b c d e f) and translate(x y). */
            juce::AffineTransform parseTransformAttribute (const juce::String& text)
            {
                const auto body = text.fromFirstOccurrenceOf ("(", false, false)
                                     .upToFirstOccurrenceOf (")", false, false);
                const auto t = juce::StringArray::fromTokens (body, " ,", "");
                const auto v = [&t] (int i) { return t.size() > i ? t[i].getFloatValue() : 0.0f; };

                if (text.startsWithIgnoreCase ("matrix") && t.size() >= 6)
                    return juce::AffineTransform (v (0), v (2), v (4), v (1), v (3), v (5));
                if (text.startsWithIgnoreCase ("translate"))
                    return juce::AffineTransform::translation (v (0), v (1));
                return {};
            }

            float attr (const juce::XmlElement& e, const char* name, float fallback = 0.0f)
            {
                return e.getStringAttribute (name, juce::String (fallback)).getFloatValue();
            }

            void collectShapes (const juce::XmlElement& element, juce::Colour fill,
                                juce::AffineTransform transform, std::vector<QrShape>& out)
            {
                if (element.hasTagNameIgnoringNamespace ("g"))
                {
                    if (element.hasAttribute ("fill"))
                        fill = parseSvgColour (element.getStringAttribute ("fill"), fill);
                    if (element.hasAttribute ("transform"))
                        transform = parseTransformAttribute (element.getStringAttribute ("transform")).followedBy (transform);
                }
                else if (isShapeElement (element))
                {
                    const auto colour = element.hasAttribute ("fill")
                                            ? parseSvgColour (element.getStringAttribute ("fill"), fill)
                                            : fill;
                    juce::Path path;
                    const auto tag = element.getTagNameWithoutNamespace();

                    if (tag == "rect")
                    {
                        const auto x = attr (element, "x"), y = attr (element, "y");
                        const auto w = attr (element, "width"), h = attr (element, "height");
                        const auto rx = attr (element, "rx"), ry = attr (element, "ry");
                        if (rx > 0.0f || ry > 0.0f)
                            path.addRoundedRectangle (x, y, w, h, rx, ry > 0.0f ? ry : rx);
                        else
                            path.addRectangle (x, y, w, h);
                    }
                    else if (tag == "path")
                    {
                        path = juce::Drawable::parseSVGPath (element.getStringAttribute ("d"));
                        if (element.getStringAttribute ("fill-rule").trim().equalsIgnoreCase ("evenodd"))
                            path.setUsingNonZeroWinding (false);
                    }
                    else if (tag == "circle")
                    {
                        const auto r = attr (element, "r");
                        path.addEllipse (attr (element, "cx") - r, attr (element, "cy") - r, 2.0f * r, 2.0f * r);
                    }
                    else if (tag == "ellipse")
                    {
                        const auto rx = attr (element, "rx"), ry = attr (element, "ry");
                        path.addEllipse (attr (element, "cx") - rx, attr (element, "cy") - ry, 2.0f * rx, 2.0f * ry);
                    }
                    // polygon / polyline do not occur in the canonical document.

                    path.applyTransform (transform);
                    out.push_back ({ std::move (path), colour });
                }

                for (int i = 0; i < element.getNumChildElements(); ++i)
                    if (const auto* child = element.getChildElement (i))
                        collectShapes (*child, fill, transform, out);
            }
        }

        QrScene buildAuthorQrScene()
        {
            QrScene scene;
            const auto parsed = juce::XmlDocument::parse (juce::String (authorQr::kSvg));
            if (parsed == nullptr)
                return scene;

            const auto adapted = inheritGroupFills (*parsed);
            const auto box = parseViewBox (*adapted);
            scene.viewBox = box.valid ? juce::Rectangle<float> (box.x, box.y, box.w, box.h)
                                      : juce::Rectangle<float> (0.0f, 0.0f, 45.0f, 45.0f);
            collectShapes (*adapted, juce::Colours::black, {}, scene.shapes);
            return scene;
        }

        void drawQrScene (juce::Graphics& g, const QrScene& scene, juce::Rectangle<float> targetArea)
        {
            const auto box = scene.viewBox;
            if (box.isEmpty() || targetArea.isEmpty() || scene.shapes.empty())
                return;

            const float scale = juce::jmin (targetArea.getWidth() / box.getWidth(),
                                            targetArea.getHeight() / box.getHeight());
            const auto transform = juce::AffineTransform::scale (scale).translated (
                targetArea.getCentreX() - box.getCentreX() * scale,
                targetArea.getCentreY() - box.getCentreY() * scale);

            for (const auto& shape : scene.shapes)
            {
                // Bake the mapping into the path and use the single-argument fillPath:
                // the same route the spectrum uses, known to render correctly both in the
                // software renderer (unit test) and the Direct2D image context (snapshot tool).
                auto path = shape.path;
                path.applyTransform (transform);
                g.setColour (shape.colour);
                g.fillPath (path);
            }
        }

        std::unique_ptr<juce::Drawable> loadAuthorQrDrawable()
        {
            const auto parsed = juce::XmlDocument::parse (juce::String (authorQr::kSvg));
            if (parsed == nullptr)
                return nullptr;

            const auto adapted = inheritGroupFills (*parsed);
            return juce::Drawable::createFromSVG (*adapted);
        }
    }
}
