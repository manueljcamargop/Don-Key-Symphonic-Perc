#pragma once

#include "PadDefinitions.h"
#include <juce_gui_basics/juce_gui_basics.h>

namespace donkey
{

namespace palette
{
    inline const juce::Colour bgDark        { 0xFF0E1117 };
    inline const juce::Colour panelBg       { 0xFF161B24 };
    inline const juce::Colour panelElevated { 0xFF1F2633 };
    inline const juce::Colour borderSubtle  { 0xFF313B4F };
    inline const juce::Colour textPrimary   { 0xFFF3EFEA };
    inline const juce::Colour textMuted     { 0xFF9AA5B8 };
    inline const juce::Colour brassGold     { 0xFFE5B454 };
    inline const juce::Colour timpaniAmber  { 0xFFD9873B };
    inline const juce::Colour malletWood    { 0xFFD96A46 };
    inline const juce::Colour metalCyan     { 0xFF56BFD4 };
    inline const juce::Colour crimsonVelvet { 0xFFD6495B };
    inline const juce::Colour chimeEmerald  { 0xFF4EB88A };

    inline juce::Colour getSectionColour(PadSection s)
    {
        switch (s)
        {
            case PadSection::Timpani:   return timpaniAmber;
            case PadSection::Drums:     return crimsonVelvet;
            case PadSection::Cymbals:   return brassGold;
            case PadSection::Triangles: return metalCyan;
            case PadSection::Mallets:   return malletWood;
            case PadSection::Aux:       return chimeEmerald;
        }
        return brassGold;
    }
} // namespace palette

class SymLookAndFeel : public juce::LookAndFeel_V4
{
public:
    SymLookAndFeel()
    {
        setColour(juce::ResizableWindow::backgroundColourId, palette::bgDark);
        setColour(juce::ComboBox::backgroundColourId, palette::panelElevated);
        setColour(juce::ComboBox::textColourId, palette::textPrimary);
        setColour(juce::ComboBox::outlineColourId, palette::borderSubtle);
        setColour(juce::ComboBox::arrowColourId, palette::brassGold);
        setColour(juce::PopupMenu::backgroundColourId, palette::panelBg);
        setColour(juce::PopupMenu::textColourId, palette::textPrimary);
        setColour(juce::PopupMenu::highlightedBackgroundColourId, palette::brassGold.withAlpha(0.25f));
        setColour(juce::TextButton::buttonColourId, palette::panelElevated);
        setColour(juce::TextButton::buttonOnColourId, palette::brassGold);
        setColour(juce::TextButton::textColourOffId, palette::textPrimary);
        setColour(juce::TextButton::textColourOnId, palette::bgDark);
        setColour(juce::Slider::textBoxTextColourId, palette::textPrimary);
        setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    }

    void drawRotarySlider(juce::Graphics& g,
                          int x, int y, int width, int height,
                          float sliderPosProportional,
                          float rotaryStartAngle,
                          float rotaryEndAngle,
                          juce::Slider& slider) override
    {
        const auto bounds = juce::Rectangle<float>(static_cast<float>(x), static_cast<float>(y),
                                                   static_cast<float>(width), static_cast<float>(height)).reduced(4.0f);
        const float radius = juce::jmin(bounds.getWidth(), bounds.getHeight()) * 0.5f;
        const float cx = bounds.getCentreX();
        const float cy = bounds.getCentreY();
        const float angle = rotaryStartAngle + sliderPosProportional * (rotaryEndAngle - rotaryStartAngle);

        const auto accent = slider.findColour(juce::Slider::rotarySliderFillColourId).isTransparent()
            ? palette::brassGold
            : slider.findColour(juce::Slider::rotarySliderFillColourId);

        juce::Path trackArc;
        trackArc.addCentredArc(cx, cy, radius - 2.0f, radius - 2.0f, 0.0f,
                               rotaryStartAngle, rotaryEndAngle, true);
        g.setColour(palette::borderSubtle);
        g.strokePath(trackArc, juce::PathStrokeType(3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        juce::Path valueArc;
        valueArc.addCentredArc(cx, cy, radius - 2.0f, radius - 2.0f, 0.0f,
                               rotaryStartAngle, angle, true);
        g.setColour(accent);
        g.strokePath(valueArc, juce::PathStrokeType(3.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        const float innerR = radius * 0.68f;
        juce::ColourGradient grad(palette::panelElevated.brighter(0.14f), cx, cy - innerR,
                                  palette::bgDark, cx, cy + innerR, false);
        g.setGradientFill(grad);
        g.fillEllipse(cx - innerR, cy - innerR, innerR * 2.0f, innerR * 2.0f);

        g.setColour(palette::borderSubtle.brighter(0.25f));
        g.drawEllipse(cx - innerR, cy - innerR, innerR * 2.0f, innerR * 2.0f, 1.0f);

        juce::Path pointer;
        pointer.addRoundedRectangle(-1.3f, -innerR + 2.5f, 2.6f, innerR * 0.48f, 1.0f);
        pointer.applyTransform(juce::AffineTransform::rotation(angle).translated(cx, cy));
        g.setColour(palette::textPrimary);
        g.fillPath(pointer);
    }
};

} // namespace donkey
