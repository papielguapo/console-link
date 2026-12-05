#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include <ConsoleLinkSkinData.h>
#include <cmath>
namespace consoleSkin
{
inline const juce::Colour background { 0xff181a1d }, panel { 0xff23262b }, recess { 0xff101114 }, edge { 0xff626467 };
inline const juce::Colour text { 0xffd4d8dc }, muted { 0xff97999d }, orange { 0xffffa239 }, cyan { 0xff42b4ff };
inline juce::Font font(float size, bool bold = false) { return juce::Font(juce::FontOptions(juce::Font::getDefaultSansSerifFontName(), size, bold ? juce::Font::bold : juce::Font::plain)); }
inline const juce::Image& artwork()
{
    static const auto image = []
    {
        const auto decoded = juce::ImageFileFormat::loadFrom(ConsoleLinkSkinData::HeatMetal_jpg, ConsoleLinkSkinData::HeatMetal_jpgSize);
        juce::Image software(juce::Image::RGB, decoded.getWidth(), decoded.getHeight(), false, juce::SoftwareImageType());
        juce::Graphics graphics(software); graphics.drawImageAt(decoded, 0, 0);
        return software;
    }();
    return image;
}
inline juce::Colour groupColour(int group)
{
    constexpr juce::uint32 colours[] { 0xff50565c, 0xffffa239, 0xff55b8d2, 0xff79be81, 0xffbe94d7, 0xffdf7e75, 0xffd6c878, 0xff7c9fe2, 0xffd494ba };
    return juce::Colour(colours[juce::jlimit(0, 8, group)]);
}
inline void metalPanel(juce::Graphics& g, juce::Rectangle<float> r)
{
    juce::Graphics::ScopedSaveState saved(g);
    juce::Path clip; clip.addRoundedRectangle(r, 7); g.reduceClipRegion(clip);
    g.setImageResamplingQuality(juce::Graphics::highResamplingQuality);
    g.drawImage(artwork().getClippedImage({ 100, 305, 1300, 70 }), r);
    g.setColour(juce::Colours::black.withAlpha(0.42f)); g.fillRect(r);
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xff77797b), r.getX(), r.getY(), juce::Colour(0xff242527), r.getX(), r.getBottom(), false));
    g.drawRoundedRectangle(r.reduced(0.6f), 7, 1.2f);
    g.setColour(juce::Colours::black.withAlpha(0.8f)); g.drawRoundedRectangle(r.reduced(2), 5, 1.5f);
}
class Look final : public juce::LookAndFeel_V4
{
public:
    Look()
    {
        setColour(juce::ComboBox::textColourId, text); setColour(juce::ComboBox::backgroundColourId, recess);
        setColour(juce::PopupMenu::backgroundColourId, panel); setColour(juce::PopupMenu::textColourId, text);
        setColour(juce::PopupMenu::highlightedBackgroundColourId, orange.withAlpha(0.2f));
        setColour(juce::PopupMenu::highlightedTextColourId, orange);
        setColour(juce::Slider::textBoxTextColourId, orange); setColour(juce::Slider::textBoxBackgroundColourId, recess);
        setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
        setColour(juce::TooltipWindow::backgroundColourId, recess); setColour(juce::TooltipWindow::textColourId, text);
        setColour(juce::TooltipWindow::outlineColourId, edge);
    }
    void drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height, float pos, float start, float end, juce::Slider& slider) override
    {
        const auto bounds = juce::Rectangle<float>(static_cast<float>(x), static_cast<float>(y), static_cast<float>(width), static_cast<float>(height));
        const auto c = bounds.getCentre(); const float d = juce::jmin(bounds.getWidth(), bounds.getHeight());
        const auto effective = slider.getProperties().getWithDefault("effectiveValue", slider.getValue());
        const float displayPos = static_cast<float>(slider.valueToProportionOfLength(static_cast<double>(effective)));
        juce::ignoreUnused(pos);
        const float radius = d * 0.32f, ring = d * 0.395f, angle = start + displayPos * (end - start);
        const float alpha = slider.isEnabled() ? 1.0f : 0.35f;
        for (int i = 0; i <= 20; ++i)
        {
            const float a = start + static_cast<float>(i) / 20 * (end - start);
            g.setColour(muted.withAlpha((i % 5 == 0 ? 0.9f : 0.45f) * alpha));
            g.drawLine(c.x + std::sin(a) * d * 0.44f, c.y - std::cos(a) * d * 0.44f, c.x + std::sin(a) * d * 0.48f, c.y - std::cos(a) * d * 0.48f, 1.1f);
        }
        juce::Path track; track.addCentredArc(c.x, c.y, ring, ring, 0, start, end, true);
        g.setColour(recess); g.strokePath(track, juce::PathStrokeType(6));
        const float middle = slider.getMinimum() < 0 ? (start + end) * 0.5f : start;
        juce::Path arc; arc.addCentredArc(c.x, c.y, ring, ring, 0, juce::jmin(middle, angle), juce::jmax(middle, angle), true);
        const auto accent = slider.getValue() < -0.05 ? cyan : orange;
        g.setColour(accent.withAlpha(0.13f * alpha)); g.strokePath(arc, juce::PathStrokeType(8));
        g.setColour(accent.withAlpha(alpha)); g.strokePath(arc, juce::PathStrokeType(3.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour(juce::Colours::black.withAlpha(0.8f)); g.fillEllipse(c.x - radius - 1, c.y - radius + 1, radius * 2 + 2, radius * 2 + 2);
        juce::Graphics::ScopedSaveState cap(g);
        g.addTransform(juce::AffineTransform::rotation(angle - juce::MathConstants<float>::twoPi - juce::degreesToRadians(24.0f), c.x, c.y));
        juce::Path circle; circle.addEllipse(c.x - radius, c.y - radius, 2 * radius, 2 * radius); g.reduceClipRegion(circle);
        g.setOpacity(alpha); g.setImageResamplingQuality(juce::Graphics::highResamplingQuality);
        g.drawImage(artwork().getClippedImage({568, 694, 368, 368}), {c.x - radius, c.y - radius, 2 * radius, 2 * radius});
    }
    void drawToggleButton(juce::Graphics& g, juce::ToggleButton& button, bool highlighted, bool down) override
    {
        const auto r = button.getLocalBounds().toFloat().reduced(1);
        const bool on = button.getToggleState(); const float alpha = button.isEnabled() ? 1.0f : 0.35f;
        g.setGradientFill(juce::ColourGradient(juce::Colour(down ? 0xff202023 : 0xff424245), r.getX(), r.getY(), juce::Colour(0xff242426), r.getX(), r.getBottom(), false));
        g.fillRoundedRectangle(r, 4); g.setColour((on ? orange : edge).withAlpha(alpha)); g.drawRoundedRectangle(r, 4, 1);
        g.setColour(recess); g.fillRoundedRectangle(6, r.getCentreY() - 4, 3, 8, 1);
        if (on) { g.setColour(orange.withAlpha(alpha)); g.fillRoundedRectangle(6.5f, r.getCentreY() - 3.5f, 2, 7, 1); }
        g.setColour((on || highlighted ? text : muted).withAlpha(alpha));
        g.setFont(font(button.getComponentID() == "heatAutoGain" ? 9.5f : 12.0f, true));
        g.drawText(button.getButtonText(), r.withTrimmedLeft(11), juce::Justification::centred);
    }
    void drawButtonText(juce::Graphics& g, juce::TextButton& button, bool, bool) override
    {
        g.setColour(text); g.setFont(font(12, true)); g.drawText(button.getButtonText(), button.getLocalBounds(), juce::Justification::centred);
    }
    void drawCornerResizer(juce::Graphics& g, int width, int height, bool, bool) override
    {
        g.setColour(muted.withAlpha(0.65f));
        for (int i = 1; i <= 3; ++i)
            g.drawLine(static_cast<float>(width - 2 - i * 3), static_cast<float>(height - 2),
                       static_cast<float>(width - 2), static_cast<float>(height - 2 - i * 3), 1);
    }
    juce::Font getComboBoxFont(juce::ComboBox& box) override { return font(box.getComponentID() == "channelId" ? 20.0f : 14.0f, true); }
    void drawComboBox(juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox&) override
    {
        const auto r = juce::Rectangle<float>(0, 0, static_cast<float>(w), static_cast<float>(h)).reduced(0.5f);
        g.setColour(recess); g.fillRoundedRectangle(r, 3); g.setColour(edge.withAlpha(0.65f)); g.drawRoundedRectangle(r, 3, 1);
        const float cx = static_cast<float>(w) - 9, cy = static_cast<float>(h) * 0.5f;
        juce::Path arrow; arrow.startNewSubPath(cx - 2, cy - 1); arrow.lineTo(cx, cy + 1); arrow.lineTo(cx + 2, cy - 1);
        g.setColour(muted); g.strokePath(arrow, juce::PathStrokeType(1));
    }
    void positionComboBoxText(juce::ComboBox& box, juce::Label& label) override
    {
        label.setBounds(4, 1, box.getWidth() - 18, box.getHeight() - 2); label.setFont(getComboBoxFont(box)); label.setJustificationType(juce::Justification::centred);
    }
};
}
