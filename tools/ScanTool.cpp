#include <juce_audio_processors/juce_audio_processors.h>

#include <atomic>

#include "PluginCatalog.h"

// Out-of-process VST3 scanner.
//
// Why a separate process: a single misbehaving module (we already have one that
// segfaults on load) would otherwise take down whichever host is running the
// scan — Wave Link included.  Here a crash costs only this child process, and
// the parent restarts it with the offending file excluded.
//
// Log protocol (tab separated, one record per line, flushed immediately):
//   TOTAL   <count>              how many bundles this pass will try
//   START   <path>               written immediately before the module is opened
//   OK      <base64>             base64 of one PluginDescription XML
//   TIMEOUT <path>               watchdog killed the pass on this file
//   DONE                         every file was tried
//
// The parent treats a log without DONE as "the last START crashed or hung".

namespace
{
    constexpr int perPluginTimeoutMs = 15000;

    std::unique_ptr<juce::FileOutputStream> logStream;
    juce::CriticalSection logLock;
    std::atomic<bool> scanning { false };
    std::atomic<juce::int64> startedAtMs { 0 };
    juce::String currentPath;

    void writeLine (const juce::String& line)
    {
        const juce::ScopedLock sl (logLock);

        if (logStream != nullptr)
        {
            logStream->write (line.toRawUTF8(), line.getNumBytesAsUTF8());
            logStream->writeByte ('\n');
            logStream->flush();
        }
    }

    void collectBundles (const juce::File& dir, std::vector<juce::File>& out)
    {
        for (const auto& entry : juce::RangedDirectoryIterator (dir, false, "*",
                                                                juce::File::findFilesAndDirectories))
        {
            const auto file = entry.getFile();

            if (file.isDirectory())
            {
                // A .vst3 directory is a bundle: descend no further, or we would
                // pick up the inner dll that shares the extension.
                if (file.getFileName().endsWithIgnoreCase (".vst3"))
                    out.push_back (file);
                else
                    collectBundles (file, out);
            }
            else if (file.getFileName().endsWithIgnoreCase (".vst3"))
            {
                out.push_back (file);
            }
        }
    }

    juce::StringArray readExclusions (const juce::File& file)
    {
        juce::StringArray lines;

        if (file.existsAsFile())
            lines.addLines (file.loadFileAsString());

        lines.removeEmptyStrings();
        return lines;
    }

    /** Watchdog: a plugin that hangs inside its initialisation cannot time out by
        itself, so this thread hard-exits the process and lets the parent move on. */
    class Watchdog : public juce::Thread
    {
    public:
        Watchdog() : juce::Thread ("VoiceRack scan watchdog") {}

        void run() override
        {
            while (! threadShouldExit())
            {
                if (scanning.load())
                {
                    const auto elapsed = juce::Time::currentTimeMillis() - startedAtMs.load();

                    if (elapsed > perPluginTimeoutMs)
                    {
                        const juce::ScopedLock sl (logLock);
                        writeLine ("TIMEOUT\t" + currentPath);
                        std::_Exit (9);
                    }
                }

                wait (400);
            }
        }
    };
}

int main (int argc, char* argv[])
{
    juce::ScopedJuceInitialiser_GUI juceInit;

    juce::File logFile { juce::File::getCurrentWorkingDirectory().getChildFile ("scan-log.txt") };
    juce::File excludeFile;
    juce::StringArray searchPaths;
    juce::String singleFile;
    bool gotPaths = false;

    for (int i = 1; i < argc; ++i)
    {
        const juce::String arg (argv[i]);

        if (arg == "--log" && i + 1 < argc)
            logFile = juce::File (juce::String (argv[++i]));
        else if (arg == "--exclude-file" && i + 1 < argc)
            excludeFile = juce::File (juce::String (argv[++i]));
        else if (arg == "--file" && i + 1 < argc)
            singleFile = juce::String (argv[++i]);
        else if (arg == "--paths" && i + 1 < argc)
        {
            searchPaths.addTokens (juce::String (argv[++i]), ";", "");
            gotPaths = true;
        }
    }

    if (! gotPaths)
    {
        const auto defaults = voicerack::PluginCatalog::standardVst3Paths();

        for (int i = 0; i < defaults.getNumPaths(); ++i)
            searchPaths.add (defaults[i].getFullPathName());
    }

    logFile.deleteFile();
    logStream = std::make_unique<juce::FileOutputStream> (logFile);

    if (logStream == nullptr || ! logStream->openedOk())
        return 2;

    const auto exclusions = readExclusions (excludeFile);

    std::vector<juce::File> bundles;

    if (singleFile.isNotEmpty())
    {
        // One module per process: the parent isolates every plugin so a bad one
        // cannot poison the ones scanned after it.
        bundles.push_back (juce::File (singleFile));
    }
    else
    {
        for (const auto& path : searchPaths)
        {
            const juce::File dir (path);

            if (dir.isDirectory())
                collectBundles (dir, bundles);
        }

        std::sort (bundles.begin(), bundles.end(), [] (const juce::File& a, const juce::File& b)
        {
            return a.getFullPathName().compareIgnoreCase (b.getFullPathName()) < 0;
        });
    }

    writeLine ("TOTAL\t" + juce::String ((int) bundles.size()));

    juce::AudioPluginFormatManager formats;
    formats.addDefaultFormats();

    juce::AudioPluginFormat* vst3 = nullptr;

    for (auto* format : formats.getFormats())
        if (format->getName().containsIgnoreCase ("VST3"))
            vst3 = format;

    if (vst3 == nullptr)
    {
        writeLine ("ERROR\tno VST3 format");
        return 3;
    }

    Watchdog watchdog;
    watchdog.startThread();

    for (const auto& bundle : bundles)
    {
        const auto path = bundle.getFullPathName();

        if (exclusions.contains (path))
            continue;

        currentPath = path;
        startedAtMs = juce::Time::currentTimeMillis();
        scanning = true;

        writeLine ("START\t" + path);

        juce::OwnedArray<juce::PluginDescription> found;
        vst3->findAllTypesForFile (found, path);

        for (const auto* description : found)
        {
            if (auto xml = description->createXml())
            {
                const auto text = xml->toString (juce::XmlElement::TextFormat().singleLine());

                // Base64 over the raw UTF-8 bytes. A MemoryOutputStream round trip
                // here produced a block whose bytes did not match what was written,
                // and the parent decoded garbage, so that route is not used.
                writeLine ("OK\t" + juce::Base64::toBase64 (text.toRawUTF8(), (size_t) text.getNumBytesAsUTF8()));
            }
        }

        scanning = false;
    }

    scanning = false;
    writeLine ("DONE");

    watchdog.stopThread (1000);
    return 0;
}