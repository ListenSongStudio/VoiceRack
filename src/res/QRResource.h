#pragma once

// ============================================================================
// V17 section 9.3 -- CANONICAL AUTHOR QR CODE. SINGLE SOURCE OF TRUTH.
// ============================================================================
// This string is a BYTE-FOR-BYTE copy of the ROOT <svg viewBox="2 2 41 41">
// embedded in <template id="tpl-author"> of:
//   D:/WorkBuddy-Data/WorkBuddy/2026-10-28-08-40-26/聆歌通用界面设计规范_v6.html
// It includes the nested <svg> that holds the two centre WeChat-bubble paths,
// and the outer </svg> closing tag. Do not truncate at the nested close.
//
// The SVG is split into adjacent raw-string literals ONLY because MSVC C2026
// truncates a single string literal over ~16 KB. C++ concatenates adjacent
// literals at compile time with no inserted bytes, so kSvg is still exactly
// the original SVG document. Do NOT merge the chunks back into one literal.
//
// ABSOLUTE RULES (do not "improve" this file):
//   * Never generate a QR code (no qrcode library, no online generator,
//     no matrix recomputation, no redrawing "the same content").
//   * Never replace, resample or re-quantise the dot pattern.
//   * Never edit a coordinate, corner radius, colour or element order.
//   * The two <path> elements at the centre are the WeChat DOUBLE bubble.
//     Replacing them with a single bubble or a hand-drawn icon is a violation.
//
// Runtime rendering: juce::XmlDocument::parse (kSvg) ->
//                    juce::Drawable::createFromSVG (...)  (verbatim, path 1).
// ============================================================================

namespace voicerack
{
    namespace authorQr
    {
        /** 1 white background rect + 538 blue module rects = 539 total. */
        inline constexpr int kRectCount = 539;

        /** Two WeChat double-bubble paths at the centre of the code. */
        inline constexpr int kPathCount = 2;

        /** Characteristic path starts -- used by tests to detect substitution. */
        inline constexpr const char* kCentrePathAStart = "M678.115556";
        inline constexpr const char* kCentrePathBStart = "M992.142222";

        inline constexpr const char* kSvgViewBox = "viewBox=\"2 2 41 41\"";

