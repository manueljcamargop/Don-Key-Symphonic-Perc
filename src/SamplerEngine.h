#pragma once

#include "PadDefinitions.h"
#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_dsp/juce_dsp.h>
#include <array>
#include <atomic>
#include <memory>
#include <unordered_map>
#include <vector>

namespace donkey
{

struct SampleAsset
{
    juce::AudioBuffer<float> buffer;
    double sampleRate = 44100.0;
    juce::String name;
};

using SampleAssetPtr = std::shared_ptr<const SampleAsset>;

struct VelocityLayer
{
    int minVelocity = 1;
    int maxVelocity = 127;
    std::vector<SampleAssetPtr> roundRobins;
};

struct ChromaticZoneRuntime
{
    float rootMidiFloat = 60.0f;
    int lowNote = 0;
    int highNote = 127;
    int transposeSemitones = 0;
    bool isRollZone = false;
    int rrCursor = 0;
    std::vector<VelocityLayer> layers;
};

struct PadParams
{
    float gainDb = 0.0f;
    float pan = 0.0f;
    float tuneSemitones = 0.0f;
    float decay = 1.0f;
    float reverbSend = 0.28f;
};

struct MasterParams
{
    float masterGainDb = 0.0f;
    float punch = 0.20f;
    float reverbMix = 0.30f;
    float reverbSize = 0.62f; // Concert hall size
    float tone = 0.0f;
    MidiMappingMode midiMode = MidiMappingMode::Dual;
};

class SamplerEngine
{
public:
    static constexpr int kMaxVoices = 48;

    SamplerEngine();

    void loadEmbeddedSamples();
    void applyPreset(KitPreset preset, bool clearCustomSamples = true);
    KitPreset getActivePreset() const { return activePreset; }
    bool isChromaticMode() const { return isChromaticPreset(activePreset); }

    bool loadCustomSampleForPad(int padIndex, const juce::File& file, juce::String& errorOut);
    bool resetPadToDefaultSamples(int padIndex);

    void prepare(double sampleRate, int maxBlockSize);
    void reset();

    void setPadParams(int padIndex, const PadParams& params);
    PadParams getPadParams(int padIndex) const;
    void setMasterParams(const MasterParams& params);

    void triggerMidiNote(int midiNote, float velocity01, int sampleOffset = 0);
    void releaseMidiNote(int midiNote, int sampleOffset = 0);
    void triggerPad(int padIndex, float velocity01, int sampleOffset = 0);
    void allNotesOff();

    void process(juce::AudioBuffer<float>& outputBuffer,
                 const juce::MidiBuffer& midiMessages,
                 int numSamples);

    int findPadForMidiNote(int midiNote) const;
    bool isPadLoaded(int padIndex) const;
    int getLoadedSampleCountForPad(int padIndex) const;
    int getLoadedChromaticZoneCount() const;
    juce::String getCustomSampleName(int padIndex) const;
    bool hasCustomSample(int padIndex) const;

    float consumePadActivity(int padIndex);
    float consumeNoteActivity(int midiNote);
    float getMasterPeakLeft() const { return peakLeft.load(std::memory_order_relaxed); }
    float getMasterPeakRight() const { return peakRight.load(std::memory_order_relaxed); }

    std::vector<PadDef> getPadDefinitions() const;

private:
    struct PadSlot
    {
        PadDef def;
        std::vector<VelocityLayer> defaultLayers;
        std::vector<VelocityLayer> activeLayers;
        bool usingCustomSample = false;
        juce::String customSampleName;
        int rrCursor = 0;
        PadParams params;
    };

    struct PresetBankEntry
    {
        PadDef def;
        std::vector<VelocityLayer> layers;
    };

    struct Voice
    {
        bool active = false;
        int padIndex = -1;
        int midiNote = -1;
        int chokeGroup = 0;
        bool isChromatic = false;
        bool isRoll = false;
        SampleAssetPtr asset;
        double position = 0.0;
        double increment = 1.0;
        int startDelaySamples = 0;
        float gainL = 0.0f;
        float gainR = 0.0f;
        float reverbSend = 0.0f;
        float envLevel = 1.0f;
        float envDecayPerSample = 1.0f;
        int ageSamples = 0;
        bool choking = false;
        float chokeFadeStep = 0.0f;
        float chokeGain = 1.0f;
        bool releasing = false;
        float releaseFadeStep = 0.0f;
    };

    SampleAssetPtr decodeAudioMemory(const void* data, size_t sizeBytes, const juce::String& name);
    SampleAssetPtr decodeAudioFile(const juce::File& file, juce::String& errorOut);
    SampleAssetPtr selectSampleFromLayers(std::vector<VelocityLayer>& layers, int& rrCursor, int velocity127);
    void applyPresetLocked(KitPreset preset, bool clearCustomSamples);
    void triggerChromaticNoteLocked(int midiNote, float velocity01, int sampleOffset);
    void releaseChromaticNoteLocked(int midiNote);
    Voice* allocateVoiceLocked();

    KitPreset activePreset = KitPreset::SymphonicFullKit;
    std::array<std::vector<PresetBankEntry>, kNumPresets> presetBanks;
    std::array<std::vector<ChromaticZoneRuntime>, kNumPresets> chromaticBanks;
    std::vector<ChromaticZoneRuntime> activeChromaticZones;
    bool sustainPedalDown = false;

    std::array<PadSlot, kNumTotalPads> pads;
    std::array<Voice, kMaxVoices> voices;

    std::vector<SampleAssetPtr> retainedAssets;
    mutable juce::SpinLock sampleLock;

    MasterParams masterParams;
    double currentSampleRate = 44100.0;
    int currentBlockSize = 512;

    juce::AudioBuffer<float> reverbBuffer;
    juce::dsp::Reverb reverb;
    juce::dsp::Reverb::Parameters reverbSpec;

    float toneLpL = 0.0f;
    float toneLpR = 0.0f;

    std::array<std::atomic<float>, kNumTotalPads> padActivities;
    std::array<std::atomic<float>, 128> noteActivities;
    std::atomic<float> peakLeft { 0.0f };
    std::atomic<float> peakRight { 0.0f };

    juce::AudioFormatManager formatManager;
};

} // namespace donkey
