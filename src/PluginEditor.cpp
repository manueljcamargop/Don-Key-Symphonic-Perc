#include "PluginEditor.h"
#include "BinaryData.h"
#include <algorithm>
#include <cmath>

namespace donkey
{

//==============================================================================
void DonKeySymphonicAudioProcessorEditor::drawAspectFillImage(juce::Graphics& g,
                                                              const juce::Image& img,
                                                              juce::Rectangle<float> target,
                                                              float cornerRadius,
                                                              float alpha)
{
    if (!img.isValid() || target.getWidth() <= 1.0f || target.getHeight() <= 1.0f)
        return;

    juce::Graphics::ScopedSaveState saved(g);
    juce::Path clip;
    clip.addRoundedRectangle(target, cornerRadius);
    g.reduceClipRegion(clip);

    const float iw = static_cast<float>(img.getWidth());
    const float ih = static_cast<float>(img.getHeight());
    const float scale = std::max(target.getWidth() / iw, target.getHeight() / ih);
    const float dw = iw * scale;
    const float dh = ih * scale;
    const float dx = target.getCentreX() - dw * 0.5f;
    const float dy = target.getCentreY() - dh * 0.5f;

    g.setOpacity(alpha);
    g.drawImage(img, dx, dy, dw, dh, 0, 0, img.getWidth(), img.getHeight());
}

//==============================================================================
InstrumentSelectorButton::InstrumentSelectorButton(int presetIdx,
                                                   const juce::String& titleText,
                                                   const juce::String& subText,
                                                   juce::Colour accentCol)
    : presetIndex(presetIdx), title(titleText), subtitle(subText), accent(accentCol)
{
    setRepaintsOnMouseActivity(true);
    setMouseCursor(juce::MouseCursor::PointingHandCursor);
}

void InstrumentSelectorButton::setSelected(bool shouldBeSelected)
{
    if (selected != shouldBeSelected)
    {
        selected = shouldBeSelected;
        repaint();
    }
}

void InstrumentSelectorButton::setThumbnail(const juce::Image& img)
{
    thumbnail = img;
    repaint();
}

void InstrumentSelectorButton::setUiScale(float scale)
{
    uiScale = scale;
    repaint();
}

void InstrumentSelectorButton::mouseDown(const juce::MouseEvent&)
{
    if (onClick)
        onClick(presetIndex);
}

void InstrumentSelectorButton::paint(juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat().reduced(2.0f, 1.5f);
    const float radius = 7.0f * uiScale;

    auto bg = selected ? palette::panelElevated.brighter(0.14f)
                       : (isMouseOver() ? palette::panelElevated.withAlpha(0.85f) : palette::bgDark.withAlpha(0.75f));
    g.setColour(bg);
    g.fillRoundedRectangle(bounds, radius);

    if (selected)
    {
        g.setColour(accent.withAlpha(0.22f));
        g.fillRoundedRectangle(bounds, radius);
    }

    // Left accent bar
    auto stripe = bounds.withWidth(3.5f * uiScale).reduced(0.0f, 5.0f * uiScale);
    g.setColour(selected ? accent : accent.withAlpha(0.45f));
    g.fillRoundedRectangle(stripe, 2.0f);

    g.setColour(selected ? accent : (isMouseOver() ? palette::borderSubtle.brighter(0.3f) : palette::borderSubtle.withAlpha(0.65f)));
    g.drawRoundedRectangle(bounds, radius, selected ? 1.5f : 1.0f);

    auto inner = bounds.reduced(7.0f * uiScale, 5.0f * uiScale);
    inner.removeFromLeft(3.0f * uiScale);

    // Photorealistic mini thumbnail on the left of each instrument button
    const float thumbW = juce::jmax(34.0f, inner.getHeight() * 1.25f);
    auto thumbRect = inner.removeFromLeft(thumbW);
    if (thumbnail.isValid())
    {
        DonKeySymphonicAudioProcessorEditor::drawAspectFillImage(
            g, thumbnail, thumbRect, 5.0f * uiScale, selected ? 1.0f : 0.78f);
        g.setColour(selected ? accent.withAlpha(0.8f) : palette::borderSubtle);
        g.drawRoundedRectangle(thumbRect, 5.0f * uiScale, 1.0f);
    }

    inner.removeFromLeft(8.0f * uiScale);

    auto titleRect = inner.removeFromTop(inner.getHeight() * 0.56f);
    g.setColour(selected ? palette::textPrimary : palette::textPrimary.withAlpha(0.88f));
    g.setFont(juce::Font(juce::FontOptions(12.2f * uiScale, juce::Font::bold)));
    g.drawText(title, titleRect.toNearestInt(), juce::Justification::bottomLeft, true);

    g.setColour(selected ? accent : palette::textMuted);
    g.setFont(juce::Font(juce::FontOptions(10.0f * uiScale, selected ? juce::Font::bold : juce::Font::plain)));
    g.drawText(subtitle, inner.toNearestInt(), juce::Justification::topLeft, true);
}

//==============================================================================
SymPadComponent::SymPadComponent(int idx, const PadDef& def)
    : padIndex(idx), padDef(def)
{
    setRepaintsOnMouseActivity(true);
}

void SymPadComponent::setPadDefinition(const PadDef& def)
{
    padDef = def;
    repaint();
}

void SymPadComponent::setThumbnail(const juce::Image& img)
{
    thumbnail = img;
    repaint();
}

void SymPadComponent::setUiScale(float scale)
{
    uiScale = scale;
    repaint();
}

void SymPadComponent::setSelected(bool shouldBeSelected)
{
    if (selected != shouldBeSelected)
    {
        selected = shouldBeSelected;
        repaint();
    }
}

void SymPadComponent::triggerFlash(float intensity)
{
    flashLevel = std::max(flashLevel, juce::jlimit(0.25f, 1.0f, intensity));
    repaint();
}

void SymPadComponent::decayFlash()
{
    if (flashLevel > 0.01f)
    {
        flashLevel *= 0.72f;
        if (flashLevel < 0.02f)
            flashLevel = 0.0f;
        repaint();
    }
}

void SymPadComponent::setCustomSampleLabel(const juce::String& name)
{
    if (customLabel != name)
    {
        customLabel = name;
        repaint();
    }
}

void SymPadComponent::mouseDown(const juce::MouseEvent& e)
{
    const float yRatio = 1.0f - juce::jlimit(0.0f, 1.0f, static_cast<float>(e.y) / static_cast<float>(std::max(1, getHeight())));
    const float velocity = juce::jlimit(0.42f, 1.0f, 0.96f - yRatio * 0.44f);
    triggerFlash(velocity);

    if (onTriggered)
        onTriggered(padIndex, velocity);
}

void SymPadComponent::paint(juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat().reduced(2.5f);
    const auto accent = palette::getSectionColour(padDef.section);
    const float radius = 8.0f * uiScale;

    if (thumbnail.isValid())
    {
        DonKeySymphonicAudioProcessorEditor::drawAspectFillImage(
            g, thumbnail, bounds, radius, isMouseOver() ? 0.44f : 0.32f);
    }

    auto overlay = isMouseOver() ? palette::panelElevated.withAlpha(0.60f)
                                 : palette::bgDark.withAlpha(0.68f);
    if (flashLevel > 0.01f)
        overlay = overlay.interpolatedWith(accent.withAlpha(0.84f), flashLevel * 0.62f);

    g.setColour(overlay);
    g.fillRoundedRectangle(bounds, radius);

    juce::ColourGradient grad(juce::Colours::transparentBlack, bounds.getX(), bounds.getY(),
                              palette::bgDark.withAlpha(0.56f), bounds.getX(), bounds.getBottom(), false);
    g.setGradientFill(grad);
    g.fillRoundedRectangle(bounds, radius);

    auto stripe = bounds.withHeight(3.5f * uiScale).reduced(7.0f * uiScale, 0.0f);
    g.setColour(accent.withAlpha(0.85f + 0.15f * flashLevel));
    g.fillRoundedRectangle(stripe, 2.0f);

    if (selected)
    {
        g.setColour(palette::brassGold);
        g.drawRoundedRectangle(bounds, radius, 2.0f);
    }
    else
    {
        g.setColour(palette::borderSubtle.brighter(0.20f).interpolatedWith(accent, flashLevel * 0.85f));
        g.drawRoundedRectangle(bounds, radius, 1.15f);
    }

    const bool compact = getHeight() < 68;
    auto inner = bounds.reduced(8.0f * uiScale, (compact ? 4.5f : 7.5f) * uiScale);

    auto topRow = inner.removeFromTop((compact ? 13.0f : 15.5f) * uiScale);
    g.setColour(palette::textPrimary.withAlpha(0.76f));
    g.setFont(juce::Font(juce::FontOptions((compact ? 9.5f : 10.5f) * uiScale, juce::Font::bold)));
    g.drawText(padDef.noteLabel, topRow, juce::Justification::centredLeft, false);

    if (padDef.chokeGroup > 0)
    {
        g.setColour(accent);
        g.drawText("M" + juce::String(padDef.chokeGroup), topRow, juce::Justification::centredRight, false);
    }

    g.setColour(palette::textPrimary);
    g.setFont(juce::Font(juce::FontOptions((compact ? 11.5f : 13.0f) * uiScale, juce::Font::bold)));
    g.drawFittedText(padDef.displayName, inner.toNearestInt(), juce::Justification::centredLeft, 2);

    if (customLabel.isNotEmpty() && !compact)
    {
        auto bot = inner.removeFromBottom(13.0f * uiScale);
        g.setColour(palette::brassGold);
        g.setFont(juce::Font(juce::FontOptions(9.5f * uiScale)));
        g.drawText("WAV: " + customLabel, bot, juce::Justification::centredLeft, true);
    }
}

//==============================================================================
ConcertKeyboardComponent::ConcertKeyboardComponent()
{
    keyFlash.fill(0.0f);
}

bool ConcertKeyboardComponent::isBlackKey(int midiNote)
{
    const int pc = midiNote % 12;
    return pc == 1 || pc == 3 || pc == 6 || pc == 8 || pc == 10;
}

void ConcertKeyboardComponent::setPlayableRange(int lowMidi, int highMidi, int rollLowMidi, int rollHighMidi, juce::Colour accent)
{
    playableLow = lowMidi;
    playableHigh = highMidi;
    rollLow = rollLowMidi;
    rollHigh = rollHighMidi;
    accentColour = accent;
    repaint();
}

void ConcertKeyboardComponent::triggerNoteFlash(int midiNote, float intensity)
{
    if (midiNote < 0 || midiNote >= 128)
        return;
    keyFlash[static_cast<size_t>(midiNote)] = std::max(keyFlash[static_cast<size_t>(midiNote)], juce::jlimit(0.25f, 1.0f, intensity));
    repaint();
}

void ConcertKeyboardComponent::decayFlashes()
{
    bool changed = false;
    for (float& f : keyFlash)
    {
        if (f > 0.01f)
        {
            f *= 0.74f;
            if (f < 0.02f)
                f = 0.0f;
            changed = true;
        }
    }
    if (changed)
        repaint();
}

int ConcertKeyboardComponent::findMidiNoteAt(juce::Point<int> pos) const
{
    const auto bounds = getLocalBounds().toFloat().reduced(2.0f);
    if (!bounds.contains(pos.toFloat()))
        return -1;

    int numWhites = 0;
    for (int n = minDisplayMidi; n <= maxDisplayMidi; ++n)
        if (!isBlackKey(n))
            ++numWhites;
    if (numWhites <= 0)
        return -1;

    const float whiteW = bounds.getWidth() / static_cast<float>(numWhites);
    const float blackH = bounds.getHeight() * 0.62f;

    if (static_cast<float>(pos.y) <= bounds.getY() + blackH)
    {
        int wIdx = 0;
        for (int n = minDisplayMidi; n <= maxDisplayMidi; ++n)
        {
            if (!isBlackKey(n))
            {
                ++wIdx;
                continue;
            }
            const float bx = bounds.getX() + (static_cast<float>(wIdx) - 0.34f) * whiteW;
            const float bw = whiteW * 0.68f;
            if (static_cast<float>(pos.x) >= bx && static_cast<float>(pos.x) <= bx + bw)
                return n;
        }
    }

    int wIdx = 0;
    for (int n = minDisplayMidi; n <= maxDisplayMidi; ++n)
    {
        if (isBlackKey(n))
            continue;
        const float wx = bounds.getX() + static_cast<float>(wIdx) * whiteW;
        if (static_cast<float>(pos.x) >= wx && static_cast<float>(pos.x) <= wx + whiteW)
            return n;
        ++wIdx;
    }

    return -1;
}

void ConcertKeyboardComponent::mouseDown(const juce::MouseEvent& e)
{
    const int note = findMidiNoteAt(e.getPosition());
    if (note >= 0)
    {
        const float vel = juce::jlimit(0.40f, 1.0f, static_cast<float>(e.y) / static_cast<float>(std::max(1, getHeight())));
        activeMouseNote = note;
        triggerNoteFlash(note, vel);
        if (onNoteOn)
            onNoteOn(note, vel);
    }
}

void ConcertKeyboardComponent::mouseDrag(const juce::MouseEvent& e)
{
    const int note = findMidiNoteAt(e.getPosition());
    if (note != activeMouseNote)
    {
        if (activeMouseNote >= 0 && onNoteOff)
            onNoteOff(activeMouseNote);
        activeMouseNote = note;
        if (note >= 0)
        {
            const float vel = juce::jlimit(0.40f, 1.0f, static_cast<float>(e.y) / static_cast<float>(std::max(1, getHeight())));
            triggerNoteFlash(note, vel);
            if (onNoteOn)
                onNoteOn(note, vel);
        }
    }
}

void ConcertKeyboardComponent::mouseUp(const juce::MouseEvent&)
{
    if (activeMouseNote >= 0 && onNoteOff)
        onNoteOff(activeMouseNote);
    activeMouseNote = -1;
}

void ConcertKeyboardComponent::paint(juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat().reduced(2.0f);
    g.setColour(palette::bgDark);
    g.fillRoundedRectangle(bounds, 6.0f);

    int numWhites = 0;
    for (int n = minDisplayMidi; n <= maxDisplayMidi; ++n)
        if (!isBlackKey(n))
            ++numWhites;
    if (numWhites <= 0)
        return;

    const float whiteW = bounds.getWidth() / static_cast<float>(numWhites);
    const float blackH = bounds.getHeight() * 0.62f;

    int wIdx = 0;
    for (int n = minDisplayMidi; n <= maxDisplayMidi; ++n)
    {
        if (isBlackKey(n))
            continue;

        const juce::Rectangle<float> r(bounds.getX() + static_cast<float>(wIdx) * whiteW,
                                       bounds.getY(),
                                       whiteW - 0.8f,
                                       bounds.getHeight());

        const bool inMain = (n >= playableLow && n <= playableHigh);
        const bool inRoll = (rollLow >= 0 && n >= rollLow && n <= rollHigh);
        const float flash = keyFlash[static_cast<size_t>(n)];

        juce::Colour keyCol = inMain ? juce::Colour(0xFFEBE7DF)
                            : (inRoll ? juce::Colour(0xFFF3DEC0) : juce::Colour(0xFF3E4554));

        if (flash > 0.01f)
            keyCol = keyCol.interpolatedWith(inRoll ? palette::crimsonVelvet : accentColour, 0.72f * flash);

        g.setColour(keyCol);
        g.fillRoundedRectangle(r, 2.0f);

        if (inMain || inRoll)
        {
            g.setColour((inRoll ? palette::crimsonVelvet : accentColour).withAlpha(0.80f));
            g.fillRect(r.withHeight(3.5f));
        }

        if (n % 12 == 0)
        {
            g.setColour(inMain || inRoll ? juce::Colour(0xFF22252A) : palette::textMuted);
            g.setFont(juce::Font(juce::FontOptions(juce::jlimit(8.0f, 12.0f, whiteW * 0.48f), juce::Font::bold)));
            g.drawText("C" + juce::String(n / 12 - 1),
                       r.withTrimmedTop(r.getHeight() - 16.0f).toNearestInt(),
                       juce::Justification::centred, false);
        }

        ++wIdx;
    }

    wIdx = 0;
    for (int n = minDisplayMidi; n <= maxDisplayMidi; ++n)
    {
        if (!isBlackKey(n))
        {
            ++wIdx;
            continue;
        }

        const juce::Rectangle<float> r(bounds.getX() + (static_cast<float>(wIdx) - 0.34f) * whiteW,
                                       bounds.getY(),
                                       whiteW * 0.68f,
                                       blackH);

        const bool inMain = (n >= playableLow && n <= playableHigh);
        const bool inRoll = (rollLow >= 0 && n >= rollLow && n <= rollHigh);
        const float flash = keyFlash[static_cast<size_t>(n)];

        juce::Colour keyCol = (inMain || inRoll) ? juce::Colour(0xFF151820) : juce::Colour(0xFF282E3A);
        if (flash > 0.01f)
            keyCol = keyCol.interpolatedWith(inRoll ? palette::crimsonVelvet : accentColour, 0.82f * flash);

        g.setColour(keyCol);
        g.fillRoundedRectangle(r, 2.0f);
        g.setColour(palette::bgDark);
        g.drawRoundedRectangle(r, 2.0f, 0.8f);
    }

    g.setColour(palette::borderSubtle);
    g.drawRoundedRectangle(bounds, 6.0f, 1.0f);
}

//==============================================================================
void StereoMeterComponent::setLevels(float l, float r)
{
    levelL = juce::jlimit(0.0f, 1.0f, l);
    levelR = juce::jlimit(0.0f, 1.0f, r);
    repaint();
}

void StereoMeterComponent::paint(juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat();
    g.setColour(palette::bgDark);
    g.fillRoundedRectangle(bounds, 4.0f);
    g.setColour(palette::borderSubtle);
    g.drawRoundedRectangle(bounds, 4.0f, 1.0f);

    auto inner = bounds.reduced(3.0f);
    const float barH = (inner.getHeight() - 2.0f) * 0.5f;

    auto drawChannel = [&](juce::Rectangle<float> r, float lvl) {
        g.setColour(palette::panelBg);
        g.fillRoundedRectangle(r, 2.0f);
        const float w = r.getWidth() * std::sqrt(lvl);
        if (w > 1.0f)
        {
            juce::Colour c = lvl > 0.88f ? palette::crimsonVelvet
                           : (lvl > 0.65f ? palette::brassGold : palette::metalCyan);
            g.setColour(c);
            g.fillRoundedRectangle(r.withWidth(w), 2.0f);
        }
    };

    drawChannel(inner.removeFromTop(barH), levelL);
    inner.removeFromTop(2.0f);
    drawChannel(inner.removeFromTop(barH), levelR);
}

//==============================================================================
void DonKeySymphonicAudioProcessorEditor::RotaryKnob::init(juce::Component& parent,
                                                           const juce::String& title,
                                                           juce::Colour accent)
{
    slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 56, 15);
    slider.setColour(juce::Slider::rotarySliderFillColourId, accent);
    parent.addAndMakeVisible(slider);

