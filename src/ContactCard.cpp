#include "ContactCard.h"

#include "QrSvgLoader.h"

#include <cmath>

namespace voicerack
{
    // ---------------------------------------------------------------------------
    // Colours copied verbatim from :root of 聆歌通用界面设计规范_v6.html
    // ---------------------------------------------------------------------------
    namespace
    {
        const juce::Colour kAccent  = juce::Colour::fromString ("FF4A8FD8");  // --accent
        const juce::Colour kText    = juce::Colour::fromString ("FFE2E2EA");  // --text
        const juce::Colour kText2   = juce::Colour::fromString ("FFA8A8B2");  // --text-2
        const juce::Colour kText3   = juce::Colour::fromString ("FF7C7C86");  // --text-3
        const juce::Colour kPanel2  = juce::Colour::fromString ("FF1C1C22");  // --panel-2
        const juce::Colour kBorder  = juce::Colour::fromString ("FF2A2A30");  // --border
        const juce::Colour kBorder2 = juce::Colour::fromString ("FF3A3A42");  // --border-2
        const juce::Colour kCardBg  = juce::Colour::fromString ("FF161616");  // .contact-card

        // .contact-card geometry (box-sizing: border-box)
        constexpr int kBorderWidth = 1;
        constexpr int kPadding = 22;
        constexpr float kCardRadius = 14.0f;
        constexpr int kContentX = kBorderWidth + kPadding;                       // 23
        constexpr int kContentW = ContactCard::kCardWidth - 2 * kContentX;       // 254

        // .cc-title: margin 2px 0 16px, 16px bold
        constexpr int kTitleY = kContentX + 2;                                   // 25
        constexpr int kTitleH = 21;
        constexpr int kTitleMarginBottom = 16;

        // .cc-row: height 46, margin-bottom 9, radius 9, padding 0 11px, gap 10px
        constexpr int kRowH = 46;
        constexpr int kRowGap = 9;
        constexpr int kRow0Y = kTitleY + kTitleH + kTitleMarginBottom;           // 62
        constexpr float kRowRadius = 9.0f;
        constexpr int kRowPaddingX = 11;
        constexpr int kRowGapX = 10;
        constexpr int kRowLabelW = 56;

        // .cc-copy: 62 x 28, radius 6, 12px text
        constexpr int kCopyW = 62;
        constexpr int kCopyH = 28;
        constexpr float kCopyRadius = 6.0f;

        // .cc-qr-wrap: margin 16px 0 14px; .cc-qr: 184 x 184, padding 4, radius 10, white
        constexpr int kQrMarginTop = 16;
        constexpr int kQrMarginBottom = 14;
        constexpr int kQrY = kRow0Y + 3 * kRowH + 2 * kRowGap + kQrMarginTop;    // 234
        constexpr float kQrRadius = 10.0f;

        // .cc-qr-cap: 12px, margin-top 8; .cc-pitch: 12.5px / 1.9 line-height, margin-top 4
        constexpr int kCaptionMarginTop = 8;
        constexpr int kCaptionH = 14;
        constexpr int kCaptionY = kQrY + ContactCard::kQrSize + kCaptionMarginTop;  // 426
        constexpr int kPitchMarginTop = 4;
        constexpr int kPitchLineH = 24;                                           // 12.5 * 1.9 = 23.75
        constexpr int kPitchY = kCaptionY + kCaptionH + kQrMarginBottom + kPitchMarginTop; // 458
        constexpr int kPaddingBottom = 11;                                        // calc(16px - 5.3px)
    }

    static_assert (kPitchY + 3 * kPitchLineH + kPaddingBottom + kBorderWidth == ContactCard::kCardHeight,
                   "card height must match the spec vertical rhythm");

    // ---------------------------------------------------------------------------
    class ContactCard::CopyButtonLnf : public juce::LookAndFeel_V4
    {
    public:
        void drawButtonBackground (juce::Graphics& g, juce::Button& button,
                                   const juce::Colour& backgroundColour,
                                   bool shouldDrawButtonAsHighlighted,
                                   bool shouldDrawButtonAsDown) override
        {
            const auto bounds = button.getLocalBounds().toFloat().reduced (0.5f);
            const bool active = backgroundColour.isTransparent() == false;
            if (active)
            {
                g.setColour (backgroundColour);
                g.fillRoundedRectangle (bounds, kCopyRadius);
            }
            // .cc-copy: 1px --border-2; hover -> --accent; .done -> --accent fill
            const bool hover = shouldDrawButtonAsHighlighted || shouldDrawButtonAsDown;
            g.setColour (active || hover ? kAccent : kBorder2);
            g.drawRoundedRectangle (bounds, kCopyRadius, 1.0f);
        }

