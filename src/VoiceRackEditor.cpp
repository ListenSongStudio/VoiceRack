#include "VoiceRackEditor.h"

#include "ContactCard.h"
#include "PluginEditorWindow.h"
#include "PresetDropdown.h"
#include "PresetDialog.h"
#include "PresetManager.h"
#include "ScanProgressWindow.h"
#include "VoiceRackProcessor.h"

namespace voicerack
{
    namespace
    {
        constexpr int titleBarHeight = 44;
        constexpr int presetBarHeight = PresetBarComponent::barHeight;
        constexpr int meterStripHeight = 18;
        constexpr int meterBottomGap = 2;
        constexpr int workTopGap = 10;
        constexpr int presetBarGap = 6;

        juce::Rectangle<int> dialogBounds (const juce::Component& owner, int w, int h)
        {
            return juce::Rectangle<int> (w, h).withCentre (owner.getLocalBounds().getCentre());
        }

        // Editor heights: the old default predates the preset row, which adds 30px.
        constexpr int legacyEditorHeight = 521;
        constexpr int defaultEditorHeight = legacyEditorHeight + presetBarHeight;
        constexpr int minEditorHeight = 250 + presetBarHeight;

        const juce::String manufacturerOf (const juce::PluginDescription& d)
        {
            return d.manufacturerName.isNotEmpty() ? d.manufacturerName
                                                    : juce::String::fromUTF8 ("未署名厂牌");
        }

        void sortTypesByManufacturer (juce::Array<juce::PluginDescription>& types)
        {
            struct Order
            {
                int compareElements (const juce::PluginDescription& a, const juce::PluginDescription& b) const
                {
                    const auto ma = manufacturerOf (a);
                    const auto mb = manufacturerOf (b);

                    if (ma != mb)
                        return ma.compareIgnoreCase (mb);

                    return a.name.compareIgnoreCase (b.name);
                }
            };

            Order order;
            types.sort (order);
        }
    }

    //==============================================================================
    VoiceRackEditor::ZoneView::ZoneView (VoiceRackProcessor& p, VoiceRackProcessor::Zone zone,
                                         const juce::String& label, const juce::String& hint)
        : header (label, hint), list (p, zone)
    {
        viewport.setViewedComponent (&list, false);
        viewport.setScrollBarsShown (true, false);
        viewport.setScrollBarThickness (6);
        viewport.setScrollBarThickness (6);
        viewport.getVerticalScrollBar().setColour (juce::ScrollBar::thumbColourId, juce::Colour (0x38ffffff));
        viewport.getVerticalScrollBar().setColour (juce::ScrollBar::trackColourId, juce::Colours::transparentBlack);
        viewport.getVerticalScrollBar().setColour (juce::ScrollBar::backgroundColourId, juce::Colours::transparentBlack);
    }

    //==============================================================================
    TextButtonComponent::TextButtonComponent (juce::String text) : label (std::move (text))
    {
        setMouseCursor (juce::MouseCursor::PointingHandCursor);
    }

    void TextButtonComponent::paint (juce::Graphics& g)
    {
        g.setColour (hovered ? theme::accent : theme::text2);
        g.setFont (theme::uiFont (13.0f));
        g.drawText (label, getLocalBounds(), juce::Justification::centred, false);
    }

    void TextButtonComponent::mouseEnter (const juce::MouseEvent&)
    {
        hovered = true;
        repaint();
    }

    void TextButtonComponent::mouseExit (const juce::MouseEvent&)
    {
        hovered = false;
        repaint();
    }

    void TextButtonComponent::mouseUp (const juce::MouseEvent&)
    {
        if (onClick != nullptr)
            onClick();
    }

    int TextButtonComponent::preferredWidth() const
    {
        return (int) std::ceil (theme::textWidth (theme::uiFont (13.0f), label)) + 16;
    }

    //==============================================================================
    PresetBarComponent::PresetBarComponent()
    {
        setMouseCursor (juce::MouseCursor::PointingHandCursor);
        setInterceptsMouseClicks (true, false);
    }

    void PresetBarComponent::setCurrentName (const juce::String& name)
    {
        currentName = name;
        repaint();
    }

    void PresetBarComponent::paint (juce::Graphics& g)
    {
        const auto area = getLocalBounds().toFloat();

        // Same surface for the selector, the dropdown panel and the dialogs.
        theme::drawPanel (g, area, hovered ? theme::panel3 : theme::panel2, theme::border);

        const auto name = currentName.isNotEmpty() ? currentName
                                                   : juce::String::fromUTF8 ("选择预设");

        g.setColour (currentName.isNotEmpty() ? theme::text : theme::text3);
        g.setFont (theme::uiFont (11.5f));
        g.drawFittedText (name,
                          area.reduced (9.0f, 1.0f).withTrimmedRight (14.0f).toNearestInt(),
                          juce::Justification::centredLeft, 1);

        // Caret drawn as vector strokes, never as a glyph.
        const auto caretX = area.getRight() - 11.0f;
        const auto caretY = area.getCentreY();

        juce::Path caret;
        caret.startNewSubPath (caretX - 3.5f, caretY - 1.2f);
        caret.lineTo (caretX, caretY + 2.4f);
        caret.lineTo (caretX + 3.5f, caretY - 1.2f);

        g.setColour (hovered ? theme::accentSoft : theme::text3);
        g.strokePath (caret, juce::PathStrokeType (1.2f, juce::PathStrokeType::curved,
                                                    juce::PathStrokeType::rounded));
    }

    void PresetBarComponent::mouseMove (const juce::MouseEvent&)
    {
        if (! hovered)
        {
            hovered = true;
            repaint();
        }
    }

    void PresetBarComponent::mouseExit (const juce::MouseEvent&)
    {
        if (hovered)
        {
            hovered = false;
            repaint();
        }
    }

    void PresetBarComponent::mouseUp (const juce::MouseEvent&)
    {
        if (onOpenDropdown != nullptr)
            onOpenDropdown();
    }

    //==============================================================================
    ClickCatcherComponent::ClickCatcherComponent()
    {
        setInterceptsMouseClicks (true, false);
    }

    void ClickCatcherComponent::mouseUp (const juce::MouseEvent&)
    {
        if (onClick != nullptr)
            onClick();
    }