    label.setText(title, juce::dontSendNotification);
    label.setJustificationType(juce::Justification::centred);
    label.setColour(juce::Label::textColourId, palette::textMuted);
    label.setFont(juce::Font(juce::FontOptions(11.0f, juce::Font::bold)));
    parent.addAndMakeVisible(label);
}

void DonKeySymphonicAudioProcessorEditor::RotaryKnob::layout(juce::Rectangle<int> area, float scale)
{
    const int labelH = juce::roundToInt(14.0f * scale);
    label.setFont(juce::Font(juce::FontOptions(juce::jlimit(9.5f, 14.0f, 11.0f * scale), juce::Font::bold)));
    label.setBounds(area.removeFromTop(labelH));
    slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false,
                           juce::roundToInt(54.0f * scale),
                           juce::roundToInt(15.0f * scale));
    slider.setBounds(area);
}

//==============================================================================
DonKeySymphonicAudioProcessorEditor::DonKeySymphonicAudioProcessorEditor(DonKeySymphonicAudioProcessor& p)
    : AudioProcessorEditor(&p),
      audioProcessor(p),
      padDefs(p.getSamplerEngine().getPadDefinitions()),
      lastPresetRevision(p.getPresetRevision())
{
    setLookAndFeel(&lookAndFeel);

    for (int i = 0; i < DonKeySamples::namedResourceListSize; ++i)
    {
        const juce::String origName(DonKeySamples::originalFilenames[i]);
        int sz = 0;
        const char* data = DonKeySamples::getNamedResource(DonKeySamples::namedResourceList[i], sz);
        if (data == nullptr || sz <= 0)
            continue;

        if (origName == "don-key-icon-256.png")
            brandLogo = juce::ImageCache::getFromMemory(data, static_cast<size_t>(sz));
        else if (origName.endsWithIgnoreCase(".jpg"))
            instrumentImages[origName.toStdString()] = juce::ImageCache::getFromMemory(data, static_cast<size_t>(sz));
    }

    // Header transport & global controls
    auditionButton.setClickingTogglesState(true);
    auditionButton.setToggleState(audioProcessor.isAuditionPlaying(), juce::dontSendNotification);
    auditionButton.setColour(juce::TextButton::buttonOnColourId, palette::crimsonVelvet);
    auditionButton.setColour(juce::TextButton::textColourOnId, palette::textPrimary);
    auditionButton.onClick = [this] {
        const bool play = auditionButton.getToggleState();
        audioProcessor.setAuditionPlaying(play);
        auditionButton.setButtonText(play ? "STOP" : "AUDICION");
    };
    auditionButton.setButtonText(audioProcessor.isAuditionPlaying() ? "STOP" : "AUDICION");
    addAndMakeVisible(auditionButton);

    patternCombo.addItemList({ "Sinfonia Clasica", "Marcha & Scherzo", "Fanfarria de Sala" }, 1);
    addAndMakeVisible(patternCombo);
    patternAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
        audioProcessor.getAPVTS(), "audition_pattern", patternCombo);

    bpmSlider.setSliderStyle(juce::Slider::LinearHorizontal);
    bpmSlider.setTextBoxStyle(juce::Slider::TextBoxRight, false, 44, 20);
    addAndMakeVisible(bpmSlider);
    bpmAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        audioProcessor.getAPVTS(), "audition_bpm", bpmSlider);

    bpmLabel.setText("BPM", juce::dontSendNotification);
    bpmLabel.setColour(juce::Label::textColourId, palette::textMuted);
    bpmLabel.setFont(juce::Font(juce::FontOptions(11.0f, juce::Font::bold)));
    addAndMakeVisible(bpmLabel);

    midiModeLabel.setText("MIDI", juce::dontSendNotification);
    midiModeLabel.setColour(juce::Label::textColourId, palette::textMuted);
    midiModeLabel.setFont(juce::Font(juce::FontOptions(11.0f, juce::Font::bold)));
    addAndMakeVisible(midiModeLabel);

    midiModeCombo.addItemList({ "Dual (Pads + GM)", "Pads (C1-G2)", "GM Orquesta" }, 1);
    addAndMakeVisible(midiModeCombo);
    midiModeAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
        audioProcessor.getAPVTS(), "midi_mode", midiModeCombo);

    addAndMakeVisible(outputMeter);

    aboutButton.setColour(juce::TextButton::buttonColourId, palette::panelElevated);
    aboutButton.setColour(juce::TextButton::textColourOffId, palette::brassGold);
    aboutButton.onClick = [this] {
        aboutPanel.setVisible(true);
        aboutPanel.toFront(true);
    };
    addAndMakeVisible(aboutButton);

    // Left Instrument Selector Rail (9 instruments, similar to Don-Key-Strings)
    leftRailLabel.setText("INSTRUMENTOS", juce::dontSendNotification);
    leftRailLabel.setColour(juce::Label::textColourId, palette::brassGold);
    leftRailLabel.setFont(juce::Font(juce::FontOptions(11.5f, juce::Font::bold)));
    addAndMakeVisible(leftRailLabel);

    struct LeftBtnMeta { const char* title; const char* sub; PadSection sec; };
    const std::array<LeftBtnMeta, kNumPresets> btnMeta {{
        { "Orquesta Sinfonica",  "Kit Completo • 20 Pads",  PadSection::Drums },
        { "Triangulos y Platos", "Efectos • 20 Pads",       PadSection::Triangles },
        { "Timbales (Timpani)",  "C2-C4 Golpes + Redobles", PadSection::Timpani },
        { "Xilofono (Dura)",     "F3-C7 • Brillante",       PadSection::Mallets },
        { "Xilofono (Media)",    "F3-C7 • Calido",          PadSection::Mallets },
        { "Marimba Sinfonica",   "F1-C6 • 5 Octavas",       PadSection::Mallets },
        { "Glockenspiel",        "G4-C7 • Carillon",        PadSection::Triangles },
        { "Vibrafono",           "F2-E5 • Expresivo",       PadSection::Aux },
        { "Campanas Tubulares",  "C3-F5 • Chimes",          PadSection::Cymbals }
    }};

    for (int i = 0; i < kNumPresets; ++i)
    {
        const auto preset = static_cast<KitPreset>(i);
        const auto& m = btnMeta[static_cast<size_t>(i)];
        auto btn = std::make_unique<InstrumentSelectorButton>(
            i, m.title, m.sub, palette::getSectionColour(m.sec));
        btn->setThumbnail(getImageForPreset(preset));
        btn->onClick = [this](int idx) {
            audioProcessor.selectPreset(idx, true);
            syncFromPresetRevision();
        };
        addAndMakeVisible(*btn);
        instrumentButtons[static_cast<size_t>(i)] = std::move(btn);
    }

    // 20 Pads
    for (int i = 0; i < kNumTotalPads; ++i)
    {
        auto pad = std::make_unique<SymPadComponent>(i, padDefs[static_cast<size_t>(i)]);
        pad->setThumbnail(getImageForPad(padDefs[static_cast<size_t>(i)]));
        pad->onTriggered = [this](int idx, float vel) {
            selectPad(idx);
            audioProcessor.triggerPadFromUI(idx, vel);
        };
        addAndMakeVisible(*pad);
        padComponents[static_cast<size_t>(i)] = std::move(pad);
    }

    stageTitleLabel.setFont(juce::Font(juce::FontOptions(24.0f, juce::Font::bold)));
    stageTitleLabel.setColour(juce::Label::textColourId, palette::textPrimary);
    addChildComponent(stageTitleLabel);

    stageSubtitleLabel.setFont(juce::Font(juce::FontOptions(13.0f, juce::Font::bold)));
    stageSubtitleLabel.setColour(juce::Label::textColourId, palette::brassGold);
    addChildComponent(stageSubtitleLabel);

    concertKeyboard.onNoteOn = [this](int note, float vel) {
        audioProcessor.triggerMidiNoteFromUI(note, vel);
    };
    concertKeyboard.onNoteOff = [this](int note) {
        audioProcessor.releaseMidiNoteFromUI(note);
    };
    addAndMakeVisible(concertKeyboard);

    inspectorTitleLabel.setFont(juce::Font(juce::FontOptions(14.5f, juce::Font::bold)));
    inspectorTitleLabel.setColour(juce::Label::textColourId, palette::textPrimary);
    addAndMakeVisible(inspectorTitleLabel);

    inspectorSubtitleLabel.setFont(juce::Font(juce::FontOptions(11.0f)));
    inspectorSubtitleLabel.setColour(juce::Label::textColourId, palette::textMuted);
    addAndMakeVisible(inspectorSubtitleLabel);

    padTuneKnob.init(*this, "Afinacion (st)", palette::brassGold);
    padGainKnob.init(*this, "Nivel (dB)", palette::timpaniAmber);
    padPanKnob.init(*this, "Paneo", palette::metalCyan);
    padDecayKnob.init(*this, "Decay", palette::malletWood);
    padReverbKnob.init(*this, "Envio Hall", palette::chimeEmerald);

    loadWavButton.onClick = [this] { openCustomSampleChooser(); };
    addAndMakeVisible(loadWavButton);

    resetPadButton.onClick = [this] {
        audioProcessor.resetPadToDefault(selectedPadIndex);
        refreshInspectorInfo();
    };
    addAndMakeVisible(resetPadButton);

    masterTitleLabel.setText("SALA SINFONICA MASTER", juce::dontSendNotification);
    masterTitleLabel.setFont(juce::Font(juce::FontOptions(13.0f, juce::Font::bold)));
    masterTitleLabel.setColour(juce::Label::textColourId, palette::brassGold);
    addAndMakeVisible(masterTitleLabel);

    masterGainKnob.init(*this, "Master (dB)", palette::brassGold);
    masterPunchKnob.init(*this, "Cuerpo", palette::crimsonVelvet);
    masterToneKnob.init(*this, "Brillo", palette::metalCyan);
    masterReverbMixKnob.init(*this, "Hall Mix", palette::chimeEmerald);
    masterReverbSizeKnob.init(*this, "Hall Size", palette::chimeEmerald);

    masterGainKnob.attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        audioProcessor.getAPVTS(), "master_gain", masterGainKnob.slider);
    masterPunchKnob.attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        audioProcessor.getAPVTS(), "punch", masterPunchKnob.slider);
    masterToneKnob.attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        audioProcessor.getAPVTS(), "tone", masterToneKnob.slider);
    masterReverbMixKnob.attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        audioProcessor.getAPVTS(), "reverb_mix", masterReverbMixKnob.slider);
    masterReverbSizeKnob.attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        audioProcessor.getAPVTS(), "reverb_size", masterReverbSizeKnob.slider);

    addChildComponent(aboutPanel);

    // Fully resizable plugin window (standalone & DAW)
    setResizable(true, true);
    setResizeLimits(940, 600, 2400, 1500);
    setSize(1240, 730);

    syncFromPresetRevision();
    startTimerHz(30);
}