        /** The verbatim root SVG document (7 adjacent chunks, one exact string). */
        inline constexpr const char* kSvg =
        R"VC_AUTHOR_QR(<svg xmlns="http://www.w3.org/2000/svg" width="900" height="900" viewBox="2 2 41 41" shape-rendering="geometricPrecision">
<rect width="45" height="45" fill="white"/>
<g fill="#224596">
<rect x="15.085" y="4.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="17.085" y="4.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="19.085" y="4.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="25.085" y="4.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="30.085" y="4.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="31.085" y="4.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="13.085" y="5.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="14.085" y="5.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="15.085" y="5.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="16.085" y="5.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="20.085" y="5.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="21.085" y="5.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="22.085" y="5.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="24.085" y="5.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="25.085" y="5.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="26.085" y="5.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="27.085" y="5.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="28.085" y="5.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="30.085" y="5.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="31.085" y="5.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="32.085" y="5.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="12.085" y="6.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="15.085" y="6.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="18.085" y="6.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="20.085" y="6.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="25.085" y="6.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="26.085" y="6.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="27.085" y="6.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="31.085" y="6.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="12.085" y="7.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="13.085" y="7.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="14.085" y="7.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="15.085" y="7.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="16.085" y="7.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="18.085" y="7.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="21.085" y="7.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="26.085" y="7.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="27.085" y="7.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="29.085" y="7.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="31.085" y="7.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="32.085" y="7.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="12.085" y="8.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="14.085" y="8.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="15.085" y="8.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="17.085" y="8.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="19.085" y="8.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="20.085" y="8.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="21.085" y="8.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="22.085" y="8.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="24.085" y="8.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="25.085" y="8.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="26.085" y="8.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="27.085" y="8.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="29.085" y="8.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="32.085" y="8.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="12.085" y="9.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="13.085" y="9.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="14.085" y="9.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="16.085" y="9.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="17.085" y="9.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="18.085" y="9.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="21.085" y="9.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="25.085" y="9.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="28.085" y="9.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="29.085" y="9.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="30.085" y="9.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="31.085" y="9.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="32.085" y="9.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="12.085" y="10.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="14.085" y="10.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="16.085" y="10.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="18.085" y="10.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="20.085" y="10.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="22.085" y="10.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="24.085" y="10.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="26.085" y="10.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="28.085" y="10.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="30.085" y="10.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="32.085" y="10.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="12.085" y="11.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="14.085" y="11.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="15.085" y="11.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="16.085" y="11.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="18.085" y="11.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="19.085" y="11.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="21.085" y="11.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="22.085" y="11.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="25.085" y="11.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="26.085" y="11.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="27.085" y="11.085" w)VC_AUTHOR_QR"
        R"VC_AUTHOR_QR(idth="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="28.085" y="11.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="29.085" y="11.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="31.085" y="11.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="4.085" y="12.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="6.085" y="12.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="7.085" y="12.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="8.085" y="12.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="9.085" y="12.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="10.085" y="12.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="15.085" y="12.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="18.085" y="12.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="20.085" y="12.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="23.085" y="12.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="25.085" y="12.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="30.085" y="12.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="31.085" y="12.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="34.085" y="12.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="35.085" y="12.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="36.085" y="12.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="37.085" y="12.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="38.085" y="12.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="4.085" y="13.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="6.085" y="13.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="9.085" y="13.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="12.085" y="13.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="13.085" y="13.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="15.085" y="13.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="18.085" y="13.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="19.085" y="13.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="21.085" y="13.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="22.085" y="13.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="24.085" y="13.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="26.085" y="13.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="28.085" y="13.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="29.085" y="13.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="31.085" y="13.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="32.085" y="13.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="34.085" y="13.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="35.085" y="13.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="36.085" y="13.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="38.085" y="13.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="39.085" y="13.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="4.085" y="14.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="5.085" y="14.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="7.085" y="14.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="8.085" y="14.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="10.085" y="14.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="12.085" y="14.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="13.085" y="14.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="15.085" y="14.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="16.085" y="14.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="17.085" y="14.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="18.085" y="14.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="19.085" y="14.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="20.085" y="14.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="21.085" y="14.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="22.085" y="14.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="23.085" y="14.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="25.085" y="14.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="29.085" y="14.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="30.085" y="14.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="33.085" y="14.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="34.085" y="14.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="36.085" y="14.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="37.085" y="14.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="38.085" y="14.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="39.085" y="14.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="40.085" y="14.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="4.085" y="15.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="5.085" y="15.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="9.085" y="15.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="11.085" y="15.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="13.085" y="15.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="16.085" y="15.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="18.085" y="15.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="19.085" y="15.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="23.085" y="15.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="24.085" y="15.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="25.085" y="15.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="26.085" y="15.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="28.085" y="15.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="32.085" y="15.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="33.085" y="15.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="34.085" y="15.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="35.085" y="15.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="36.085" y="15.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="38.085" y="15.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="40.085" y="15.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="5.085" y="16.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="6.085" y="16.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="9.085" y="16.085" width="0.83")VC_AUTHOR_QR"
        R"VC_AUTHOR_QR( height="0.83" rx="0.24" ry="0.24"/>
<rect x="10.085" y="16.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="12.085" y="16.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="14.085" y="16.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="18.085" y="16.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="19.085" y="16.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="23.085" y="16.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="24.085" y="16.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="25.085" y="16.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="26.085" y="16.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="28.085" y="16.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="29.085" y="16.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="30.085" y="16.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="34.085" y="16.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="35.085" y="16.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="36.085" y="16.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="37.085" y="16.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="39.085" y="16.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="40.085" y="16.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="4.085" y="17.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="5.085" y="17.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="8.085" y="17.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="9.085" y="17.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="11.085" y="17.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="13.085" y="17.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="14.085" y="17.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="32.085" y="17.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="35.085" y="17.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="40.085" y="17.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="4.085" y="18.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="5.085" y="18.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="6.085" y="18.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="9.085" y="18.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="10.085" y="18.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="11.085" y="18.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="12.085" y="18.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="13.085" y="18.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="15.085" y="18.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="31.085" y="18.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="34.085" y="18.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="35.085" y="18.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="36.085" y="18.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="37.085" y="18.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="40.085" y="18.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="8.085" y="19.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="9.085" y="19.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="13.085" y="19.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="16.085" y="19.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="30.085" y="19.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="31.085" y="19.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="33.085" y="19.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="34.085" y="19.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="35.085" y="19.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="36.085" y="19.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="40.085" y="19.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="4.085" y="20.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="5.085" y="20.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="10.085" y="20.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="15.085" y="20.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="32.085" y="20.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="34.085" y="20.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="35.085" y="20.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="38.085" y="20.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="5.085" y="21.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="6.085" y="21.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="7.085" y="21.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="8.085" y="21.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="9.085" y="21.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="11.085" y="21.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="30.085" y="21.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="31.085" y="21.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="33.085" y="21.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="34.085" y="21.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="37.085" y="21.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="39.085" y="21.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="5.085" y="22.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="7.085" y="22.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="8.085" y="22.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="9.085" y="22.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="10.085" y="22.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="11.085" y="22.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="13.085" y="22.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="15.085" y="22.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="29.085" y="22.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="31.085" y="22.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="32.085" y="22.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="33.085" y="22.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="35.085" y="22.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="39.085" y="22.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="40.085" y="22.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="6.085" y="23.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="7.085" y="23.085" width="0.83" height="0.83" r)VC_AUTHOR_QR"
        R"VC_AUTHOR_QR(x="0.24" ry="0.24"/>
