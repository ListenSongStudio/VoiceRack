#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

#include "InsertZone.h"
#include "PresetDropdown.h"

namespace voicerack
{
    class VoiceRackProcessor;
    class ContactCard;
    class PresetNameDialog;
    class ScanProgressWindow;

    /** Borderless text button, v6 `.btn-contact` metrics (13px, transparent, accent on hover). */
    class TextButtonComponent : public juce::Component
    {
    public:
        explicit TextButtonComponent (juce::String text);

        void paint (juce::Graphics&) override;
        void mouseEnter (const juce::MouseEvent&) override;
        void mouseExit (const juce::MouseEvent&) override;
        void mouseUp (const juce::MouseEvent&) override;

        int preferredWidth() const;

        std::function<void()> onClick;

    private:
        juce::String label;
        bool hovered = false;
    };

    /**
        Preset row under the title bar: the dropdown control on the left and a
        standalone save button on the right.

        The control is drawn by hand and opens PresetDropdown, a panel inside the
        editor. A juce::ComboBox is not used because its list is an OS-level
        PopupMenu: fixed chrome, separate window, and it always looks like a
        context menu rather than a dropdown belonging to the control.
    */
    class PresetBarComponent : public juce::Component
    {
    public:
        PresetBarComponent();

        void paint (juce::Graphics&) override;
        void mouseMove (const juce::MouseEvent&) override;
        void mouseExit (const juce::MouseEvent&) override;
        void mouseUp (const juce::MouseEvent&) override;

        void setCurrentName (const juce::String& name);
        juce::String getCurrentName() const            { return currentName; }

        /** The whole control: the dropdown panel matches this width exactly. */
        juce::Rectangle<int> getSelectorArea() const   { return getLocalBounds(); }

        /** Save / import / delete all live in the dropdown, so the row is one control. */
        std::function<void()> onOpenDropdown;

        static constexpr int barHeight = 30;

    private:
        juce::String currentName;
        bool hovered = false;
    };

    /** Transparent full-editor layer: a click anywhere closes the dropdown. */
    class ClickCatcherComponent : public juce::Component
    {
    public:
        ClickCatcherComponent();

        void mouseUp (const juce::MouseEvent&) override;

        std::function<void()> onClick;
    };

    /** Transparent edge strip that drags the editor to a new size.
        direction bits: 1 = north, 2 = south, 4 = west, 8 = east. */
    class ResizeHandleComponent : public juce::Component
    {
    public:
        explicit ResizeHandleComponent (int directionBits);

        void mouseDown (const juce::MouseEvent&) override;
        void mouseDrag (const juce::MouseEvent&) override;
        void mouseUp (const juce::MouseEvent&) override;

        std::function<void (int directionBits, juce::Point<int> delta, juce::Point<int> startSize)> onDrag;

    private:
        int direction;
        juce::Point<int> startScreen;
        juce::Point<int> startSize;
        bool dragging = false;
    };
    class PluginEditorWindow;

