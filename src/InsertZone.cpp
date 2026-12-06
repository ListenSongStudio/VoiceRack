#include "InsertZone.h"

#include <cmath>

namespace voicerack
{
    namespace
    {
        juce::String formatSendDb (float db)
        {
            if (db <= -99.5f)
                return juce::String::fromUTF8 ("−∞");

            return (db > 0.0f ? "+" : "") + juce::String (db, 1);
        }
    }

    //==============================================================================
    SlotRowComponent::SlotRowComponent (int id, Kind rowKind, juce::String name,
                                        bool isEnabled, float gainDb, juce::String label)
        : rowId (id), kind (rowKind), pluginName (std::move (name)),
          indexLabel (std::move (label)), enabled (isEnabled), sendGainDb (gainDb)
    {
        setInterceptsMouseClicks (true, false);
        setMouseCursor (juce::MouseCursor::DraggingHandCursor);
    }

    juce::Colour SlotRowComponent::accentColour() const
    {
        switch (kind)
        {
            case Kind::insert: return theme::accent;
            case Kind::send:   return theme::purple;
            case Kind::bus:    return theme::success;
        }

        return theme::accent;
    }

    juce::Rectangle<float> SlotRowComponent::powerArea() const
    {
        return { 7.0f, ((float) getHeight() - 11.0f) * 0.5f, 11.0f, 11.0f };
    }

    juce::Rectangle<float> SlotRowComponent::sendLevelArea() const
    {
        if (kind != Kind::send)
            return {};

        return { (float) getWidth() - 7.0f - 14.0f - 16.0f - 14.0f - 6.0f * 3.0f - 74.0f,
                 ((float) getHeight() - 12.0f) * 0.5f, 74.0f, 12.0f };
    }

    juce::Rectangle<float> SlotRowComponent::removeArea() const
    {
        return { (float) getWidth() - 7.0f - 14.0f - 16.0f - 14.0f - 6.0f * 2.0f,
                 ((float) getHeight() - 14.0f) * 0.5f, 14.0f, 14.0f };
    }

    juce::Rectangle<float> SlotRowComponent::controlArea() const
    {
        return { (float) getWidth() - 7.0f - 16.0f - 14.0f - 6.0f,
                 ((float) getHeight() - 20.0f) * 0.5f, 16.0f, 20.0f };
    }

    juce::Rectangle<float> SlotRowComponent::swapArea() const
    {
        return { (float) getWidth() - 7.0f - 14.0f,
                 ((float) getHeight() - 20.0f) * 0.5f, 14.0f, 20.0f };
    }

    SlotRowComponent::Hit SlotRowComponent::hitTest (juce::Point<float> p) const
    {
        if (powerArea().contains (p))      return Hit::power;
        if (removeArea().contains (p))     return Hit::remove;
        if (controlArea().contains (p))    return Hit::control;
        if (swapArea().contains (p))       return Hit::swap;

        const auto level = sendLevelArea();

        if (! level.isEmpty() && level.contains (p))
            return Hit::sendLevel;

        return Hit::none;
    }