DonKeySymphonicAudioProcessorEditor::~DonKeySymphonicAudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel(nullptr);
}

juce::Image DonKeySymphonicAudioProcessorEditor::getImageForPreset(KitPreset preset) const
{
    auto lookup = [this](const char* name) -> juce::Image {
        auto it = instrumentImages.find(name);
        return it != instrumentImages.end() ? it->second : juce::Image{};
    };

    switch (preset)
    {
        case KitPreset::SymphonicFullKit:  return lookup("symphonic_stage_bg.jpg");
        case KitPreset::AuxAndEffects:     return lookup("triangle_cymbals_concert.jpg");
        case KitPreset::TimpaniChromatic:  return lookup("timpani_concert.jpg");
        case KitPreset::XylophoneHard:
        case KitPreset::XylophoneMed:      return lookup("xylophone_concert.jpg");
        case KitPreset::MarimbaConcert:    return lookup("marimba_concert.jpg");
        case KitPreset::Glockenspiel:      return lookup("glockenspiel_concert.jpg");
        case KitPreset::Vibraphone:        return lookup("vibraphone_concert.jpg");
        case KitPreset::TubularBells:      return lookup("tubular_bells_concert.jpg");
    }
    return lookup("symphonic_stage_bg.jpg");
}

juce::Image DonKeySymphonicAudioProcessorEditor::getImageForPad(const PadDef& def) const
{
    auto lookup = [this](const char* name) -> juce::Image {
        auto it = instrumentImages.find(name);
        return it != instrumentImages.end() ? it->second : juce::Image{};
    };

    const juce::String id(def.id);
    if (id.contains("timp"))
        return lookup("timpani_concert.jpg");
    if (id.contains("cassa") || id.contains("snare"))
        return lookup("gran_cassa_snare.jpg");
    if (id.contains("xylo"))
        return lookup("xylophone_concert.jpg");
    if (id.contains("glock") || id.contains("belltree"))
        return lookup("glockenspiel_concert.jpg");
    if (id.contains("chimes"))
        return lookup("tubular_bells_concert.jpg");
    if (id.contains("tamb") || id.contains("slapstick") || id.contains("sleigh") || id.contains("wood") || id.contains("anvil"))
        return lookup("tambourine_aux_perc.jpg");
    if (id.contains("tri") || id.contains("piatti") || id.contains("sus") || id.contains("gong") || id.contains("fing"))
        return lookup("triangle_cymbals_concert.jpg");

    return lookup("symphonic_stage_bg.jpg");
}

