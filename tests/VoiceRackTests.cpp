#include <juce_audio_processors/juce_audio_processors.h>

#if JUCE_WINDOWS
 #include <windows.h>
#endif

#include "ContactCard.h"
#include "PluginCatalog.h"
#include "PresetManager.h"
#include "VoiceRackEditor.h"
#include "VoiceRackProcessor.h"

// Headless P0 verification:
//   1. an empty container is bit-exact passthrough and reports 0 latency
//   2. a real VST3 loads into the slot through the same async path the UI uses
//   3. audio flows through the hosted plugin and it is not silenced
//   4. removing the slot returns the container to passthrough
// Exit code 0 means every check passed.

namespace
{
    /** Reports a latency the test can change at run time (SW Gate lookahead case). */
    class LatencyStubProcessor : public juce::AudioProcessor
    {
    public:
        LatencyStubProcessor()
            : juce::AudioProcessor (BusesProperties()
                                        .withInput ("In", juce::AudioChannelSet::stereo(), true)
                                        .withOutput ("Out", juce::AudioChannelSet::stereo(), true)) {}

        void setReportedLatency (int samples)      { setLatencySamples (samples); }
        void prepareToPlay (double, int) override  {}
        void releaseResources() override           {}
        void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override {}

        juce::AudioProcessorEditor* createEditor() override  { return nullptr; }
        bool hasEditor() const override                      { return false; }
        const juce::String getName() const override          { return "LatencyStub"; }
        bool acceptsMidi() const override                    { return false; }
        bool producesMidi() const override                   { return false; }
        bool isMidiEffect() const override                   { return false; }
        double getTailLengthSeconds() const override         { return 0.0; }
        int getNumPrograms() override                        { return 1; }
        int getCurrentProgram() override                     { return 0; }
        void setCurrentProgram (int) override                {}
        const juce::String getProgramName (int) override     { return {}; }
        void changeProgramName (int, const juce::String&) override {}
        void getStateInformation (juce::MemoryBlock&) override {}
        void setStateInformation (const void*, int) override {}
    };

    /** Minimal serial-chain probe: multiplies the signal by a fixed gain. */
    class GainStubProcessor : public juce::AudioProcessor
    {
    public:
        explicit GainStubProcessor (float g, juce::String n = "GainStub")
            : juce::AudioProcessor (BusesProperties()
                                        .withInput ("In", juce::AudioChannelSet::stereo(), true)
                                        .withOutput ("Out", juce::AudioChannelSet::stereo(), true)),
              gain (g), name (std::move (n)) {}

        void prepareToPlay (double, int) override {}
        void releaseResources() override {}
        void processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&) override
        {
            buffer.applyGain (gain);
        }

        juce::AudioProcessorEditor* createEditor() override  { return nullptr; }
        bool hasEditor() const override                     { return false; }
        const juce::String getName() const override         { return name; }
        bool acceptsMidi() const override                   { return false; }
        bool producesMidi() const override                  { return false; }
        bool isMidiEffect() const override                  { return false; }
        double getTailLengthSeconds() const override        { return 0.0; }
        int getNumPrograms() override                       { return 1; }
        int getCurrentProgram() override                    { return 0; }
        void setCurrentProgram (int) override               {}
        const juce::String getProgramName (int) override    { return {}; }
        void changeProgramName (int, const juce::String&) override {}
        void getStateInformation (juce::MemoryBlock&) override {}
        void setStateInformation (const void*, int) override {}

    private:
        float gain;
        juce::String name;
    };

    int failures = 0;
    bool selfTestForceCatalog = false;

    /** Grabs a rectangle of the real screen, so an open dropdown can be inspected. */
    juce::Image captureScreenRegion (juce::Rectangle<int> area)
    {
       #if JUCE_WINDOWS
        HDC screen = GetDC (nullptr);
        HDC mem = CreateCompatibleDC (screen);
        HBITMAP bmp = CreateCompatibleBitmap (screen, area.getWidth(), area.getHeight());
        HGDIOBJ old = SelectObject (mem, bmp);

        BitBlt (mem, 0, 0, area.getWidth(), area.getHeight(), screen,
                area.getX(), area.getY(), SRCCOPY);

        BITMAPINFOHEADER bi {};
        bi.biSize = sizeof (BITMAPINFOHEADER);
        bi.biWidth = area.getWidth();
        bi.biHeight = -area.getHeight();
        bi.biPlanes = 1;
        bi.biBitCount = 32;
        bi.biCompression = BI_RGB;

        juce::Image img (juce::Image::ARGB, area.getWidth(), area.getHeight(), true);
        juce::Image::BitmapData bitmap (img, juce::Image::BitmapData::writeOnly);

        GetDIBits (mem, bmp, 0, (UINT) area.getHeight(), bitmap.getLinePointer (0),
                   reinterpret_cast<BITMAPINFO*> (&bi), DIB_RGB_COLORS);

        SelectObject (mem, old);
        DeleteObject (bmp);
        DeleteDC (mem);
        ReleaseDC (nullptr, screen);

        // BitBlt leaves the alpha channel at zero; force it opaque.
        auto* pixels = bitmap.getPixelPointer (0, 0);

        for (int i = 0; i < area.getWidth() * area.getHeight(); ++i)
            pixels[i * 4 + 3] = 0xff;

        return img;
       #else
        juce::ignoreUnused (area);
        return {};
       #endif
    }

    void check (bool condition, const juce::String& what)
    {
        if (condition)
        {
            std::cout << "  PASS  " << what << std::endl;
        }
        else
        {
            std::cout << "  FAIL  " << what << std::endl;
            ++failures;
        }
    }

    void fillSine (juce::AudioBuffer<float>& buffer, float amplitude = 0.5f)
    {
        const auto numChannels = buffer.getNumChannels();
        const auto numSamples = buffer.getNumSamples();

        for (int ch = 0; ch < numChannels; ++ch)
            for (int i = 0; i < numSamples; ++i)
                buffer.setSample (ch, i, amplitude * std::sin (juce::MathConstants<float>::twoPi * 440.0f
                                                               * (float) i / 44100.0f));
    }

    float maxDifference (const juce::AudioBuffer<float>& a, const juce::AudioBuffer<float>& b)
    {
        float worst = 0.0f;

        for (int ch = 0; ch < juce::jmin (a.getNumChannels(), b.getNumChannels()); ++ch)
            for (int i = 0; i < juce::jmin (a.getNumSamples(), b.getNumSamples()); ++i)
                worst = juce::jmax (worst, std::abs (a.getSample (ch, i) - b.getSample (ch, i)));

        return worst;
    }
}