    //==============================================================================
    ResizeHandleComponent::ResizeHandleComponent (int directionBits) : direction (directionBits)
    {
        const auto isNorth = (direction & 1) != 0;
        const auto isSouth = (direction & 2) != 0;
        const auto isWest  = (direction & 4) != 0;
        const auto isEast  = (direction & 8) != 0;

        if ((isNorth && isWest) || (isSouth && isEast))
            setMouseCursor (juce::MouseCursor::TopLeftCornerResizeCursor);
        else if ((isNorth && isEast) || (isSouth && isWest))
            setMouseCursor (juce::MouseCursor::TopRightCornerResizeCursor);
        else if (isNorth || isSouth)
            setMouseCursor (juce::MouseCursor::UpDownResizeCursor);
        else
            setMouseCursor (juce::MouseCursor::LeftRightResizeCursor);
    }

    void ResizeHandleComponent::mouseDown (const juce::MouseEvent& e)
    {
        dragging = true;
        startScreen = e.getScreenPosition();
        startSize = { getParentComponent() != nullptr ? getParentComponent()->getWidth() : 0,
                      getParentComponent() != nullptr ? getParentComponent()->getHeight() : 0 };
    }

    void ResizeHandleComponent::mouseDrag (const juce::MouseEvent& e)
    {
        if (! dragging)
            return;

        if (onDrag != nullptr)
            onDrag (direction, e.getScreenPosition() - startScreen, startSize);
    }

    void ResizeHandleComponent::mouseUp (const juce::MouseEvent&)
    {
        dragging = false;
    }

    //==============================================================================
    VoiceRackEditor::VoiceRackEditor (VoiceRackProcessor& p)
        : juce::AudioProcessorEditor (&p),
          processor (p),
          insertView (p, VoiceRackProcessor::Zone::insert,
                      juce::String::fromUTF8 ("插入 · INSERT"),
                      juce::String::fromUTF8 ("默认 5 · 无限")),
          sendView (p, VoiceRackProcessor::Zone::send,
                    juce::String::fromUTF8 ("发送 · SEND"),
                    juce::String::fromUTF8 ("默认 2 · 无限")),
          busView (p, VoiceRackProcessor::Zone::bus,
                   juce::String::fromUTF8 ("总线 · BUS"),
                   juce::String::fromUTF8 ("dry+wet → 输出"))
    {
        setOpaque (true);

        // Read the saved size *before* applying the limits: setResizeLimits fires an
        // internal resized() at the minimum size, and resized() writes the size back
        // to the processor. Reading afterwards picked up 220x250 instead of the size
        // that was actually saved with the project.
        const auto initialWidth = juce::jlimit (220, 360, processor.getEditorWidth());
        auto initialHeight = juce::jlimit (minEditorHeight, 4000, processor.getEditorHeight());

        // Documents saved before the preset row existed carry the old 521 default, which
        // no longer fits three zones plus the new row. Lift those (and only those) once.
        if (initialHeight == legacyEditorHeight)
            initialHeight = defaultEditorHeight;

        setResizeLimits (220, minEditorHeight, 360, 4000);
        setResizable (true, false);
        setSize (initialWidth, initialHeight);

        menuLookAndFeel = std::make_unique<juce::LookAndFeel_V4>();
        menuLookAndFeel->setColour (juce::PopupMenu::backgroundColourId, theme::bg);
        menuLookAndFeel->setColour (juce::PopupMenu::textColourId, theme::text);
        menuLookAndFeel->setColour (juce::PopupMenu::headerTextColourId, theme::text3);
        menuLookAndFeel->setColour (juce::PopupMenu::highlightedBackgroundColourId, juce::Colour (0xff303030));
        menuLookAndFeel->setColour (juce::PopupMenu::highlightedTextColourId, juce::Colours::white);

        const auto wireZone = [this] (ZoneView& view, VoiceRackProcessor::Zone zone)
        {
            addAndMakeVisible (view.header);
            addAndMakeVisible (view.viewport);

            view.list.onPlaceholderClicked = [this, zone] (int rowId)
            {
                openPluginPicker (rowId, zone, juce::Desktop::getInstance().getMainMouseSource()
                                                  .getScreenPosition().toInt(), false);
            };

            view.list.onAddClicked = [this, zone]
            {
                openPluginPicker (-1, zone, juce::Desktop::getInstance().getMainMouseSource()
                                               .getScreenPosition().toInt(), false);
            };

            view.list.onToggleRow = [this] (int rowId) { toggleRow (rowId); };
            view.list.onRemoveRow = [this] (int rowId) { removeRow (rowId); };
            view.list.onOpenEditor = [this] (int rowId) { openRowEditor (rowId); };
            view.list.onReplaceRow = [this, zone] (int rowId)
            {
                const auto* row = processor.findRow (rowId);

                if (row == nullptr || row->placeholder)
                    return;

                openPluginPicker (rowId, zone, juce::Desktop::getInstance().getMainMouseSource()
                                                   .getScreenPosition().toInt(), true);
            };

            view.list.onSendGainChanged = [this] (int rowId, float db)
            {
                processor.setSendGainDb (rowId, db);

                const auto* row = processor.findRow (rowId);
                const auto text = db <= -99.5f ? juce::String::fromUTF8 ("−∞")
                                               : (juce::String (db, 1) + " dB");

                juce::ignoreUnused (row);
                sendView.header.setHint (juce::String::fromUTF8 ("默认 2 · 无限"));
                juce::ignoreUnused (text);
            };

            view.list.onDropFinished = [this] { refreshLists(); };

            // Released over another zone = copy into that zone (per the agreed rule:
            // inside a zone reorders, across zones duplicates).
            view.list.onRowDroppedOutside = [this, zone] (int rowId, juce::Point<int> screenPos)
            {
                const auto overZone = [&] (ZoneView& candidate, VoiceRackProcessor::Zone candidateZone)
                {
                    if (candidateZone == zone)
                        return false;

                    if (! candidate.viewport.getScreenBounds().contains (screenPos))
                        return false;

                    juce::Component::SafePointer<VoiceRackEditor> safe (this);
                    const auto* row = processor.findRow (rowId);
                    const auto name = row != nullptr ? row->name : juce::String();
                    const auto target = candidateZone;

                    processor.copyRowToZone (rowId, target, [safe, name] (int, const juce::String& error)
                    {
                        if (safe == nullptr)
                            return;

                        if (error.isNotEmpty())
                            safe->showToast (juce::String::fromUTF8 ("复制失败：") + error);
                        else
                            safe->showToast (juce::String::fromUTF8 ("已复制到其他区：") + name);
                    });

                    return true;
                };

                if (overZone (insertView, VoiceRackProcessor::Zone::insert)) return;
                if (overZone (sendView, VoiceRackProcessor::Zone::send)) return;
                overZone (busView, VoiceRackProcessor::Zone::bus);
            };
        };

        wireZone (insertView, VoiceRackProcessor::Zone::insert);
        wireZone (sendView, VoiceRackProcessor::Zone::send);
        wireZone (busView, VoiceRackProcessor::Zone::bus);

        addAndMakeVisible (splitter1);
        addAndMakeVisible (splitter2);

        addAndMakeVisible (presetBar);
        addAndMakeVisible (contactButton);

        presetBar.onOpenDropdown = [this] { openPresetDropdown(); };

        presetClickCatcher.onClick = [this] { closePresetDropdown(); };
        addChildComponent (presetClickCatcher);
        presetClickCatcher.setVisible (false);

        // The dropdown is filled from disk on open, so presets saved in an earlier
        // session show up without any extra action.
        refreshPresetList();
        contactButton.onClick = [this] { showContactCard(); };

        // Eight-way resize: a strip per edge and corner. They only move the edge the
        // user grabbed; the host keeps the window anchored, which is a VST3 limit.
        for (const auto bits : { 1, 2, 4, 8, 1 | 4, 1 | 8, 2 | 4, 2 | 8 })
        {
            auto* handle = new ResizeHandleComponent (bits);
            handle->onDrag = [this] (int directionBits, juce::Point<int> delta, juce::Point<int> startSize)
            {
                applyResizeDrag (directionBits, delta, startSize);
            };

            addAndMakeVisible (*handle);
            resizeHandles.add (handle);
        }

        splitter1.onDragDelta = [this] (int, int dy)
        {
            const auto avail = getHeight() - zoneAreaTop() - meterStripHeight - meterBottomGap
                               - metrics::splitter * 2;

            if (avail <= 0)
                return;

            const auto totalHeight = zoneHeights[0] + zoneHeights[1] + zoneHeights[2];

            if (totalHeight <= 0)
                return;

            const auto scale = (float) avail / (float) totalHeight;
            auto delta = dy / juce::jmax (0.0001f, scale);

            const auto minH = metrics::zoneHead + metrics::addHeight + 12;

            delta = juce::jlimit ((float) minH - (float) zoneHeights[0],
                                  (float) zoneHeights[1] - (float) minH,
                                  delta);

            zoneHeights[0] += (int) std::lround (delta);
            zoneHeights[1] -= (int) std::lround (delta);
            layoutZones();
        };

        splitter2.onDragDelta = [this] (int, int dy)
        {
            const auto avail = getHeight() - zoneAreaTop() - meterStripHeight - meterBottomGap
                               - metrics::splitter * 2;

            if (avail <= 0)
                return;

            const auto totalHeight = zoneHeights[0] + zoneHeights[1] + zoneHeights[2];

            if (totalHeight <= 0)
                return;

            const auto scale = (float) avail / (float) totalHeight;
            auto delta = dy / juce::jmax (0.0001f, scale);

            const auto minH = metrics::zoneHead + metrics::addHeight + 12;

            delta = juce::jlimit ((float) minH - (float) zoneHeights[1],
                                  (float) zoneHeights[2] - (float) minH,
                                  delta);

            zoneHeights[1] += (int) std::lround (delta);
            zoneHeights[2] -= (int) std::lround (delta);
            layoutZones();
        };

        juce::Component::SafePointer<VoiceRackEditor> safe (this);

        processor.getCatalog().onScanFinished = [safe]
        {
            if (safe == nullptr)
                return;

            // Let the progress window settle on 100% briefly, then close it.
            if (safe->scanProgressWindow != nullptr && ! safe->scanProgressWindow->wasClosed())
            {
                safe->scanProgressWindow->setProgress (
                    safe->processor.getCatalog().getScanProgress().total,
                    safe->processor.getCatalog().getScanProgress().total,
                    {}, false);
                safe->scanProgressWindow->setState (ScanProgressWindow::State::done);
                safe->scanDoneCloseAt = juce::Time::getMillisecondCounterHiRes() + 700.0;
            }

            safe->updateZoneHints();
            safe->refreshLists();
            safe->reopenPendingPickerIfScanFinished();
        };

        processor.addChangeListener (this);

        // Instant menus on reopen: the catalog loads its cache without touching any
        // third-party module.
        if (! processor.getCatalog().isScanning())
            processor.getCatalog().loadFromCache();

        refreshLists();
        startTimerHz (10);
    }