void DonKeySymphonicAudioProcessorEditor::selectPad(int padIndex)
{
    selectedPadIndex = juce::jlimit(0, kNumTotalPads - 1, padIndex);
    for (int i = 0; i < kNumTotalPads; ++i)
        padComponents[static_cast<size_t>(i)]->setSelected(i == selectedPadIndex);

    padTuneKnob.attachment.reset();
    padGainKnob.attachment.reset();
    padPanKnob.attachment.reset();
    padDecayKnob.attachment.reset();
    padReverbKnob.attachment.reset();

    auto& apvts = audioProcessor.getAPVTS();
    padTuneKnob.attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        apvts, DonKeySymphonicAudioProcessor::getPadParamId(selectedPadIndex, "tune"), padTuneKnob.slider);
    padGainKnob.attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        apvts, DonKeySymphonicAudioProcessor::getPadParamId(selectedPadIndex, "gain"), padGainKnob.slider);
    padPanKnob.attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        apvts, DonKeySymphonicAudioProcessor::getPadParamId(selectedPadIndex, "pan"), padPanKnob.slider);
    padDecayKnob.attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        apvts, DonKeySymphonicAudioProcessor::getPadParamId(selectedPadIndex, "decay"), padDecayKnob.slider);
    padReverbKnob.attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        apvts, DonKeySymphonicAudioProcessor::getPadParamId(selectedPadIndex, "rev"), padReverbKnob.slider);

    refreshInspectorInfo();
    repaint();
}