    void SlotRowComponent::paint (juce::Graphics& g)
    {
        const auto bounds = getLocalBounds().toFloat().reduced (0.5f);

        theme::drawPanel (g, bounds,
                          mouseOver ? theme::panel3 : theme::panel2,
                          mouseOver ? theme::border2 : theme::border);

        if (dragging)
            g.setOpacity (0.45f);

        // Power dot
        const auto power = powerArea();
        g.setColour (enabled ? accentColour() : juce::Colour (0xff34343d));
        g.fillEllipse (power);

        g.setColour (enabled ? accentColour().brighter (0.35f) : juce::Colour (0xff44444e));
        g.drawEllipse (power, 1.0f);

        if (enabled)
        {
            g.setColour (juce::Colours::white);
            g.fillEllipse (power.reduced (4.0f));
        }

        // Index
        g.setColour (theme::text3);
        g.setFont (theme::monoFont (9.0f));
        g.drawText (indexLabel, 20, 0, 17, getHeight(), juce::Justification::centredLeft, false);

        // Name
        auto nameRight = (float) getWidth() - 7.0f;

        if (kind == Kind::send)
            nameRight = sendLevelArea().getX() - 4.0f;
        else
            nameRight = removeArea().getX() - 4.0f;

        g.setColour (enabled ? theme::text : theme::text3);
        g.setFont (theme::uiFont (11.0f));
        g.drawFittedText (pluginName, 39, 0, juce::jmax (10, (int) (nameRight - 39.0f)),
                          getHeight(), juce::Justification::centredLeft, 1);

        // Send amount strip
        if (kind == Kind::send)
        {
            const auto area = sendLevelArea();
            const auto trackWidth = 42.0f;

            const juce::Rectangle<float> track (area.getX(), area.getCentreY() - 1.5f, trackWidth, 3.0f);
            g.setColour (theme::panel4);
            g.fillRoundedRectangle (track, 2.0f);

            const auto norm = juce::jlimit (0.0f, 1.0f, (sendGainDb + 60.0f) / 60.0f);

            g.setColour (theme::purple);
            g.fillRoundedRectangle (track.withWidth (juce::jmax (2.0f, trackWidth * norm)), 2.0f);

            // Thumb
            const auto thumbX = track.getX() + trackWidth * norm;
            g.setColour (juce::Colour (0xffd8c8f5));
            g.fillEllipse (thumbX - 4.0f, area.getCentreY() - 4.0f, 8.0f, 8.0f);

            g.setColour (hovered == Hit::sendLevel ? theme::purpleSoft : theme::text3);
            g.setFont (theme::monoFont (9.0f));
            g.drawText (formatSendDb (sendGainDb),
                        (int) (track.getRight() + 4.0f), 0, 26, getHeight(),
                        juce::Justification::centredRight, false);
        }

        // × remove (hover only)
        if (mouseOver)
        {
            const auto del = removeArea();

            if (hovered == Hit::remove)
            {
                g.setColour (theme::danger.withAlpha (0.10f));
                g.fillRoundedRectangle (del.reduced (1.0f), 3.0f);
            }

            // Drawn as two strokes, not as the "×" glyph: a non-ASCII literal goes
            // through String(const char*) and renders as a broken glyph.
            g.setColour (hovered == Hit::remove ? theme::danger : juce::Colour (0xff55555f));

            const auto c = del.getCentre();
            const auto r = 3.6f;

            juce::Path cross;
            cross.startNewSubPath (c.x - r, c.y - r);
            cross.lineTo (c.x + r, c.y + r);
            cross.startNewSubPath (c.x + r, c.y - r);
            cross.lineTo (c.x - r, c.y + r);

            g.strokePath (cross, juce::PathStrokeType (1.2f, juce::PathStrokeType::curved,
                                                       juce::PathStrokeType::rounded));
        }

        // 调参
        {
            const auto ctrl = controlArea();

            if (hovered == Hit::control)
            {
                g.setColour (theme::panel3);
                g.fillRoundedRectangle (ctrl.reduced (0.0f, 4.0f), 4.0f);
            }

            g.setColour (hovered == Hit::control ? theme::accentSoft : theme::text3);
            g.strokePath (theme::sliderIcon (ctrl.reduced (2.0f, 4.0f)), juce::PathStrokeType (1.0f));
        }

        // › replace
        {
            const auto swap = swapArea();

            if (hovered == Hit::swap)
            {
                g.setColour (theme::panel3);
                g.fillRoundedRectangle (swap.reduced (0.0f, 4.0f), 4.0f);
            }

            g.setColour (hovered == Hit::swap ? theme::accentSoft : theme::text3);

            const auto c = swap.getCentre();

            juce::Path chevron;
            chevron.startNewSubPath (c.x - 2.5f, c.y - 4.2f);
            chevron.lineTo (c.x + 2.2f, c.y);
            chevron.lineTo (c.x - 2.5f, c.y + 4.2f);

            g.strokePath (chevron, juce::PathStrokeType (1.4f, juce::PathStrokeType::curved,
                                                         juce::PathStrokeType::rounded));
        }
    }

    void SlotRowComponent::mouseMove (const juce::MouseEvent& e)
    {
        mouseOver = true;

        const auto hit = draggingSend ? Hit::sendLevel : hitTest (e.position);

        if (hit != hovered)
        {
            hovered = hit;
            repaint();
        }

        setMouseCursor (hit == Hit::sendLevel ? juce::MouseCursor::LeftRightResizeCursor
                                              : juce::MouseCursor::DraggingHandCursor);
    }