<rect x="8.085" y="23.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="9.085" y="23.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="12.085" y="23.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="14.085" y="23.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="15.085" y="23.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="16.085" y="23.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="30.085" y="23.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="31.085" y="23.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="37.085" y="23.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="40.085" y="23.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="4.085" y="24.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="6.085" y="24.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="7.085" y="24.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="8.085" y="24.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="9.085" y="24.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="10.085" y="24.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="12.085" y="24.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="13.085" y="24.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="14.085" y="24.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="29.085" y="24.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="30.085" y="24.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="31.085" y="24.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="33.085" y="24.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="34.085" y="24.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="36.085" y="24.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="4.085" y="25.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="5.085" y="25.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="8.085" y="25.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="9.085" y="25.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="13.085" y="25.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="14.085" y="25.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="15.085" y="25.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="16.085" y="25.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="29.085" y="25.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="32.085" y="25.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="33.085" y="25.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="37.085" y="25.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="39.085" y="25.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="5.085" y="26.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="7.085" y="26.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="10.085" y="26.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="11.085" y="26.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="13.085" y="26.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="16.085" y="26.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="29.085" y="26.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="30.085" y="26.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="31.085" y="26.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="32.085" y="26.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="33.085" y="26.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="35.085" y="26.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="36.085" y="26.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="37.085" y="26.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="40.085" y="26.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="4.085" y="27.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="5.085" y="27.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="8.085" y="27.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="9.085" y="27.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="11.085" y="27.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="12.085" y="27.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="29.085" y="27.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="35.085" y="27.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="36.085" y="27.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="39.085" y="27.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="4.085" y="28.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="10.085" y="28.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="12.085" y="28.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="14.085" y="28.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="16.085" y="28.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="30.085" y="28.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="31.085" y="28.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="33.085" y="28.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="38.085" y="28.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="40.085" y="28.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="4.085" y="29.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="6.085" y="29.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="7.085" y="29.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="9.085" y="29.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="12.085" y="29.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="14.085" y="29.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="15.085" y="29.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="16.085" y="29.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="18.085" y="29.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="19.085" y="29.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="22.085" y="29.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="24.085" y="29.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="26.085" y="29.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="28.085" y="29.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="29.085" y="29.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="31.085" y="29.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="32.085" y="29.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="34.085" y="29.085" width="0.83" height="0.83" rx="0.24" ry="0.)VC_AUTHOR_QR"
        R"VC_AUTHOR_QR(24"/>
