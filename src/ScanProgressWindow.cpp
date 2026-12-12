#include "ScanProgressWindow.h"
#include "UiTheme.h"

namespace voicerack
{
    //==============================================================================
    class ScanProgressWindow::Content : public juce::Component
    {
    public:
        Content()
        {
            setSize (384, 150);
        }

        void setProgress (int doneValue, int totalValue, const juce::String& file, bool timedOut)
        {
            done = doneValue;
            total = totalValue;
            currentFile = file;
            timedOutLast = timedOut;
            repaint();
        }

        void setState (ScanProgressWindow::State s, const juce::String& msg)
        {
            state = s;
            message = msg;
            repaint();
        }

        void paint (juce::Graphics& g) override
        {
            const auto b = getLocalBounds();

            // Card body: #161616, 1px accent border, rounded 14 (v6 spec).
            g.fillAll (theme::bg);
            g.setColour (theme::accent);
            g.drawRoundedRectangle (b.toFloat().reduced (0.5f), 14.0f, 1.0f);

            // Title row (top 16, h22, side padding 26).
            g.setFont (theme::uiFont (14.0f, true));
            g.setColour (theme::text);
            g.drawText (juce::String::fromUTF8 ("扫描 VST3 插件"),
                        26, 16, b.getWidth() - 52, 22, juce::Justification::centredLeft, true);

            // Name row (top 56, h18): current bundle, ellipsis-truncated.
            g.setFont (theme::uiFont (13.0f));
            g.setColour (theme::text2);
            g.drawText (currentFile, 26, 56, b.getWidth() - 52 - 132, 18,
                        juce::Justification::centredLeft, true);

            // Progress track (top 90, h10, rounded 5) and fill.
            const auto track = juce::Rectangle<int> (26, 90, b.getWidth() - 52, 10);
            g.setColour (theme::panel3);
            g.fillRoundedRectangle (track.toFloat(), 5.0f);

            const float fraction = (total > 0) ? juce::jlimit (0.0f, 1.0f, (float) done / (float) total)
                                               : 0.0f;
            const float fillW = fraction * (float) track.getWidth();

            if (fillW > 0.5f)
            {
                const auto fill = track.toFloat().withWidth (fillW);
                g.setColour (state == State::done ? theme::success
                             : state == State::fail ? theme::error
                             : theme::accent);
                g.fillRoundedRectangle (fill, 5.0f);
            }

            // Status row (top 116, h18): left text, right percentage.
            g.setFont (theme::uiFont (13.0f));
            g.setColour (state == State::done ? theme::success
                         : state == State::fail ? theme::error
                         : theme::text);
            g.drawText (statusText(), 26, 116, b.getWidth() - 52 - 48, 18,
                        juce::Justification::centredLeft, true);
            g.drawText (juce::String ((int) (fraction * 100.0f)) + "%",
                        b.getWidth() - 26 - 48, 116, 48, 18,
                        juce::Justification::centredRight, true);
        }

    private:
        juce::String statusText() const
        {
            if (state == State::done)
                return juce::String::fromUTF8 ("已完成");
            if (state == State::fail)
                return message.isNotEmpty() ? message : juce::String::fromUTF8 ("扫描中断");
            return juce::String::fromUTF8 ("正在扫描  ")
                 + juce::String (done) + "/" + juce::String (total)
                 + (timedOutLast ? juce::String::fromUTF8 ("  · 超时跳过") : juce::String());
        }

        ScanProgressWindow::State state = ScanProgressWindow::State::running;
        int done = 0;
        int total = 0;
        bool timedOutLast = false;
        juce::String currentFile;
        juce::String message;
    };

    //==============================================================================
    ScanProgressWindow::ScanProgressWindow()
        : juce::DocumentWindow (juce::String::fromUTF8 ("扫描 VST3 插件"),
                                theme::bg,
                                juce::DocumentWindow::closeButton,
                                false)
    {
        content = new Content();
        setContentOwned (content, true);
        setResizable (false, false);
        setDropShadowEnabled (false);
        setBackgroundColour (theme::bg);
        setSize (384, 150);
        setVisible (true);
    }

    void ScanProgressWindow::setProgress (int done, int total, const juce::String& currentFile, bool timedOutLast)
    {
        if (content != nullptr)
            content->setProgress (done, total, currentFile, timedOutLast);
    }

    void ScanProgressWindow::setState (State newState, const juce::String& message)
    {
        if (content != nullptr)
            content->setState (newState, message);
    }

    void ScanProgressWindow::closeButtonPressed()
    {
        closed = true;
        setVisible (false);
    }
} // namespace voicerack