    VoiceRackEditor::~VoiceRackEditor()
    {
        processor.removeChangeListener (this);
        processor.getCatalog().onScanFinished = nullptr;
        closeAllEditorWindows();
    }

    //==============================================================================
    void VoiceRackEditor::paint (juce::Graphics& g)
    {
        const auto bounds = getLocalBounds().toFloat();

        // Square outer frame: rounded corners were rejected for the main window only.
        g.setColour (theme::bg);
        g.fillRect (bounds);
        g.setColour (theme::border2);
        g.drawRect (bounds.reduced (0.5f), 1.0f);

        // v6 rule: title bar and content are one block, same colour, no rule line.
        g.setColour (theme::accent);
        g.fillEllipse (11.0f, titleBarHeight * 0.5f - 3.5f + 2.0f, 7.0f, 7.0f);

        auto brandFont = theme::uiFont (13.0f);
        g.setColour (theme::text);
        g.setFont (brandFont);
        g.drawText ("Voice Rack", 24, 2, 140, titleBarHeight - 4, juce::Justification::centredLeft, false);

        // v6: version sits directly after the product name, 4px gap.
        const auto brandWidth = theme::textWidth (brandFont, "Voice Rack");

        g.setColour (theme::text3);
        g.setFont (theme::uiFont (11.0f));
        // Version comes from project(VoiceRack VERSION ...) -> JUCE_VERSION, so a
        // bump during packaging shows up here without touching any drawing code.
        g.drawText (juce::String ("-") + VOICERACK_VERSION,
                    (int) (24.0f + brandWidth + 4.0f), 2, 60, titleBarHeight - 4,
                    juce::Justification::centredLeft, false);

        // Input / output peak meters: what the container itself sees.
        {
            const auto metreFont = theme::uiFont (9.0f);
            const auto dbText = [] (float linear)
            {
                const auto db = juce::Decibels::gainToDecibels (linear, -60.0f);

                if (db <= -59.5f)
                    return juce::String::fromUTF8 ("−∞");

                return (db > 0.0f ? "+" : "") + juce::String (db, 1);
            };

            const auto stripY = (float) getHeight() - (float) meterStripHeight - (float) meterBottomGap;
            const auto half = (float) (getWidth() - metrics::zonePadding * 2) * 0.5f;

            const auto drawMeter = [&] (const juce::String& name, float level,
                                        float x, float width, juce::Colour colour)
            {
                constexpr float labelW = 18.0f;
                constexpr float valueW = 30.0f;
                constexpr float gap = 4.0f;

                const auto barX = x + labelW;
                const auto barW = juce::jmax (12.0f, width - labelW - valueW - gap);

                g.setColour (theme::text3);
                g.setFont (metreFont);
                g.drawText (name, (int) x, (int) stripY, (int) labelW, meterStripHeight,
                            juce::Justification::centredLeft, false);

                const juce::Rectangle<float> track (barX, stripY + meterStripHeight * 0.5f - 2.0f, barW, 4.0f);
                g.setColour (theme::panel4);
                g.fillRoundedRectangle (track, 2.0f);

                const auto norm = juce::jlimit (0.0f, 1.0f,
                                                juce::Decibels::gainToDecibels (level, -60.0f) / 60.0f + 1.0f);

                if (norm > 0.001f)
                {
                    g.setColour (colour);
                    g.fillRoundedRectangle (track.withWidth (juce::jmax (3.0f, barW * norm)), 2.0f);
                }

                g.setColour (theme::text2);
                g.setFont (metreFont);
                g.drawText (dbText (level), (int) (x + width - valueW), (int) stripY, (int) valueW, meterStripHeight,
                            juce::Justification::centredRight, false);
            };

            const auto meterW = half - 8.0f;

            drawMeter ("IN", processor.getInputLevel(), (float) metrics::zonePadding, meterW, theme::accent);
            drawMeter ("OUT", processor.getOutputLevel(), (float) metrics::zonePadding + half + 12.0f, meterW,
                       theme::success);
        }

        // Toast
        if (toastText.isNotEmpty())
        {
            const auto toastFont = theme::uiFont (11.0f);
            const auto textWidth = theme::textWidth (toastFont, toastText);
            const auto toastWidth = juce::jmin ((float) getWidth() - 20.0f, textWidth + 26.0f);
            const juce::Rectangle<float> toastArea ((getWidth() - toastWidth) * 0.5f,
                                                    (float) getHeight() - 42.0f - meterStripHeight,
                                                    toastWidth, 24.0f);

            g.setColour (juce::Colour (0xff26262e));
            g.fillRoundedRectangle (toastArea, 6.0f);
            g.setColour (theme::border2);
            g.drawRoundedRectangle (toastArea.reduced (0.5f), 6.0f, 1.0f);
            g.setColour (theme::text2);
            g.setFont (toastFont);
            g.drawFittedText (toastText, toastArea.toNearestInt(), juce::Justification::centred, 1);
        }
    }