        juce::Font getTextButtonFont (juce::TextButton&, int) override
        {
            return juce::Font (juce::FontOptions (12.0f));
        }

        // Spec: .cc-copy{color:var(--text-2)}; :hover -> --accent;
        // .done -> #fff on --accent (wins over hover, because .done is declared after).
        void drawButtonText (juce::Graphics& g, juce::TextButton& button,
                             bool shouldDrawButtonAsHighlighted, bool /*down*/) override
        {
            const bool done = button.getButtonText() == juce::String::fromUTF8 ("已复制");
            g.setColour (done ? juce::Colours::white
                              : (shouldDrawButtonAsHighlighted ? kAccent : kText2));
            g.setFont (getTextButtonFont (button, button.getHeight()));
            g.drawText (button.getButtonText(), button.getLocalBounds(),
                        juce::Justification::centred, false);
        }
    };

    // ---------------------------------------------------------------------------
    ContactCard::ContactCard()
    {
        // Shown as a popup window with rounded corners: must be translucent.
        setOpaque (false);
        setWantsKeyboardFocus (true);

        copyLnf_ = std::make_unique<CopyButtonLnf>();

        const auto setupLabel = [this] (juce::Label& label, const juce::String& text,
                                        float size, juce::Colour colour,
                                        juce::Justification justification)
        {
            label.setText (text, juce::dontSendNotification);
            label.setColour (juce::Label::textColourId, colour);
            label.setFont (juce::Font (juce::FontOptions (size)));
            label.setJustificationType (justification);
            label.setInterceptsMouseClicks (false, false);
            addAndMakeVisible (label);
        };

        // .cc-title: 16px 700, letter-spacing .5px, centred
        setupLabel (titleLabel_, juce::String::fromUTF8 ("本软件由【聆歌】开发"), 16.0f, kText,
                    juce::Justification::centred);
        titleLabel_.setFont (juce::Font (juce::FontOptions (16.0f, juce::Font::bold))
                                 .withExtraKerningFactor (0.5f / 16.0f));

        setupLabel (wechatLabel_, juce::String::fromUTF8 ("微信号"), 13.0f, kText3, juce::Justification::centred);
        setupLabel (wechatValue_, "lingge-90", 14.0f, kText, juce::Justification::centred);
        setupLabel (qqLabel_, juce::String::fromUTF8 ("QQ号"), 13.0f, kText3, juce::Justification::centred);
        setupLabel (qqValue_, "472898565", 14.0f, kText, juce::Justification::centred);
        setupLabel (groupLabel_, juce::String::fromUTF8 ("QQ群"), 13.0f, kText3, juce::Justification::centred);
        setupLabel (groupValue_, "688214236", 14.0f, kText, juce::Justification::centred);

        const auto setupCopyButton = [this] (juce::TextButton& button, const juce::String& value)
        {
            button.setButtonText (juce::String::fromUTF8 ("复制"));
            button.setLookAndFeel (copyLnf_.get());
            button.setColour (juce::TextButton::buttonColourId, juce::Colour (0x00000000));
            button.setColour (juce::TextButton::buttonOnColourId, juce::Colour (0x00000000));
            button.setColour (juce::TextButton::textColourOffId, kText2);
            button.setColour (juce::TextButton::textColourOnId, kText2);
            button.onClick = [this, &button, value]() { copyValue (button, value); };
            addAndMakeVisible (button);
        };
        setupCopyButton (wechatCopy_, "lingge-90");
        setupCopyButton (qqCopy_, "472898565");
        setupCopyButton (groupCopy_, "688214236");

        // V17 9.3: the ONLY permitted QR source is the tpl-author SVG, loaded
        // verbatim. The loader materialises <g fill> inheritance and the nested
        // <svg> viewport transform; each primitive is then painted as-is.
        qrScene_ = qr::buildAuthorQrScene();

        setupLabel (qrCaption_, juce::String::fromUTF8 ("微信扫码添加 · 备注软件名"), 12.0f, kText3,
                    juce::Justification::centred);

        setupLabel (promoLine1_, juce::String::fromUTF8 ("声卡调试 / 设备购买 / 直播搭建 / 课程教学"), 12.5f, kText2,
                    juce::Justification::centred);
        setupLabel (promoLine2_, juce::String::fromUTF8 ("软件问题反馈"), 12.5f, kText2,
                    juce::Justification::centred);
        setupLabel (promoLine3_, juce::String::fromUTF8 ("均欢迎添加好友联系"), 12.5f, kText2,
                    juce::Justification::centred);

        setSize (kCardWidth, kCardHeight);
    }

