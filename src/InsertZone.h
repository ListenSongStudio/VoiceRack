#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

#include "UiTheme.h"
#include "VoiceRackProcessor.h"

namespace voicerack
{
    namespace metrics
    {
        inline constexpr int rowHeight   = 29;
        inline constexpr int rowGap      = 4;
        inline constexpr int addHeight   = 26;
        inline constexpr int zonePadding = 10;
        inline constexpr int zoneHead    = 21;
        inline constexpr int splitter    = 9;
    }

    //==============================================================================
    /** One loaded plugin row: power dot, index, name, then × / 调参 / ›.
        Send rows additionally carry the send-amount strip before the buttons. */
    class SlotRowComponent : public juce::Component
    {
    public:
        enum class Kind { insert, send, bus };

        SlotRowComponent (int rowId, Kind kind, juce::String name, bool enabled,
                          float sendGainDb, juce::String indexLabel);

        void paint (juce::Graphics&) override;

        void mouseMove (const juce::MouseEvent&) override;
        void mouseExit (const juce::MouseEvent&) override;
        void mouseDown (const juce::MouseEvent&) override;
        void mouseDrag (const juce::MouseEvent&) override;
        void mouseUp (const juce::MouseEvent&) override;

        void setEnabledState (bool shouldBeEnabled);
        void setIndexLabel (juce::String newLabel);
        void setPluginName (juce::String newName);
        void setSendGainDb (float db);
        void setDragging (bool isDragging);

        int getRowId() const noexcept                { return rowId; }
        Kind getKind() const noexcept                { return kind; }

        std::function<void()> onToggle;
        std::function<void()> onRemove;
        std::function<void()> onOpenEditor;
        std::function<void()> onReplace;
        std::function<void (float)> onSendGainChanged;
        std::function<void (juce::Point<int> screenPos)> onDragStarted;
        std::function<void (juce::Point<int> screenPos)> onDragMoved;
        std::function<void()> onDragEnded;

    private:
        enum class Hit { none, power, remove, control, swap, sendLevel };

        juce::Rectangle<float> powerArea() const;
        juce::Rectangle<float> sendLevelArea() const;
        juce::Rectangle<float> removeArea() const;
        juce::Rectangle<float> controlArea() const;
        juce::Rectangle<float> swapArea() const;
        Hit hitTest (juce::Point<float>) const;

        juce::Colour accentColour() const;

        int rowId;
        Kind kind;
        juce::String pluginName;
        juce::String indexLabel;
        bool enabled = true;
        bool dragging = false;
        bool mouseOver = false;
        Hit hovered = Hit::none;
        bool draggingRow = false;
        bool draggingSend = false;
        float sendGainDb = -6.0f;
        juce::Point<int> dragStartScreen;

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SlotRowComponent)
    };

    //==============================================================================
    /** Empty reserve row: dashed frame, click to pick a plugin. */
    class PlaceholderRowComponent : public juce::Component
    {
    public:
        PlaceholderRowComponent (int rowId, SlotRowComponent::Kind kind,
                                 juce::String indexLabel, juce::String hint);

        void paint (juce::Graphics&) override;
        void mouseEnter (const juce::MouseEvent&) override;
        void mouseExit (const juce::MouseEvent&) override;
        void mouseUp (const juce::MouseEvent&) override;

        void setIndexLabel (juce::String newLabel)   { indexLabel = std::move (newLabel); repaint(); }

        int getRowId() const noexcept                { return rowId; }

        std::function<void()> onClick;

    private:
        juce::Colour accentColour() const;

        int rowId;
        SlotRowComponent::Kind kind;
        juce::String indexLabel;
        juce::String hint;
        bool hovered = false;

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PlaceholderRowComponent)
    };

    //==============================================================================
    /** The dashed "＋ 添加…插件" bar at the bottom of a zone. */
    class AddRowComponent : public juce::Component
    {
    public:
        AddRowComponent (juce::String text, SlotRowComponent::Kind kind);

        void paint (juce::Graphics&) override;
        void mouseEnter (const juce::MouseEvent&) override;
        void mouseExit (const juce::MouseEvent&) override;
        void mouseUp (const juce::MouseEvent&) override;

        std::function<void()> onClick;

    private:
        juce::String label;
        SlotRowComponent::Kind kind;
        bool hovered = false;

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AddRowComponent)
    };

    //==============================================================================
    /** Scrolling list of one zone's rows plus its add bar; owns drag-to-reorder. */
    class ZoneListComponent : public juce::Component
    {
    public:
        ZoneListComponent (VoiceRackProcessor&, VoiceRackProcessor::Zone);

        void resized() override;
        void paintOverChildren (juce::Graphics&) override;

        void refresh();

        int getPreferredHeight() const noexcept { return preferredHeight; }

        void beginDrag (int rowId);
        void dragTo (juce::Point<int> screenPos);
        void endDrag();

        VoiceRackProcessor::Zone getZone() const noexcept { return zone; }

        std::function<void (int rowId)> onPlaceholderClicked;
        std::function<void()> onAddClicked;
        std::function<void (int rowId)> onToggleRow;
        std::function<void (int rowId)> onRemoveRow;
        std::function<void (int rowId)> onOpenEditor;
        std::function<void (int rowId)> onReplaceRow;
        std::function<void (int rowId, float db)> onSendGainChanged;

        /** Cross-zone drop: the editor routes a row dragged out of this list. */
        std::function<void (int rowId, VoiceRackProcessor::Zone target)> onRowDroppedOnOtherZone;

        /** Fired when a drag ends outside this list, so the editor can route a copy
            into whichever zone the pointer was released over. */
        std::function<void (int rowId, juce::Point<int> screenPos)> onRowDroppedOutside;

        /** Called after a reorder so the editor can resync other views. */
        std::function<void()> onDropFinished;

    private:
        SlotRowComponent::Kind kind() const;
        juce::String rowLabel (int index) const;
        int indexForInsertion (int y) const;
        void layoutRows();

        VoiceRackProcessor& processor;
        VoiceRackProcessor::Zone zone;

        juce::OwnedArray<juce::Component> rowComponents;
        AddRowComponent addRow;

        int preferredHeight = 0;
        int dragRowId = -1;
        int dropIndex = -1;
        bool dragging = false;

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ZoneListComponent)
    };

    //==============================================================================
    /** Zone header strip: "插入 · INSERT ——— 默认 5 · 无限". */
    class ZoneHeaderComponent : public juce::Component
    {
    public:
        ZoneHeaderComponent (juce::String label, juce::String hint);

        void paint (juce::Graphics&) override;
        void setHint (juce::String newHint);

    private:
        juce::String label;
        juce::String hint;
    };

    //==============================================================================
    /** Vertical splitter between two zones. Dragging moves height between neighbours,
        keeping their sum (and therefore the window) unchanged. */
    class SplitterComponent : public juce::Component
    {
    public:
        explicit SplitterComponent (int index);

        void paint (juce::Graphics&) override;
        void mouseEnter (const juce::MouseEvent&) override;
        void mouseExit (const juce::MouseEvent&) override;
        void mouseDown (const juce::MouseEvent&) override;
        void mouseDrag (const juce::MouseEvent&) override;
        void mouseUp (const juce::MouseEvent&) override;

        std::function<void (int index, int deltaY)> onDragDelta;
        std::function<void (int index)> onDragFinished;

    private:
        int index;
        bool hovered = false;
        bool active = false;
        int lastY = 0;
    };
} // namespace voicerack