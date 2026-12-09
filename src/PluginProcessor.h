#pragma once

#include "OrchestralSequencer.h"
#include "SamplerEngine.h"
#include <juce_audio_processors/juce_audio_processors.h>
#include <array>
#include <atomic>

namespace donkey
{

class DonKeySymphonicAudioProcessor : public juce::AudioProcessor,
                                      private juce::AudioProcessorValueTreeState::Listener
{
public:
    DonKeySymphonicAudioProcessor();
    ~DonKeySymphonicAudioProcessor() override;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;

    using juce::AudioProcessor::processBlock;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }

    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 3.5; }

    int getNumPrograms() override { return kNumPresets; }
    int getCurrentProgram() override { return activePresetIndex.load(std::memory_order_relaxed); }
    void setCurrentProgram(int index) override;
    const juce::String getProgramName(int index) override;
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState& getAPVTS() { return apvts; }
    SamplerEngine& getSamplerEngine() { return samplerEngine; }
    const SamplerEngine& getSamplerEngine() const { return samplerEngine; }

    void selectPreset(int presetIndex, bool resetPadControls = true);
    int getActivePresetIndex() const { return activePresetIndex.load(std::memory_order_relaxed); }
    uint32_t getPresetRevision() const { return presetRevision.load(std::memory_order_relaxed); }

    void triggerPadFromUI(int padIndex, float velocity01);
    void triggerMidiNoteFromUI(int midiNote, float velocity01);
    void releaseMidiNoteFromUI(int midiNote);

    void setAuditionPlaying(bool shouldPlay);
    bool isAuditionPlaying() const { return auditionPlaying.load(std::memory_order_relaxed); }

    bool loadCustomSample(int padIndex, const juce::File& file, juce::String& errorOut);
    void resetPadToDefault(int padIndex);
    void resetAllPadsToDefaults();

    static juce::String getPadParamId(int padIndex, const char* suffix);

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
    void parameterChanged(const juce::String& parameterID, float newValue) override;
    void syncParametersToEngine();
    void applyPresetDefaultsToParams(const std::vector<PadDef>& defs, KitPreset preset);

    juce::AudioProcessorValueTreeState apvts;
    SamplerEngine samplerEngine;
    OrchestralSequencer sequencer;

    std::array<std::atomic<float>, kNumTotalPads> uiPadTriggers;
    std::array<std::atomic<float>, 128> uiNoteOnTriggers;
    std::array<std::atomic<bool>, 128> uiNoteOffTriggers;
    std::array<juce::String, kNumTotalPads> customSamplePaths;
    std::atomic<bool> auditionPlaying { false };
    std::atomic<int> activePresetIndex { 0 };
    std::atomic<uint32_t> presetRevision { 1 };
    bool suppressPresetListener = false;

    struct CachedPadAtomicPtrs
    {
        std::atomic<float>* gain = nullptr;
        std::atomic<float>* pan = nullptr;
        std::atomic<float>* tune = nullptr;
        std::atomic<float>* decay = nullptr;
        std::atomic<float>* rev = nullptr;
    };

    std::array<CachedPadAtomicPtrs, kNumTotalPads> padParamPtrs;
    std::atomic<float>* kitPresetPtr = nullptr;
    std::atomic<float>* masterGainPtr = nullptr;
    std::atomic<float>* punchPtr = nullptr;
    std::atomic<float>* reverbMixPtr = nullptr;
    std::atomic<float>* reverbSizePtr = nullptr;
    std::atomic<float>* tonePtr = nullptr;
    std::atomic<float>* midiModePtr = nullptr;
    std::atomic<float>* auditionPatternPtr = nullptr;
    std::atomic<float>* auditionBpmPtr = nullptr;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(DonKeySymphonicAudioProcessor)
};

} // namespace donkey
