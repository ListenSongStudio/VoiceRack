#pragma once

#include "QrSvgLoader.h"

#include <juce_gui_basics/juce_gui_basics.h>

#include <functional>
#include <memory>

namespace voicerack
{
    /**
     * V17 section 9.2 contact card, pixel-for-pixel from the CSS of
     * 聆歌通用界面设计规范_v6.html (.contact-card / .cc-title / .cc-row /
     * .cc-copy / .cc-qr / .cc-qr-cap / .cc-pitch). All strings are verbatim.
     *
     * The card (300 x ~540) is taller than the 381 px plugin, exactly as in the
     * prototype where it overflows the plugin frame. A native editor cannot
     * paint outside its window, so the card is shown as a temporary owned
     * popup window centred on the editor: no dimming mask, ESC or a click
     * anywhere outside the card closes it, clicks inside the rows do not.
     *
     * The QR code is NOT generated, redrawn or resampled: it is the verbatim
     * tpl-author SVG (V17 9.3). QrSvgLoader only materialises the <g fill>
     * inheritance and the nested <svg> viewport transform, then paints every
     * primitive with its own coordinates, so the 535 blue data modules and the
     * white centre icon land where the browser puts them.
     */
    class ContactCard : public juce::Component, private juce::Timer
    {
    public:
        // v6 定稿数值：卡片 300 宽、二维码 184、内边距 4。
        static constexpr int kCardWidth = 300;
        static constexpr int kCardHeight = 542;
        static constexpr int kQrSize = 184;
        static constexpr int kQrPadding = 4;

        ContactCard();
        ~ContactCard() override;

        void paint (juce::Graphics& g) override;
        void resized() override;

        /** Swallows clicks inside the card; while open it also receives every
            other JUCE mouse-down through the Desktop global listener and
            closes the popup when the click is outside the card. */
        void mouseDown (const juce::MouseEvent& event) override;
        bool keyPressed (const juce::KeyPress& key) override;

        /** Opens the card as a temporary popup centred on `owner`. */
        void showCentredOn (juce::Component& owner);
        /** Closes the popup (safe to call when it is not open). */
        void dismiss();

        bool isOpen() const noexcept { return isOnDesktop() && isVisible(); }

        std::function<void()> onDismissed;

    private:
        class CopyButtonLnf;

        void timerCallback() override;
        void copyValue (juce::TextButton& button, const juce::String& value);
        void resetCopyButtons();

        juce::Label titleLabel_;
        juce::Label wechatLabel_, wechatValue_;
        juce::Label qqLabel_, qqValue_;
        juce::Label groupLabel_, groupValue_;
        juce::TextButton wechatCopy_ { juce::String::fromUTF8 ("复制") };
        juce::TextButton qqCopy_ { juce::String::fromUTF8 ("复制") };
        juce::TextButton groupCopy_ { juce::String::fromUTF8 ("复制") };
        qr::QrScene qrScene_;
        juce::Label qrCaption_;
        juce::Label promoLine1_, promoLine2_, promoLine3_;
        std::unique_ptr<CopyButtonLnf> copyLnf_;

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ContactCard)
    };
}