    int VoiceRackEditor::zoneAreaTop() const
    {
        return titleBarHeight + presetBarHeight + workTopGap;
    }

    void VoiceRackEditor::resized()
    {
        // A panel anchored to old coordinates is wrong the moment the window moves,
        // so resizing simply dismisses it.
        closePresetDropdown();

        layoutZones();
        layoutResizeHandles();

        const auto pad = metrics::zonePadding;

        presetBar.setBounds (pad, titleBarHeight, getWidth() - pad * 2, presetBarHeight);

        const auto contactW = contactButton.preferredWidth();
        contactButton.setBounds (getWidth() - 8 - contactW, 0, contactW, titleBarHeight);

        if (presetNameDialog != nullptr)
            presetNameDialog->setBounds (dialogBounds (*this, PresetNameDialog::dialogWidth,
                                                      PresetNameDialog::dialogHeight));

        processor.setEditorSize (getWidth(), getHeight());
    }

    void VoiceRackEditor::layoutResizeHandles()
    {
        const auto w = (float) getWidth();
        const auto h = (float) getHeight();
        const auto edge = 5.0f;
        const auto corner = 12.0f;

        const auto place = [this] (int index, juce::Rectangle<float> area)
        {
            if (index < resizeHandles.size())
                resizeHandles[index]->setBounds (area.toNearestInt());
        };

        // Order matches construction: n, s, w, e, nw, ne, sw, se
        place (0, { corner, 0.0f, w - corner * 2.0f, edge });
        place (1, { corner, h - edge, w - corner * 2.0f, edge });
        place (2, { 0.0f, corner, edge, h - corner * 2.0f });
        place (3, { w - edge, corner, edge, h - corner * 2.0f });
        place (4, { 0.0f, 0.0f, corner, corner });
        place (5, { w - corner, 0.0f, corner, corner });
        place (6, { 0.0f, h - corner, corner, corner });
        place (7, { w - corner, h - corner, corner, corner });
    }

    void VoiceRackEditor::applyResizeDrag (int directionBits, juce::Point<int> delta,
                                           juce::Point<int> startSize)
    {
        auto width = startSize.x;
        auto height = startSize.y;

        if ((directionBits & 4) != 0)  width -= delta.x;
        if ((directionBits & 8) != 0)  width += delta.x;
        if ((directionBits & 1) != 0)  height -= delta.y;
        if ((directionBits & 2) != 0)  height += delta.y;

        width = juce::jlimit (220, 360, width);
        height = juce::jlimit (minEditorHeight, 4000, height);

        if (width == getWidth() && height == getHeight())
            return;

        setSize (width, height);
        processor.setEditorSize (getWidth(), getHeight());
    }

