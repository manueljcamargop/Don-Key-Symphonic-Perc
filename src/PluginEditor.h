#pragma once

#include "AboutPanel.h"
#include "PluginProcessor.h"
#include "SymLookAndFeel.h"
#include <juce_gui_basics/juce_gui_basics.h>
#include <array>
#include <memory>
#include <unordered_map>

namespace donkey
{

class InstrumentSelectorButton : public juce::Component
{
public:
    InstrumentSelectorButton(int presetIdx,
                             const juce::String& titleText,
                             const juce::String& subText,
                             juce::Colour accentCol);

    void setSelected(bool shouldBeSelected);
    void setThumbnail(const juce::Image& img);
    void setUiScale(float scale);

    void paint(juce::Graphics& g) override;
    void mouseDown(const juce::MouseEvent&) override;

    std::function<void(int presetIndex)> onClick;

private:
    int presetIndex = 0;
    juce::String title;
    juce::String subtitle;
    juce::Colour accent;
    juce::Image thumbnail;
    float uiScale = 1.0f;
    bool selected = false;
};

class SymPadComponent : public juce::Component
{
public:
    SymPadComponent(int padIdx, const PadDef& def);

    void paint(juce::Graphics& g) override;
    void mouseDown(const juce::MouseEvent& e) override;

    void setPadDefinition(const PadDef& def);
    void setThumbnail(const juce::Image& img);
    void setUiScale(float scale);
    void setSelected(bool shouldBeSelected);
    void triggerFlash(float intensity);
    void decayFlash();
    void setCustomSampleLabel(const juce::String& name);

    std::function<void(int padIndex, float velocity01)> onTriggered;

private:
    int padIndex = 0;
    PadDef padDef;
    juce::Image thumbnail;
    float uiScale = 1.0f;
    bool selected = false;
    float flashLevel = 0.0f;
    juce::String customLabel;
};

class ConcertKeyboardComponent : public juce::Component
{
public:
    ConcertKeyboardComponent();

    void setPlayableRange(int lowMidi, int highMidi, int rollLowMidi, int rollHighMidi, juce::Colour accent);
    void triggerNoteFlash(int midiNote, float intensity);
    void decayFlashes();

    void paint(juce::Graphics& g) override;
    void mouseDown(const juce::MouseEvent& e) override;
    void mouseDrag(const juce::MouseEvent& e) override;
    void mouseUp(const juce::MouseEvent& e) override;

    std::function<void(int midiNote, float velocity01)> onNoteOn;
    std::function<void(int midiNote)> onNoteOff;

private:
    int findMidiNoteAt(juce::Point<int> pos) const;
    static bool isBlackKey(int midiNote);

    int minDisplayMidi = 29; // F1
    int maxDisplayMidi = 96; // C7
    int playableLow = 36;
    int playableHigh = 96;
    int rollLow = -1;
    int rollHigh = -1;
    juce::Colour accentColour { palette::brassGold };

    std::array<float, 128> keyFlash {};
    int activeMouseNote = -1;
};

class StereoMeterComponent : public juce::Component
{
public:
    void setLevels(float l, float r);
    void paint(juce::Graphics& g) override;

private:
    float levelL = 0.0f;
    float levelR = 0.0f;
};

class DonKeySymphonicAudioProcessorEditor : public juce::AudioProcessorEditor,
                                             private juce::Timer
{
public:
    explicit DonKeySymphonicAudioProcessorEditor(DonKeySymphonicAudioProcessor&);
    ~DonKeySymphonicAudioProcessorEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;

    static void drawAspectFillImage(juce::Graphics& g,
                                    const juce::Image& img,
                                    juce::Rectangle<float> target,
                                    float cornerRadius,
                                    float alpha = 1.0f);

private:
    void timerCallback() override;
    void syncFromPresetRevision();
    void selectPad(int padIndex);
    void refreshInspectorInfo();
    void openCustomSampleChooser();
    juce::Image getImageForPreset(KitPreset preset) const;
    juce::Image getImageForPad(const PadDef& def) const;

    struct RotaryKnob
    {
        juce::Slider slider;
        juce::Label label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;

        void init(juce::Component& parent, const juce::String& title, juce::Colour accent);
        void layout(juce::Rectangle<int> area, float scale);
    };

    DonKeySymphonicAudioProcessor& audioProcessor;
    SymLookAndFeel lookAndFeel;
    std::vector<PadDef> padDefs;
    uint32_t lastPresetRevision = 0;
    float currentScale = 1.0f;
    float stagePulse = 0.0f;

    // Header & Photorealistic Instrument Image Bank
    juce::Image brandLogo;
    std::unordered_map<std::string, juce::Image> instrumentImages;

    juce::TextButton auditionButton { "AUDICION" };
    juce::ComboBox patternCombo;
    juce::Slider bpmSlider;
    juce::Label bpmLabel;
    juce::ComboBox midiModeCombo;
    juce::Label midiModeLabel;
    StereoMeterComponent outputMeter;
    juce::TextButton aboutButton { "Creditos" };

    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> patternAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> bpmAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> midiModeAtt;

    // Left Instrument Selector Rail (like Don-Key Strings)
    juce::Label leftRailLabel;
    std::array<std::unique_ptr<InstrumentSelectorButton>, kNumPresets> instrumentButtons;

    // Pad grid (Kit mode)
    std::array<std::unique_ptr<SymPadComponent>, kNumTotalPads> padComponents;
    int selectedPadIndex = 0;

    // Chromatic Instrument Stage Card + Concert Keyboard
    juce::Label stageTitleLabel;
    juce::Label stageSubtitleLabel;
    ConcertKeyboardComponent concertKeyboard;

    // Layout backdrop rectangles
    juce::Rectangle<int> leftRailBounds;
    juce::Rectangle<int> inspectorPhotoBounds;
    juce::Rectangle<int> stageBounds;
    juce::Rectangle<int> padBackdropBounds;

    // Right sidebar: Pad / Instrument Inspector
    juce::Label inspectorTitleLabel;
    juce::Label inspectorSubtitleLabel;
    RotaryKnob padTuneKnob;
    RotaryKnob padGainKnob;
    RotaryKnob padPanKnob;
    RotaryKnob padDecayKnob;
    RotaryKnob padReverbKnob;
    juce::TextButton loadWavButton { "Cargar WAV..." };
    juce::TextButton resetPadButton { "Original" };
    std::unique_ptr<juce::FileChooser> fileChooser;

    // Right sidebar: Master Concert Hall Bus
    juce::Label masterTitleLabel;
    RotaryKnob masterGainKnob;
    RotaryKnob masterPunchKnob;
    RotaryKnob masterToneKnob;
    RotaryKnob masterReverbMixKnob;
    RotaryKnob masterReverbSizeKnob;

    AboutPanel aboutPanel;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(DonKeySymphonicAudioProcessorEditor)
};

} // namespace donkey
