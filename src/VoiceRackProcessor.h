#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

#include "PluginCatalog.h"

namespace voicerack
{
    /**
        VoiceRack — a VST3 container aimed at Elgato Wave Link 3.5.

        Signal flow (final shape, only the insert chain exists in P1):

            input -> insert row 1 -> insert row 2 -> ... -> output

        Every row is either a placeholder (default reserve, no plugin) or a loaded
        plugin. Routing is rebuilt on the message thread under renderLock, so the
        audio thread never renders a half-built graph. An empty container is a
        bit-exact passthrough and reports zero latency.

        Threading contract: the row list belongs to the message thread only.
        Structure changes notify listeners through the change broadcaster.
    */
    class VoiceRackProcessor : public juce::AudioProcessor,
                               public juce::ChangeBroadcaster,
                               private juce::Timer
    {
    public:
        /** Chain section a row belongs to. */
        enum class Zone { insert, send, bus };

        struct Row
        {
            int id = 0;
            Zone zone = Zone::insert;
            bool placeholder = true;
            bool extra = false;
            bool enabled = true;

            /** Send amount in dB, 0 dB = unity, -100 dB is treated as -inf.
                Only used by rows in Zone::send. */
            float sendGainDb = -6.0f;
            juce::PluginDescription description;
            juce::String name;
            juce::AudioProcessorGraph::Node::Ptr node;

            /** Send rows only: gain node that sits before the plugin. */
            juce::AudioProcessorGraph::Node::Ptr gainNode;

            /** Branch-end alignment delay (send rows). */
            juce::AudioProcessorGraph::Node::Ptr delayNode;

            juce::AudioProcessor* getProcessor() const noexcept
            {
                return node != nullptr ? node->getProcessor() : nullptr;
            }
        };

        static constexpr int defaultInsertRows = 5;
        static constexpr int defaultSendRows   = 2;
        static constexpr int defaultBusRows    = 1;

        VoiceRackProcessor();
        ~VoiceRackProcessor() override;

        //==============================================================================
        void prepareToPlay (double sampleRate, int expectedBlockSize) override;
        void releaseResources() override;

        void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

        juce::AudioProcessorEditor* createEditor() override;
        bool hasEditor() const override                         { return true; }

        const juce::String getName() const override             { return "Voice Rack"; }

        bool acceptsMidi() const override                       { return false; }
        bool producesMidi() const override                      { return false; }
        bool isMidiEffect() const override                      { return false; }
        double getTailLengthSeconds() const override            { return 0.0; }

        int getNumPrograms() override                           { return 1; }
        int getCurrentProgram() override                        { return 0; }
        void setCurrentProgram (int) override                   {}
        const juce::String getProgramName (int) override        { return {}; }
        void changeProgramName (int, const juce::String&) override {}

        void getStateInformation (juce::MemoryBlock&) override;
        void setStateInformation (const void*, int) override;

        //==============================================================================
        juce::AudioPluginFormatManager& getFormatManager() noexcept  { return formatManager; }
        juce::KnownPluginList& getKnownPlugins() noexcept            { return knownPlugins; }
        PluginCatalog& getCatalog() noexcept                         { return catalog; }

        //== row model (message thread) =============================================
        /** Rows of one zone, in chain order. */
        juce::Array<int> getRowIds (Zone zone) const;

        int getNumRowsInZone (Zone zone) const;
        Zone getRowZone (int rowId) const noexcept;

        /** Index of the row inside its own zone, or -1. */
        int indexOfRowInZone (int rowId) const noexcept;

        /** Ids of every zone, used by the editor to build its three lists. */
        int getNumRows() const noexcept                              { return getNumRowsInZone (Zone::insert); }

        const Row* getRow (int index) const noexcept                 { return rows[index]; }
        const Row* findRow (int id) const noexcept;
        int indexOfRow (int id) const noexcept;
        int getIdForIndex (int index) const noexcept;

        /** Fills the first placeholder row of a zone; appends an extra row when full. */
        void addPluginToFirstFreeRow (Zone zone, const juce::PluginDescription&,
                                     std::function<void (int rowId, const juce::String& error)> onComplete = {});

        /** Convenience for the insert zone (tests and the old call sites). */
        void addPluginToFirstFreeRow (const juce::PluginDescription& description,
                                     std::function<void (int rowId, const juce::String& error)> onComplete = {})
        {
            addPluginToFirstFreeRow (Zone::insert, description, std::move (onComplete));
        }

        /** Fills one specific placeholder row. */
        void addPluginToRow (int rowId, const juce::PluginDescription&,
                             std::function<void (int rowId, const juce::String& error)> onComplete = {});

        /** Swaps the plugin of an existing row; keeps enabled state and position. */
        void replacePluginInRow (int rowId, const juce::PluginDescription&,
                                 std::function<void (int rowId, const juce::String& error)> onComplete = {});

        /** Default rows fall back to a placeholder, extra rows disappear. */
        void removeRow (int rowId);

        void setRowEnabled (int rowId, bool shouldBeEnabled);

        /** Moves a row to a new index inside its own zone. */
        void moveRow (int rowId, int newIndex);

        /** Send amount of a send row, in dB (-100 = -inf). */
        void setSendGainDb (int rowId, float db);
        float getSendGainDb (int rowId) const noexcept;

        /** Cross-zone drag: clones the row (plugin + its parameter state) into the
            target zone. Returns false when the row cannot be cloned. */
        bool copyRowToZone (int rowId, Zone targetZone,
                            std::function<void (int newRowId, const juce::String& error)> onComplete = {});

        /** Linear gain used by a send row (0 dB -> 1.0, -inf -> 0.0). */
        static float sendGainToLinear (float db) noexcept;

        juce::AudioProcessor* getRowProcessor (int rowId) const noexcept;

        /** Latency currently reported to the host, in samples. */
        int getReportedLatency() const noexcept                      { return reportedLatency; }

        /** User-chosen editor size, persisted with the project. */
        int getEditorWidth() const noexcept                          { return editorWidth; }
        int getEditorHeight() const noexcept                         { return editorHeight; }
        void setEditorSize (int w, int h) noexcept                   { editorWidth = juce::jlimit (220, 360, w);
                                                                       editorHeight = juce::jlimit (250, 4000, h); }

        /** Peak levels seen by the container, 0..1, for the UI meters. */
        float getInputLevel() const noexcept                         { return inputLevel.load(); }
        float getOutputLevel() const noexcept                        { return outputLevel.load(); }

        /** True when at least one enabled row hosts a plugin. */
        bool hasActivePlugin() const noexcept;

        /** Message-thread only: rebuilds connections and re-publishes latency. */
        void refreshRouting();

        /** Test seam: put an already-built processor into a row (no async load). */
        void attachProcessorForTesting (int rowId, std::unique_ptr<juce::AudioProcessor> processor);

        /** Test seam: run one latency poll without waiting for the timer. */
        void pollLatencyForTesting()                                  { checkHostedLatency(); }

    private:
        void buildIoNodes();
        void connectChainLocked();
        void clearHelperNodesLocked();
        int computeBranchLatency (const Row& row) const;
        int computeTotalLatency() const;
        void applyAlignmentDelays();
        void checkHostedLatency();
        void timerCallback() override;
        void detachRowLocked (Row& row);
        void attachRowLocked (Row& row, std::unique_ptr<juce::AudioProcessor> processor);
        void updateReportedLatency();
        void createDefaultRows();
        bool loadIntoRow (int rowId, const juce::PluginDescription&,
                          std::function<void (int, const juce::String&)> onComplete,
                          bool replaceExisting);

        juce::AudioPluginFormatManager formatManager;
        juce::KnownPluginList knownPlugins;
        PluginCatalog catalog;

        juce::AudioProcessorGraph graph;
        juce::AudioProcessorGraph::NodeID inputNodeId { 1 };
        juce::AudioProcessorGraph::NodeID outputNodeId { 2 };

        // Wave Link feeds a mono microphone channel, while hosted effects expect
        // stereo. This scratch buffer does the mono -> stereo -> mono around the
        // graph so the child plugin never sees a one-channel buffer.
        juce::AudioBuffer<float> stereoScratch;
        juce::AudioProcessorGraph::Node::Ptr dryDelayNode;

        juce::OwnedArray<Row> rows;
        int nextRowId = 1;

        double currentSampleRate = 44100.0;
        int currentBlockSize = 512;
        int reportedLatency = 0;
        bool preparedForPlay = false;
        int editorWidth = 248;
        int editorHeight = 551;   // three zones + the 30px preset row
        std::atomic<float> inputLevel { 0.0f };
        std::atomic<float> outputLevel { 0.0f };

        /** Guards graph topology against the audio thread. */
        juce::CriticalSection renderLock;

        friend class VoiceRackEditor;
        friend class InsertListComponent;

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VoiceRackProcessor)
    };
} // namespace voicerack