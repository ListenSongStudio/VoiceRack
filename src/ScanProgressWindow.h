#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

namespace voicerack
{
    /**
        Floating progress card for the VST3 scan, following 聆歌通用界面设计规范 v6
        "进度条三态 · 384×150 窗口": one frame, three states (running / done / fail).
        Painted with the same palette as the rest of the UI, no native chrome.
    */
    class ScanProgressWindow : public juce::DocumentWindow
    {
    public:
        enum class State { running, done, fail };

        ScanProgressWindow();

        void setProgress (int done, int total, const juce::String& currentFile, bool timedOutLast);
        void setState (State newState, const juce::String& message = {});

        void closeButtonPressed() override;

        /** True once the user closed it (so the owner stops updating). */
        bool wasClosed() const noexcept { return closed; }

    private:
        class Content;
        Content* content = nullptr;
        bool closed = false;

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ScanProgressWindow)
    };
} // namespace voicerack