    void VoiceRackEditor::layoutZones()
    {
        const auto width = (float) getWidth();
        const auto pad = (float) metrics::zonePadding;
        const auto top = (float) zoneAreaTop();
        const auto avail = (float) getHeight() - top - (float) meterStripHeight - (float) meterBottomGap
                           - (float) metrics::splitter * 2.0f;

        if (avail <= 0.0f)
            return;

        const auto totalHeight = (float) (zoneHeights[0] + zoneHeights[1] + zoneHeights[2]);

        if (totalHeight <= 0.0f)
            return;

        const auto scale = avail / totalHeight;
        int heights[3];

        heights[0] = juce::jmax (metrics::zoneHead + metrics::addHeight + 12, (int) std::lround (zoneHeights[0] * scale));
        heights[1] = juce::jmax (metrics::zoneHead + metrics::addHeight + 12, (int) std::lround (zoneHeights[1] * scale));
        heights[2] = (int) avail - heights[0] - heights[1];

        if (heights[2] < metrics::zoneHead + metrics::addHeight + 12)
        {
            heights[2] = metrics::zoneHead + metrics::addHeight + 12;
            heights[0] = juce::jmax (metrics::zoneHead + metrics::addHeight + 12, (int) avail - heights[2] - heights[1]);
        }

        const auto place = [] (ZoneView& view, float x, float y, float w, float h)
        {
            const auto headHeight = (float) metrics::zoneHead;

            view.header.setBounds (juce::Rectangle<float> (x, y, w, headHeight).toNearestInt());

            const auto listTop = y + headHeight + 2.0f;
            const auto listHeight = juce::jmax (10.0f, h - headHeight - 2.0f);

            view.viewport.setBounds (juce::Rectangle<float> (x, listTop, w, listHeight).toNearestInt());
            view.list.setSize (view.viewport.getMaximumVisibleWidth(),
                               juce::jmax (10, view.list.getPreferredHeight()));
        };

        float y = top;

        place (insertView, pad, y, width - pad * 2.0f, (float) heights[0]);
        y += (float) heights[0];

        splitter1.setBounds (juce::Rectangle<float> (pad, y, width - pad * 2.0f, (float) metrics::splitter).toNearestInt());
        y += (float) metrics::splitter;

        place (sendView, pad, y, width - pad * 2.0f, (float) heights[1]);
        y += (float) heights[1];

        splitter2.setBounds (juce::Rectangle<float> (pad, y, width - pad * 2.0f, (float) metrics::splitter).toNearestInt());
        y += (float) metrics::splitter;

        place (busView, pad, y, width - pad * 2.0f, (float) heights[2]);
    }

    void VoiceRackEditor::reopenPendingPickerIfScanFinished()
    {
        if (pendingRowId == -1)
            return;

        const auto rowId = pendingRowId;
        const auto zone = pendingZone;
        const auto replace = pendingReplace;
        auto pos = pendingScreenPos;

        pendingRowId = -1;

        if (pos.isOrigin())
            pos = localPointToGlobal (getLocalBounds().getCentre());

        openPluginPicker (rowId, zone, pos, replace);
    }

    void VoiceRackEditor::updateZoneHints()
    {
        const auto& catalog = processor.getCatalog();

        if (catalog.isScanning())
        {
            const auto text = catalog.getProgressText();

            insertView.header.setHint (text);
            sendView.header.setHint (text);
            busView.header.setHint (text);
            return;
        }

        insertView.header.setHint (juce::String::fromUTF8 ("默认 5 · 无限"));
        sendView.header.setHint (juce::String::fromUTF8 ("默认 2 · 无限"));
        busView.header.setHint (juce::String::fromUTF8 ("dry+wet → 输出"));
    }

    void VoiceRackEditor::refreshLists()
    {
        insertView.list.refresh();
        sendView.list.refresh();
        busView.list.refresh();
        updateZoneHints();
        layoutZones();
        repaint();
    }

    //==============================================================================
    void VoiceRackEditor::changeListenerCallback (juce::ChangeBroadcaster*)
    {
        // Closing an editor window also happens here: the hosted instance can go away
        // underneath us when a row is removed, replaced or restored.
        for (int i = (int) editorWindows.size() - 1; i >= 0; --i)
        {
            const auto rowId = editorWindows[(size_t) i].rowId;
            const auto* row = processor.findRow (rowId);

            if (row == nullptr || row->node == nullptr || row->placeholder)
            {
                editorWindows.erase (editorWindows.begin() + i);
                continue;
            }

            if (editorWindows[(size_t) i].window != nullptr && ! editorWindows[(size_t) i].window->isVisible())
                editorWindows.erase (editorWindows.begin() + i);
        }

        refreshLists();
    }

    void VoiceRackEditor::timerCallback()
    {
        if (scanDoneCloseAt > 0.0 && juce::Time::getMillisecondCounterHiRes() > scanDoneCloseAt)
        {
            scanDoneCloseAt = 0.0;
            scanProgressWindow.reset();
            repaint();
        }

        if (toastText.isNotEmpty() && juce::Time::getMillisecondCounterHiRes() > toastHideTime)
        {
            toastText.clear();
            repaint();
        }

        const auto inLevel = processor.getInputLevel();
        const auto outLevel = processor.getOutputLevel();

        if (std::abs (inLevel - lastInputLevel) > 0.0005f || std::abs (outLevel - lastOutputLevel) > 0.0005f)
        {
            lastInputLevel = inLevel;
            lastOutputLevel = outLevel;
            repaint();
        }

        if (processor.getCatalog().isScanning())
        {
            updateZoneHints();
            refreshScanProgressWindow();
        }
    }

    void VoiceRackEditor::showToast (const juce::String& text)
    {
        toastText = text;
        toastHideTime = juce::Time::getMillisecondCounterHiRes() + 2000.0;
        repaint();
    }

    //==============================================================================
    void VoiceRackEditor::refreshPresetList()
    {
        presetNames = voicerack::PresetManager::listPresetNames();

        const auto current = presetBar.getCurrentName();

        // A preset deleted from disk drops out of the display.
        if (current.isNotEmpty() && ! presetNames.contains (current))
            presetBar.setCurrentName ({});
    }

    bool VoiceRackEditor::isPresetPopupActiveForTesting() const
    {
        return presetDropdown != nullptr && presetDropdown->isVisible();
    }

    void VoiceRackEditor::openPresetDropdown()
    {
        if (isPresetPopupActiveForTesting())
        {
            closePresetDropdown();
            return;
        }

        refreshPresetList();

        if (presetDropdown == nullptr)
        {
            presetDropdown = std::make_unique<PresetDropdown>();
            presetDropdown->onChosen = [this] (int presetIndex, PresetDropdown::Action action)
            {
                presetRowChosen (presetIndex, action);
            };
            addChildComponent (*presetDropdown);
        }

        const auto current = presetNames.indexOf (presetBar.getCurrentName());

        presetDropdown->setPresets (presetNames, current);

        const auto selectorBounds = getLocalArea (&presetBar, presetBar.getSelectorArea());

        const auto rows = PresetDropdown::rowCountFor (presetNames.size());
        const auto maxH = juce::jlimit (PresetDropdown::itemHeight * 2 + PresetDropdown::padding * 2,
                                        240,
                                        rows * PresetDropdown::itemHeight + PresetDropdown::padding * 2);

        auto y = selectorBounds.getBottom() + 2;

        // Flip above the control when there is no room below.
        if (y + maxH > getHeight() - 4)
            y = juce::jmax (4, selectorBounds.getY() - maxH - 2);

        presetDropdown->setBounds (selectorBounds.getX(), y, selectorBounds.getWidth(), maxH);
        presetDropdown->setVisible (true);

        presetClickCatcher.setBounds (getLocalBounds());
        presetClickCatcher.setVisible (true);
        presetClickCatcher.toFront (false);
        presetDropdown->toFront (false);
    }