<rect x="35.085" y="29.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="36.085" y="29.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="38.085" y="29.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="4.085" y="30.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="6.085" y="30.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="8.085" y="30.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="10.085" y="30.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="12.085" y="30.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="15.085" y="30.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="19.085" y="30.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="20.085" y="30.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="23.085" y="30.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="29.085" y="30.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="30.085" y="30.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="33.085" y="30.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="34.085" y="30.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="36.085" y="30.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="37.085" y="30.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="38.085" y="30.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="39.085" y="30.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="40.085" y="30.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="4.085" y="31.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="9.085" y="31.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="17.085" y="31.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="18.085" y="31.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="19.085" y="31.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="22.085" y="31.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="23.085" y="31.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="24.085" y="31.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="25.085" y="31.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="26.085" y="31.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="28.085" y="31.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="30.085" y="31.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="32.085" y="31.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="33.085" y="31.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="35.085" y="31.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="36.085" y="31.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="38.085" y="31.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="40.085" y="31.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="4.085" y="32.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="7.085" y="32.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="10.085" y="32.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="13.085" y="32.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="17.085" y="32.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="18.085" y="32.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="19.085" y="32.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="21.085" y="32.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="23.085" y="32.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="24.085" y="32.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="25.085" y="32.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="26.085" y="32.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="28.085" y="32.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="29.085" y="32.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="30.085" y="32.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="32.085" y="32.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="33.085" y="32.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="34.085" y="32.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="35.085" y="32.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="36.085" y="32.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="37.085" y="32.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="39.085" y="32.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="12.085" y="33.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="13.085" y="33.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="14.085" y="33.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="17.085" y="33.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="18.085" y="33.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="19.085" y="33.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="20.085" y="33.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="24.085" y="33.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="31.085" y="33.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="32.085" y="33.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="36.085" y="33.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="37.085" y="33.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="39.085" y="33.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="14.085" y="34.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="17.085" y="34.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="19.085" y="34.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="22.085" y="34.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="26.085" y="34.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="32.085" y="34.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="34.085" y="34.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="36.085" y="34.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="38.085" y="34.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="39.085" y="34.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="40.085" y="34.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="12.085" y="35.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="13.085" y="35.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="15.085" y="35.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="19.085" y="35.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="24.085" y="35.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="27.085" y="35.085" width="0.83" height="0.83" rx="0.24" ry="0.)VC_AUTHOR_QR"
        R"VC_AUTHOR_QR(24"/>
