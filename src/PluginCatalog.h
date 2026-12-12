#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

namespace voicerack
{
    /**
        VST3 catalog for the slot menu.

        Scanning runs in a **separate process per plugin** (`VoiceRackScanner.exe`).
        Two reasons, both learned the hard way on this machine:

        - 158 third-party modules in one process eventually collide: the scan died
          inside WaveShell after 149 modules had been loaded, and died at
          `Wider.vst3` even earlier when run inside the host process itself.
        - Whatever a plugin does on load (crash, hang, license dialog) is then
          contained: it costs exactly one plugin, not the host.

        Results are cached as KnownPluginList XML, so after the first scan the menu
        opens instantly and no module is loaded at all.
    */
    class PluginCatalog : public juce::Thread,
                          public juce::ChangeBroadcaster,
                          private juce::Timer
    {
    public:
        PluginCatalog (juce::KnownPluginList& listToFill,
                       juce::AudioPluginFormatManager& formatsToUse);
        ~PluginCatalog() override;

        /** VST3 bundle locations to scan.

            Normally the standard system folders plus the user's custom folders.
            When "custom only" is enabled, only the user-added folders are returned.
        */
        static juce::FileSearchPath standardVst3Paths();

        /** File backing the user-added VST3 folders. */
        static juce::File getCustomPathsFile();

        /** User-added VST3 folders, read from `%APPDATA%/VoiceRack/custom-paths.txt`. */
        static juce::StringArray getCustomPaths();

        /** Replaces the custom folder list. Invalid folders are dropped. */
        static void setCustomPaths (const juce::StringArray& paths);

        /** File backing the "custom folders only" switch. */
        static juce::File getCustomOnlyFile();

        /** True when scanning is restricted to the user-added folders. */
        static bool isCustomOnly();

        /** Persists the "custom folders only" switch. */
        static void setCustomOnly (bool enabled);

        /** Structured scan progress for a progress window. Thread-safe. */
        struct ScanProgress
        {
            int done = 0;
            int total = 0;
            juce::String currentFile;   // file name of the bundle being scanned
            bool timedOutLast = false;
        };
        ScanProgress getScanProgress() const;

        /** True when a description points at this very bundle.

            The scan walks the standard VST3 folders and therefore finds Voice Rack
            itself. Offering it as a slot plugin would nest the container inside
            itself, so it is filtered out of the menu and refused at load time.
        */
        static bool isOwnModule (const juce::PluginDescription&);

        static int countVst3Types (const juce::KnownPluginList& list);

        /** Loads the cached list without touching any module. Message thread. */
        bool loadFromCache();

        /** Starts a scan in the background. `force` ignores the cache. */
        void startScan (bool force = false);

        bool isScanning() const noexcept                 { return isThreadRunning(); }
        juce::String getProgressText() const;

        /** Bundles that failed to scan, newest last. For the UI to report. */
        const juce::StringArray& getFailedFiles() const noexcept  { return lastFailedFiles; }

        juce::File getCacheFile() const;
        juce::File getScanLogFile() const;
        juce::File getScannerExecutable() const;

        /** Called on the message thread when a scan pass finishes. */
        std::function<void()> onScanFinished;

        /** WaveShell bundles found in the standard VST3 folders.

            Waves ships one shell module per install and hides every plugin inside
            it, so there is no per-plugin bundle to point at.
        */
        static juce::Array<juce::File> findWaveShellBundles();

        /** True only when the in-process action would actually add something.

            The in-process cache is rewritten on every successful enumeration, so its
            modification time records when Waves was last read. If every WaveShell
            bundle is older than that, the menu already lists all the Waves plugins
            and offering the action again would carry the crash risk for no gain —
            so the menu hides it until Waves is reinstalled or updated.
        */
        static bool needsWaveShellEnumeration();

        /** Set before an in-process attempt, removed when it succeeds.

            A WaveShell enumeration can take the host down with it, and when it does
            there is no chance to write anything afterwards — so the marker is
            written *before* the attempt. If it survives, the next start shows that
            the previous attempt crashed and the menu stops offering it again.
        */
        static juce::File getInProcessAttemptMarker();
        static bool previousInProcessAttemptFailed();

        /**
            Enumerates WaveShell bundles **inside the calling process** (the host).

            WaveShell only enumerates when it sees a real host, so the child-process
            scan reports zero plugins. This path reaches it by running in-process —
            and that is exactly why it can take the host down with it, so it is only
            ever started by an explicit user action, never automatically.

            The enumeration runs on a worker thread while the message loop keeps
            pumping (shell modules post messages while they build their list), and
            the result arrives through `onDone` on the message thread.
        */
        void scanBundlesInProcess (juce::Array<juce::File> bundles,
                                   std::function<void (int totalFound, const juce::String& lastError)> onDone);

    private:
        void run() override;

        bool scanOneFile (const juce::String& path, bool& timedOut);
        bool importLog();
        bool addTypeFromBase64 (const juce::String& encoded);
        void publishCache();
        void mergeInProcessCache();
        static juce::File getInProcessCacheFile();

        void timerCallback() override;
        void startNextInProcessBundle();
        void finishInProcessScan();

        juce::Array<juce::File> inProcessQueue;
        std::unique_ptr<juce::Thread> inProcessWorker;
        std::unique_ptr<juce::OwnedArray<juce::PluginDescription>> inProcessFound;
        std::atomic<bool> inProcessFinished { false };
        juce::String inProcessWorkerError;
        juce::String inProcessLastError;
        double inProcessStartedMs = 0.0;
        int inProcessIndex = -1;
        int inProcessTotal = 0;
        std::function<void (int, const juce::String&)> inProcessCallback;

        juce::KnownPluginList& known;
        juce::AudioPluginFormatManager& formats;

        mutable juce::CriticalSection progressLock;
        juce::String progressText;
        ScanProgress scanProgress;
        bool forceRescan = false;
        juce::StringArray lastFailedFiles;

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PluginCatalog)
    };
} // namespace voicerack