    void VoiceRackEditor::closePresetDropdown()
    {
        if (presetDropdown != nullptr)
            presetDropdown->setVisible (false);

        presetClickCatcher.setVisible (false);
    }

    void VoiceRackEditor::presetRowChosen (int presetIndex, PresetDropdown::Action action)
    {
        // Read the name before closing: closing does not clear the list, but the
        // command branch below can refresh it.
        const auto name = (presetIndex >= 0 && presetIndex < presetNames.size())
                              ? presetNames[presetIndex]
                              : juce::String();

        closePresetDropdown();

        switch (action)
        {
            case PresetDropdown::Action::save:
                saveCurrentAsPreset();
                return;

            case PresetDropdown::Action::importPreset:
                importPresetFromFile();
                return;

            case PresetDropdown::Action::deletePreset:
                deleteCurrentPreset();
                return;

            case PresetDropdown::Action::none:
                break;
        }

        if (name.isNotEmpty())
            loadPreset (name);
    }

    void VoiceRackEditor::importPresetFromFile()
    {
        juce::Component::SafePointer<VoiceRackEditor> safe (this);

        fileChooser = std::make_unique<juce::FileChooser> (
            juce::String::fromUTF8 ("导入预设"),
            juce::File::getSpecialLocation (juce::File::userDocumentsDirectory),
            juce::String ("*") + PresetManager::extension);

        fileChooser->launchAsync (juce::FileBrowserComponent::openMode
                                      | juce::FileBrowserComponent::canSelectFiles,
            [safe] (const juce::FileChooser& chooser)
            {
                if (safe == nullptr)
                    return;

                const auto file = chooser.getResult();

                if (file == juce::File())
                    return;

                juce::String error;
                const auto name = PresetManager::importPresetFromFile (file, error);

                if (name.isEmpty())
                {
                    safe->showToast (juce::String::fromUTF8 ("导入失败：")
                                         + (error.isNotEmpty() ? error
                                                               : juce::String::fromUTF8 ("未知原因")));
                    return;
                }

                safe->refreshPresetList();
                safe->presetBar.setCurrentName (name);
                safe->showToast (juce::String::fromUTF8 ("已导入预设：") + name);
            });
    }

    void VoiceRackEditor::deleteCurrentPreset()
    {
        // Delete exactly what the selector is showing. No second list to pick from:
        // "which preset" was already answered by the current selection, and asking
        // again in a popup was one step too many.
        const auto name = presetBar.getCurrentName();

        if (name.isEmpty() || ! presetNames.contains (name))
        {
            showToast (juce::String::fromUTF8 ("当前没有选中预设"));
            return;
        }

        voicerack::PresetManager::deletePreset (name);

        // The chain itself is untouched — it just no longer corresponds to a file,
        // so the selector goes back to "nothing selected".
        presetBar.setCurrentName ({});
        refreshPresetList();

        showToast (juce::String::fromUTF8 ("已删除预设：") + name);
    }

    void VoiceRackEditor::showPresetDropdownForTesting()
    {
        openPresetDropdown();
    }

    void VoiceRackEditor::setPresetDisplayName (const juce::String& name)
    {
        presetBar.setCurrentName (name);
    }

    void VoiceRackEditor::addScanPath()
    {
        juce::Component::SafePointer<VoiceRackEditor> safe (this);

        fileChooser = std::make_unique<juce::FileChooser> (
            juce::String::fromUTF8 ("选择 VST3 扫描目录"),
            juce::File::getSpecialLocation (juce::File::userDocumentsDirectory),
            "*");

        fileChooser->launchAsync (juce::FileBrowserComponent::openMode
                                      | juce::FileBrowserComponent::canSelectDirectories,
            [safe] (const juce::FileChooser& chooser)
            {
                if (safe == nullptr)
                    return;

                const auto result = chooser.getResult();

                if (result == juce::File() || ! result.isDirectory())
                    return;

                auto paths = PluginCatalog::getCustomPaths();
                const auto chosen = result.getFullPathName();

                if (paths.contains (chosen))
                {
                    safe->showToast (juce::String::fromUTF8 ("该目录已在列表中"));
                    return;
                }

                paths.add (chosen);
                PluginCatalog::setCustomPaths (paths);
                safe->showToast (juce::String::fromUTF8 ("已添加：") + result.getFileName()
                                 + juce::String::fromUTF8 ("，正在重新扫描"));
                safe->processor.getCatalog().startScan (true);
            });
    }

    void VoiceRackEditor::refreshScanProgressWindow()
    {
        auto& catalog = processor.getCatalog();

        if (! catalog.isScanning())
            return;

        const auto p = catalog.getScanProgress();

        if (scanProgressWindow == nullptr || scanProgressWindow->wasClosed())
        {
            scanProgressWindow = std::make_unique<ScanProgressWindow>();
            scanProgressWindow->setCentrePosition (getScreenBounds().getCentre());
        }

        scanProgressWindow->setProgress (p.done, p.total, p.currentFile, p.timedOutLast);
    }

    void VoiceRackEditor::scanWavesInProcess()
    {
        const auto shells = PluginCatalog::findWaveShellBundles();

        if (shells.isEmpty())
        {
            showToast (juce::String::fromUTF8 ("未找到 Waves 组件"));
            return;
        }

        juce::Component::SafePointer<VoiceRackEditor> safe (this);

        showToast (juce::String::fromUTF8 ("正在就地枚举 Waves…若宿主无响应请重开"));

        processor.getCatalog().scanBundlesInProcess (shells,
            [safe] (int total, const juce::String& error)
            {
                if (safe == nullptr)
                    return;

                if (total > 0)
                {
                    safe->refreshLists();
                    safe->showToast (juce::String::fromUTF8 ("就地枚举完成：")
                                         + juce::String (total)
                                         + juce::String::fromUTF8 (" 个 Waves 插件，重开菜单可见"));
                }
                else
                {
                    // Enumeration returned without a crash, so drop the marker:
                    // it must only survive when the host actually died.
                    PluginCatalog::getInProcessAttemptMarker().deleteFile();
                    safe->showToast (juce::String::fromUTF8 ("Waves 就地枚举未返回插件")
                                         + (error.isNotEmpty() ? juce::String::fromUTF8 ("：") + error
                                                               : juce::String()));
                }
            });
    }

