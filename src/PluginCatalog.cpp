#include "PluginCatalog.h"

#include <atomic>

#if JUCE_WINDOWS
 #include <windows.h>
#endif

namespace voicerack
{
    namespace
    {
        constexpr int perPluginTimeoutMs = 20000;

        bool isVst3Description (const juce::PluginDescription& d)
        {
            return d.pluginFormatName.containsIgnoreCase ("VST3");
        }

        juce::File moduleFile();

        bool looksLikeOwnBundle (const juce::PluginDescription& d)
        {
            const auto own = moduleFile();
            const juce::File described (d.fileOrIdentifier);

            if (own == juce::File() || described == juce::File())
                return false;

            // The scanned file is the .vst3 bundle; this code lives inside it.
            if (described == own || own.isAChildOf (described))
                return true;

            // Fallback by identity. When the scan is driven by a console app the
            // "current module" is that exe, not the bundle, so the path test alone
            // would miss it — the bundle's own name plus manufacturer are stable.
            return described.getFileName().equalsIgnoreCase ("Voice Rack.vst3")
                   && d.manufacturerName.equalsIgnoreCase ("Lingge");
        }

        juce::File appDataFolder()
        {
            return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
                       .getChildFile ("VoiceRack");
        }

        /** Path of the module this code lives in (the plugin dll), not the host exe. */
        juce::File moduleFile()
        {
           #if JUCE_WINDOWS
            HMODULE handle = nullptr;

            if (GetModuleHandleExW (GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS
                                        | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                                    reinterpret_cast<LPCWSTR> (&moduleFile), &handle))
            {
                wchar_t buffer[MAX_PATH * 2] = {};

                if (GetModuleFileNameW (handle, buffer, (DWORD) juce::numElementsInArray (buffer)) > 0)
                    return juce::File (juce::String (buffer));
            }
           #endif

            return juce::File::getSpecialLocation (juce::File::currentApplicationFile);
        }