    ContactCard::~ContactCard()
    {
        juce::Desktop::getInstance().removeGlobalMouseListener (this);
        for (auto* button : { &wechatCopy_, &qqCopy_, &groupCopy_ })
            button->setLookAndFeel (nullptr);
    }

    void ContactCard::paint (juce::Graphics& g)
    {
        const auto bounds = getLocalBounds().toFloat();

        // .contact-card{background:#161616;border:1px solid var(--accent);border-radius:14px}
        g.setColour (kCardBg);
        g.fillRoundedRectangle (bounds, kCardRadius);
        g.setColour (kAccent);
        g.drawRoundedRectangle (bounds.reduced (0.5f), kCardRadius, 1.0f);

        for (int row = 0; row < 3; ++row)
        {
            const float y = static_cast<float> (kRow0Y + row * (kRowH + kRowGap));
            // .cc-row{background:var(--panel-2);border:1px solid var(--border);border-radius:9px}
            g.setColour (kPanel2);
            g.fillRoundedRectangle (static_cast<float> (kContentX), y,
                                    static_cast<float> (kContentW), static_cast<float> (kRowH), kRowRadius);
            g.setColour (kBorder);
            g.drawRoundedRectangle (static_cast<float> (kContentX) + 0.5f, y + 0.5f,
                                    static_cast<float> (kContentW - 1), static_cast<float> (kRowH - 1),
                                    kRowRadius, 1.0f);
        }

        // .cc-qr{background:#fff;border-radius:10px;padding:4px} centred in the card
        const float qrX = static_cast<float> ((kCardWidth - kQrSize) / 2);
        const float qrY = static_cast<float> (kQrY);
        g.setColour (juce::Colours::white);
        g.fillRoundedRectangle (qrX, qrY,
                                static_cast<float> (kQrSize), static_cast<float> (kQrSize), kQrRadius);

        // Root viewBox 2 2 41 41 (the 41-module code, quiet zone already excluded)
        // -> the 176 x 176 code face inside the 4px padding.
        const float face = static_cast<float> (kQrSize - 2 * kQrPadding);
        {
            // Spec .cc-qr{overflow:hidden;border-radius:10px}: the verbatim SVG
            // has a root <rect width="45" height="45" fill="white"> that spills
            // past the rounded box. Clip exactly as the browser's overflow does,
            // so no QR primitive, coordinate or colour is touched.
            juce::Path roundedClip;
            roundedClip.addRoundedRectangle (qrX, qrY, static_cast<float> (kQrSize),
                                             static_cast<float> (kQrSize), kQrRadius);
            const juce::Graphics::ScopedSaveState saveState (g);
            g.reduceClipRegion (roundedClip);
            qr::drawQrScene (g, qrScene_,
                juce::Rectangle<float> (qrX + kQrPadding, qrY + kQrPadding, face, face));
        }
    }

