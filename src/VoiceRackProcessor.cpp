#include "VoiceRackProcessor.h"

#include "VoiceRackEditor.h"

namespace voicerack
{
    using Graph = juce::AudioProcessorGraph;

    namespace
    {
        //==============================================================================
        /** Send-level gain. A send row feeds one of these before its plugin, so the
            send amount lives on the "send" side of the branch (same maths as a return
            gain for a linear processor, but it is where the prototype puts it). */
        class GainProcessor : public juce::AudioProcessor
        {
        public:
            GainProcessor()
                : juce::AudioProcessor (BusesProperties()
                                            .withInput ("In", juce::AudioChannelSet::stereo(), true)
                                            .withOutput ("Out", juce::AudioChannelSet::stereo(), true))
            {
            }

            void setGain (float newGain) noexcept { gain.store (newGain); }

            void prepareToPlay (double, int) override {}
            void releaseResources() override {}

            void processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi) override
            {
                midi.clear();
                buffer.applyGain (gain.load());
            }

            double getTailLengthSeconds() const override { return 0.0; }
            bool acceptsMidi() const override  { return false; }
            bool producesMidi() const override { return false; }
            juce::AudioProcessorEditor* createEditor() override { return nullptr; }
            bool hasEditor() const override { return false; }
            const juce::String getName() const override { return "Send gain"; }

            int getNumPrograms() override { return 1; }
            int getCurrentProgram() override { return 0; }
            void setCurrentProgram (int) override {}
            const juce::String getProgramName (int) override { return {}; }
            void changeProgramName (int, const juce::String&) override {}
            void getStateInformation (juce::MemoryBlock&) override {}
            void setStateInformation (const void*, int) override {}

        private:
            std::atomic<float> gain { 1.0f };
        };

        //==============================================================================
        /** Sample delay used to align a short branch with the longest one. Integer
            samples only; the host is told the longest branch latency, so dry and wet
            stay phase-aligned instead of smearing each other. */
        class AlignDelayProcessor : public juce::AudioProcessor
        {
        public:
            AlignDelayProcessor()
                : juce::AudioProcessor (BusesProperties()
                                            .withInput ("In", juce::AudioChannelSet::stereo(), true)
                                            .withOutput ("Out", juce::AudioChannelSet::stereo(), true))
            {
            }

            void setDelaySamples (int samples)
            {
                delay = juce::jmax (0, samples);

                const auto needed = delay + 8192;

                if (ring.getNumSamples() < needed)
                    ring.setSize (2, needed, false, true, true);

                ring.clear();
                writePos = 0;
            }

            void prepareToPlay (double, int blockSize) override
            {
                const auto needed = delay + juce::jmax (8192, blockSize * 2);

                if (ring.getNumSamples() < needed)
                    ring.setSize (2, needed, false, true, true);

                ring.clear();
                writePos = 0;
            }

            void releaseResources() override {}

            void processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi) override
            {
                midi.clear();

                const auto d = delay;

                if (d <= 0 || ring.getNumSamples() == 0)
                    return;

                const auto numSamples = buffer.getNumSamples();
                const auto numChannels = juce::jmin (2, buffer.getNumChannels());
                const auto ringSize = ring.getNumSamples();

                for (int i = 0; i < numSamples; ++i)
                {
                    for (int ch = 0; ch < numChannels; ++ch)
                    {
                        auto* data = buffer.getWritePointer (ch);
                        const auto delayed = ring.getSample (ch, writePos);
                        ring.setSample (ch, writePos, data[i]);
                        data[i] = delayed;
                    }

                    writePos = (writePos + 1) % ringSize;
                }
            }

            double getTailLengthSeconds() const override { return 0.0; }
            bool acceptsMidi() const override  { return false; }
            bool producesMidi() const override { return false; }
            juce::AudioProcessorEditor* createEditor() override { return nullptr; }
            bool hasEditor() const override { return false; }
            const juce::String getName() const override { return "Align delay"; }

            int getNumPrograms() override { return 1; }
            int getCurrentProgram() override { return 0; }
            void setCurrentProgram (int) override {}
            const juce::String getProgramName (int) override { return {}; }
            void changeProgramName (int, const juce::String&) override {}
            void getStateInformation (juce::MemoryBlock&) override {}
            void setStateInformation (const void*, int) override {}