int main (int argc, char* argv[])
{
    juce::ScopedJuceInitialiser_GUI juceInit;

   #if JUCE_WINDOWS
    // The test prints UTF-8; switch the console to code page 65001 so it decodes.
    std::system ("chcp 65001 > nul");
   #endif

    // Probe mode: loads one real VST3 into row 0 through the same graph path the UI
    // uses, then reports bus channels and input/output RMS, so "no level in the
    // child" can be traced to a stage instead of guessed at.
    // Usage: VoiceRackTests --probe <bundle.vst3> [numChannels]
    for (int i = 1; i < argc; ++i)
    {
        if (juce::String (argv[i]) == "--probe" && i + 1 < argc)
        {
            const juce::File bundle { juce::String (argv[i + 1]) };
            const int channels = (i + 2 < argc) ? juce::String (argv[i + 2]).getIntValue() : 2;

            voicerack::VoiceRackProcessor probeProcessor;
            probeProcessor.setPlayConfigDetails (channels, channels, 44100.0, 512);
            probeProcessor.prepareToPlay (44100.0, 512);

            juce::AudioPluginFormat* vst3 = nullptr;

            for (auto* format : probeProcessor.getFormatManager().getFormats())
                if (format->getName().containsIgnoreCase ("VST3"))
                    vst3 = format;

            juce::OwnedArray<juce::PluginDescription> found;

            if (vst3 != nullptr)
                vst3->findAllTypesForFile (found, bundle.getFullPathName());

            std::cout << "bundle=" << bundle.getFileName().toRawUTF8()
                      << " types=" << found.size() << std::endl;

            if (found.isEmpty())
                return 2;

            juce::String createError;
            auto instance = probeProcessor.getFormatManager().createPluginInstance (*found[0], 44100.0, 512, createError);

            if (instance == nullptr)
            {
                std::cout << "create failed: " << createError.toRawUTF8() << std::endl;
                return 3;
            }

            std::cout << "created in=" << instance->getTotalNumInputChannels()
                      << " out=" << instance->getTotalNumOutputChannels()
                      << " buses=" << instance->getBusCount (true) << "/" << instance->getBusCount (false)
                      << " mainIn=" << instance->getChannelCountOfBus (true, 0)
                      << " mainOut=" << instance->getChannelCountOfBus (false, 0) << std::endl;

            const auto rowId = probeProcessor.getIdForIndex (0);
            probeProcessor.attachProcessorForTesting (rowId, std::move (instance));

            auto* child = probeProcessor.getRowProcessor (rowId);

            std::cout << "childIn=" << (child != nullptr ? child->getTotalNumInputChannels() : -1)
                      << " childOut=" << (child != nullptr ? child->getTotalNumOutputChannels() : -1)
                      << " childLatency=" << (child != nullptr ? child->getLatencySamples() : -1)
                      << " active=" << (int) probeProcessor.hasActivePlugin() << std::endl;

            juce::MidiBuffer midi;
            juce::AudioBuffer<float> buffer (channels, 512);
            fillSine (buffer, 0.5f);

            juce::AudioBuffer<float> inputCopy (buffer);

            probeProcessor.processBlock (buffer, midi);

            std::cout << "inRms=" << inputCopy.getRMSLevel (0, 0, 512)
                      << " outRms=" << buffer.getRMSLevel (0, 0, 512)
                      << " outPeak=" << buffer.getMagnitude (0, 512) << std::endl;

            probeProcessor.setRowEnabled (rowId, false);

            juce::AudioBuffer<float> bypassed (channels, 512);
            fillSine (bypassed, 0.5f);
            probeProcessor.processBlock (bypassed, midi);

            std::cout << "bypassedOutRms=" << bypassed.getRMSLevel (0, 0, 512) << std::endl;

            return 0;
        }
    }

    // Snapshot mode: render the editor offscreen so UI changes can be eyeballed
    // without a host.  Usage: VoiceRackTests --snapshot <out.png>
    for (int i = 1; i < argc; ++i)
    {
        if (juce::String (argv[i]) == "--snapshot" && i + 1 < argc)
        {
            voicerack::VoiceRackProcessor snapshotProcessor;
            snapshotProcessor.setPlayConfigDetails (2, 2, 44100.0, 512);
            snapshotProcessor.prepareToPlay (44100.0, 512);

            // --snapshot <out.png> filled   renders the list with two plugins in it,
            // so row layout (power dot, name, buttons) can be inspected headlessly.
            if (i + 2 < argc && juce::String (argv[i + 2]) == "filled")
            {
                snapshotProcessor.attachProcessorForTesting (
                    snapshotProcessor.getIdForIndex (0),
                    std::make_unique<GainStubProcessor> (1.0f, "SW EQ"));
                snapshotProcessor.attachProcessorForTesting (
                    snapshotProcessor.getIdForIndex (2),
                    std::make_unique<GainStubProcessor> (1.0f, juce::String::fromUTF8 ("Nebula 混响")));
                snapshotProcessor.setRowEnabled (snapshotProcessor.getIdForIndex (2), false);
            }

            // --snapshot <out.png> sends   fills the send and bus zones so the send
            // amount strip and the three zone colours can be inspected headlessly.
            if (i + 2 < argc && juce::String (argv[i + 2]) == "sends")
            {
                snapshotProcessor.attachProcessorForTesting (
                    snapshotProcessor.getIdForIndex (0),
                    std::make_unique<GainStubProcessor> (1.0f, "SW EQ"));

                const auto sendIds = snapshotProcessor.getRowIds (voicerack::VoiceRackProcessor::Zone::send);

                snapshotProcessor.attachProcessorForTesting (
                    sendIds[0], std::make_unique<GainStubProcessor> (1.0f, juce::String::fromUTF8 ("混响 · Plate")));
                snapshotProcessor.setSendGainDb (sendIds[0], -6.0f);

                snapshotProcessor.attachProcessorForTesting (
                    sendIds[1], std::make_unique<GainStubProcessor> (1.0f, juce::String::fromUTF8 ("并行压缩")));
                snapshotProcessor.setSendGainDb (sendIds[1], -100.0f);

                const auto busIds = snapshotProcessor.getRowIds (voicerack::VoiceRackProcessor::Zone::bus);
                snapshotProcessor.attachProcessorForTesting (
                    busIds[0], std::make_unique<GainStubProcessor> (1.0f, juce::String::fromUTF8 ("限幅器")));
            }

            // --snapshot <out.png> preset   also fills one insert row for context.
            if (i + 2 < argc && juce::String (argv[i + 2]) == "preset")
            {
                snapshotProcessor.attachProcessorForTesting (
                    snapshotProcessor.getIdForIndex (0),
                    std::make_unique<GainStubProcessor> (1.0f, "SW EQ"));
            }

            std::unique_ptr<juce::AudioProcessorEditor> editor (snapshotProcessor.createEditor());

            if (editor == nullptr)
            {
                std::cout << "no editor" << std::endl;
                return 1;
            }

            std::cout << "editor size: " << editor->getWidth() << " x " << editor->getHeight() << std::endl;

            // --snapshot <out.png> preset   shows a preset name in the selector row.
            if (i + 2 < argc && juce::String (argv[i + 2]) == "preset")
            {
                if (auto* rack = dynamic_cast<voicerack::VoiceRackEditor*> (editor.get()))
                {
                    rack->setPresetDisplayName (juce::String::fromUTF8 ("直播人声链"));
                    rack->showPresetDropdownForTesting();
                    juce::MessageManager::getInstance()->runDispatchLoopUntil (120);
                }
            }

            // --snapshot <out.png> dialog   opens the in-editor save-preset dialog.
            if (i + 2 < argc && juce::String (argv[i + 2]) == "dialog")
                if (auto* rack = dynamic_cast<voicerack::VoiceRackEditor*> (editor.get()))
                    rack->showSavePresetDialogForTesting();

            // --snapshot <out.png> dropdown   opens the in-editor preset panel so its
            // geometry and colours can be checked without a host.
            if (i + 2 < argc && juce::String (argv[i + 2]) == "dropdown")
            {
                if (auto* rack = dynamic_cast<voicerack::VoiceRackEditor*> (editor.get()))
                    rack->showPresetDropdownForTesting();
            }

            // --snapshot <out.png> contact   renders the contact card on its own, so the
            // v6 layout and the canonical QR can be checked without opening the popup.
            if (i + 2 < argc && juce::String (argv[i + 2]) == "contact")
            {
                auto card = std::make_unique<voicerack::ContactCard>();
                card->setSize (voicerack::ContactCard::kCardWidth, voicerack::ContactCard::kCardHeight);

                const auto shot = card->createComponentSnapshot (card->getLocalBounds());
                const juce::File file (juce::File::getCurrentWorkingDirectory().getChildFile (argv[i + 1]));
                file.deleteFile();

                if (auto stream = std::unique_ptr<juce::FileOutputStream> (file.createOutputStream()))
                {
                    juce::PNGImageFormat png;
                    png.writeImageToStream (shot, *stream);
                }

                std::cout << "contact: " << file.getFullPathName() << std::endl;
                return 0;
            }

            const auto image = editor->createComponentSnapshot (editor->getLocalBounds());
            const juce::File out (juce::File::getCurrentWorkingDirectory().getChildFile (argv[i + 1]));
            out.deleteFile();

            if (auto stream = std::unique_ptr<juce::FileOutputStream> (out.createOutputStream()))
            {
                juce::PNGImageFormat png;
                png.writeImageToStream (image, *stream);
            }

            std::cout << "snapshot: " << out.getFullPathName() << std::endl;
            return 0;
        }
    }

    // Scan report: enumerates the same VST3 paths the plugin scans and prints
    // every type found plus every file that failed, so "why is my list short"
    // can be answered without guessing.  Usage: VoiceRackTests --scan
    for (int i = 1; i < argc; ++i)
    {
        if (juce::String (argv[i]) == "--scan")
        {
            juce::AudioPluginFormatManager formats;
            formats.addDefaultFormats();

            juce::AudioPluginFormat* vst3 = nullptr;

            for (auto* f : formats.getFormats())
                if (f->getName().containsIgnoreCase ("VST3"))
                    vst3 = f;

            if (vst3 == nullptr)
            {
                std::cout << "no VST3 format" << std::endl;
                return 1;
            }

            juce::KnownPluginList known;
            const auto pedal = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
                                   .getChildFile ("VoiceRack").getChildFile ("scan-failed.txt");
            pedal.getParentDirectory().createDirectory();

            juce::PluginDirectoryScanner scanner (known, *vst3, voicerack::PluginCatalog::standardVst3Paths(),
                                                 true, pedal, true);

            juce::String scanning;
            int files = 0;

            while (scanner.scanNextFile (true, scanning))
            {
                ++files;
                std::cout << "  file  " << scanning.toRawUTF8() << std::endl;
            }

            std::cout << "files scanned: " << files << std::endl;
            std::cout << "types found: " << known.getTypes().size() << std::endl;

            for (const auto& d : known.getTypes())
                std::cout << "  type  " << d.manufacturerName.toRawUTF8() << " / " << d.name.toRawUTF8() << std::endl;

            for (const auto& f : scanner.getFailedFiles())
                std::cout << "  FAIL  " << f.toRawUTF8() << std::endl;

            return 0;
        }
    }

    // Catalog end-to-end: drives the same out-of-process scan the plugin uses,
    // then reports how many types landed and which bundles were skipped.
    for (int i = 1; i < argc; ++i)
    {
        // --loadwaves <nameFilter>   loads WaveShell entries from the in-process cache
        // and prints which instance each description actually produces. This is the
        // reproduction for "the slot says PSE but the panel is Silk Vocal".
        if (juce::String (argv[i]) == "--loadwaves" && i + 1 < argc)
        {
            const auto filter = juce::String (argv[i + 1]);
            const auto cache = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
                                   .getChildFile ("VoiceRack").getChildFile ("inprocess-cache.xml");

            juce::Array<juce::PluginDescription> descs;

            if (auto xml = juce::parseXML (cache))
            {
                for (auto* e : xml->getChildIterator())
                {
                    juce::PluginDescription d;

                    if (e->hasTagName ("PLUGIN") && d.loadFromXml (*e))
                        descs.add (d);
                }
            }

            std::cout << "cache entries: " << descs.size() << std::endl;

            juce::AudioPluginFormatManager fm;
            fm.addDefaultFormats();

            juce::AudioPluginFormat* vst3 = nullptr;

            for (auto* f : fm.getFormats())
                if (f->getName().containsIgnoreCase ("VST3"))
                    vst3 = f;

            if (vst3 == nullptr)
            {
                std::cout << "no VST3 format" << std::endl;
                return 1;
            }

            for (const auto& d : descs)
            {
                if (! d.name.containsIgnoreCase (filter))
                    continue;

                juce::String err;
                std::unique_ptr<juce::AudioPluginInstance> inst;

                vst3->createPluginInstanceAsync (d, 48000.0, 512,
                                                [&inst, &err] (std::unique_ptr<juce::AudioPluginInstance> created,
                                                               const juce::String& error)
                                                {
                                                    inst = std::move (created);
                                                    err = error;
                                                });

                // The callback runs on the message thread.
                for (int guard = 0; guard < 200 && inst == nullptr && err.isEmpty(); ++guard)
                {
                    juce::MessageManager::getInstance()->runDispatchLoopUntil (50);

                    if (inst != nullptr || err.isNotEmpty())
                        break;
                }

                std::cout << "desc  name=\"" << d.name << "\" uid=" << d.uniqueId
                          << " deprecated=" << d.deprecatedUid
                          << " file=" << juce::File (d.fileOrIdentifier).getFileName() << std::endl;

                if (inst == nullptr)
                {
                    std::cout << "  -> FAILED " << err << std::endl;
                    continue;
                }

                std::cout << "  -> instance name=\"" << inst->getName()
                          << "\" params=" << inst->getParameters().size() << std::endl;

                for (int k = 0; k < juce::jmin (4, inst->getParameters().size()); ++k)
                    std::cout << "     param[" << k << "] " << inst->getParameters()[k]->getName (64) << std::endl;
            }

            return 0;
        }

        // --waves   tries the in-process WaveShell enumeration (the opt-in path the
        // menu offers). Run it in its own process: it may take the process down.
        if (juce::String (argv[i]) == "--waves")
        {
            juce::AudioPluginFormatManager formats;
            formats.addDefaultFormats();

            juce::KnownPluginList known;
            voicerack::PluginCatalog catalog (known, formats);

            const auto shells = voicerack::PluginCatalog::findWaveShellBundles();
            std::cout << "waveshells=" << shells.size() << std::endl;

            for (const auto& shell : shells)
                std::cout << "  bundle " << shell.getFullPathName().toRawUTF8() << std::endl;

            std::atomic<bool> done { false };
            int total = 0;
            juce::String lastError;

            catalog.scanBundlesInProcess (shells, [&done, &total, &lastError] (int found, const juce::String& error)
            {
                total = found;
                lastError = error;
                done = true;
            });

            for (int k = 0; k < 3000 && ! done; ++k)
                juce::MessageManager::getInstance()->runDispatchLoopUntil (20);

            std::cout << "types=" << total << " error=" << lastError.toRawUTF8() << std::endl;

            for (const auto& d : known.getTypes())
                std::cout << "  type " << d.manufacturerName.toRawUTF8() << " / " << d.name.toRawUTF8() << std::endl;

            return 0;
        }

        // --statecheck <bundle>   saves a real plugin's state, restores it into a
        // fresh container and prints the parameters plus the latency on both sides.
        // This is the reproduction for "child parameters are lost on reopen".
        if (juce::String (argv[i]) == "--statecheck" && i + 1 < argc)
        {
            const juce::File bundle { juce::String (argv[i + 1]) };

            juce::AudioPluginFormatManager formats;
            formats.addDefaultFormats();

            juce::AudioPluginFormat* vst3 = nullptr;

            for (auto* f : formats.getFormats())
                if (f->getName().containsIgnoreCase ("VST3"))
                    vst3 = f;

            juce::OwnedArray<juce::PluginDescription> types;

            if (vst3 != nullptr)
                vst3->findAllTypesForFile (types, bundle.getFullPathName());

            std::cout << "types=" << types.size() << std::endl;

            if (types.isEmpty())
                return 3;

            const auto dumpParams = [] (const char* tag, juce::AudioProcessor* p)
            {
                if (p == nullptr)
                {
                    std::cout << tag << " processor=null" << std::endl;
                    return;
                }

                auto& params = p->getParameters();

                for (int j = 0; j < params.size(); ++j)
                {
                    auto* param = params[j];

                    if (param == nullptr)
                        continue;

                    std::cout << tag << " param[" << j << "] "
                              << param->getName (64).toRawUTF8()
                              << " = " << param->getText (param->getValue(), 32).toRawUTF8()
                              << " (" << param->getValue() << ")" << std::endl;
                }
            };

            voicerack::VoiceRackProcessor a;
            a.setPlayConfigDetails (2, 2, 48000.0, 512);
            a.prepareToPlay (48000.0, 512);

            bool done = false;
            juce::String err;
            int rowId = -1;

            a.addPluginToFirstFreeRow (*types[0],
                [&done, &err, &rowId] (int id, const juce::String& e)
                {
                    rowId = id;
                    err = e;
                    done = true;
                });

            for (int k = 0; k < 800 && ! done; ++k)
                juce::MessageManager::getInstance()->runDispatchLoopUntil (10);

            std::cout << "A load done=" << (int) done << " row=" << rowId
                      << " err=" << err.toRawUTF8() << std::endl;

            auto* procA = a.getRowProcessor (rowId);

            if (procA != nullptr)
            {
                // Knock the look-ahead style parameter down to 0 (or parameter 0).
                auto& params = procA->getParameters();
                int target = 0;

                for (int j = 0; j < params.size(); ++j)
                {
                    if (params[j] != nullptr
                        && params[j]->getName (64).containsIgnoreCase ("look"))
                    {
                        target = j;
                        break;
                    }
                }

                if (params[target] != nullptr)
                {
                    std::cout << "A setting param[" << target << "] '"
                              << params[target]->getName (64).toRawUTF8() << "' to 0" << std::endl;

                    params[target]->setValueNotifyingHost (0.0f);
                }

                std::cout << "A childLatency=" << procA->getLatencySamples()
                          << " reported=" << a.getReportedLatency() << std::endl;
            }

            dumpParams ("A", procA);

            juce::MemoryBlock saved;
            a.getStateInformation (saved);

            std::cout << "state bytes=" << (int) saved.getSize() << std::endl;

            // Inspect what the container actually wrote for each row.
            if (const auto tree = juce::ValueTree::readFromData (saved.getData(), (size_t) saved.getSize());
                tree.isValid())
            {
                if (const auto insertTree = tree.getChildWithName ("INSERT"); insertTree.isValid())
                {
                    for (int r = 0; r < insertTree.getNumChildren(); ++r)
                    {
                        const auto rowTree = insertTree.getChild (r);
                        const auto stateText = rowTree.getProperty ("state").toString();

                        std::cout << "  save row[" << r << "] zone="
                                  << rowTree.getProperty ("zone").toString().toRawUTF8()
                                  << " ph=" << (int) rowTree.getProperty ("placeholder")
                                  << " desc=" << (int) rowTree.getProperty ("description").toString().length()
                                  << " state=" << stateText.length() << std::endl;
                    }
                }
            }


            voicerack::VoiceRackProcessor b;
            b.setPlayConfigDetails (2, 2, 48000.0, 512);
            b.prepareToPlay (48000.0, 512);
            b.setStateInformation (saved.getData(), (int) saved.getSize());

            // Wait for the async restore to land.
            for (int k = 0; k < 800; ++k)
            {
                juce::MessageManager::getInstance()->runDispatchLoopUntil (10);

                bool allLoaded = true;

                for (int r = 0; r < b.getNumRows(); ++r)
                {
                    const auto* row = b.getRow (r);

                    if (row != nullptr && ! row->placeholder && row->getProcessor() == nullptr)
                        allLoaded = false;
                }

                if (allLoaded && k > 5)
                    break;
            }

            auto* procB = b.getRowProcessor (b.getRow (0) != nullptr ? b.getRow (0)->id : -1);

            if (procB == nullptr)
            {
                for (int r = 0; r < b.getNumRows(); ++r)
                {
                    if (const auto* row = b.getRow (r); row != nullptr && ! row->placeholder)
                    {
                        procB = b.getRowProcessor (row->id);
                        break;
                    }
                }
            }

            dumpParams ("B", procB);

            std::cout << "B childLatency=" << (procB != nullptr ? procB->getLatencySamples() : -1)
                      << " reported=" << b.getReportedLatency() << std::endl;

            // Let the 200 ms host-latency poll run for a bit and watch it converge.
            for (int t = 0; t < 12; ++t)
            {
                juce::MessageManager::getInstance()->runDispatchLoopUntil (200);
                std::cout << "  poll[" << t << "] reported=" << b.getReportedLatency()
                          << " child=" << (procB != nullptr ? procB->getLatencySamples() : -1) << std::endl;
            }

            return 0;
        }

        if (juce::String (argv[i]) == "--catalog")
        {
            if (i + 1 < argc && juce::String (argv[i + 1]) == "force")
                selfTestForceCatalog = true;

            juce::AudioPluginFormatManager formats;
            formats.addDefaultFormats();

            juce::KnownPluginList known;
            voicerack::PluginCatalog catalog (known, formats);
            catalog.startScan (selfTestForceCatalog);

            while (catalog.isScanning())
                juce::Thread::sleep (200);

            std::cout << "progress: " << catalog.getProgressText().toRawUTF8() << std::endl;
            std::cout << "types: " << voicerack::PluginCatalog::countVst3Types (known) << std::endl;
            std::cout << "cache: " << catalog.getCacheFile().getFullPathName().toRawUTF8() << std::endl;

            for (const auto& f : catalog.getFailedFiles())
                std::cout << "  SKIPPED  " << f.toRawUTF8() << std::endl;

            return 0;
        }
    }

    for (int i = 1; i < argc; ++i)
    {
        if (juce::String (argv[i]) == "--decode" && i + 1 < argc)
        {
            juce::File logFile { juce::String (argv[i + 1]) };
            juce::StringArray lines;
            lines.addLines (logFile.loadFileAsString());
            int index = 0;

            for (auto line : lines)
            {
                if (! line.startsWith ("OK"))
                    continue;

                juce::String encoded = line.substring (3);
                juce::MemoryOutputStream decoded;
                bool ok = juce::Base64::convertFromBase64 (decoded, encoded);

                std::cout << "line " << ++index
                          << " encLen=" << encoded.length()
                          << " decodeOk=" << (int) ok
                          << " dataSize=" << (int) decoded.getDataSize() << std::endl;

                if (decoded.getDataSize() > 0)
                {
                    juce::String text = juce::String::fromUTF8 (static_cast<const char*> (decoded.getData()), (int) decoded.getDataSize());
                    std::cout << "  text: " << text.substring (0, 90).toRawUTF8() << std::endl;

                    auto xml = juce::parseXML (text);
                    std::cout << "  xml=" << (xml != nullptr ? "yes" : "no") << std::endl;

                    if (xml != nullptr)
                    {
                        juce::PluginDescription description;
                        std::cout << "  loadFromXml=" << (int) description.loadFromXml (*xml)
                                  << " name=" << description.name.toRawUTF8()
                                  << " format=" << description.pluginFormatName.toRawUTF8() << std::endl;
                    }
                }
            }

            return 0;
        }
    }

    // --popup-shot <out.png>   shows the real editor on screen, opens the preset
    // dropdown, captures the screen: the only way to see how the list really looks.
    for (int i = 1; i < argc; ++i)
    {
        if (juce::String (argv[i]) == "--popup-shot" && i + 1 < argc)
        {
            voicerack::VoiceRackProcessor processor;
            processor.setPlayConfigDetails (2, 2, 44100.0, 512);
            processor.prepareToPlay (44100.0, 512);

            processor.attachProcessorForTesting (processor.getIdForIndex (0),
                                                std::make_unique<GainStubProcessor> (1.0f, "SW EQ"));

            auto* editor = dynamic_cast<voicerack::VoiceRackEditor*> (processor.createEditor());

            if (editor == nullptr)
                return 1;

            editor->addToDesktop (0);
            editor->setTopLeftPosition (90, 70);
            editor->setVisible (true);

            juce::MessageManager::getInstance()->runDispatchLoopUntil (400);

            editor->showPresetDropdownForTesting();
            juce::MessageManager::getInstance()->runDispatchLoopUntil (900);
            std::cout << "panel open: " << (int) editor->isPresetPopupActiveForTesting() << std::endl;

            const auto area = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay()->userArea;
            const auto shot = captureScreenRegion (area);

            const juce::File out (juce::File::getCurrentWorkingDirectory().getChildFile (argv[i + 1]));
            out.deleteFile();

            if (auto stream = std::unique_ptr<juce::FileOutputStream> (out.createOutputStream()))
            {
                juce::PNGImageFormat png;
                png.writeImageToStream (shot, *stream);
            }

            std::cout << "popup shot: " << out.getFullPathName() << std::endl;

            juce::PopupMenu::dismissAllActiveMenus();
            juce::MessageManager::getInstance()->runDispatchLoopUntil (200);
            return 0;
        }
    }

    std::cout << "VoiceRack P0 verification" << std::endl;

    voicerack::VoiceRackProcessor processor;
    processor.setPlayConfigDetails (2, 2, 44100.0, 512);
    processor.prepareToPlay (44100.0, 512);

    // ---------------------------------------------------------------- 1. passthrough
    {
        juce::AudioBuffer<float> buffer (2, 512);
        fillSine (buffer);

        juce::AudioBuffer<float> reference (buffer);
        juce::MidiBuffer midi;

        processor.processBlock (buffer, midi);

        check (maxDifference (buffer, reference) < 1.0e-9f, juce::String::fromUTF8 ("空容器：音频 bit-exact 直通"));
        check (processor.getReportedLatency() == 0, juce::String::fromUTF8 ("空容器：上报延迟 0 样本"));
    }

    // ------------------------------------------------- 2. default reserve rows
    check (processor.getNumRows() == voicerack::VoiceRackProcessor::defaultInsertRows,
           juce::String::fromUTF8 ("默认 5 个空槽位，实际 ") + juce::String (processor.getNumRows()));

    bool allPlaceholders = true;

    for (int i = 0; i < processor.getNumRows(); ++i)
        if (const auto* row = processor.getRow (i); row == nullptr || ! row->placeholder)
            allPlaceholders = false;

    check (allPlaceholders, juce::String::fromUTF8 ("默认槽位均为空占位"));

    // ------------------------------------------------- 3. stub chain proves ordering
    const auto firstRowId = processor.getIdForIndex (0);
    const auto secondRowId = processor.getIdForIndex (1);

    processor.attachProcessorForTesting (firstRowId, std::make_unique<GainStubProcessor> (0.5f));
    processor.attachProcessorForTesting (secondRowId, std::make_unique<GainStubProcessor> (0.5f));
    processor.prepareToPlay (44100.0, 512);

    {
        juce::AudioBuffer<float> buffer (2, 512);
        fillSine (buffer, 0.8f);
        juce::MidiBuffer midi;

        const auto inputRms = buffer.getRMSLevel (0, 0, 512);
        processor.processBlock (buffer, midi);
        const auto outputRms = buffer.getRMSLevel (0, 0, 512);

        check (std::abs (outputRms - inputRms * 0.25f) < 0.001f,
               juce::String::fromUTF8 ("两槽串行增益 0.25（in ") + juce::String (inputRms, 4)
                   + juce::String::fromUTF8 (" out ") + juce::String (outputRms, 4) + ")");
    }

    // ------------------------------------------------- 4. per-slot bypass
    processor.setRowEnabled (secondRowId, false);
    processor.prepareToPlay (44100.0, 512);

    {
        juce::AudioBuffer<float> buffer (2, 512);
        fillSine (buffer, 0.8f);
        juce::MidiBuffer midi;

        const auto inputRms = buffer.getRMSLevel (0, 0, 512);
        processor.processBlock (buffer, midi);
        const auto outputRms = buffer.getRMSLevel (0, 0, 512);

        check (std::abs (outputRms - inputRms * 0.5f) < 0.001f,
               juce::String::fromUTF8 ("关闭第二槽后只剩 0.5 增益"));
    }

    processor.setRowEnabled (secondRowId, true);

    // ------------------------------------------------- 5. reorder changes the chain
    processor.moveRow (secondRowId, 0);
    check (processor.getIdForIndex (0) == secondRowId, juce::String::fromUTF8 ("拖动排序后顺序改变"));
    processor.moveRow (secondRowId, 1);

    // ------------------------------------------------- 6. default row removal keeps the slot
    const auto rowsBefore = processor.getNumRows();
    processor.removeRow (firstRowId);

    const auto* removedRow = processor.findRow (firstRowId);
    check (processor.getNumRows() == rowsBefore, juce::String::fromUTF8 ("删除默认槽插件后槽位数量不变"));
    check (removedRow != nullptr && removedRow->placeholder,
           juce::String::fromUTF8 ("删除默认槽插件后补回空占位"));

    // ------------------------------------------------- 7. extra row disappears
    for (int i = 0; i < voicerack::VoiceRackProcessor::defaultInsertRows; ++i)
    {
        const auto id = processor.getIdForIndex (i);

        if (const auto* row = processor.findRow (id); row != nullptr && row->placeholder)
            processor.attachProcessorForTesting (id, std::make_unique<GainStubProcessor> (0.5f));
    }

    check (processor.getNumRows() == voicerack::VoiceRackProcessor::defaultInsertRows,
           juce::String::fromUTF8 ("四/五个默认槽装满后仍为 5 行"));

    // ------------------------------------------------- 8. state roundtrip
    {
        juce::MemoryBlock savedState;
        processor.getStateInformation (savedState);

        const auto state = juce::ValueTree::readFromData (savedState.getData(), (size_t) savedState.getSize());
        const auto insert = state.getChildWithName ("INSERT");

        check (insert.isValid ()
                   && insert.getNumChildren () == voicerack::VoiceRackProcessor::defaultInsertRows
                                                      + voicerack::VoiceRackProcessor::defaultSendRows
                                                      + voicerack::VoiceRackProcessor::defaultBusRows,
               juce::String::fromUTF8 ("状态保存三区总行数（")
                   + juce::String (insert.getNumChildren()) + juce::String::fromUTF8 ("，应 5+2+1=8）"));

        processor.setRowEnabled (processor.getIdForIndex (2), false);
        const auto enabledBefore = processor.findRow (processor.getIdForIndex (2))->enabled;

        processor.setStateInformation (savedState.getData(), (int) savedState.getSize());

        check (processor.getNumRows() == voicerack::VoiceRackProcessor::defaultInsertRows,
               juce::String::fromUTF8 ("状态恢复后槽位数量一致"));
        check (enabledBefore == false, juce::String::fromUTF8 ("状态恢复覆盖了临时改动"));
    }

    // ------------------------------------------------- 8b. send / bus default rows
    check (processor.getNumRowsInZone (voicerack::VoiceRackProcessor::Zone::send) == 2,
           juce::String::fromUTF8 ("发送区默认 2 个空槽位"));
    check (processor.getNumRowsInZone (voicerack::VoiceRackProcessor::Zone::bus) == 1,
           juce::String::fromUTF8 ("总线区默认 1 个空槽位"));

    // ------------------------------------------------- 8c. dry + send sum
    {
        voicerack::VoiceRackProcessor mix;
        mix.setPlayConfigDetails (2, 2, 44100.0, 512);
        mix.prepareToPlay (44100.0, 512);

        const auto insertRow = mix.getIdForIndex (0);
        mix.attachProcessorForTesting (insertRow, std::make_unique<GainStubProcessor> (1.0f));

        const auto sendIds = mix.getRowIds (voicerack::VoiceRackProcessor::Zone::send);
        const auto sendRow = sendIds.getFirst();

        // Send branch: 1.0 gain into a 0.5 plugin -> wet is half the dry.
        mix.setSendGainDb (sendRow, 0.0f);
        mix.attachProcessorForTesting (sendRow, std::make_unique<GainStubProcessor> (0.5f));

        juce::MidiBuffer midi;
        juce::AudioBuffer<float> out (2, 512);
        fillSine (out, 0.5f);

        mix.processBlock (out, midi);

        juce::AudioBuffer<float> dryOnly (2, 512);
        fillSine (dryOnly, 0.5f);
        mix.setRowEnabled (sendRow, false);
        mix.processBlock (dryOnly, midi);

        const auto sum = out.getRMSLevel (0, 0, 512);
        const auto dry = dryOnly.getRMSLevel (0, 0, 512);

        check (dry > 0.0f && std::abs (sum / dry - 1.5f) < 0.02f,
               juce::String::fromUTF8 ("dry+wet 相加：0.5 插件发送 0 dB 得 1.5 倍"));

        // -inf send means the branch contributes nothing.
        mix.setRowEnabled (sendRow, true);
        mix.setSendGainDb (sendRow, -100.0f);

        juce::AudioBuffer<float> muted (2, 512);
        fillSine (muted, 0.5f);
        mix.processBlock (muted, midi);
        const auto mutedRms = muted.getRMSLevel (0, 0, 512);

        check (dry > 0.0f && std::abs (mutedRms / dry - 1.0f) < 0.02f,
               juce::String::fromUTF8 ("发送量 −∞ 时该支路不出声"));
    }

    // ------------------------------------------------- 8d. legacy state fills zones
    {
        // A document saved before send/bus existed has only INSERT rows. Restoring it
        // must bring the two missing zones back with their default empty slots.
        voicerack::VoiceRackProcessor legacy;
        legacy.setPlayConfigDetails (2, 2, 44100.0, 512);
        legacy.prepareToPlay (44100.0, 512);

        juce::ValueTree state ("VoiceRack");
        state.setProperty ("stateVersion", 1, nullptr);

        juce::ValueTree insert ("INSERT");

        for (int i = 0; i < voicerack::VoiceRackProcessor::defaultInsertRows; ++i)
        {
            juce::ValueTree row ("ROW");
            row.setProperty ("id", i + 1, nullptr);
            row.setProperty ("placeholder", 1, nullptr);
            insert.appendChild (row, nullptr);
        }

        state.appendChild (insert, nullptr);

        juce::MemoryBlock data;
        juce::MemoryOutputStream out (data, false);
        state.writeToStream (out);

        legacy.setStateInformation (data.getData(), (int) data.getSize());

        check (legacy.getNumRowsInZone (voicerack::VoiceRackProcessor::Zone::insert) == 5
                   && legacy.getNumRowsInZone (voicerack::VoiceRackProcessor::Zone::send) == 2
                   && legacy.getNumRowsInZone (voicerack::VoiceRackProcessor::Zone::bus) == 1,
               juce::String::fromUTF8 ("旧工程恢复后补回发送 2 / 总线 1 默认槽位"));
    }

    // ------------------------------------------------- 8e. presets
    {
        // Saves the current chain, lists it, reads it back, then removes it again.
        // The preset folder is shared with the installed plugin, so the test uses a
        // name nothing else would use and cleans up after itself.
        const auto testName = juce::String ("__voicerack_test_preset__");

        voicerack::PresetManager::deletePreset (testName);

        juce::String error;
        const auto saved = voicerack::PresetManager::savePreset (processor, testName, error);
        check (saved, juce::String::fromUTF8 ("预设保存成功：") + (saved ? testName : error));

        check (voicerack::PresetManager::listPresetNames().contains (testName),
               juce::String::fromUTF8 ("保存后出现在预设列表里"));
        check (voicerack::PresetManager::fileForName (testName).existsAsFile(),
               juce::String::fromUTF8 ("预设文件已写入磁盘"));

        juce::String readError;
        const auto tree = voicerack::PresetManager::readPreset (testName, readError);
        check (tree.isValid(), juce::String::fromUTF8 ("预设可读回：") + (tree.isValid() ? juce::String() : readError));

        const auto namesBeforeDelete = voicerack::PresetManager::listPresetNames().size();
        check (voicerack::PresetManager::deletePreset (testName), juce::String::fromUTF8 ("预设删除成功"));
        check (voicerack::PresetManager::listPresetNames().size() == namesBeforeDelete - 1,
               juce::String::fromUTF8 ("删除后从列表消失"));

        // .vrp is the preset file format; an imported copy lands under its own name.
        {
            const auto srcName = juce::String ("__voicerack_import_src__");
            juce::String saveError;
            check (voicerack::PresetManager::savePreset (processor, srcName, saveError),
                   juce::String::fromUTF8 ("为导入测试保存一个预设"));

            const auto srcFile = voicerack::PresetManager::fileForName (srcName);
            check (srcFile.hasFileExtension (voicerack::PresetManager::extension),
                   juce::String::fromUTF8 ("预设文件扩展名为 .vrp：") + srcFile.getFileName());

            const auto external = juce::File::getSpecialLocation (juce::File::tempDirectory)
                                      .getChildFile (juce::String ("__voicerack_imported")
                                                     + voicerack::PresetManager::extension);
            external.deleteFile();
            srcFile.copyFileTo (external);

            juce::String importError;
            const auto imported = voicerack::PresetManager::importPresetFromFile (external, importError);
            check (imported.isNotEmpty(),
                   juce::String::fromUTF8 ("导入外部预设：") + imported
                       + (importError.isEmpty() ? juce::String() : juce::String::fromUTF8 (" / ") + importError));
            check (voicerack::PresetManager::listPresetNames().contains (imported),
                   juce::String::fromUTF8 ("导入后出现在预设列表"));

            voicerack::PresetManager::deletePreset (imported);
            voicerack::PresetManager::deletePreset (srcName);
            external.deleteFile();
        }

        check (! voicerack::PresetManager::fileForName (testName).existsAsFile(),
               juce::String::fromUTF8 ("删除后文件已移除"));
    }

    // ------------------------------------- 8g. delete acts on the selection
    {
        // No second list: "删除当前预设" removes whatever the selector shows, then the
        // selector drops back to "nothing selected" while the chain itself stays put.
        const auto testName = juce::String ("__voicerack_delete_current__");
        voicerack::PresetManager::deletePreset (testName);

        voicerack::VoiceRackProcessor uiProcessor;
        uiProcessor.setPlayConfigDetails (2, 2, 44100.0, 512);
        uiProcessor.prepareToPlay (44100.0, 512);

        juce::String saveError;
        check (voicerack::PresetManager::savePreset (uiProcessor, testName, saveError),
               juce::String::fromUTF8 ("为删除测试保存预设：") + saveError);

        std::unique_ptr<juce::AudioProcessorEditor> uiEditor (uiProcessor.createEditor());

        if (auto* rack = dynamic_cast<voicerack::VoiceRackEditor*> (uiEditor.get()))
        {
            rack->setPresetDisplayName (testName);
            const auto rowsBefore = uiProcessor.getNumRows();

            rack->deleteCurrentPresetForTesting();

            check (rack->getPresetDisplayName().isEmpty(),
                   juce::String::fromUTF8 ("删除后选单回到未选中"));
            check (! voicerack::PresetManager::fileForName (testName).existsAsFile(),
                   juce::String::fromUTF8 ("删除当前预设：文件已移除"));
            check (uiProcessor.getNumRows() == rowsBefore,
                   juce::String::fromUTF8 ("删除预设不动链本身"));
        }
        else
        {
            check (false, juce::String::fromUTF8 ("编辑器可创建"));
        }

        voicerack::PresetManager::deletePreset (testName);
    }

    // ------------------------------------- 8f. a child changing its own latency
    {
        // Regression: SW Gate reports 3 ms of look-ahead by default; setting the
        // look-ahead to 0 in its own UI has to drop the container's reported latency
        // too. Before the poll existed the value was computed once and stayed stale.
        voicerack::VoiceRackProcessor latencyProcessor;
        latencyProcessor.setPlayConfigDetails (2, 2, 48000.0, 512);

        auto stub = std::make_unique<LatencyStubProcessor>();
        auto* stubPtr = stub.get();
        stubPtr->setReportedLatency (144);

        const auto rowId = latencyProcessor.getIdForIndex (0);
        latencyProcessor.attachProcessorForTesting (rowId, std::move (stub));
        latencyProcessor.prepareToPlay (48000.0, 512);

        check (latencyProcessor.getReportedLatency() == 144,
               juce::String::fromUTF8 ("子插件 3ms 延迟上报为 144 样本"));

        stubPtr->setReportedLatency (0);
        latencyProcessor.pollLatencyForTesting();

        check (latencyProcessor.getReportedLatency() == 0,
               juce::String::fromUTF8 ("lookahead 归零后容器延迟同步归零"));

        stubPtr->setReportedLatency (96);
        latencyProcessor.pollLatencyForTesting();

        check (latencyProcessor.getReportedLatency() == 96,
               juce::String::fromUTF8 ("再次改延迟仍然同步（96 样本）"));
    }

    // ------------------------------------------------- 8f. child parameter roundtrip
    // Regression for "look-ahead went back to 3 ms after reopening the host":
    // the container saved plugin state as MemoryBlock::toBase64Encoding()
    // ("<byteCount>.<base64>"), which is not valid base64, so the restore used to
    // decode three bytes and the plugin silently fell back to its defaults.
    {
        const juce::File swGate ("C:/Program Files/Common Files/VST3/SW Suite/SW Gate.vst3");

        if (! swGate.exists())
        {
            std::cout << "  SKIP  SW Gate 未安装，跳过子插件参数往返检查" << std::endl;
        }
        else
        {
            juce::AudioPluginFormat* vst3Format = nullptr;

            for (auto* format : processor.getFormatManager().getFormats())
                if (format->getName().containsIgnoreCase ("VST3"))
                    vst3Format = format;

            juce::OwnedArray<juce::PluginDescription> types;

            if (vst3Format != nullptr)
                vst3Format->findAllTypesForFile (types, swGate.getFullPathName());

            check (! types.isEmpty(), juce::String::fromUTF8 ("SW Gate 扫描出类型"));

            if (! types.isEmpty())
            {
                voicerack::VoiceRackProcessor first;
                first.setPlayConfigDetails (2, 2, 48000.0, 512);
                first.prepareToPlay (48000.0, 512);

                bool done = false;
                juce::String err;
                int rowId = -1;

                first.addPluginToFirstFreeRow (*types[0],
                    [&done, &err, &rowId] (int id, const juce::String& e)
                    {
                        rowId = id;
                        err = e;
                        done = true;
                    });

                for (int k = 0; k < 800 && ! done; ++k)
                    juce::MessageManager::getInstance()->runDispatchLoopUntil (10);

                check (first.getRowProcessor (rowId) != nullptr, juce::String::fromUTF8 ("SW Gate 已载入槽位"));

                auto* child = first.getRowProcessor (rowId);

                if (child != nullptr)
                {
                    auto& params = child->getParameters();
                    int lookahead = -1;

                    for (int i = 0; i < params.size(); ++i)
                        if (params[i] != nullptr && params[i]->getName (64).containsIgnoreCase ("look"))
                            lookahead = i;

                    check (lookahead >= 0, juce::String::fromUTF8 ("找到 Lookahead 参数"));

                    if (lookahead >= 0)
                    {
                        params[lookahead]->setValueNotifyingHost (0.0f);
                        const auto latencyBefore = child->getLatencySamples();

                        juce::MemoryBlock saved;
                        first.getStateInformation (saved);

                        const auto restoreInto = [] (const juce::MemoryBlock& block)
                        {
                            auto second = std::make_unique<voicerack::VoiceRackProcessor>();
                            second->setPlayConfigDetails (2, 2, 48000.0, 512);
                            second->prepareToPlay (48000.0, 512);
                            second->setStateInformation (block.getData(), (int) block.getSize());

                            for (int k = 0; k < 800; ++k)
                            {
                                juce::MessageManager::getInstance()->runDispatchLoopUntil (10);

                                for (int r = 0; r < second->getNumRows(); ++r)
                                {
                                    const auto* row = second->getRow (r);

                                    if (row != nullptr && ! row->placeholder && row->getProcessor() != nullptr)
                                        return std::pair<std::unique_ptr<voicerack::VoiceRackProcessor>, int> (
                                            std::move (second), row->id);
                                }
                            }

                            return std::pair<std::unique_ptr<voicerack::VoiceRackProcessor>, int> (
                                std::move (second), -1);
                        };

                        auto [savedRestore, savedRow] = restoreInto (saved);
                        auto* restored = savedRestore->getRowProcessor (savedRow);
                        check (restored != nullptr, juce::String::fromUTF8 ("状态恢复后子插件已载入"));

                        if (restored != nullptr && lookahead < restored->getParameters().size())
                        {
                            auto* param = restored->getParameters()[lookahead];
                            check (param != nullptr && param->getValue() < 0.01f,
                                   juce::String::fromUTF8 ("重启后 Lookahead 仍为 0（延迟 ")
                                       + juce::String (latencyBefore) + juce::String::fromUTF8 (" → ")
                                       + juce::String (restored->getLatencySamples()) + juce::String::fromUTF8 ("）"));
                        }

                        // Old projects stored "<byteCount>." before the payload; the
                        // reader must still make sense of those.
                        juce::MemoryBlock rawState;
                        first.getRowProcessor (rowId)->getStateInformation (rawState);

                        auto tree = juce::ValueTree::readFromData (saved.getData(), (size_t) saved.getSize());
                        auto insertTree = tree.getChildWithName ("INSERT");

                        if (insertTree.isValid())
                            for (int i = 0; i < insertTree.getNumChildren(); ++i)
                            {
                                auto rowTree = insertTree.getChild (i);

                                if ((bool) rowTree.getProperty ("placeholder"))
                                    continue;

                                rowTree.setProperty ("state",
                                    juce::String ((int) rawState.getSize()) + "."
                                        + juce::Base64::toBase64 (rawState.getData(), rawState.getSize()),
                                    nullptr);
                                break;
                            }

                        juce::MemoryBlock legacy;
                        {
                            juce::MemoryOutputStream out (legacy, false);
                            tree.writeToStream (out);
                        }

                        auto [legacyRestore, legacyRow] = restoreInto (legacy);
                        auto* legacyChild = legacyRestore->getRowProcessor (legacyRow);

                        check (legacyChild != nullptr && lookahead < legacyChild->getParameters().size()
                                   && legacyChild->getParameters()[lookahead] != nullptr
                                   && legacyChild->getParameters()[lookahead]->getValue() < 0.01f,
                               juce::String::fromUTF8 ("旧工程（字节数前缀格式）也能还原参数"));
                    }
                }
            }
        }
    }

    // ------------------------------- 8h. audio runs while rows are edited
    {
        // Regression for "deleting a plugin mid-scan crashed the plugin and the
        // host": row edits (remove / move / enable / attach) mutated the `rows`
        // array outside renderLock, while the audio thread walked the same array
        // in processBlock. A crash needs audio and an edit at the same instant, so
        // this test keeps one thread rendering while the other hammers every edit.
        voicerack::VoiceRackProcessor stress;
        stress.setPlayConfigDetails (2, 2, 48000.0, 256);
        stress.prepareToPlay (48000.0, 256);

        const auto insertIds = stress.getRowIds (voicerack::VoiceRackProcessor::Zone::insert);

        stress.attachProcessorForTesting (insertIds[0], std::make_unique<GainStubProcessor> (0.5f, "stress A"));
        stress.attachProcessorForTesting (insertIds[1], std::make_unique<GainStubProcessor> (0.5f, "stress B"));

        std::atomic<bool> keepRunning { true };
        std::atomic<int> blocks { 0 };

        std::thread audioThread ([&stress, &keepRunning, &blocks]
        {
            juce::MidiBuffer midi;
            juce::AudioBuffer<float> buffer (2, 256);

            while (keepRunning.load())
            {
                fillSine (buffer, 0.25f);
                stress.processBlock (buffer, midi);
                blocks.fetch_add (1);
            }
        });

        const juce::ScopedJuceInitialiser_GUI notNeededHere;
        juce::ignoreUnused (notNeededHere);

        for (int round = 0; round < 40; ++round)
        {
            const auto ids = stress.getRowIds (voicerack::VoiceRackProcessor::Zone::insert);

            if (ids.size() >= 2)
                stress.moveRow (ids[0], 1);

            stress.setRowEnabled (ids[0], false);
            stress.setRowEnabled (ids[0], true);

            // Remove the plugin from a slot (detach + placeholder) and put it back,
            // which is the exact sequence that used to race with processBlock.
            stress.removeRow (ids[1]);
            stress.attachProcessorForTesting (ids[1], std::make_unique<GainStubProcessor> (0.5f, "stress B"));

            juce::Thread::sleep (1);
        }

        keepRunning.store (false);
        audioThread.join();

        check (blocks.load() > 0, juce::String::fromUTF8 ("并发编辑时音频线程持续渲染：")
                                     + juce::String (blocks.load()) + juce::String::fromUTF8 (" 个块"));

        const auto finalIds = stress.getRowIds (voicerack::VoiceRackProcessor::Zone::insert);
        const auto* restored = stress.findRow (finalIds[1]);
        const auto enabledNow = restored != nullptr && ! restored->placeholder && restored->enabled;

        check (enabledNow, juce::String::fromUTF8 ("并发编辑后槽位仍处于可用状态"));
        check (stress.getNumRowsInZone (voicerack::VoiceRackProcessor::Zone::insert)
                   == voicerack::VoiceRackProcessor::defaultInsertRows,
               juce::String::fromUTF8 ("并发编辑过程中插入区行数保持不变"));
    }

    // ------------------------------------------------- 9. real VST3 instance
    const juce::File childPlugin ("D:/Development/VoiceCleaner/dist/Voice Cleaner.vst3");
    check (childPlugin.exists(), juce::String::fromUTF8 ("测试子插件存在：") + childPlugin.getFullPathName());

    juce::AudioPluginFormat* vst3Format = nullptr;

    for (auto* format : processor.getFormatManager().getFormats())
        if (format->getName().containsIgnoreCase ("VST3"))
            vst3Format = format;

    check (vst3Format != nullptr, juce::String::fromUTF8 ("VST3 宿主端格式已注册"));

    juce::OwnedArray<juce::PluginDescription> descriptions;

    if (vst3Format != nullptr)
        vst3Format->findAllTypesForFile (descriptions, childPlugin.getFullPathName());

    check (! descriptions.isEmpty(), juce::String::fromUTF8 ("从子插件包扫描出类型（")
                                           + juce::String (descriptions.size()) + juce::String::fromUTF8 (" 个）"));

    if (! descriptions.isEmpty())
    {
        bool done = false;
        juce::String loadError;
        int loadedRow = -1;

        processor.addPluginToFirstFreeRow (*descriptions[0],
            [&done, &loadError, &loadedRow] (int rowId, const juce::String& error)
            {
                loadError = error;
                loadedRow = rowId;
                done = true;
            });

        for (int i = 0; i < 600 && ! done; ++i)
            juce::MessageManager::getInstance()->runDispatchLoopUntil (10);

        check (done && loadedRow > 0, juce::String::fromUTF8 ("异步加载回调返回"));
        check (loadError.isEmpty(), juce::String::fromUTF8 ("加载无错误")
                                        + (loadError.isEmpty() ? juce::String()
                                                               : juce::String::fromUTF8 ("：") + loadError));

        const auto* row = processor.findRow (loadedRow);
        check (row != nullptr && ! row->placeholder, juce::String::fromUTF8 ("真实插件已进入槽位"));
        check (row != nullptr && row->name.isNotEmpty(),
               juce::String::fromUTF8 ("槽名可读：") + (row != nullptr ? row->name : juce::String()));

        processor.prepareToPlay (44100.0, 512);

        juce::AudioBuffer<float> through (2, 512);
        fillSine (through);
        juce::MidiBuffer midi;
        processor.processBlock (through, midi);

        check (through.getRMSLevel (0, 0, 512) > 1.0e-4f,
               juce::String::fromUTF8 ("子插件处理后有信号（RMS ")
                   + juce::String (through.getRMSLevel (0, 0, 512), 5) + juce::String::fromUTF8 ("）"));

        // ------------------------------------------- 10. save/restore with a real plugin
        {
            juce::MemoryBlock stateWithPlugin;
            processor.getStateInformation (stateWithPlugin);
            const auto savedName = row != nullptr ? row->name : juce::String();

            processor.setStateInformation (stateWithPlugin.getData(), (int) stateWithPlugin.getSize());

            bool restored = false;

            for (int attempt = 0; attempt < 600 && ! restored; ++attempt)
            {
                juce::MessageManager::getInstance()->runDispatchLoopUntil (10);

                for (int i = 0; i < processor.getNumRows(); ++i)
                    if (const auto* r = processor.getRow (i); r != nullptr && ! r->placeholder && r->name == savedName)
                        restored = true;
            }

            check (restored, juce::String::fromUTF8 ("工程重开后插件与名称还原：") + savedName);
        }

        processor.removeRow (loadedRow);

        const auto* cleared = processor.findRow (loadedRow);
        check (cleared != nullptr && cleared->placeholder, juce::String::fromUTF8 ("移除后该槽回到空占位"));
    }

    // --- Custom VST3 scan paths (0.19) -----------------------------------------
    {
        const auto pathsFile = voicerack::PluginCatalog::getCustomPathsFile();
        const juce::String backup = pathsFile.existsAsFile() ? pathsFile.loadFileAsString() : juce::String();
        const bool hadBackup = pathsFile.existsAsFile();

        const auto tempDir = juce::File::getSpecialLocation (juce::File::tempDirectory)
                                 .getChildFile ("voicerack_scanpath_test");
        tempDir.createDirectory();
        const auto otherDir = juce::File::getSpecialLocation (juce::File::tempDirectory)
                                  .getChildFile ("voicerack_scanpath_test2");
        otherDir.createDirectory();

        // Invalid (missing) folders must be dropped on write.
        juce::StringArray input;
        input.add (tempDir.getFullPathName());
        input.add (juce::File::getSpecialLocation (juce::File::tempDirectory)
                       .getChildFile ("__definitely_missing__").getFullPathName());
        input.add (tempDir.getFullPathName());  // duplicate
        voicerack::PluginCatalog::setCustomPaths (input);

        const auto readBack = voicerack::PluginCatalog::getCustomPaths();
        check (readBack.size() == 1, juce::String::fromUTF8 ("自定义扫描目录：无效/重复项被过滤"));
        check (readBack.size() == 1 && readBack[0] == tempDir.getFullPathName(),
               juce::String::fromUTF8 ("自定义扫描目录：有效路径可持久读回"));

        // standardVst3Paths includes the custom folder.
        bool inPaths = false;
        const auto paths = voicerack::PluginCatalog::standardVst3Paths();
        for (int i = 0; i < paths.getNumPaths(); ++i)
            if (paths[i] == juce::File (tempDir.getFullPathName()))
                inPaths = true;
        check (inPaths, juce::String::fromUTF8 ("自定义扫描目录：已纳入扫描路径"));

        // Restore the user's real file.
        if (hadBackup)
            pathsFile.replaceWithText (backup);
        else
            pathsFile.deleteFile();
        tempDir.deleteRecursively();
        otherDir.deleteRecursively();
    }

    // --- Structured scan progress (0.20) ---------------------------------------
    {
        juce::KnownPluginList localKnown;
        juce::AudioPluginFormatManager localFormats;
        voicerack::PluginCatalog catalog (localKnown, localFormats);
        const auto p = catalog.getScanProgress();
        check (p.done == 0 && p.total == 0 && p.currentFile.isEmpty(),
               juce::String::fromUTF8 ("扫描进度结构：初始状态为空"));
    }

    // --- Custom-only scan mode (0.20) ------------------------------------------
    {
        const auto onlyFile = voicerack::PluginCatalog::getCustomOnlyFile();
        const auto pathsFile = voicerack::PluginCatalog::getCustomPathsFile();
        const juce::String backupPaths = pathsFile.existsAsFile() ? pathsFile.loadFileAsString() : juce::String();
        const bool hadPaths = pathsFile.existsAsFile();
        const bool hadOnly = onlyFile.existsAsFile();

        const auto tempDir = juce::File::getSpecialLocation (juce::File::tempDirectory)
                                 .getChildFile ("voicerack_customonly_test");
        tempDir.createDirectory();

        juce::StringArray onlyOne;
        onlyOne.add (tempDir.getFullPathName());
        voicerack::PluginCatalog::setCustomPaths (onlyOne);

        // Persist on/off.
        voicerack::PluginCatalog::setCustomOnly (true);
        check (voicerack::PluginCatalog::isCustomOnly(),
               juce::String::fromUTF8 ("仅自定义模式：开关可持久打开"));
        voicerack::PluginCatalog::setCustomOnly (false);
        check (! voicerack::PluginCatalog::isCustomOnly(),
               juce::String::fromUTF8 ("仅自定义模式：开关可持久关闭"));

        // In normal mode the custom folder is present alongside system folders.
        bool customInNormal = false;
        const auto normal = voicerack::PluginCatalog::standardVst3Paths();
        for (int i = 0; i < normal.getNumPaths(); ++i)
            if (normal[i] == tempDir)
                customInNormal = true;
        check (customInNormal, juce::String::fromUTF8 ("仅自定义模式：关闭时自定义目录仍在路径中"));

        // In custom-only mode EVERY returned path must be the chosen folder.
        voicerack::PluginCatalog::setCustomOnly (true);
        const auto only = voicerack::PluginCatalog::standardVst3Paths();
        bool allCustom = only.getNumPaths() > 0;
        for (int i = 0; i < only.getNumPaths(); ++i)
            if (only[i] != tempDir)
                allCustom = false;
        check (allCustom, juce::String::fromUTF8 ("仅自定义模式：开启后只返回自定义目录，系统目录被排除"));

        // Restore the user's real files.
        voicerack::PluginCatalog::setCustomOnly (hadOnly);
        if (hadPaths)
            pathsFile.replaceWithText (backupPaths);
        else
            pathsFile.deleteFile();
        tempDir.deleteRecursively();
    }

    std::cout << (failures == 0 ? "ALL CHECKS PASSED" : (juce::String (failures) + " CHECK(S) FAILED"))
              << std::endl;

    return failures == 0 ? 0 : 1;
}