<rect x="30.085" y="35.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="32.085" y="35.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="36.085" y="35.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="37.085" y="35.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="12.085" y="36.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="13.085" y="36.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="19.085" y="36.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="22.085" y="36.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="24.085" y="36.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="25.085" y="36.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="26.085" y="36.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="27.085" y="36.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="28.085" y="36.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="31.085" y="36.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="32.085" y="36.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="33.085" y="36.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="34.085" y="36.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="35.085" y="36.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="36.085" y="36.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="38.085" y="36.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="39.085" y="36.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="12.085" y="37.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="13.085" y="37.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="15.085" y="37.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="17.085" y="37.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="19.085" y="37.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="20.085" y="37.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="21.085" y="37.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="25.085" y="37.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="29.085" y="37.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="30.085" y="37.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="33.085" y="37.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="34.085" y="37.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="36.085" y="37.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="37.085" y="37.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="12.085" y="38.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="13.085" y="38.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="14.085" y="38.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="15.085" y="38.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="16.085" y="38.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="17.085" y="38.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="22.085" y="38.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="24.085" y="38.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="27.085" y="38.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="28.085" y="38.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="30.085" y="38.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="40.085" y="38.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="14.085" y="39.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="17.085" y="39.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="20.085" y="39.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="22.085" y="39.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="25.085" y="39.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="26.085" y="39.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="27.085" y="39.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="30.085" y="39.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="34.085" y="39.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="36.085" y="39.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="37.085" y="39.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="40.085" y="39.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="12.085" y="40.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="13.085" y="40.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="14.085" y="40.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="18.085" y="40.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="20.085" y="40.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="26.085" y="40.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="27.085" y="40.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="28.085" y="40.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="29.085" y="40.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="31.085" y="40.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="33.085" y="40.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="34.085" y="40.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="36.085" y="40.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="39.085" y="40.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="40.085" y="40.085" width="0.83" height="0.83" rx="0.24" ry="0.24"/>
<rect x="4" y="4" width="7" height="7" rx="0.5" ry="0.5"/>
<rect x="5" y="5" width="5" height="5" rx="0.3" ry="0.3" fill="white"/>
<rect x="6" y="6" width="3" height="3" rx="0.3" ry="0.3"/>
<rect x="4" y="34" width="7" height="7" rx="0.5" ry="0.5"/>
<rect x="5" y="35" width="5" height="5" rx="0.3" ry="0.3" fill="white"/>
<rect x="6" y="36" width="3" height="3" rx="0.3" ry="0.3"/>
<rect x="34" y="4" width="7" height="7" rx="0.5" ry="0.5"/>
<rect x="35" y="5" width="5" height="5" rx="0.3" ry="0.3" fill="white"/>
<rect x="36" y="6" width="3" height="3" rx="0.3" ry="0.3"/>
<rect x="18" y="18" width="9" height="9" rx="1.4" ry="1.4"/>
</g>
<g fill="white">
<svg x="18.8" y="18.8" width="7.4" height="7.4" viewBox="0 0 1024 1024" shape-rendering="geometricPrecision"><path d="M678.115556 361.81333300000006c11.377778 0 22.755556 0 34.133333 2.275556C682.666667 227.55555600000002 534.755556 125.15555599999999 366.364444 125.15555599999999c-188.871111 0-341.333333 127.43111099999999-341.333333 291.271111 0 93.297778 52.337778 170.666667 136.533333 229.831111l-34.133333 102.4 120.60444500000001-59.164445c43.235556 9.102222 77.368889 18.204444 120.604444 18.204445 11.377778 0 20.48 0 31.857778-2.275556-6.826667-22.755556-11.377778-47.786667-11.377778-72.817778 0-147.911111 127.4311109999999)VC_AUTHOR_QR"
        R"VC_AUTHOR_QR(9-270.791111 288.99555599999997-270.791111z m-182.044445-91.022222c25.031111 0 43.235556 15.928889 43.235556 43.235556 0 25.031111-15.928889 43.235556-43.235556 43.235555-25.031111 0-52.337778-18.204444-52.337778-43.235555 0-27.306666999999997 25.031111-43.235556 52.337778-43.235556z m-241.208889 84.195556c-25.031111 0-52.337778-18.204444-52.337778-43.235556 0-25.031111 25.031111-43.235556 52.337778-43.235555 25.031111 0 43.235556 15.928889 43.235556 43.235555s-15.928889 43.235556-43.235556 43.235556z m0 0" fill="white" fill-rule="evenodd"/><path d="M992.1422220000001 630.328889c0-136.533333-136.533333-248.03555600000004-291.271111-248.03555600000004-163.84 0-291.271111 111.502222-291.271111 248.03555600000004s127.43111099999999 248.03555600000004 291.271111 248.035555c34.133333 0 68.266667-9.102222 102.4-18.204444l93.297778 52.337778-25.031111-86.471111c68.266667-50.062222 120.604444-120.604444 120.604444-195.697778z m-386.844444-43.235556c-15.928889 0-34.133333-15.928889-34.133334-34.133333 0-15.928889 18.204444-34.133333 34.133334-34.133333 25.031111 0 43.235556 18.204444 43.235555 34.133333s-15.928889 34.133333-43.235555 34.133333z m188.871111 0c-15.928889 0-34.133333-15.928889-34.133333-34.133333 0-15.928889 18.204444-34.133333 34.133333-34.133333 25.031111 0 43.235556 18.204444 43.235555 34.133333s-18.204444 34.133333-43.235555 34.133333z m0 0" fill="white" fill-rule="evenodd"/></svg>
</g>
</svg>)VC_AUTHOR_QR";
    }
}