void DonKeySymphonicAudioProcessorEditor::refreshInspectorInfo()
{
    const auto preset = static_cast<KitPreset>(audioProcessor.getActivePresetIndex());
    if (isChromaticPreset(preset))
    {
        const auto info = getChromaticInstrumentInfo(preset);
        inspectorTitleLabel.setText("Instrumento Cromatico", juce::dontSendNotification);
        inspectorSubtitleLabel.setText(info.title, juce::dontSendNotification);
        loadWavButton.setVisible(false);
        resetPadButton.setVisible(true);
        return;
    }

    loadWavButton.setVisible(true);
    resetPadButton.setVisible(true);

    const auto& def = padDefs[static_cast<size_t>(selectedPadIndex)];
    inspectorTitleLabel.setText(def.displayName, juce::dontSendNotification);

    const auto customName = audioProcessor.getSamplerEngine().getCustomSampleName(selectedPadIndex);
    padComponents[static_cast<size_t>(selectedPadIndex)]->setCustomSampleLabel(customName);

    if (customName.isNotEmpty())
        inspectorSubtitleLabel.setText("Custom: " + customName + "  (" + def.noteLabel + ")", juce::dontSendNotification);
    else
        inspectorSubtitleLabel.setText(juce::String(def.noteLabel) + "  •  "
            + juce::String(audioProcessor.getSamplerEngine().getLoadedSampleCountForPad(selectedPadIndex))
            + " muestras CC0", juce::dontSendNotification);
}