    void VoiceRackEditor::saveCurrentAsPreset()
    {
        closePresetDropdown();

        if (presetNameDialog != nullptr)
            return;

        presetNameDialog = std::make_unique<PresetNameDialog> (juce::String::fromUTF8 ("我的链"));

        juce::Component::SafePointer<VoiceRackEditor> safe (this);

        presetNameDialog->onSave = [safe] (const juce::String& name)
        {
            if (safe == nullptr)
                return;

            if (name.isEmpty())
            {
                safe->showToast (juce::String::fromUTF8 ("预设名称不能为空"));
                return;
            }

            juce::String error;

            if (PresetManager::savePreset (safe->processor, name, error))
            {
                safe->presetBar.setCurrentName (name);
                safe->refreshPresetList();
                safe->showToast (juce::String::fromUTF8 ("已保存预设：") + name);
            }
            else
            {
                safe->showToast (error);
            }

            safe->closePresetNameDialog();
        };

        presetNameDialog->onCancel = [safe]
        {
            if (safe != nullptr)
                safe->closePresetNameDialog();
        };

        addAndMakeVisible (*presetNameDialog);
        presetNameDialog->setBounds (dialogBounds (*this, PresetNameDialog::dialogWidth,
                                                       PresetNameDialog::dialogHeight));
        presetNameDialog->focusNameField();
    }

    void VoiceRackEditor::closePresetNameDialog()
    {
        if (presetNameDialog == nullptr)
            return;

        presetNameDialog->setVisible (false);
        removeChildComponent (presetNameDialog.get());
        presetNameDialog.reset();
        repaint();
    }

    void VoiceRackEditor::loadPreset (const juce::String& name)
    {
        juce::String error;
        const auto tree = PresetManager::readPreset (name, error);

        if (! tree.isValid())
        {
            showToast (error);
            return;
        }

        // Presets carry the chain only; the window size stays whatever the user has now.
        const auto width = getWidth();
        const auto height = getHeight();

        juce::MemoryBlock data;
        juce::MemoryOutputStream out (data, false);
        tree.writeToStream (out);

        closeAllEditorWindows();
        processor.setStateInformation (data.getData(), (int) data.getSize());

        setSize (width, height);
        processor.setEditorSize (width, height);

        refreshLists();
        presetBar.setCurrentName (name);
        refreshPresetList();
        showToast (juce::String::fromUTF8 ("已加载预设：") + name);
    }

    void VoiceRackEditor::showContactCard()
    {
        if (contactCard == nullptr)
            contactCard = std::make_unique<ContactCard>();

        contactCard->showCentredOn (*this);
    }

    //==============================================================================
    void VoiceRackEditor::openPluginPicker (int rowId, VoiceRackProcessor::Zone zone,
                                            juce::Point<int> screenPos, bool replaceExisting)
    {
        auto& known = processor.getKnownPlugins();

        if (processor.getCatalog().isScanning() || known.getTypes().isEmpty())
        {
            pendingRowId = rowId;
            pendingZone = zone;
            pendingReplace = replaceExisting;
            pendingScreenPos = screenPos;

            if (! processor.getCatalog().isScanning())
            {
                showToast (juce::String::fromUTF8 ("首次使用，正在扫描 VST3…"));
                processor.getCatalog().startScan (false);
            }
            else
            {
                showToast (processor.getCatalog().getProgressText());
            }

            updateZoneHints();
            return;
        }

        juce::Array<juce::PluginDescription> types;

        for (const auto& d : known.getTypes())
            if (d.pluginFormatName.containsIgnoreCase ("VST3"))
                types.add (d);

        if (types.isEmpty())
        {
            showToast (juce::String::fromUTF8 ("未扫描到 VST3 插件"));
            return;
        }

        sortTypesByManufacturer (types);

        juce::StringArray manufacturers;

        for (const auto& d : types)
            manufacturers.addIfNotAlreadyThere (manufacturerOf (d));

        manufacturers.sort (true);

        juce::PopupMenu menu;
        std::vector<juce::PluginDescription> byId;
        int nextId = 1;

        for (const auto& manufacturer : manufacturers)
        {
            juce::PopupMenu sub;

            for (const auto& d : types)
            {
                if (manufacturerOf (d) != manufacturer)
                    continue;

                sub.addItem (nextId, d.name);
                byId.push_back (d);
                ++nextId;
            }

            menu.addSubMenu (manufacturer, sub, true);
        }

        menu.addSeparator();
        menu.addItem (-1, juce::String::fromUTF8 ("重新扫描 VST3 列表…"));

        // Custom scan folders live next to the rescan action. The submenu lists
        // the current folders (click to remove) plus an "add" action.
        {
            juce::PopupMenu sub;
            const auto paths = PluginCatalog::getCustomPaths();

            for (int i = 0; i < paths.size(); ++i)
                sub.addItem (1000 + i, juce::File (paths[i]).getFileName());

            if (! paths.isEmpty())
                sub.addSeparator();

            sub.addItem (1099, juce::String::fromUTF8 ("添加扫描目录…"));

            if (paths.isEmpty())
                sub.addItem (-4, juce::String::fromUTF8 ("（未添加自定义目录）"), false, false);

            sub.addSeparator();
            sub.addItem (1100, juce::String::fromUTF8 ("仅扫描自定义目录"),
                         true, PluginCatalog::isCustomOnly());

            menu.addSubMenu (juce::String::fromUTF8 ("扫描目录…"), sub, true);
        }

        if (! processor.getCatalog().getFailedFiles().isEmpty())
            menu.addItem (-2, juce::String::fromUTF8 ("查看 ")
                             + juce::String (processor.getCatalog().getFailedFiles().size())
                             + juce::String::fromUTF8 (" 个无法扫描的插件"));

        // Waves hides every plugin inside WaveShell and only enumerates in a real
        // host process, so that one pass has to run in-process. It stays manual and
        // is only offered when it would actually add something: a fresh machine, or
        // Waves reinstalled/updated. Once the list already holds Waves, the entry
        // disappears instead of sitting there as a permanent warning.
        if (PluginCatalog::previousInProcessAttemptFailed())
        {
            menu.addItem (-3, juce::String::fromUTF8 ("上次枚举 Waves 导致宿主崩溃，已停用"));
        }
        else if (PluginCatalog::needsWaveShellEnumeration())
        {
            menu.addItem (2001, juce::String::fromUTF8 ("扫描 Waves 插件…"));
        }

        menu.setLookAndFeel (menuLookAndFeel.get());

        juce::Component::SafePointer<VoiceRackEditor> safe (this);

        menu.showMenuAsync (juce::PopupMenu::Options()
                                .withTargetScreenArea (juce::Rectangle<int> (screenPos.x, screenPos.y, 1, 1))
                                .withMinimumWidth (170),
                            [safe, byId, rowId, zone, replaceExisting] (int result)
                            {
                                if (safe == nullptr)
                                    return;

                                if (result == -1)
                                {
                                    safe->showToast (juce::String::fromUTF8 ("正在重新扫描 VST3…"));
                                    safe->pendingRowId = rowId;
                                    safe->pendingZone = zone;
                                    safe->pendingReplace = replaceExisting;
                                    safe->pendingScreenPos = safe->localPointToGlobal (safe->getLocalBounds().getCentre());
                                    safe->processor.getCatalog().startScan (true);
                                    return;
                                }

                                if (result == -3)
                                {
                                    safe->showToast (juce::String::fromUTF8 (
                                        "上次枚举引起崩溃；Waves 请在 Wave Link 原生槽使用"));
                                    return;
                                }

                                if (result == 2001)
                                {
                                    safe->scanWavesInProcess();
                                    return;
                                }

                                if (result == 1099)
                                {
                                    safe->addScanPath();
                                    return;
                                }

                                if (result == 1100)
                                {
                                    const bool enabling = ! PluginCatalog::isCustomOnly();

                                    if (enabling && PluginCatalog::getCustomPaths().isEmpty())
                                    {
                                        safe->showToast (juce::String::fromUTF8 (
                                            "请先添加自定义目录"));
                                        return;
                                    }

                                    PluginCatalog::setCustomOnly (enabling);
                                    safe->showToast (juce::String::fromUTF8 (
                                        enabling ? "已设为仅扫描自定义目录，正在重新扫描"
                                                 : "已恢复扫描系统目录，正在重新扫描"));
                                    safe->processor.getCatalog().startScan (true);
                                    return;
                                }

                                if (result >= 1000 && result < 1099)
                                {
                                    auto paths = PluginCatalog::getCustomPaths();
                                    const int idx = result - 1000;

                                    if (idx >= 0 && idx < paths.size())
                                    {
                                        const auto removed = paths[idx];
                                        paths.remove (idx);
                                        PluginCatalog::setCustomPaths (paths);
                                        safe->showToast (juce::String::fromUTF8 ("已移除：") + juce::File (removed).getFileName());
                                        safe->processor.getCatalog().startScan (true);
                                    }
                                    return;
                                }

                                if (result == -2)
                                {
                                    juce::String text;

                                    for (const auto& file : safe->processor.getCatalog().getFailedFiles())
                                        text += juce::File (file).getFileName() + "\n";

                                    safe->showToast (juce::String::fromUTF8 ("无法扫描：") + text.replace ("\n", " "));
                                    return;
                                }

                                if (result <= 0 || result > (int) byId.size())
                                    return;

                                safe->handlePluginChosen (byId[(size_t) result - 1], rowId, zone, replaceExisting);
                            });
    }