    void ContactCard::resized()
    {
        titleLabel_.setBounds (kContentX, kTitleY, kContentW, kTitleH);

        for (int row = 0; row < 3; ++row)
        {
            const int y = kRow0Y + row * (kRowH + kRowGap);
            const int innerX = kContentX + kBorderWidth + kRowPaddingX;
            const int innerRight = kContentX + kContentW - kBorderWidth - kRowPaddingX;
            const int copyX = innerRight - kCopyW;
            const int valueX = innerX + kRowLabelW + kRowGapX;
            const int valueW = copyX - kRowGapX - valueX;
            const auto layoutRow = [&] (juce::Label& name, juce::Label& value, juce::TextButton& button)
            {
                name.setBounds (innerX, y + (kRowH - 20) / 2, kRowLabelW, 20);
                value.setBounds (valueX, y + (kRowH - 20) / 2, valueW, 20);
                button.setBounds (copyX, y + (kRowH - kCopyH) / 2, kCopyW, kCopyH);
            };
            if (row == 0)      layoutRow (wechatLabel_, wechatValue_, wechatCopy_);
            else if (row == 1) layoutRow (qqLabel_, qqValue_, qqCopy_);
            else               layoutRow (groupLabel_, groupValue_, groupCopy_);
        }

        qrCaption_.setBounds (kContentX, kCaptionY, kContentW, kCaptionH);
        promoLine1_.setBounds (kContentX, kPitchY, kContentW, kPitchLineH);
        promoLine2_.setBounds (kContentX, kPitchY + kPitchLineH, kContentW, kPitchLineH);
        promoLine3_.setBounds (kContentX, kPitchY + 2 * kPitchLineH, kContentW, kPitchLineH);
    }

    void ContactCard::mouseDown (const juce::MouseEvent& event)
    {
        if (! isOpen())
            return;

        // Spec modal close: a click on the overlay (outside) OR on the card
        // outside a .cc-row closes it; clicks inside a row (incl. copy buttons)
        // do not. ESC is handled in keyPressed().
        auto* source = const_cast<juce::Component*> (event.eventComponent);
        const bool insideCard = (source == this || isParentOf (source));
        if (! insideCard)
        {
            dismiss();
            return;
        }

        const auto p = event.getEventRelativeTo (this).getPosition();
        for (int row = 0; row < 3; ++row)
        {
            const juce::Rectangle<int> rowRect (
                kContentX, kRow0Y + row * (kRowH + kRowGap), kContentW, kRowH);
            if (rowRect.contains (p))
                return;   // .cc-row: keep the card open so copy buttons work
        }
        dismiss();        // title / QR / caption / pitch: blank card area
    }

    bool ContactCard::keyPressed (const juce::KeyPress& key)
    {
        if (key == juce::KeyPress::escapeKey)
        {
            dismiss();
            return true;
        }
        return juce::Component::keyPressed (key);
    }

    void ContactCard::showCentredOn (juce::Component& owner)
    {
        const auto ownerScreen = owner.getScreenBounds();
        const int x = ownerScreen.getCentreX() - kCardWidth / 2;
        const int y = ownerScreen.getCentreY() - kCardHeight / 2;

        if (! isOnDesktop())
            addToDesktop (juce::ComponentPeer::windowIsTemporary);

        setTopLeftPosition (x, y);
        setVisible (true);
        toFront (true);
        grabKeyboardFocus();

        juce::Desktop::getInstance().addGlobalMouseListener (this);
    }

    void ContactCard::dismiss()
    {
        if (! isOpen())
            return;

        juce::Desktop::getInstance().removeGlobalMouseListener (this);
        setVisible (false);
        if (isOnDesktop())
            removeFromDesktop();

        if (onDismissed)
            onDismissed();
    }

    void ContactCard::timerCallback()
    {
        stopTimer();
        resetCopyButtons();
    }

    void ContactCard::copyValue (juce::TextButton& button, const juce::String& value)
    {
        juce::SystemClipboard::copyTextToClipboard (value);

        // Spec copyText(): btn.textContent='已复制'; btn.classList.add('done');
        // 1200 ms later textContent reverts to '复制' and .done is removed.
        // No toast: the feedback is the button's own label + accent fill.
        resetCopyButtons();
        button.setButtonText (juce::String::fromUTF8 ("已复制"));
        button.setColour (juce::TextButton::buttonColourId, kAccent);
        button.repaint();

        startTimer (1200);   // 1.2 s, exactly as the spec's setTimeout
    }

    void ContactCard::resetCopyButtons()
    {
        for (auto* button : { &wechatCopy_, &qqCopy_, &groupCopy_ })
        {
            button->setButtonText (juce::String::fromUTF8 ("复制"));
            button->setColour (juce::TextButton::buttonColourId, juce::Colour (0x00000000));
            button->repaint();
        }
    }

}