    void SlotRowComponent::mouseExit (const juce::MouseEvent&)
    {
        mouseOver = false;
        hovered = Hit::none;
        repaint();
    }

    void SlotRowComponent::mouseDown (const juce::MouseEvent& e)
    {
        const auto hit = hitTest (e.position);

        if (hit == Hit::sendLevel)
        {
            draggingSend = true;
            const auto area = sendLevelArea();
            const auto norm = juce::jlimit (0.0f, 1.0f, (e.position.x - area.getX()) / 42.0f);
            const auto db = juce::jlimit (-60.0f, 0.0f, norm * 60.0f - 60.0f);
            sendGainDb = db;
            repaint();

            if (onSendGainChanged != nullptr)
                onSendGainChanged (db);

            return;
        }

        if (hit == Hit::power)
        {
            if (onToggle != nullptr)
                onToggle();

            return;
        }

        if (hit == Hit::remove)
        {
            if (onRemove != nullptr)
                onRemove();

            return;
        }

        if (hit == Hit::control)
        {
            if (onOpenEditor != nullptr)
                onOpenEditor();

            return;
        }

        if (hit == Hit::swap)
        {
            if (onReplace != nullptr)
                onReplace();

            return;
        }

        draggingRow = true;
        dragStartScreen = e.getScreenPosition();

        if (onDragStarted != nullptr)
            onDragStarted (dragStartScreen);
    }

    void SlotRowComponent::mouseDrag (const juce::MouseEvent& e)
    {
        if (draggingSend)
        {
            const auto area = sendLevelArea();
            const auto norm = juce::jlimit (0.0f, 1.0f, (e.position.x - area.getX()) / 42.0f);
            const auto db = juce::jlimit (-60.0f, 0.0f, norm * 60.0f - 60.0f);

            if (std::abs (db - sendGainDb) > 0.01f)
            {
                sendGainDb = db;
                repaint();

                if (onSendGainChanged != nullptr)
                    onSendGainChanged (db);
            }

            return;
        }

        if (draggingRow && e.getDistanceFromDragStart() > 3)
            if (onDragMoved != nullptr)
                onDragMoved (e.getScreenPosition());
    }

    void SlotRowComponent::mouseUp (const juce::MouseEvent&)
    {
        if (draggingSend || draggingRow)
        {
            if (draggingRow && onDragEnded != nullptr)
                onDragEnded();

            draggingSend = false;
            draggingRow = false;
        }
    }

    void SlotRowComponent::setEnabledState (bool shouldBeEnabled)
    {
        enabled = shouldBeEnabled;
        repaint();
    }

    void SlotRowComponent::setIndexLabel (juce::String newLabel)
    {
        indexLabel = std::move (newLabel);
        repaint();
    }

    void SlotRowComponent::setPluginName (juce::String newName)
    {
        pluginName = std::move (newName);
        repaint();
    }

    void SlotRowComponent::setSendGainDb (float db)
    {
        sendGainDb = db;
        repaint();
    }

    void SlotRowComponent::setDragging (bool isDragging)
    {
        dragging = isDragging;
        repaint();
    }

    //==============================================================================
    PlaceholderRowComponent::PlaceholderRowComponent (int id, SlotRowComponent::Kind rowKind,
                                                      juce::String label, juce::String hintText)
        : rowId (id), kind (rowKind), indexLabel (std::move (label)), hint (std::move (hintText))
    {
        setMouseCursor (juce::MouseCursor::PointingHandCursor);
    }

    juce::Colour PlaceholderRowComponent::accentColour() const
    {
        switch (kind)
        {
            case SlotRowComponent::Kind::insert: return theme::accent;
            case SlotRowComponent::Kind::send:   return theme::purple;
            case SlotRowComponent::Kind::bus:    return theme::success;
        }

        return theme::accent;
    }