    /**
        P2 editor: v6 title bar, three zones (insert / send / bus), two splitters and
        the container level meters.

        Layout, colours and interaction follow VoiceRack-界面原型.html. The eight-way
        resize handles and the contact card arrive in P3.
    */
    class VoiceRackEditor : public juce::AudioProcessorEditor,
                            private juce::ChangeListener,
                            private juce::Timer
    {
    public:
        explicit VoiceRackEditor (VoiceRackProcessor&);
        ~VoiceRackEditor() override;

        void paint (juce::Graphics&) override;
        void resized() override;

        /** Shows a preset name in the selector without loading anything (tests/snapshots). */
        void setPresetDisplayName (const juce::String& name);

        /** Name currently shown in the selector ("" = nothing selected). */
        juce::String getPresetDisplayName() const      { return presetBar.getCurrentName(); }

        /** Opens the preset dropdown (tests: verify the list geometry headlessly). */
        void showPresetDropdownForTesting();

        /** Deletes the preset shown in the selector (tests: no popup involved). */
        void deleteCurrentPresetForTesting()           { deleteCurrentPreset(); }

        /** Opens the save-preset dialog (tests/snapshots: check its layout). */
        void showSavePresetDialogForTesting()          { saveCurrentAsPreset(); }

        bool isPresetPopupActiveForTesting() const;

    private:
        void changeListenerCallback (juce::ChangeBroadcaster*) override;
        void timerCallback() override;

        float lastInputLevel = -1.0f;
        float lastOutputLevel = -1.0f;

        void refreshLists();
        void layoutZones();

        /** Y coordinate where the zone stack starts (below title bar + preset row). */
        int zoneAreaTop() const;
        void updateZoneHints();
        void reopenPendingPickerIfScanFinished();

        void openPluginPicker (int rowId, VoiceRackProcessor::Zone zone,
                               juce::Point<int> screenPos, bool replaceExisting);
        void handlePluginChosen (const juce::PluginDescription&, int rowId,
                                 VoiceRackProcessor::Zone zone, bool replaceExisting);

        void toggleRow (int rowId);
        void removeRow (int rowId);
        void openRowEditor (int rowId);
        void closeEditorWindowForRow (int rowId);
        void closeAllEditorWindows();

        void showToast (const juce::String& text);
        void layoutResizeHandles();

        void refreshPresetList();
        void openPresetDropdown();
        void closePresetDropdown();
        void presetRowChosen (int presetIndex, PresetDropdown::Action action);
        void importPresetFromFile();
        void deleteCurrentPreset();
        void saveCurrentAsPreset();
        void scanWavesInProcess();
        void manageScanPaths();
        void addScanPath();
        void refreshScanProgressWindow();
        void closePresetNameDialog();
        void loadPreset (const juce::String& name);
        void showContactCard();
        void applyResizeDrag (int directionBits, juce::Point<int> delta, juce::Point<int> startSize);

        VoiceRackProcessor& processor;

        struct ZoneView
        {
            ZoneView (VoiceRackProcessor&, VoiceRackProcessor::Zone, const juce::String& label,
                      const juce::String& hint);

            ZoneHeaderComponent header;
            juce::Viewport viewport;
            ZoneListComponent list;
            float grow = 1.0f;
        };

        ZoneView insertView;
        ZoneView sendView;
        ZoneView busView;

        SplitterComponent splitter1 { 0 };
        SplitterComponent splitter2 { 1 };

        juce::String toastText;
        double toastHideTime = 0.0;

        // Zone heights in "logical" units; scaled to the window and kept in sync by
        // the two splitters (their sum never changes when one is dragged).
        int zoneHeights[3] { 220, 121, 90 };

        // Pending picker request while a scan is running.
        int pendingRowId = -1;
        VoiceRackProcessor::Zone pendingZone = VoiceRackProcessor::Zone::insert;
        bool pendingReplace = false;
        juce::Point<int> pendingScreenPos;

        struct EditorWindowEntry
        {
            int rowId = 0;
            std::unique_ptr<PluginEditorWindow> window;
        };

        std::vector<EditorWindowEntry> editorWindows;
        std::unique_ptr<juce::LookAndFeel_V4> menuLookAndFeel;

        // Eight edge/corner strips (n, s, w, e, nw, ne, sw, se).
        juce::OwnedArray<ResizeHandleComponent> resizeHandles;

        PresetBarComponent presetBar;
        juce::StringArray presetNames;
        ClickCatcherComponent presetClickCatcher;
        std::unique_ptr<PresetDropdown> presetDropdown;
        std::unique_ptr<PresetNameDialog> presetNameDialog;
        std::unique_ptr<juce::FileChooser> fileChooser;
        std::unique_ptr<ScanProgressWindow> scanProgressWindow;
        juce::StringArray customScanPaths;
        double scanDoneCloseAt = 0.0;   // 0 = no pending close

        TextButtonComponent contactButton { juce::String::fromUTF8 ("联系作者") };
        std::unique_ptr<ContactCard> contactCard;

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VoiceRackEditor)
    };
} // namespace voicerack