    void VoiceRackEditor::handlePluginChosen (const juce::PluginDescription& description,
                                              int rowId, VoiceRackProcessor::Zone zone,
                                              bool replaceExisting)
    {
        juce::Component::SafePointer<VoiceRackEditor> safe (this);
        const auto name = description.name;

        auto onLoaded = [safe, name, replaceExisting] (int, const juce::String& error)
        {
            if (safe == nullptr)
                return;

            if (error.isNotEmpty())
            {
                safe->showToast (juce::String::fromUTF8 ("加载失败：") + error);
                return;
            }

            safe->showToast (replaceExisting ? (juce::String::fromUTF8 ("已替换：") + name)
                                             : (juce::String::fromUTF8 ("已添加：") + name));
        };

        if (replaceExisting && rowId >= 0)
        {
            closeEditorWindowForRow (rowId);
            processor.replacePluginInRow (rowId, description, onLoaded);
        }
        else if (rowId >= 0)
        {
            processor.addPluginToRow (rowId, description, onLoaded);
        }
        else
        {
            processor.addPluginToFirstFreeRow (zone, description, onLoaded);
        }
    }

    //==============================================================================
    void VoiceRackEditor::toggleRow (int rowId)
    {
        const auto* row = processor.findRow (rowId);

        if (row == nullptr || row->placeholder)
            return;

        const auto nextState = ! row->enabled;

        if (! nextState)
            closeEditorWindowForRow (rowId);

        processor.setRowEnabled (rowId, nextState);
    }

    void VoiceRackEditor::removeRow (int rowId)
    {
        const auto* row = processor.findRow (rowId);

        if (row == nullptr)
            return;

        const auto wasExtra = row->extra;

        closeEditorWindowForRow (rowId);
        processor.removeRow (rowId);

        showToast (wasExtra ? juce::String::fromUTF8 ("已移除：槽位已删除")
                            : juce::String::fromUTF8 ("已移除：槽位保留为空"));
    }

    void VoiceRackEditor::openRowEditor (int rowId)
    {
        for (auto& entry : editorWindows)
        {
            if (entry.rowId == rowId && entry.window != nullptr)
            {
                entry.window->setVisible (true);
                entry.window->toFront (true);
                return;
            }
        }

        auto* pluginProcessor = processor.getRowProcessor (rowId);

        if (pluginProcessor == nullptr)
        {
            showToast (juce::String::fromUTF8 ("该槽位还没有插件"));
            return;
        }

        const auto* row = processor.findRow (rowId);
        const auto name = row != nullptr ? row->name : juce::String ("Voice Rack");

        EditorWindowEntry entry;
        entry.rowId = rowId;
        entry.window = std::make_unique<PluginEditorWindow> (name, *pluginProcessor, [this, rowId]
        {
            closeEditorWindowForRow (rowId);
        });

        if (! entry.window->hasPluginEditor())
        {
            showToast (juce::String::fromUTF8 ("该插件没有调参界面"));
            return;
        }

        entry.window->setVisible (true);
        editorWindows.push_back (std::move (entry));
    }

    void VoiceRackEditor::closeEditorWindowForRow (int rowId)
    {
        for (int i = (int) editorWindows.size() - 1; i >= 0; --i)
        {
            if (editorWindows[(size_t) i].rowId == rowId)
            {
                editorWindows.erase (editorWindows.begin() + i);
                return;
            }
        }
    }

    void VoiceRackEditor::closeAllEditorWindows()
    {
        editorWindows.clear();
    }
} // namespace voicerack