    void PlaceholderRowComponent::paint (juce::Graphics& g)
    {
        const auto bounds = getLocalBounds().toFloat().reduced (0.5f);

        if (hovered)
        {
            g.setColour (accentColour().withAlpha (0.05f));
            g.fillRoundedRectangle (bounds, 6.0f);
        }

        juce::Path outline;
        outline.addRoundedRectangle (bounds, 6.0f);

        const float dashes[] = { 3.0f, 3.0f };
        juce::Path dashed;
        juce::PathStrokeType (1.0f).createDashedStroke (dashed, outline, dashes, 2);

        g.setColour (hovered ? accentColour() : theme::border2);
        g.fillPath (dashed);

        g.setColour (juce::Colour (0xff5e5e68));
        g.setFont (theme::monoFont (9.0f));
        g.drawText (indexLabel, 7, 0, 17, getHeight(), juce::Justification::centredLeft, false);

        g.setColour (hovered ? accentColour().brighter (0.4f) : theme::text3);
        g.setFont (theme::uiFont (11.0f));
        g.drawFittedText (hint, 30, 0, juce::jmax (0, getWidth() - 58), getHeight(),
                          juce::Justification::centredLeft, 1);

        g.setColour (hovered ? accentColour().brighter (0.4f) : theme::text3);
        g.setFont (theme::uiFont (13.0f));
        g.drawText ("+", getWidth() - 24, 0, 17, getHeight(), juce::Justification::centred, false);
    }

    void PlaceholderRowComponent::mouseEnter (const juce::MouseEvent&)
    {
        hovered = true;
        repaint();
    }

    void PlaceholderRowComponent::mouseExit (const juce::MouseEvent&)
    {
        hovered = false;
        repaint();
    }

    void PlaceholderRowComponent::mouseUp (const juce::MouseEvent&)
    {
        if (onClick != nullptr)
            onClick();
    }

    //==============================================================================
    AddRowComponent::AddRowComponent (juce::String text, SlotRowComponent::Kind rowKind)
        : label (std::move (text)), kind (rowKind)
    {
        setMouseCursor (juce::MouseCursor::PointingHandCursor);
    }

    void AddRowComponent::paint (juce::Graphics& g)
    {
        const auto bounds = getLocalBounds().toFloat().reduced (0.5f);

        juce::Colour accent = theme::accent;

        if (kind == SlotRowComponent::Kind::send)
            accent = theme::purple;
        else if (kind == SlotRowComponent::Kind::bus)
            accent = theme::success;

        if (hovered)
        {
            g.setColour (accent.withAlpha (0.05f));
            g.fillRoundedRectangle (bounds, 6.0f);
        }

        juce::Path outline;
        outline.addRoundedRectangle (bounds, 6.0f);

        const float dashes[] = { 3.0f, 3.0f };
        juce::Path dashed;
        juce::PathStrokeType (1.0f).createDashedStroke (dashed, outline, dashes, 2);

        g.setColour (hovered ? accent : theme::border2);
        g.fillPath (dashed);

        g.setColour (hovered ? accent.brighter (0.4f) : theme::text3);
        g.setFont (theme::uiFont (10.5f));
        g.drawText (label, getLocalBounds(), juce::Justification::centred, false);
    }

    void AddRowComponent::mouseEnter (const juce::MouseEvent&)
    {
        hovered = true;
        repaint();
    }

    void AddRowComponent::mouseExit (const juce::MouseEvent&)
    {
        hovered = false;
        repaint();
    }

    void AddRowComponent::mouseUp (const juce::MouseEvent&)
    {
        if (onClick != nullptr)
            onClick();
    }

    //==============================================================================
    ZoneListComponent::ZoneListComponent (VoiceRackProcessor& p, VoiceRackProcessor::Zone z)
        : processor (p), zone (z), addRow (juce::String::fromUTF8 ("＋ 添加插件"), kind())
    {
        addRow.onClick = [this]
        {
            if (onAddClicked != nullptr)
                onAddClicked();
        };

        addChildComponent (addRow);
        addRow.setVisible (true);
    }

    SlotRowComponent::Kind ZoneListComponent::kind() const
    {
        switch (zone)
        {
            case VoiceRackProcessor::Zone::insert: return SlotRowComponent::Kind::insert;
            case VoiceRackProcessor::Zone::send:   return SlotRowComponent::Kind::send;
            case VoiceRackProcessor::Zone::bus:    return SlotRowComponent::Kind::bus;
        }

        return SlotRowComponent::Kind::insert;
    }