        private:
            juce::AudioBuffer<float> ring;
            int writePos = 0;
            int delay = 0;
        };

        const char* zoneName (VoiceRackProcessor::Zone zone)
        {
            switch (zone)
            {
                case VoiceRackProcessor::Zone::insert: return "insert";
                case VoiceRackProcessor::Zone::send:   return "send";
                case VoiceRackProcessor::Zone::bus:    return "bus";
            }

            return "insert";
        }

        VoiceRackProcessor::Zone zoneFromName (const juce::String& name)
        {
            if (name == "send") return VoiceRackProcessor::Zone::send;
            if (name == "bus")  return VoiceRackProcessor::Zone::bus;

            return VoiceRackProcessor::Zone::insert;
        }

        /** Decodes a row's saved plugin state.

            Also accepts projects written before this fix, which used
            MemoryBlock::toBase64Encoding() and therefore start with "<byteCount>.".
        */
        bool decodePluginState (juce::String text, juce::MemoryBlock& out)
        {
            text = text.removeCharacters ("\r\n \t");

            if (text.isEmpty())
                return false;

            if (const auto dot = text.indexOfChar ('.'); dot > 0
                && text.substring (0, dot).containsOnly ("0123456789"))
                text = text.substring (dot + 1);

            while (text.length() % 4 != 0)
                text += "=";

            juce::MemoryOutputStream decoded;

            if (! juce::Base64::convertFromBase64 (decoded, text))
                return false;

            const auto size = decoded.getDataSize();

            if (size == 0)
                return false;

            out.setSize (size);
            out.copyFrom (decoded.getData(), 0, size);
            return true;
        }

        juce::ValueTree rowToTree (const VoiceRackProcessor::Row& row)
        {
            juce::ValueTree tree ("ROW");
            tree.setProperty ("id", row.id, nullptr);
            tree.setProperty ("zone", zoneName (row.zone), nullptr);
            tree.setProperty ("sendGainDb", row.sendGainDb, nullptr);
            tree.setProperty ("placeholder", row.placeholder ? 1 : 0, nullptr);
            tree.setProperty ("extra", row.extra ? 1 : 0, nullptr);
            tree.setProperty ("enabled", row.enabled ? 1 : 0, nullptr);

            if (! row.placeholder && row.description.name.isNotEmpty())
            {
                if (auto xml = row.description.createXml())
                    tree.setProperty ("description", xml->toString (juce::XmlElement::TextFormat().singleLine()), nullptr);

                if (auto* processor = row.getProcessor())
                {
                    juce::MemoryBlock state;
                    processor->getStateInformation (state);

                    if (state.getSize() > 0)
                    {
                        // juce::Base64, not MemoryBlock::toBase64Encoding(): the latter
                        // writes "<byteCount>.<payload>", and the "." is not base64, which
                        // made the restore decode exactly three bytes and silently fall
                        // back to the plugin's defaults.
                        const auto encoded = juce::Base64::toBase64 (state.getData(), state.getSize());
                        tree.setProperty ("state", encoded.removeCharacters ("\r\n \t"), nullptr);
                    }
                }
            }

            return tree;
        }
    }

    VoiceRackProcessor::VoiceRackProcessor()
        : juce::AudioProcessor (BusesProperties()
                                    .withInput ("Input", juce::AudioChannelSet::stereo(), true)
                                    .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
          catalog (knownPlugins, formatManager)
    {
        formatManager.addDefaultFormats();
        buildIoNodes();

        // Instant menu on reopen: the cached list is plain XML, no module loads.
        catalog.loadFromCache();

        createDefaultRows();
    }

    VoiceRackProcessor::~VoiceRackProcessor()
    {
        // The graph must let go of the hosted instances before the format manager dies.
        const juce::ScopedLock sl (renderLock);

        for (auto* row : rows)
            if (row != nullptr)
                detachRowLocked (*row);

        if (dryDelayNode != nullptr)
        {
            graph.removeNode (dryDelayNode->nodeID, Graph::UpdateKind::sync);
            dryDelayNode = nullptr;
        }

        rows.clear();
        graph.clear();
    }

    //==============================================================================
    void VoiceRackProcessor::buildIoNodes()
    {
        auto input = graph.addNode (std::make_unique<Graph::AudioGraphIOProcessor> (Graph::AudioGraphIOProcessor::audioInputNode));
        auto output = graph.addNode (std::make_unique<Graph::AudioGraphIOProcessor> (Graph::AudioGraphIOProcessor::audioOutputNode));

        jassert (input != nullptr && output != nullptr);

        inputNodeId = input->nodeID;
        outputNodeId = output->nodeID;
    }

    void VoiceRackProcessor::createDefaultRows()
    {
        const auto addPlaceholders = [this] (Zone zone, int count)
        {
            for (int i = 0; i < count; ++i)
            {
                auto* row = rows.add (new Row());
                row->id = nextRowId++;
                row->zone = zone;
                row->placeholder = true;
            }
        };

        addPlaceholders (Zone::insert, defaultInsertRows);
        addPlaceholders (Zone::send, defaultSendRows);
        addPlaceholders (Zone::bus, defaultBusRows);
    }

    void VoiceRackProcessor::prepareToPlay (double sampleRate, int expectedBlockSize)
    {
        if (sampleRate <= 0.0)
            sampleRate = 44100.0;

        currentSampleRate = sampleRate;
        currentBlockSize = juce::jmax (1, expectedBlockSize);

        const juce::ScopedLock sl (renderLock);
        graph.setPlayConfigDetails (2, 2, sampleRate, currentBlockSize);
        graph.prepareToPlay (sampleRate, currentBlockSize);

        preparedForPlay = true;
        startTimer (200);

        // Pre-allocated so the mono upmix in processBlock never touches the heap.
        stereoScratch.setSize (2, currentBlockSize, false, false, true);

        updateReportedLatency();
    }

    void VoiceRackProcessor::releaseResources()
    {
        preparedForPlay = false;

        const juce::ScopedLock sl (renderLock);
        graph.releaseResources();
    }

    void VoiceRackProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
    {
        juce::ScopedNoDenormals noDenormals;

        const auto numIn = getTotalNumInputChannels();
        const auto numOut = getTotalNumOutputChannels();

        for (int ch = numIn; ch < numOut; ++ch)
            buffer.clear (ch, 0, buffer.getNumSamples());

        const auto meterIn = buffer.getMagnitude (0, buffer.getNumSamples());

        const juce::ScopedLock sl (renderLock);

        // No active plugin: pass the host signal through untouched, which is what
        // keeps an empty or fully bypassed VoiceRack bit-exact and zero-latency.
        if (! hasActivePlugin())
        {
            inputLevel.store (meterIn);
            outputLevel.store (meterIn);
            midi.clear();
            return;
        }

        const auto numSamples = buffer.getNumSamples();

        // Wave Link's microphone channel is mono. The internal chain runs stereo
        // because hosted effects expect it, so a mono buffer is widened before the
        // graph and folded back afterwards. Without this the plugin received nothing
        // and its own meters stayed at zero.
        if (buffer.getNumChannels() >= 2)
        {
            graph.processBlock (buffer, midi);
            inputLevel.store (meterIn);
            outputLevel.store (buffer.getMagnitude (0, numSamples));
            return;
        }

        if (buffer.getNumChannels() == 1)
        {
            if (stereoScratch.getNumSamples() < numSamples)
                stereoScratch.setSize (2, numSamples, false, false, true);

            stereoScratch.copyFrom (0, 0, buffer, 0, 0, numSamples);
            stereoScratch.copyFrom (1, 0, buffer, 0, 0, numSamples);

            graph.processBlock (stereoScratch, midi);

            buffer.copyFrom (0, 0, stereoScratch, 0, 0, numSamples);
            buffer.addFrom (0, 0, stereoScratch, 1, 0, numSamples);
            buffer.applyGain (0, 0, numSamples, 0.5f);

            inputLevel.store (meterIn);
            outputLevel.store (buffer.getMagnitude (0, numSamples));
            return;
        }

        midi.clear();
    }

    //==============================================================================
    bool VoiceRackProcessor::hasActivePlugin() const noexcept
    {
        for (const auto* row : rows)
            if (row != nullptr && ! row->placeholder && row->enabled && row->node != nullptr)
                return true;

        return false;
    }

    const VoiceRackProcessor::Row* VoiceRackProcessor::findRow (int id) const noexcept
    {
        for (const auto* row : rows)
            if (row != nullptr && row->id == id)
                return row;

        return nullptr;
    }

    juce::Array<int> VoiceRackProcessor::getRowIds (Zone zone) const
    {
        juce::Array<int> ids;

        for (const auto* row : rows)
            if (row != nullptr && row->zone == zone)
                ids.add (row->id);

        return ids;
    }

    int VoiceRackProcessor::getNumRowsInZone (Zone zone) const
    {
        int count = 0;

        for (const auto* row : rows)
            if (row != nullptr && row->zone == zone)
                ++count;

        return count;
    }

    VoiceRackProcessor::Zone VoiceRackProcessor::getRowZone (int rowId) const noexcept
    {
        if (const auto* row = findRow (rowId))
            return row->zone;

        return Zone::insert;
    }

    int VoiceRackProcessor::indexOfRowInZone (int rowId) const noexcept
    {
        const auto* target = findRow (rowId);

        if (target == nullptr)
            return -1;

        int index = 0;

        for (const auto* row : rows)
        {
            if (row == nullptr || row->zone != target->zone)
                continue;

            if (row->id == rowId)
                return index;

            ++index;
        }

        return -1;
    }

    float VoiceRackProcessor::sendGainToLinear (float db) noexcept
    {
        if (db <= -99.5f)
            return 0.0f;

        return juce::Decibels::decibelsToGain (db);
    }

    void VoiceRackProcessor::setSendGainDb (int rowId, float db)
    {
        auto* row = const_cast<Row*> (findRow (rowId));

        if (row == nullptr || row->zone != Zone::send)
            return;

        {
            const juce::ScopedLock sl (renderLock);

            row->sendGainDb = juce::jlimit (-100.0f, 0.0f, db);

            // Live gain update without rebuilding the graph.
            if (row->gainNode != nullptr)
                if (auto* gain = dynamic_cast<GainProcessor*> (row->gainNode->getProcessor()))
                    gain->setGain (sendGainToLinear (row->sendGainDb));
        }

        sendChangeMessage();
    }

    float VoiceRackProcessor::getSendGainDb (int rowId) const noexcept
    {
        if (const auto* row = findRow (rowId))
            return row->sendGainDb;

        return -6.0f;
    }

    int VoiceRackProcessor::indexOfRow (int id) const noexcept
    {
        for (int i = 0; i < rows.size(); ++i)
            if (rows[i] != nullptr && rows[i]->id == id)
                return i;

        return -1;
    }

    int VoiceRackProcessor::getIdForIndex (int index) const noexcept
    {
        if (index >= 0 && index < rows.size() && rows[index] != nullptr)
            return rows[index]->id;

        return -1;
    }

    bool VoiceRackProcessor::copyRowToZone (int rowId, Zone targetZone,
                                            std::function<void (int, const juce::String&)> onComplete)
    {
        const auto* source = findRow (rowId);

        if (source == nullptr || source->placeholder || source->node == nullptr)
            return false;

        const auto description = source->description;
        const auto sendGainDb = source->sendGainDb;

        juce::MemoryBlock state;

        if (auto* processor = source->node->getProcessor())
            processor->getStateInformation (state);

        // Cross-zone drag copies into the first free slot of the target zone, and only
        // appends a row when that zone is full.
        int targetId = -1;

        for (auto* row : rows)
            if (row != nullptr && row->zone == targetZone && row->placeholder)
            {
                targetId = row->id;
                break;
            }

        if (targetId < 0)
        {
            const juce::ScopedLock sl (renderLock);

            auto* row = rows.add (new Row());
            row->id = nextRowId++;
            row->zone = targetZone;
            row->placeholder = true;
            row->extra = true;
            targetId = row->id;
        }

        {
            const juce::ScopedLock sl (renderLock);

            if (auto* row = const_cast<Row*> (findRow (targetId)))
                row->sendGainDb = sendGainDb;
        }

        const auto targetRowId = targetId;

        loadIntoRow (targetRowId, description,
            [this, targetRowId, state, onComplete] (int loadedId, const juce::String& error)
            {
                if (error.isEmpty() && state.getSize() > 0)
                {
                    if (auto* row = const_cast<Row*> (findRow (loadedId)))
                        if (auto* processor = row->getProcessor())
                            processor->setStateInformation (state.getData(), (int) state.getSize());
                }

                if (onComplete != nullptr)
                    onComplete (loadedId, error);
            },
            false);

        return true;
    }

    juce::AudioProcessor* VoiceRackProcessor::getRowProcessor (int rowId) const noexcept
    {
        if (const auto* row = findRow (rowId))
            return row->getProcessor();

        return nullptr;
    }

    //==============================================================================
    bool VoiceRackProcessor::loadIntoRow (int rowId, const juce::PluginDescription& description,
                                         std::function<void (int, const juce::String&)> onComplete,
                                         bool replaceExisting)
    {
        auto* row = const_cast<Row*> (findRow (rowId));

        if (row == nullptr)
            return false;

        // Never host this container inside itself.
        if (PluginCatalog::isOwnModule (description))
        {
            if (onComplete != nullptr)
                onComplete (rowId, juce::String::fromUTF8 ("不能把 Voice Rack 装进它自己"));

            return false;
        }

        const auto safeDescription = description;

        formatManager.createPluginInstanceAsync (description, currentSampleRate, currentBlockSize,
            [this, rowId, safeDescription, onComplete, replaceExisting] (std::unique_ptr<juce::AudioPluginInstance> instance,
                                                                       const juce::String& error)
            {
                auto* target = findRow (rowId);

                if (target == nullptr)
                {
                    if (onComplete != nullptr)
                        onComplete (rowId, error);
                    return;
                }

                if (instance == nullptr)
                {
                    if (onComplete != nullptr)
                        onComplete (rowId, error.isNotEmpty() ? error
                                                              : juce::String (juce::String::fromUTF8 ("插件加载失败")));
                    return;
                }

                instance->setPlayConfigDetails (2, 2, currentSampleRate, currentBlockSize);
                instance->prepareToPlay (currentSampleRate, currentBlockSize);

                auto* mutableTarget = const_cast<Row*> (target);

                // Replace in place: the old node is dropped, the new one takes the
                // same position in the chain. The row flags are written under the
                // same lock because processBlock reads them on the audio thread.
                {
                    const juce::ScopedLock sl (renderLock);

                    if (replaceExisting)
                        detachRowLocked (*mutableTarget);

                    attachRowLocked (*mutableTarget, std::move (instance));

                    mutableTarget->placeholder = false;
                    mutableTarget->description = safeDescription;
                    mutableTarget->name = safeDescription.name;
                }

                refreshRouting();

                if (onComplete != nullptr)
                    onComplete (rowId, {});
            });

        return true;
    }

    void VoiceRackProcessor::addPluginToFirstFreeRow (Zone zone, const juce::PluginDescription& description,
                                                     std::function<void (int, const juce::String&)> onComplete)
    {
        for (auto* row : rows)
        {
            if (row != nullptr && row->zone == zone && row->placeholder)
            {
                loadIntoRow (row->id, description, onComplete, false);
                return;
            }
        }

        const auto newRowId = [this, zone]
        {
            const juce::ScopedLock sl (renderLock);

            auto* row = rows.add (new Row());
            row->id = nextRowId++;
            row->zone = zone;
            row->placeholder = true;
            row->extra = true;

            return row->id;
        }();

        loadIntoRow (newRowId, description, onComplete, false);
        sendChangeMessage();
    }

    void VoiceRackProcessor::addPluginToRow (int rowId, const juce::PluginDescription& description,
                                             std::function<void (int, const juce::String&)> onComplete)
    {
        if (const auto* row = findRow (rowId); row != nullptr && row->placeholder)
            loadIntoRow (rowId, description, onComplete, false);
    }

    void VoiceRackProcessor::replacePluginInRow (int rowId, const juce::PluginDescription& description,
                                                 std::function<void (int, const juce::String&)> onComplete)
    {
        if (const auto* row = findRow (rowId); row != nullptr && ! row->placeholder)
            loadIntoRow (rowId, description, onComplete, true);
    }

    void VoiceRackProcessor::removeRow (int rowId)
    {
        // The whole mutation happens under renderLock. The audio thread walks the
        // same `rows` array in processBlock (hasActivePlugin), so erasing from it
        // outside the lock let the audio thread iterate a vector that was being
        // shifted and freed — a crash that only appeared while audio was running,
        // for example when a plugin doing its own scanning was removed mid-scan.
        {
            const juce::ScopedLock sl (renderLock);

            const auto index = indexOfRow (rowId);

            if (index < 0)
                return;

            auto* row = rows[index];

            detachRowLocked (*row);

            if (row->extra)
            {
                rows.remove (index);
            }
            else
            {
                // Default reserve rows keep their place in the list as an empty slot.
                row->placeholder = true;
                row->enabled = true;
                row->description = {};
                row->name = {};
            }
        }

        refreshRouting();
    }

    void VoiceRackProcessor::setRowEnabled (int rowId, bool shouldBeEnabled)
    {
        auto* row = const_cast<Row*> (findRow (rowId));

        if (row == nullptr || row->placeholder || row->enabled == shouldBeEnabled)
            return;

        {
            const juce::ScopedLock sl (renderLock);
            row->enabled = shouldBeEnabled;
        }

        refreshRouting();
    }

    void VoiceRackProcessor::moveRow (int rowId, int newIndex)
    {
        const auto from = indexOfRow (rowId);

        if (from < 0 || from >= rows.size())
            return;

        // Reordering moves elements inside the same array the audio thread walks,
        // so the move and the re-insert both happen under renderLock.
        {
            const juce::ScopedLock sl (renderLock);

            auto* moved = rows[from];

            if (moved == nullptr)
                return;

            const auto zone = moved->zone;

            // newIndex is zone-local. Build the zone order *without* the moved row
            // first: keeping its own id in the list made "move to the end" resolve to
            // the row that had just been removed, which then inserted at -1.
            auto others = getRowIds (zone);
            others.removeAllInstancesOf (rowId);

            const auto clamped = juce::jlimit (0, others.size(), newIndex);

            if (clamped == indexOfRowInZone (rowId) && ! others.isEmpty())
                return;

            // removeAndReturn, not remove: OwnedArray::remove deletes the object,
            // which left `moved` dangling right before re-inserting it.
            rows.removeAndReturn (from);

            if (others.isEmpty())
            {
                rows.insert (juce::jlimit (0, rows.size(), from), moved);
            }
            else if (clamped >= others.size())
            {
                const auto lastIndex = indexOfRow (others.getLast());
                rows.insert (lastIndex >= 0 ? lastIndex + 1 : rows.size(), moved);
            }
            else
            {
                const auto anchorIndex = indexOfRow (others[clamped]);
                rows.insert (anchorIndex >= 0 ? anchorIndex : rows.size(), moved);
            }
        }

        refreshRouting();
    }

    //==============================================================================
    void VoiceRackProcessor::attachRowLocked (Row& row, std::unique_ptr<juce::AudioProcessor> processor)
    {
        row.node = graph.addNode (std::move (processor), std::nullopt, Graph::UpdateKind::sync);
    }

    void VoiceRackProcessor::detachRowLocked (Row& row)
    {
        const auto drop = [this] (juce::AudioProcessorGraph::Node::Ptr& node)
        {
            if (node != nullptr)
            {
                graph.disconnectNode (node->nodeID, Graph::UpdateKind::sync);
                graph.removeNode (node->nodeID, Graph::UpdateKind::sync);
                node = nullptr;
            }
        };

        drop (row.gainNode);
        drop (row.delayNode);

        if (row.node != nullptr)
        {
            graph.disconnectNode (row.node->nodeID, Graph::UpdateKind::sync);
            graph.removeNode (row.node->nodeID, Graph::UpdateKind::sync);
            row.node = nullptr;
        }
    }

    void VoiceRackProcessor::clearHelperNodesLocked()
    {
        const auto removeNode = [this] (juce::AudioProcessorGraph::Node::Ptr& node)
        {
            if (node != nullptr)
            {
                graph.disconnectNode (node->nodeID, Graph::UpdateKind::sync);
                graph.removeNode (node->nodeID, Graph::UpdateKind::sync);
                node = nullptr;
            }
        };

        for (auto* row : rows)
        {
            if (row == nullptr)
                continue;

            removeNode (row->gainNode);
            removeNode (row->delayNode);
        }

        removeNode (dryDelayNode);
    }

    int VoiceRackProcessor::computeBranchLatency (const Row& row) const
    {
        if (row.placeholder || ! row.enabled || row.node == nullptr)
            return 0;

        if (auto* processor = row.node->getProcessor())
            return juce::jmax (0, processor->getLatencySamples());

        return 0;
    }

    void VoiceRackProcessor::connectChainLocked()
    {
        // Every connection this container owns is rebuilt from the model:
        //
        //   input -> insert chain -> [insertEnd]
        //   [insertEnd] -> dry delay -------------------------+
        //   [insertEnd] -> sendGain -> send plugin -> align --+--> sum
        //   sum -> bus chain -> output
        //
        // "sum" is the first enabled bus plugin, or the output node when the bus is
        // empty. Multiple connections into one input port are summed by the graph,
        // which is exactly dry + wet.
        graph.removeIllegalConnections (Graph::UpdateKind::sync);

        const auto connect = [this] (Graph::NodeID from, Graph::NodeID to)
        {
            for (int ch = 0; ch < 2; ++ch)
                graph.addConnection ({{ from, ch }, { to, ch }}, Graph::UpdateKind::sync);
        };

        const auto channelPair = [this] (Graph::NodeID from, Graph::NodeID to)
        {
            juce::ignoreUnused (from, to);
        };

        channelPair (inputNodeId, outputNodeId);

        // ---------------------------------------------------------------- insert chain
        auto insertEnd = inputNodeId;
        int insertLatency = 0;

        for (auto* row : rows)
        {
            if (row == nullptr || row->zone != Zone::insert || row->placeholder
                || ! row->enabled || row->node == nullptr)
                continue;

            if (auto* processor = row->node->getProcessor())
            {
                const auto channels = juce::jmin (2, processor->getTotalNumInputChannels(),
                                                  processor->getTotalNumOutputChannels());

                if (channels <= 0)
                    continue;

                for (int ch = 0; ch < channels; ++ch)
                    graph.addConnection ({{ insertEnd, ch }, { row->node->nodeID, ch }},
                                         Graph::UpdateKind::sync);
            }

            insertEnd = row->node->nodeID;
            insertLatency += computeBranchLatency (*row);
        }

        // ---------------------------------------------------------- longest branch
        int maxLatency = insertLatency;

        for (auto* row : rows)
            if (row != nullptr && row->zone == Zone::send)
                maxLatency = juce::jmax (maxLatency, computeBranchLatency (*row));

        // ------------------------------------------------------------------ sum node
        int firstBusIndex = -1;

        for (int i = 0; i < rows.size(); ++i)
            if (rows[i] != nullptr && rows[i]->zone == Zone::bus && ! rows[i]->placeholder
                && rows[i]->enabled && rows[i]->node != nullptr)
            {
                firstBusIndex = i;
                break;
            }

        const auto sumNode = firstBusIndex >= 0 ? rows[firstBusIndex]->node->nodeID : outputNodeId;

        // ------------------------------------------------------------------ dry branch
        {
            auto delay = std::make_unique<AlignDelayProcessor>();
            delay->setDelaySamples (maxLatency - insertLatency);

            dryDelayNode = graph.addNode (std::move (delay), std::nullopt, Graph::UpdateKind::sync);

            if (dryDelayNode != nullptr)
            {
                connect (insertEnd, dryDelayNode->nodeID);
                connect (dryDelayNode->nodeID, sumNode);
            }
            else
            {
                connect (insertEnd, sumNode);
            }
        }

        // ----------------------------------------------------------------- send branches
        for (auto* row : rows)
        {
            if (row == nullptr || row->zone != Zone::send || row->placeholder
                || ! row->enabled || row->node == nullptr)
                continue;

            auto* processor = row->node->getProcessor();

            if (processor == nullptr)
                continue;

            const auto channels = juce::jmin (2, processor->getTotalNumInputChannels(),
                                              processor->getTotalNumOutputChannels());

            if (channels <= 0)
                continue;

            auto gain = std::make_unique<GainProcessor>();
            gain->setGain (sendGainToLinear (row->sendGainDb));
            row->gainNode = graph.addNode (std::move (gain), std::nullopt, Graph::UpdateKind::sync);

            if (row->gainNode == nullptr)
                continue;

            connect (insertEnd, row->gainNode->nodeID);

            for (int ch = 0; ch < channels; ++ch)
                graph.addConnection ({{ row->gainNode->nodeID, ch }, { row->node->nodeID, ch }},
                                     Graph::UpdateKind::sync);

            auto align = std::make_unique<AlignDelayProcessor>();
            align->setDelaySamples (maxLatency - computeBranchLatency (*row));
            row->delayNode = graph.addNode (std::move (align), std::nullopt, Graph::UpdateKind::sync);

            if (row->delayNode != nullptr)
            {
                connect (row->node->nodeID, row->delayNode->nodeID);
                connect (row->delayNode->nodeID, sumNode);
            }
            else
            {
                connect (row->node->nodeID, sumNode);
            }
        }

        // ------------------------------------------------------------------- bus chain
        if (firstBusIndex >= 0)
        {
            auto previous = sumNode;

            for (int i = firstBusIndex + 1; i < rows.size(); ++i)
            {
                auto* row = rows[i];

                if (row == nullptr || row->zone != Zone::bus || row->placeholder
                    || ! row->enabled || row->node == nullptr)
                    continue;

                if (auto* processor = row->node->getProcessor())
                {
                    const auto channels = juce::jmin (2, processor->getTotalNumInputChannels(),
                                                      processor->getTotalNumOutputChannels());

                    if (channels <= 0)
                        continue;

                    for (int ch = 0; ch < channels; ++ch)
                        graph.addConnection ({{ previous, ch }, { row->node->nodeID, ch }},
                                             Graph::UpdateKind::sync);
                }

                previous = row->node->nodeID;
            }

            connect (previous, outputNodeId);
        }
    }

    void VoiceRackProcessor::refreshRouting()
    {
        {
            const juce::ScopedLock sl (renderLock);

            // Clear everything this container created: input/output connections of
            // every row and of the IO nodes, then reconnect the chain.
            clearHelperNodesLocked();

            for (auto* row : rows)
                if (row != nullptr && row->node != nullptr)
                    graph.disconnectNode (row->node->nodeID, Graph::UpdateKind::sync);

            graph.disconnectNode (inputNodeId, Graph::UpdateKind::sync);
            graph.disconnectNode (outputNodeId, Graph::UpdateKind::sync);

            connectChainLocked();
            updateReportedLatency();
        }

        sendChangeMessage();
    }

    int VoiceRackProcessor::computeTotalLatency() const
    {
        // The host is told the longest path, not the sum of every branch: dry and wet
        // run in parallel, so their latency adds up only inside one branch.
        int insertLatency = 0;

        for (auto* row : rows)
            if (row != nullptr && row->zone == Zone::insert)
                insertLatency += computeBranchLatency (*row);

        int latency = insertLatency;

        for (auto* row : rows)
            if (row != nullptr && row->zone == Zone::send)
                latency = juce::jmax (latency, computeBranchLatency (*row));

        return latency;
    }

    void VoiceRackProcessor::updateReportedLatency()
    {
        const auto latency = computeTotalLatency();

        if (latency != reportedLatency)
        {
            reportedLatency = latency;
            setLatencySamples (latency);
        }
    }

    void VoiceRackProcessor::applyAlignmentDelays()
    {
        int insertLatency = 0;

        for (auto* row : rows)
            if (row != nullptr && row->zone == Zone::insert)
                insertLatency += computeBranchLatency (*row);

        auto maxLatency = insertLatency;

        for (auto* row : rows)
            if (row != nullptr && row->zone == Zone::send)
                maxLatency = juce::jmax (maxLatency, computeBranchLatency (*row));

        const juce::ScopedLock sl (renderLock);

        if (dryDelayNode != nullptr)
            if (auto* delay = dynamic_cast<AlignDelayProcessor*> (dryDelayNode->getProcessor()))
                delay->setDelaySamples (maxLatency - insertLatency);

        for (auto* row : rows)
        {
            if (row == nullptr || row->delayNode == nullptr)
                continue;

            if (auto* delay = dynamic_cast<AlignDelayProcessor*> (row->delayNode->getProcessor()))
                delay->setDelaySamples (maxLatency - computeBranchLatency (*row));
        }
    }

    void VoiceRackProcessor::checkHostedLatency()
    {
        if (! preparedForPlay)
            return;

        // A child plugin may change latency whenever its own UI is touched. Rebuilding
        // the routing also re-computes the alignment delays, which is exactly what a
        // new latency value needs, so one call covers both.
        if (computeTotalLatency() == reportedLatency)
            return;

        // Only the alignment delays and the reported number change — the graph itself
        // stays as it is, so this is cheap and needs no throttle.
        applyAlignmentDelays();
        updateReportedLatency();
    }

    void VoiceRackProcessor::timerCallback()
    {
        checkHostedLatency();
    }

    //==============================================================================
    void VoiceRackProcessor::attachProcessorForTesting (int rowId, std::unique_ptr<juce::AudioProcessor> processor)
    {
        auto* row = const_cast<Row*> (findRow (rowId));

        if (row == nullptr || processor == nullptr)
            return;

        processor->setPlayConfigDetails (2, 2, currentSampleRate, currentBlockSize);
        processor->prepareToPlay (currentSampleRate, currentBlockSize);

        {
            const juce::ScopedLock sl (renderLock);

            detachRowLocked (*row);
            attachRowLocked (*row, std::move (processor));

            row->placeholder = false;
            row->enabled = true;
            row->name = row->node != nullptr ? row->node->getProcessor()->getName() : juce::String();
        }

        refreshRouting();
    }

    //==============================================================================
    void VoiceRackProcessor::getStateInformation (juce::MemoryBlock& destData)
    {
        juce::ValueTree state ("VoiceRack");
        state.setProperty ("stateVersion", 2, nullptr);

        juce::ValueTree insert ("INSERT");

        for (const auto* row : rows)
            if (row != nullptr)
                insert.appendChild (rowToTree (*row), nullptr);

        state.appendChild (insert, nullptr);

        juce::ValueTree ui ("UI");
        ui.setProperty ("width", editorWidth, nullptr);
        ui.setProperty ("height", editorHeight, nullptr);
        state.appendChild (ui, nullptr);

        juce::MemoryOutputStream out (destData, false);
        state.writeToStream (out);
    }

    void VoiceRackProcessor::setStateInformation (const void* data, int sizeInBytes)
    {
        if (data == nullptr || sizeInBytes <= 0)
            return;

        const auto state = juce::ValueTree::readFromData (data, (size_t) sizeInBytes);

        if (! state.hasType ("VoiceRack"))
            return;

        const auto insert = state.getChildWithName ("INSERT");

        if (! insert.isValid())
            return;

        if (const auto ui = state.getChildWithName ("UI"); ui.isValid())
            setEditorSize ((int) ui.getProperty ("width", 248), (int) ui.getProperty ("height", 521));

        // Rebuild the row list from the saved document, then load the plugins
        // asynchronously; the chain reconnects itself as each one arrives.
        {
            const juce::ScopedLock sl (renderLock);

            for (auto* row : rows)
                if (row != nullptr)
                    detachRowLocked (*row);

            rows.clear();
            nextRowId = 1;
        }

        for (int i = 0; i < insert.getNumChildren(); ++i)
        {
            const auto tree = insert.getChild (i);

            if (! tree.hasType ("ROW"))
                continue;

            const juce::ScopedLock sl (renderLock);

            auto* row = rows.add (new Row());
            row->id = juce::jmax (1, (int) tree.getProperty ("id", nextRowId));
            nextRowId = juce::jmax (nextRowId, row->id + 1);
            row->zone = zoneFromName (tree.getProperty ("zone", "insert").toString());
            row->sendGainDb = (float) (double) tree.getProperty ("sendGainDb", -6.0);
            row->placeholder = (bool) tree.getProperty ("placeholder", true);
            row->extra = (bool) tree.getProperty ("extra", false);
            row->enabled = (bool) tree.getProperty ("enabled", true);

            const auto descriptionXml = tree.getProperty ("description").toString();

            if (row->placeholder || descriptionXml.isEmpty())
            {
                row->placeholder = true;
                continue;
            }

            juce::PluginDescription description;
            auto xml = juce::parseXML (descriptionXml);

            if (xml == nullptr || ! description.loadFromXml (*xml))
            {
                // Missing plugin: keep the row as an empty slot rather than losing
                // the position in the chain.
                row->placeholder = true;
                continue;
            }

            row->description = description;
            row->name = description.name;

            const auto stateText = tree.getProperty ("state").toString();

            // Apply the saved plugin state to *this* row once it has loaded, not to
            // whichever row happens to come first.
            loadIntoRow (row->id, description, [this, stateText, rowId = row->id] (int loadedRowId, const juce::String&)
            {
                juce::ignoreUnused (rowId);

                if (stateText.isEmpty())
                    return;

                const auto* target = findRow (loadedRowId);
                auto* pluginProcessor = target != nullptr ? target->getProcessor() : nullptr;

                if (pluginProcessor == nullptr)
                    return;

                juce::MemoryBlock pluginState;

                if (decodePluginState (stateText, pluginState))
                    pluginProcessor->setStateInformation (pluginState.getData(), (int) pluginState.getSize());

            }, false);
        }

        // A saved document can predate a zone (older projects only stored the insert
        // chain), so any zone left with no rows at all gets its default reserve back.
        // Without this the send and bus zones came back as a bare add button.
        const auto ensureZoneReserve = [this] (Zone zone, int count)
        {
            if (getNumRowsInZone (zone) > 0)
                return;

            const auto zoneIds = getRowIds (zone);
            juce::ignoreUnused (zoneIds);

            const juce::ScopedLock sl (renderLock);

            for (int i = 0; i < count; ++i)
            {
                auto* row = rows.add (new Row());
                row->id = nextRowId++;
                row->zone = zone;
                row->placeholder = true;
            }
        };

        ensureZoneReserve (Zone::send, defaultSendRows);
        ensureZoneReserve (Zone::bus, defaultBusRows);

        refreshRouting();
    }

    //==============================================================================
    juce::AudioProcessorEditor* VoiceRackProcessor::createEditor()
    {
        return new VoiceRackEditor (*this);
    }
} // namespace voicerack
//==============================================================================
// VST3 entry point used by juce_audio_plugin_client.
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new voicerack::VoiceRackProcessor();
}