void DonKeySymphonicAudioProcessorEditor::syncFromPresetRevision()
{
    lastPresetRevision = audioProcessor.getPresetRevision();
    padDefs = audioProcessor.getSamplerEngine().getPadDefinitions();

    const int activeIdx = audioProcessor.getActivePresetIndex();
    const auto preset = static_cast<KitPreset>(activeIdx);
    const bool chrom = isChromaticPreset(preset);

    for (int i = 0; i < kNumPresets; ++i)
        instrumentButtons[static_cast<size_t>(i)]->setSelected(i == activeIdx);

    for (int i = 0; i < kNumTotalPads; ++i)
    {
        padComponents[static_cast<size_t>(i)]->setPadDefinition(padDefs[static_cast<size_t>(i)]);
        padComponents[static_cast<size_t>(i)]->setThumbnail(getImageForPad(padDefs[static_cast<size_t>(i)]));
        padComponents[static_cast<size_t>(i)]->setCustomSampleLabel(
            audioProcessor.getSamplerEngine().getCustomSampleName(i));
        padComponents[static_cast<size_t>(i)]->setVisible(!chrom);
    }

    stageTitleLabel.setVisible(chrom);
    stageSubtitleLabel.setVisible(chrom);

    if (chrom)
    {
        const auto info = getChromaticInstrumentInfo(preset);
        stageTitleLabel.setText(info.title, juce::dontSendNotification);
        stageSubtitleLabel.setText(info.subtitle, juce::dontSendNotification);
        concertKeyboard.setPlayableRange(info.rangeLowMidi, info.rangeHighMidi,
                                         info.rollLowMidi, info.rollHighMidi,
                                         palette::getSectionColour(info.accentSection));
        selectedPadIndex = 0;
        selectPad(0);
    }
    else
    {
        concertKeyboard.setPlayableRange(36, 55, -1, -1, palette::brassGold);
        selectPad(selectedPadIndex);
    }

    midiModeCombo.setEnabled(!chrom);
    resized();
    repaint();
}

void DonKeySymphonicAudioProcessorEditor::openCustomSampleChooser()
{
    fileChooser = std::make_unique<juce::FileChooser>(
        "Selecciona una muestra de percusion (.wav, .flac, .aiff)",
        juce::File::getSpecialLocation(juce::File::userHomeDirectory),
        "*.wav;*.flac;*.aif;*.aiff");

    fileChooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
        [this](const juce::FileChooser& chooser) {
            const auto file = chooser.getResult();
            if (file.existsAsFile())
            {
                juce::String err;
                if (!audioProcessor.loadCustomSample(selectedPadIndex, file, err))
                {
                    juce::AlertWindow::showMessageBoxAsync(
                        juce::AlertWindow::WarningIcon,
                        "No se pudo cargar la muestra",
                        err);
                }
                else
                {
                    refreshInspectorInfo();
                    audioProcessor.triggerPadFromUI(selectedPadIndex, 0.85f);
                }
            }
        });
}

void DonKeySymphonicAudioProcessorEditor::timerCallback()
{
    if (audioProcessor.getPresetRevision() != lastPresetRevision)
        syncFromPresetRevision();

    auto& engine = audioProcessor.getSamplerEngine();
    float peakAct = 0.0f;
    for (int i = 0; i < kNumTotalPads; ++i)
    {
        const float act = engine.consumePadActivity(i);
        peakAct = std::max(peakAct, act);
        if (act > 0.0f)
            padComponents[static_cast<size_t>(i)]->triggerFlash(act);
        else
            padComponents[static_cast<size_t>(i)]->decayFlash();
    }

    for (int n = 0; n < 128; ++n)
    {
        const float nAct = engine.consumeNoteActivity(n);
        peakAct = std::max(peakAct, nAct);
        if (nAct > 0.0f)
            concertKeyboard.triggerNoteFlash(n, nAct);
    }
    concertKeyboard.decayFlashes();

    if (peakAct > 0.0f)
    {
        stagePulse = std::max(stagePulse, peakAct);
        repaint();
    }
    else if (stagePulse > 0.01f)
    {
        stagePulse *= 0.78f;
        if (stagePulse < 0.02f)
            stagePulse = 0.0f;
        repaint();
    }

    outputMeter.setLevels(engine.getMasterPeakLeft(), engine.getMasterPeakRight());

    const bool playing = audioProcessor.isAuditionPlaying();
    if (auditionButton.getToggleState() != playing)
    {
        auditionButton.setToggleState(playing, juce::dontSendNotification);
        auditionButton.setButtonText(playing ? "STOP" : "AUDICION");
    }
}