    juce::String ZoneListComponent::rowLabel (int index) const
    {
        switch (zone)
        {
            case VoiceRackProcessor::Zone::insert:
                return juce::String (index + 1).paddedLeft ('0', 2);

            case VoiceRackProcessor::Zone::send:
                return "S" + juce::String (index + 1);

            case VoiceRackProcessor::Zone::bus:
                return "B" + juce::String (index + 1);
        }

        return {};
    }

    void ZoneListComponent::refresh()
    {
        rowComponents.clear();
        addRow.setVisible (true);

        const auto ids = processor.getRowIds (zone);
        int index = 0;

        for (const auto id : ids)
        {
            const auto* row = processor.findRow (id);

            if (row == nullptr)
                continue;

            const auto label = rowLabel (index++);

            if (row->placeholder)
            {
                auto* placeholder = new PlaceholderRowComponent (id, kind(), label,
                                                                 juce::String::fromUTF8 ("空槽位 · 点击添加插件"));
                placeholder->onClick = [this, id]
                {
                    if (onPlaceholderClicked != nullptr)
                        onPlaceholderClicked (id);
                };

                addAndMakeVisible (*placeholder);
                rowComponents.add (placeholder);
            }
            else
            {
                auto* slot = new SlotRowComponent (id, kind(), row->name, row->enabled,
                                                   row->sendGainDb, label);

                slot->onToggle = [this, id] { if (onToggleRow != nullptr) onToggleRow (id); };
                slot->onRemove = [this, id] { if (onRemoveRow != nullptr) onRemoveRow (id); };
                slot->onOpenEditor = [this, id] { if (onOpenEditor != nullptr) onOpenEditor (id); };
                slot->onReplace = [this, id] { if (onReplaceRow != nullptr) onReplaceRow (id); };

                slot->onSendGainChanged = [this, id] (float db)
                {
                    if (onSendGainChanged != nullptr)
                        onSendGainChanged (id, db);
                    else
                        processor.setSendGainDb (id, db);
                };

                slot->onDragStarted = [this, id] (juce::Point<int>)
                {
                    beginDrag (id);
                };

                slot->onDragMoved = [this] (juce::Point<int> p) { dragTo (p); };
                slot->onDragEnded = [this] { endDrag(); };

                addAndMakeVisible (*slot);
                rowComponents.add (slot);
            }
        }

        layoutRows();
        repaint();
    }

    void ZoneListComponent::layoutRows()
    {
        const auto width = getWidth();
        int y = 0;

        for (auto* component : rowComponents)
        {
            component->setBounds (0, y, width, metrics::rowHeight);
            y += metrics::rowHeight + metrics::rowGap;
        }

        addRow.setBounds (0, y + 4, width, metrics::addHeight);
        preferredHeight = y + 4 + metrics::addHeight;
    }

    void ZoneListComponent::resized()
    {
        layoutRows();
    }

    void ZoneListComponent::paintOverChildren (juce::Graphics& g)
    {
        if (dragging && dropIndex >= 0)
        {
            const auto y = dropIndex * (metrics::rowHeight + metrics::rowGap) - 2;

            g.setColour (theme::accent);
            g.fillRoundedRectangle (2.0f, (float) y, (float) getWidth() - 4.0f, 2.0f, 1.0f);
        }
    }

    int ZoneListComponent::indexForInsertion (int y) const
    {
        const auto count = rowComponents.size();

        for (int i = 0; i < count; ++i)
            if (y < (i + 1) * (metrics::rowHeight + metrics::rowGap))
                return i;

        return count;
    }

    void ZoneListComponent::beginDrag (int rowId)
    {
        dragRowId = rowId;
        dragging = true;
        dropIndex = -1;
    }

    void ZoneListComponent::dragTo (juce::Point<int> screenPos)
    {
        if (! dragging)
            return;

        const auto local = getLocalPoint (nullptr, screenPos);
        dropIndex = indexForInsertion (local.y);

        for (auto* component : rowComponents)
            if (auto* slot = dynamic_cast<SlotRowComponent*> (component))
                slot->setDragging (slot->getRowId() == dragRowId);

        repaint();
    }