        void collectBundles (const juce::File& dir, std::vector<juce::File>& out)
        {
            for (const auto& entry : juce::RangedDirectoryIterator (dir, false, "*",
                                                                    juce::File::findFilesAndDirectories))
            {
                const auto file = entry.getFile();

                if (file.isDirectory())
                {
                    // A .vst3 directory is a bundle: don't descend, or we would pick
                    // up the inner dll that shares the extension.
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
    }

    PluginCatalog::PluginCatalog (juce::KnownPluginList& listToFill,
                                 juce::AudioPluginFormatManager& formatsToUse)
        : juce::Thread ("VoiceRack plugin scan"),
          known (listToFill),
          formats (formatsToUse)
    {
    }

    PluginCatalog::~PluginCatalog()
    {
        signalThreadShouldExit();
        stopThread (8000);
    }

    //==============================================================================
    bool PluginCatalog::isOwnModule (const juce::PluginDescription& d)
    {
        return looksLikeOwnBundle (d);
    }

    juce::File PluginCatalog::getCustomPathsFile()
    {
        return appDataFolder().getChildFile ("custom-paths.txt");
    }

    juce::File PluginCatalog::getCustomOnlyFile()
    {
        return appDataFolder().getChildFile ("custom-only.txt");
    }

    bool PluginCatalog::isCustomOnly()
    {
        return getCustomOnlyFile().existsAsFile();
    }

    void PluginCatalog::setCustomOnly (bool enabled)
    {
        const auto file = getCustomOnlyFile();

        if (enabled)
        {
            file.getParentDirectory().createDirectory();
            file.replaceWithText ("1");
        }
        else
        {
            file.deleteFile();
        }
    }

    juce::StringArray PluginCatalog::getCustomPaths()
    {
        juce::StringArray result;
        const auto file = getCustomPathsFile();

        if (! file.existsAsFile())
            return result;

        const auto lines = juce::StringArray::fromLines (file.loadFileAsString());

        for (const auto& line : lines)
        {
            const auto trimmed = line.trim();

            if (trimmed.isNotEmpty() && juce::File (trimmed).isDirectory())
                result.addIfNotAlreadyThere (trimmed);
        }

        return result;
    }

    void PluginCatalog::setCustomPaths (const juce::StringArray& paths)
    {
        const auto file = getCustomPathsFile();
        file.getParentDirectory().createDirectory();

        juce::StringArray kept;

        for (const auto& p : paths)
        {
            const auto trimmed = p.trim();

            if (trimmed.isNotEmpty() && juce::File (trimmed).isDirectory())
                kept.addIfNotAlreadyThere (trimmed);
        }

        file.replaceWithText (kept.joinIntoString ("\n"));
    }

    juce::FileSearchPath PluginCatalog::standardVst3Paths()
    {
        juce::FileSearchPath paths;

        auto addIfPresent = [&paths] (const juce::File& f)
        {
            if (f.isDirectory())
                paths.addIfNotAlreadyThere (f);
        };

        // In "custom only" mode the four system folders are deliberately skipped:
        // the scan must see exactly the folders the user picked, nothing else.
        // This also hides Waves enumeration, which relies on a WaveShell bundle
        // living in one of the system folders.
        if (! isCustomOnly())
        {
            addIfPresent (juce::File::getSpecialLocation (juce::File::windowsLocalAppData)
                              .getChildFile ("Programs/Common/VST3"));
            addIfPresent (juce::File ("C:/Program Files/Common Files/VST3"));
            addIfPresent (juce::File ("C:/Program Files (x86)/Common Files/VST3"));
            addIfPresent (juce::File::getSpecialLocation (juce::File::globalApplicationsDirectory)
                              .getChildFile ("Common Files/VST3"));
        }

        // User-added folders are always scanned, in both modes.
        for (const auto& p : getCustomPaths())
            addIfPresent (juce::File (p));

        return paths;
    }

    int PluginCatalog::countVst3Types (const juce::KnownPluginList& list)
    {
        int count = 0;

        for (const auto& d : list.getTypes())
            if (isVst3Description (d))
                ++count;

        return count;
    }

    //==============================================================================
    juce::File PluginCatalog::getCacheFile() const
    {
        return appDataFolder().getChildFile ("plugin-cache.xml");
    }

    juce::File PluginCatalog::getScanLogFile() const
    {
        return appDataFolder().getChildFile ("scan-log.txt");
    }

    juce::File PluginCatalog::getScannerExecutable() const
    {
        // Shipped inside the plugin bundle, next to the dll: the bundle is the one
        // thing guaranteed to travel with this code.
        const auto alongModule = moduleFile().getParentDirectory().getChildFile ("VoiceRackScanner.exe");

        if (alongModule.existsAsFile())
            return alongModule;

        const auto installed = appDataFolder().getChildFile ("VoiceRackScanner.exe");

        if (installed.existsAsFile())
            return installed;

        return {};
    }

    juce::String PluginCatalog::getProgressText() const
    {
        const juce::ScopedLock sl (progressLock);
        return progressText;
    }

    PluginCatalog::ScanProgress PluginCatalog::getScanProgress() const
    {
        const juce::ScopedLock sl (progressLock);
        return scanProgress;
    }

    //==============================================================================
    bool PluginCatalog::loadFromCache()
    {
        const auto file = getCacheFile();

        if (! file.existsAsFile())
            return false;

        if (auto xml = juce::parseXML (file))
        {
            known.recreateFromXml (*xml);

            // A cache written by an earlier build still lists this bundle itself.
            for (const auto& d : known.getTypes())
                if (isOwnModule (d))
                {
                    known.removeType (d);
                    break;
                }

            mergeInProcessCache();
            return ! known.getTypes().isEmpty();
        }

        return false;
    }

    void PluginCatalog::startScan (bool force)
    {
        if (isThreadRunning())
            return;

        if (! force && loadFromCache())
        {
            sendChangeMessage();
            return;
        }

        {
            const juce::ScopedLock sl (progressLock);
            progressText = juce::String::fromUTF8 ("准备扫描…");
        }

        forceRescan = force;
        startThread (juce::Thread::Priority::normal);
    }

    void PluginCatalog::run()
    {
        const auto scanner = getScannerExecutable();

        if (! scanner.existsAsFile())
        {
            {
                const juce::ScopedLock sl (progressLock);
                progressText = juce::String::fromUTF8 ("未找到扫描器 VoiceRackScanner.exe");
            }

            if (onScanFinished != nullptr)
                juce::MessageManager::callAsync ([this] { if (onScanFinished != nullptr) onScanFinished(); });

            return;
        }

        // Files already in the cache are skipped unless a full rescan was asked
        // for, so refreshing an install only costs the new plugins.
        juce::StringArray cachedFiles;

        for (const auto& d : known.getTypes())
            cachedFiles.addIfNotAlreadyThere (d.fileOrIdentifier);

        std::vector<juce::File> bundles;

        const auto paths = standardVst3Paths();

        for (int i = 0; i < paths.getNumPaths(); ++i)
            collectBundles (paths[i], bundles);

        std::sort (bundles.begin(), bundles.end(), [] (const juce::File& a, const juce::File& b)
        {
            return a.getFullPathName().compareIgnoreCase (b.getFullPathName()) < 0;
        });

        if (forceRescan)
        {
            known.clear();
            mergeInProcessCache();
        }

        lastFailedFiles.clear();

        const auto total = (int) bundles.size();
        int done = 0;

        {
            const juce::ScopedLock sl (progressLock);
            scanProgress = ScanProgress { 0, total, {}, false };
            progressText = juce::String::fromUTF8 ("扫描中 0/") + juce::String (total);
        }

        for (const auto& bundle : bundles)
        {
            if (threadShouldExit())
                break;

            const auto path = bundle.getFullPathName();

            // Publish the bundle about to be scanned so the progress window can
            // show its name. Skipped (cached) bundles update the counter only.
            {
                const juce::ScopedLock sl (progressLock);
                scanProgress.currentFile = bundle.getFileName();
                scanProgress.timedOutLast = false;
            }

            if (! forceRescan && cachedFiles.contains (path))
            {
                ++done;
                continue;
            }

            bool timedOut = false;
            const auto ok = scanOneFile (path, timedOut);

            if (ok)
                importLog();
            else
                lastFailedFiles.addIfNotAlreadyThere (path);

            ++done;

            {
                const juce::ScopedLock sl (progressLock);
                scanProgress.done = done;
                scanProgress.total = total;
                scanProgress.timedOutLast = timedOut;
                progressText = juce::String::fromUTF8 ("扫描中 ")
                             + juce::String (done) + "/" + juce::String (total)
                             + (timedOut ? juce::String::fromUTF8 (" · 超时跳过") : juce::String());
            }
        }

        publishCache();

        if (threadShouldExit())
            return;

        if (onScanFinished != nullptr)
            juce::MessageManager::callAsync ([this] { if (onScanFinished != nullptr) onScanFinished(); });
    }

    bool PluginCatalog::scanOneFile (const juce::String& path, bool& timedOut)
    {
        const auto scanner = getScannerExecutable();
        const auto logFile = getScanLogFile();

        logFile.getParentDirectory().createDirectory();
        logFile.deleteFile();

        juce::StringArray command;
        command.add (scanner.getFullPathName());
        command.add ("--file");
        command.add (path);
        command.add ("--log");
        command.add (logFile.getFullPathName());

        juce::ChildProcess child;

        if (! child.start (command, juce::ChildProcess::wantStdOut | juce::ChildProcess::wantStdErr))
            return false;

        const auto deadline = juce::Time::getMillisecondCounter() + (juce::uint32) perPluginTimeoutMs;

        while (child.isRunning())
        {
            if (threadShouldExit() || juce::Time::getMillisecondCounter() > deadline)
            {
                child.kill();
                timedOut = true;
                break;
            }

            juce::Thread::sleep (40);
        }

        child.waitForProcessToFinish (3000);

        if (timedOut)
            return false;

        if (! logFile.existsAsFile())
            return false;

        const auto log = logFile.loadFileAsString();
        return log.contains ("\nDONE") || log.startsWith ("DONE");
    }

    bool PluginCatalog::importLog()
    {
        const auto logFile = getScanLogFile();

        if (! logFile.existsAsFile())
            return false;

        const auto lines = juce::StringArray::fromLines (logFile.loadFileAsString());

        for (const auto& line : lines)
            if (line.startsWith ("OK\t"))
                addTypeFromBase64 (line.fromFirstOccurrenceOf ("\t", false, false));

        return true;
    }

    bool PluginCatalog::addTypeFromBase64 (const juce::String& encoded)
    {
        // juce::Base64::toBase64 does not pad its output, but convertFromBase64
        // consumes strict 4-character groups and refuses a short tail.
        juce::String padded (encoded);

        while (padded.length() % 4 != 0)
            padded += "=";

        juce::MemoryOutputStream decoded;
        juce::Base64::convertFromBase64 (decoded, padded);

        const auto* bytes = static_cast<const char*> (decoded.getData());

        if (bytes == nullptr || decoded.getDataSize() == 0)
            return false;

        const auto text = juce::String::fromUTF8 (bytes, (int) decoded.getDataSize());
        auto xml = juce::parseXML (text);

        if (xml == nullptr)
            return false;

        juce::PluginDescription description;

        if (! description.loadFromXml (*xml))
            return false;

        if (! isVst3Description (description))
            return false;

        if (isOwnModule (description))
            return false;

        for (const auto& existing : known.getTypes())
        {
            if (existing.createIdentifierString() == description.createIdentifierString())
                return false;
        }

        known.addType (description);
        return true;
    }

    juce::File PluginCatalog::getInProcessCacheFile()
    {
        return appDataFolder().getChildFile ("inprocess-cache.xml");
    }

    void PluginCatalog::mergeInProcessCache()
    {
        const auto file = getInProcessCacheFile();

        if (! file.existsAsFile())
            return;

        if (const auto xml = juce::parseXML (file))
        {
            juce::KnownPluginList extra;
            extra.recreateFromXml (*xml.get());

            for (const auto& type : extra.getTypes())
                known.addType (type);
        }
    }

    juce::Array<juce::File> PluginCatalog::findWaveShellBundles()
    {
        juce::Array<juce::File> shells;
        const auto paths = standardVst3Paths();

        for (int i = 0; i < paths.getNumPaths(); ++i)
        {
            for (const auto& entry : juce::RangedDirectoryIterator (paths[i], false, "*",
                                                                   juce::File::findFilesAndDirectories))
            {
                const auto file = entry.getFile();

                if (file.getFileName().containsIgnoreCase ("WaveShell"))
                    shells.addIfNotAlreadyThere (file);
            }
        }

        return shells;
    }

    bool PluginCatalog::needsWaveShellEnumeration()
    {
        const auto shells = findWaveShellBundles();

        if (shells.isEmpty())
            return false;

        const auto cache = getInProcessCacheFile();

        if (! cache.existsAsFile())
            return true;

        const auto lastRead = cache.getLastModificationTime();

        for (const auto& shell : shells)
            if (shell.getLastModificationTime() > lastRead)
                return true;

        return false;
    }

    juce::File PluginCatalog::getInProcessAttemptMarker()
    {
        return appDataFolder().getChildFile ("inprocess-attempt.txt");
    }

    bool PluginCatalog::previousInProcessAttemptFailed()
    {
        return getInProcessAttemptMarker().existsAsFile();
    }

    void PluginCatalog::scanBundlesInProcess (juce::Array<juce::File> bundles,
                                              std::function<void (int, const juce::String&)> onDone)
    {
        if (inProcessWorker != nullptr)
            return;

        inProcessQueue = std::move (bundles);
        inProcessIndex = -1;
        inProcessTotal = 0;
        inProcessLastError.clear();
        inProcessCallback = std::move (onDone);

        // Written before the first attempt: if the host dies, this file survives and
        // the next start can tell the user what happened.
        getInProcessAttemptMarker().replaceWithText ("attempted");

        startTimer (50);
        startNextInProcessBundle();
    }

    void PluginCatalog::startNextInProcessBundle()
    {
        ++inProcessIndex;
        inProcessLastError.clear();

        if (inProcessIndex >= inProcessQueue.size())
        {
            finishInProcessScan();
            return;
        }

        juce::AudioPluginFormat* vst3 = nullptr;

        for (auto* format : formats.getFormats())
            if (format->getName().containsIgnoreCase ("VST3"))
            {
                vst3 = format;
                break;
            }

        if (vst3 == nullptr)
        {
            inProcessLastError = juce::String::fromUTF8 ("VST3 宿主端格式未注册");
            inProcessIndex = inProcessQueue.size();
            finishInProcessScan();
            return;
        }

        inProcessFound = std::make_unique<juce::OwnedArray<juce::PluginDescription>>();
        inProcessFinished = false;
        inProcessWorkerError.clear();
        inProcessStartedMs = juce::Time::getMillisecondCounterHiRes();

        const auto bundle = inProcessQueue[inProcessIndex];
        auto* found = inProcessFound.get();

        struct Worker final : juce::Thread
        {
            Worker (std::function<void()> jobToRun)
                : juce::Thread ("VoiceRack in-process scan"), job (std::move (jobToRun)) {}

            void run() override { job(); }

            std::function<void()> job;
        };

        inProcessWorker = std::make_unique<Worker> ([this, vst3, bundle, found]
        {
            juce::Thread::setCurrentThreadName ("VoiceRack Waves scan");

            try
            {
                vst3->findAllTypesForFile (*found, bundle.getFullPathName());
            }
            catch (...)
            {
                inProcessWorkerError = juce::String::fromUTF8 ("枚举时抛出异常");
            }

            inProcessFinished = true;
        });

        inProcessWorker->startThread (juce::Thread::Priority::normal);
    }

    void PluginCatalog::timerCallback()
    {
        if (inProcessWorker == nullptr)
        {
            stopTimer();
            return;
        }

        const auto timedOut = (juce::Time::getMillisecondCounterHiRes() - inProcessStartedMs) > 30000.0;

        if (! inProcessFinished.load() && ! timedOut)
            return;

        inProcessWorker->stopThread (2000);
        inProcessWorker.reset();

        if (! inProcessFinished.load())
            inProcessLastError = juce::String::fromUTF8 ("枚举超时（30 秒），该组件可能卡死");
        else if (inProcessWorkerError.isNotEmpty())
            inProcessLastError = inProcessWorkerError;

        juce::KnownPluginList fresh;

        if (inProcessFound != nullptr)
        {
            for (auto* description : *inProcessFound)
                if (description != nullptr && ! isOwnModule (*description))
                    fresh.addType (*description);
        }

        if (! fresh.getTypes().isEmpty())
        {
            for (const auto& type : fresh.getTypes())
                known.addType (type);

            // Kept in its own file: a normal rescan clears the main cache and must
            // not throw away results that can only be produced in-process.
            const auto file = getInProcessCacheFile();
            file.getParentDirectory().createDirectory();

            juce::KnownPluginList merged;

            if (const auto existing = juce::parseXML (file))
                merged.recreateFromXml (*existing);

            for (const auto& type : fresh.getTypes())
                merged.addType (type);

            if (const auto xml = merged.createXml())
                xml->writeTo (file, juce::XmlElement::TextFormat().singleLine());

            inProcessTotal += fresh.getTypes().size();
            getInProcessAttemptMarker().deleteFile();
            publishCache();
            sendChangeMessage();
        }

        inProcessFound.reset();
        startNextInProcessBundle();
    }

    void PluginCatalog::finishInProcessScan()
    {
        stopTimer();

        auto callback = std::move (inProcessCallback);
        inProcessCallback = nullptr;

        if (callback != nullptr)
            callback (inProcessTotal, inProcessLastError);
    }

    void PluginCatalog::publishCache()
    {
        auto xml = known.createXml();

        if (xml == nullptr)
            return;

        const auto file = getCacheFile();
        file.getParentDirectory().createDirectory();
        xml->writeTo (file, juce::XmlElement::TextFormat().singleLine());
    }
} // namespace voicerack