void DonKeySymphonicAudioProcessorEditor::paint(juce::Graphics& g)
{
    juce::ColourGradient bgGrad(juce::Colour(0xFF111622), 0.0f, 0.0f,
                                palette::bgDark, 0.0f, static_cast<float>(getHeight()), false);
    g.setGradientFill(bgGrad);
    g.fillAll();

    const float s = currentScale;
    const int headerH = juce::roundToInt(64.0f * s);
    auto header = getLocalBounds().removeFromTop(headerH);
    g.setColour(palette::panelBg);
    g.fillRect(header);
    g.setColour(palette::brassGold.withAlpha(0.38f));
    g.drawLine(0.0f, static_cast<float>(header.getBottom()),
               static_cast<float>(getWidth()), static_cast<float>(header.getBottom()), 1.5f);

    if (brandLogo.isValid())
    {
        const float logoSz = 44.0f * s;
        g.drawImage(brandLogo,
                    juce::Rectangle<float>(12.0f * s, (static_cast<float>(headerH) - logoSz) * 0.5f, logoSz, logoSz),
                    juce::RectanglePlacement::centred);
    }

    const int titleX = juce::roundToInt(64.0f * s);
    g.setColour(palette::textPrimary);
    g.setFont(juce::Font(juce::FontOptions(17.0f * s, juce::Font::bold)));
    g.drawText("DON-KEY SYMPHONIC PERC",
               titleX, juce::roundToInt(10.0f * s), juce::roundToInt(270.0f * s), juce::roundToInt(22.0f * s),
               juce::Justification::centredLeft, false);

    g.setColour(palette::brassGold);
    g.setFont(juce::Font(juce::FontOptions(10.0f * s, juce::Font::bold)));
    g.drawText("ORQUESTA SINFONICA  •  VCSL CC0-1.0",
               titleX, juce::roundToInt(33.0f * s), juce::roundToInt(270.0f * s), juce::roundToInt(16.0f * s),
               juce::Justification::centredLeft, false);

    // Left Instrument Rail panel
    if (!leftRailBounds.isEmpty())
    {
        g.setColour(palette::panelBg.withAlpha(0.95f));
        g.fillRoundedRectangle(leftRailBounds.toFloat(), 10.0f * s);
        g.setColour(palette::borderSubtle);
        g.drawRoundedRectangle(leftRailBounds.toFloat(), 10.0f * s, 1.2f);
    }

    const auto preset = static_cast<KitPreset>(audioProcessor.getActivePresetIndex());
    const bool chrom = isChromaticPreset(preset);

    // Photorealistic backdrop behind pads in Kit mode
    if (!chrom && !padBackdropBounds.isEmpty())
    {
        const auto stageImg = getImageForPreset(preset);
        drawAspectFillImage(g, stageImg, padBackdropBounds.toFloat(), 10.0f * s, 0.28f);
        g.setColour(palette::borderSubtle.withAlpha(0.65f));
        g.drawRoundedRectangle(padBackdropBounds.toFloat(), 10.0f * s, 1.0f);
    }

    // Photorealistic Chromatic Instrument Stage Showcase
    if (chrom && !stageBounds.isEmpty())
    {
        const auto stageImg = getImageForPreset(preset);
        const auto sf = stageBounds.toFloat();

        g.setColour(palette::bgDark);
        g.fillRoundedRectangle(sf, 12.0f * s);

        drawAspectFillImage(g, stageImg, sf, 12.0f * s, 0.96f);

        juce::ColourGradient topGrad(palette::bgDark.withAlpha(0.84f), sf.getX(), sf.getY(),
                                     juce::Colours::transparentBlack, sf.getX(), sf.getY() + sf.getHeight() * 0.42f, false);
        g.setGradientFill(topGrad);
        g.fillRoundedRectangle(sf, 12.0f * s);

        juce::ColourGradient botGrad(juce::Colours::transparentBlack, sf.getX(), sf.getBottom() - sf.getHeight() * 0.26f,
                                     palette::bgDark.withAlpha(0.86f), sf.getX(), sf.getBottom(), false);
        g.setGradientFill(botGrad);
        g.fillRoundedRectangle(sf, 12.0f * s);

        const auto info = getChromaticInstrumentInfo(preset);
        const auto accent = palette::getSectionColour(info.accentSection);
        g.setColour(accent.withAlpha(0.45f + 0.45f * stagePulse));
        g.drawRoundedRectangle(sf, 12.0f * s, 1.5f + 1.2f * stagePulse);

        auto botText = stageBounds.reduced(juce::roundToInt(18.0f * s), juce::roundToInt(12.0f * s))
                           .removeFromBottom(juce::roundToInt(22.0f * s));
        g.setColour(palette::textPrimary.withAlpha(0.86f));
        g.setFont(juce::Font(juce::FontOptions(11.5f * s, juce::Font::bold)));
        g.drawText("Muestras reales CC0 (VCSL)  •  Afinacion A4=440 Hz  •  Toca con teclado MIDI o haz clic abajo",
                   botText, juce::Justification::centredLeft, true);
    }

    // Right sidebar backdrop + photorealistic Inspector Preview Card
    const int margin = juce::roundToInt(12.0f * s);
    const int sidebarW = juce::roundToInt(288.0f * s);
    auto body = getLocalBounds().withTrimmedTop(headerH).reduced(margin);
    auto sidebar = body.removeFromRight(sidebarW);

    g.setColour(palette::panelBg.withAlpha(0.96f));
    g.fillRoundedRectangle(sidebar.toFloat(), 10.0f * s);
    g.setColour(palette::borderSubtle);
    g.drawRoundedRectangle(sidebar.toFloat(), 10.0f * s, 1.2f);

    if (!inspectorPhotoBounds.isEmpty())
    {
        const auto previewImg = chrom
            ? getImageForPreset(preset)
            : getImageForPad(padDefs[static_cast<size_t>(selectedPadIndex)]);

        const auto pf = inspectorPhotoBounds.toFloat();
        drawAspectFillImage(g, previewImg, pf, 8.0f * s, 0.96f);

        juce::ColourGradient pGrad(juce::Colours::transparentBlack, pf.getX(), pf.getY() + pf.getHeight() * 0.45f,
                                   palette::bgDark.withAlpha(0.82f), pf.getX(), pf.getBottom(), false);
        g.setGradientFill(pGrad);
        g.fillRoundedRectangle(pf, 8.0f * s);

        const auto accent = chrom
            ? palette::getSectionColour(getChromaticInstrumentInfo(preset).accentSection)
            : palette::getSectionColour(padDefs[static_cast<size_t>(selectedPadIndex)].section);
        g.setColour(accent.withAlpha(0.75f));
        g.drawRoundedRectangle(pf, 8.0f * s, 1.3f);
    }
}