    void ZoneListComponent::endDrag()
    {
        if (! dragging)
            return;

        dragging = false;

        const auto movedId = dragRowId;
        const auto target = dropIndex > 0 ? dropIndex : 0;

        for (auto* component : rowComponents)
            if (auto* slot = dynamic_cast<SlotRowComponent*> (component))
                slot->setDragging (false);

        repaint();

        dragRowId = -1;
        dropIndex = -1;

        // Released outside this list: hand the row to the editor, which decides
        // whether it landed on another zone (a copy) or nowhere (no change).
        const auto screenPos = juce::Desktop::getInstance().getMainMouseSource().getScreenPosition().toInt();

        if (movedId >= 0 && ! getScreenBounds().contains (screenPos)
            && onRowDroppedOutside != nullptr)
        {
            onRowDroppedOutside (movedId, screenPos);
        }
        else if (movedId >= 0 && target >= 0)
        {
            processor.moveRow (movedId, target);
        }

        refresh();

        if (onDropFinished != nullptr)
            onDropFinished();
    }

    //==============================================================================
    ZoneHeaderComponent::ZoneHeaderComponent (juce::String labelText, juce::String hintText)
        : label (std::move (labelText)), hint (std::move (hintText))
    {
        setInterceptsMouseClicks (false, false);
    }

    void ZoneHeaderComponent::setHint (juce::String newHint)
    {
        if (hint == newHint)
            return;

        hint = std::move (newHint);
        repaint();
    }

    void ZoneHeaderComponent::paint (juce::Graphics& g)
    {
        const auto width = (float) getWidth();

        g.setColour (theme::text3);
        g.setFont (theme::uiFont (10.0f));
        g.drawText (label, 0, 0, 160, getHeight(), juce::Justification::centredLeft, false);

        const auto labelWidth = theme::textWidth (theme::uiFont (10.0f), label);
        const auto hintWidth = theme::textWidth (theme::uiFont (9.0f), hint);

        const auto lineLeft = labelWidth + 6.0f;
        const auto lineRight = width - hintWidth - 6.0f;

        if (lineRight > lineLeft)
        {
            g.setColour (theme::border);
            g.fillRect (lineLeft, (float) getHeight() * 0.5f, lineRight - lineLeft, 1.0f);
        }

        g.setColour (juce::Colour (0xff5e5e68));
        g.setFont (theme::uiFont (9.0f));
        g.drawText (hint, (int) (width - hintWidth), 0, (int) hintWidth + 2, getHeight(),
                    juce::Justification::centredRight, false);
    }

    //==============================================================================
    SplitterComponent::SplitterComponent (int splitterIndex) : index (splitterIndex)
    {
        setMouseCursor (juce::MouseCursor::UpDownResizeCursor);
    }

    void SplitterComponent::paint (juce::Graphics& g)
    {
        const auto centreY = (float) getHeight() * 0.5f;
        const auto activeColour = active ? theme::accent : (hovered ? theme::accent : theme::border);

        g.setColour (activeColour);
        g.fillRoundedRectangle (14.0f, centreY - 1.0f, (float) getWidth() - 28.0f, 2.0f, 2.0f);

        g.setColour (active || hovered ? theme::accentSoft : theme::border2);
        g.fillRoundedRectangle ((float) getWidth() * 0.5f - 11.0f, centreY - 1.5f, 22.0f, 3.0f, 2.0f);
    }

    void SplitterComponent::mouseEnter (const juce::MouseEvent&)
    {
        hovered = true;
        repaint();
    }

    void SplitterComponent::mouseExit (const juce::MouseEvent&)
    {
        hovered = false;
        repaint();
    }

    void SplitterComponent::mouseDown (const juce::MouseEvent& e)
    {
        active = true;
        lastY = e.getScreenY();
        repaint();
    }

    void SplitterComponent::mouseDrag (const juce::MouseEvent& e)
    {
        if (! active)
            return;

        const auto y = e.getScreenY();
        const auto delta = y - lastY;
        lastY = y;

        if (delta != 0 && onDragDelta != nullptr)
            onDragDelta (index, delta);
    }

    void SplitterComponent::mouseUp (const juce::MouseEvent&)
    {
        active = false;
        repaint();

        if (onDragFinished != nullptr)
            onDragFinished (index);
    }
} // namespace voicerack