void DonKeySymphonicAudioProcessorEditor::resized()
{
    const float wScale = static_cast<float>(getWidth()) / 1240.0f;
    const float hScale = static_cast<float>(getHeight()) / 730.0f;
    currentScale = juce::jlimit(0.76f, 1.75f, std::min(wScale, hScale));
    const float s = currentScale;

    auto bounds = getLocalBounds();
    aboutPanel.setBounds(bounds);

    const int headerH = juce::roundToInt(64.0f * s);
    auto header = bounds.removeFromTop(headerH).reduced(juce::roundToInt(12.0f * s), juce::roundToInt(10.0f * s));
    header.removeFromLeft(juce::roundToInt(340.0f * s));

    aboutButton.setBounds(header.removeFromRight(juce::roundToInt(82.0f * s)).reduced(0, juce::roundToInt(4.0f * s)));
    header.removeFromRight(juce::roundToInt(8.0f * s));
    outputMeter.setBounds(header.removeFromRight(juce::roundToInt(76.0f * s)).reduced(0, juce::roundToInt(6.0f * s)));
    header.removeFromRight(juce::roundToInt(10.0f * s));

    midiModeCombo.setBounds(header.removeFromRight(juce::roundToInt(142.0f * s)).reduced(0, juce::roundToInt(6.0f * s)));
    midiModeLabel.setBounds(header.removeFromRight(juce::roundToInt(38.0f * s)));
    header.removeFromRight(juce::roundToInt(8.0f * s));

    bpmSlider.setTextBoxStyle(juce::Slider::TextBoxRight, false,
                              juce::roundToInt(42.0f * s), juce::roundToInt(18.0f * s));
    bpmSlider.setBounds(header.removeFromRight(juce::roundToInt(118.0f * s)).reduced(0, juce::roundToInt(6.0f * s)));
    bpmLabel.setBounds(header.removeFromRight(juce::roundToInt(32.0f * s)));
    header.removeFromRight(juce::roundToInt(8.0f * s));

    patternCombo.setBounds(header.removeFromRight(juce::roundToInt(146.0f * s)).reduced(0, juce::roundToInt(6.0f * s)));
    header.removeFromRight(juce::roundToInt(8.0f * s));
    auditionButton.setBounds(header.removeFromRight(juce::roundToInt(86.0f * s)).reduced(0, juce::roundToInt(6.0f * s)));

    const int margin = juce::roundToInt(12.0f * s);
    auto body = bounds.reduced(margin);

    // Left Instrument Selector Rail
    const int leftW = juce::roundToInt(212.0f * s);
    leftRailBounds = body.removeFromLeft(leftW);
    body.removeFromLeft(margin);

    auto lr = leftRailBounds.reduced(juce::roundToInt(8.0f * s), juce::roundToInt(8.0f * s));
    leftRailLabel.setFont(juce::Font(juce::FontOptions(11.5f * s, juce::Font::bold)));
    leftRailLabel.setBounds(lr.removeFromTop(juce::roundToInt(20.0f * s)));
    lr.removeFromTop(juce::roundToInt(4.0f * s));

    const int btnH = lr.getHeight() / kNumPresets;
    for (int i = 0; i < kNumPresets; ++i)
    {
        instrumentButtons[static_cast<size_t>(i)]->setUiScale(s);
        instrumentButtons[static_cast<size_t>(i)]->setBounds(lr.removeFromTop(btnH));
    }

    // Right Sidebar
    const int sidebarW = juce::roundToInt(288.0f * s);
    auto sidebar = body.removeFromRight(sidebarW);
    body.removeFromRight(margin);

    auto sb = sidebar.reduced(juce::roundToInt(11.0f * s));
    const int photoH = juce::roundToInt(110.0f * s);
    inspectorPhotoBounds = sb.removeFromTop(photoH);
    sb.removeFromTop(juce::roundToInt(6.0f * s));

    inspectorTitleLabel.setFont(juce::Font(juce::FontOptions(14.5f * s, juce::Font::bold)));
    inspectorTitleLabel.setBounds(sb.removeFromTop(juce::roundToInt(20.0f * s)));

    inspectorSubtitleLabel.setFont(juce::Font(juce::FontOptions(11.0f * s)));
    inspectorSubtitleLabel.setBounds(sb.removeFromTop(juce::roundToInt(16.0f * s)));
    sb.removeFromTop(juce::roundToInt(4.0f * s));

    const int knobRowH = juce::roundToInt(74.0f * s);
    auto padRow1 = sb.removeFromTop(knobRowH);
    padTuneKnob.layout(padRow1.removeFromLeft(padRow1.getWidth() / 3), s);
    padGainKnob.layout(padRow1.removeFromLeft(padRow1.getWidth() / 2), s);
    padPanKnob.layout(padRow1, s);

    auto padRow2 = sb.removeFromTop(knobRowH);
    padDecayKnob.layout(padRow2.removeFromLeft(padRow2.getWidth() / 2), s);
    padReverbKnob.layout(padRow2, s);

    sb.removeFromTop(juce::roundToInt(4.0f * s));
    auto btnRow = sb.removeFromTop(juce::roundToInt(26.0f * s));
    loadWavButton.setBounds(btnRow.removeFromLeft((btnRow.getWidth() - juce::roundToInt(8.0f * s)) / 2));
    btnRow.removeFromLeft(juce::roundToInt(8.0f * s));
    resetPadButton.setBounds(btnRow);

    sb.removeFromTop(juce::roundToInt(10.0f * s));
    masterTitleLabel.setFont(juce::Font(juce::FontOptions(12.5f * s, juce::Font::bold)));
    masterTitleLabel.setBounds(sb.removeFromTop(juce::roundToInt(20.0f * s)));
    sb.removeFromTop(juce::roundToInt(2.0f * s));

    auto mRow1 = sb.removeFromTop(knobRowH);
    masterGainKnob.layout(mRow1.removeFromLeft(mRow1.getWidth() / 3), s);
    masterPunchKnob.layout(mRow1.removeFromLeft(mRow1.getWidth() / 2), s);
    masterToneKnob.layout(mRow1, s);

    auto mRow2 = sb.removeFromTop(knobRowH);
    masterReverbMixKnob.layout(mRow2.removeFromLeft(mRow2.getWidth() / 2), s);
    masterReverbSizeKnob.layout(mRow2, s);

    // Center Stage (Pads or Photorealistic Instrument Showcase + Concert Keyboard)
    const bool chrom = isChromaticPreset(static_cast<KitPreset>(audioProcessor.getActivePresetIndex()));
    if (chrom)
    {
        padBackdropBounds = {};
        auto kbArea = body.removeFromBottom(juce::roundToInt(178.0f * s));
        concertKeyboard.setBounds(kbArea);
        body.removeFromBottom(juce::roundToInt(10.0f * s));

        stageBounds = body;
        auto stageInner = stageBounds.reduced(juce::roundToInt(20.0f * s), juce::roundToInt(16.0f * s));
        stageTitleLabel.setFont(juce::Font(juce::FontOptions(24.0f * s, juce::Font::bold)));
        stageTitleLabel.setBounds(stageInner.removeFromTop(juce::roundToInt(32.0f * s)));
        stageSubtitleLabel.setFont(juce::Font(juce::FontOptions(13.0f * s, juce::Font::bold)));
        stageSubtitleLabel.setBounds(stageInner.removeFromTop(juce::roundToInt(22.0f * s)));
    }
    else
    {
        stageBounds = {};
        auto kbArea = body.removeFromBottom(juce::roundToInt(74.0f * s));
        concertKeyboard.setBounds(kbArea);
        body.removeFromBottom(juce::roundToInt(8.0f * s));

        padBackdropBounds = body;
        auto padArea = body.reduced(juce::roundToInt(6.0f * s));
        auto extraRow = padArea.removeFromBottom(juce::roundToInt(78.0f * s));
        padArea.removeFromBottom(juce::roundToInt(6.0f * s));

        const int cellW = padArea.getWidth() / 4;
        const int cellH = padArea.getHeight() / 4;
        for (int r = 0; r < 4; ++r)
        {
            for (int c = 0; c < 4; ++c)
            {
                const int idx = r * 4 + c;
                padComponents[static_cast<size_t>(idx)]->setUiScale(s);
                padComponents[static_cast<size_t>(idx)]->setBounds(
                    padArea.getX() + c * cellW, padArea.getY() + r * cellH, cellW, cellH);
            }
        }

        const int extraW = extraRow.getWidth() / 4;
        for (int c = 0; c < 4; ++c)
        {
            const int idx = 16 + c;
            padComponents[static_cast<size_t>(idx)]->setUiScale(s);
            padComponents[static_cast<size_t>(idx)]->setBounds(
                extraRow.getX() + c * extraW, extraRow.getY(), extraW, extraRow.getHeight());
        }
    }
}

} // namespace donkey
