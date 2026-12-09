#include "SamplerEngine.h"
#include "BinaryData.h"
#include <algorithm>
#include <cmath>
#include <unordered_map>

namespace donkey
{

namespace
{
constexpr float kPiOver4 = 0.78539816339f;

inline float dbToGain(float db)
{
    return std::pow(10.0f, db / 20.0f);
}

inline float softLimit(float x)
{
    const float absX = std::abs(x);
    if (absX <= 0.72f)
        return x;
    const float sign = x >= 0.0f ? 1.0f : -1.0f;
    const float excess = absX - 0.72f;
    return sign * (0.72f + 0.26f * std::tanh(excess / 0.26f));
}
} // namespace

SamplerEngine::SamplerEngine()
{
    formatManager.registerBasicFormats();
    const auto defs = getPresetPadDefinitions(KitPreset::SymphonicFullKit);

    for (size_t i = 0; i < defs.size() && i < static_cast<size_t>(kNumTotalPads); ++i)
    {
        pads[i].def = defs[i];
        pads[i].params.gainDb = defs[i].defaultGainDb;
        pads[i].params.pan = defs[i].defaultPan;
        pads[i].params.tuneSemitones = defs[i].defaultPitchSemitones;
        pads[i].params.decay = defs[i].defaultDecay;
        pads[i].params.reverbSend = defs[i].defaultReverbSend;
    }

    for (auto& act : padActivities)
        act.store(0.0f, std::memory_order_relaxed);
    for (auto& act : noteActivities)
        act.store(0.0f, std::memory_order_relaxed);
}

SampleAssetPtr SamplerEngine::decodeAudioMemory(const void* data, size_t sizeBytes, const juce::String& name)
{
    if (data == nullptr || sizeBytes == 0)
        return {};

    auto stream = std::make_unique<juce::MemoryInputStream>(data, sizeBytes, false);
    std::unique_ptr<juce::AudioFormatReader> reader(formatManager.createReaderFor(std::move(stream)));
    if (reader == nullptr || reader->lengthInSamples <= 0)
        return {};

    const int numSamples = static_cast<int>(reader->lengthInSamples);
    const int srcChannels = static_cast<int>(reader->numChannels);

    juce::AudioBuffer<float> raw(srcChannels, numSamples);
    reader->read(&raw, 0, numSamples, 0, true, srcChannels > 1);

    auto asset = std::make_shared<SampleAsset>();
    asset->sampleRate = reader->sampleRate > 0.0 ? reader->sampleRate : 44100.0;
    asset->name = name;
    asset->buffer.setSize(2, numSamples);

    if (srcChannels == 1)
    {
        asset->buffer.copyFrom(0, 0, raw, 0, 0, numSamples);
        asset->buffer.copyFrom(1, 0, raw, 0, 0, numSamples);
    }
    else
    {
        asset->buffer.copyFrom(0, 0, raw, 0, 0, numSamples);
        asset->buffer.copyFrom(1, 0, raw, 1, 0, numSamples);
    }

    // Tight transient trim while keeping natural acoustic onset
    const float peak = asset->buffer.getMagnitude(0, numSamples);
    if (peak > 1e-5f)
    {
        const float thresh = peak * 0.015f;
        int firstActive = 0;
        const float* ch0 = asset->buffer.getReadPointer(0);
        const float* ch1 = asset->buffer.getReadPointer(1);
        for (int i = 0; i < numSamples; ++i)
        {
            if (std::abs(ch0[i]) >= thresh || std::abs(ch1[i]) >= thresh)
            {
                firstActive = std::max(0, i - 12);
                break;
            }
        }
        if (firstActive > 16 && firstActive < numSamples - 64)
        {
            const int trimmedLen = numSamples - firstActive;
            juce::AudioBuffer<float> trimmed(2, trimmedLen);
            trimmed.copyFrom(0, 0, asset->buffer, 0, firstActive, trimmedLen);
            trimmed.copyFrom(1, 0, asset->buffer, 1, firstActive, trimmedLen);
            trimmed.applyGainRamp(0, std::min(12, trimmedLen), 0.0f, 1.0f);
            asset->buffer = std::move(trimmed);
        }
    }

    return asset;
}

SampleAssetPtr SamplerEngine::decodeAudioFile(const juce::File& file, juce::String& errorOut)
{
    if (!file.existsAsFile())
    {
        errorOut = "El archivo no existe.";
        return {};
    }

    std::unique_ptr<juce::AudioFormatReader> reader(formatManager.createReaderFor(file));
    if (reader == nullptr || reader->lengthInSamples <= 0)
    {
        errorOut = "Formato de audio no compatible o archivo vacio.";
        return {};
    }

    const int maxSamples = static_cast<int>(std::min<juce::int64>(
        reader->lengthInSamples,
        static_cast<juce::int64>(reader->sampleRate * 12.0)));
    const int srcChannels = static_cast<int>(reader->numChannels);

    juce::AudioBuffer<float> raw(srcChannels, maxSamples);
    reader->read(&raw, 0, maxSamples, 0, true, srcChannels > 1);

    auto asset = std::make_shared<SampleAsset>();
    asset->sampleRate = reader->sampleRate > 0.0 ? reader->sampleRate : 44100.0;
    asset->name = file.getFileNameWithoutExtension();
    asset->buffer.setSize(2, maxSamples);

    if (srcChannels == 1)
    {
        asset->buffer.copyFrom(0, 0, raw, 0, 0, maxSamples);
        asset->buffer.copyFrom(1, 0, raw, 0, 0, maxSamples);
    }
    else
    {
        asset->buffer.copyFrom(0, 0, raw, 0, 0, maxSamples);
        asset->buffer.copyFrom(1, 0, raw, 1, 0, maxSamples);
    }

    return asset;
}

void SamplerEngine::loadEmbeddedSamples()
{
    std::unordered_map<std::string, SampleAssetPtr> decodedCache;

    for (int i = 0; i < DonKeySamples::namedResourceListSize; ++i)
    {
        const char* origName = DonKeySamples::originalFilenames[i];
        const juce::String fn(origName);
        if (!fn.endsWithIgnoreCase(".flac") && !fn.endsWithIgnoreCase(".wav"))
            continue;

        const char* resName = DonKeySamples::namedResourceList[i];
        int dataSize = 0;
        const char* data = DonKeySamples::getNamedResource(resName, dataSize);
        if (data != nullptr && dataSize > 0)
        {
            auto asset = decodeAudioMemory(data, static_cast<size_t>(dataSize), origName);
            if (asset)
                decodedCache[origName] = asset;
        }
    }

    std::unordered_map<std::string, SampleAssetPtr> normalizedCache;

    auto buildVelocityLayers = [&](const std::vector<SampleLayerDef>& layerDefs,
                                   std::vector<VelocityLayer>& outLayers) {
        const int numLayers = static_cast<int>(layerDefs.size());
        for (int layerIdx = 0; layerIdx < numLayers; ++layerIdx)
        {
            const auto& layerDef = layerDefs[static_cast<size_t>(layerIdx)];
            const float targetPeak = (numLayers <= 1)
                ? 0.78f
                : (0.42f + 0.44f * (static_cast<float>(layerIdx) / static_cast<float>(numLayers - 1)));
            const int peakKey = static_cast<int>(std::round(targetPeak * 100.0f));

            VelocityLayer vl;
            vl.minVelocity = layerDef.minVelocity;
            vl.maxVelocity = layerDef.maxVelocity;

            for (const char* fn : layerDef.filenames)
            {
                const std::string cacheKey = std::string(fn) + "#" + std::to_string(peakKey);
                auto normIt = normalizedCache.find(cacheKey);
                if (normIt != normalizedCache.end())
                {
                    vl.roundRobins.push_back(normIt->second);
                    continue;
                }

                auto rawIt = decodedCache.find(fn);
                if (rawIt != decodedCache.end() && rawIt->second != nullptr)
                {
                    auto normalized = std::make_shared<SampleAsset>(*rawIt->second);
                    const float currentPeak = normalized->buffer.getMagnitude(0, normalized->buffer.getNumSamples());
                    if (currentPeak > 1e-5f)
                        normalized->buffer.applyGain(targetPeak / currentPeak);

                    retainedAssets.push_back(normalized);
                    normalizedCache[cacheKey] = normalized;
                    vl.roundRobins.push_back(std::move(normalized));
                }
            }

            if (!vl.roundRobins.empty())
                outLayers.push_back(std::move(vl));
        }
    };

    const juce::SpinLock::ScopedLockType lock(sampleLock);

    for (int pIdx = 0; pIdx < kNumPresets; ++pIdx)
    {
        const auto preset = static_cast<KitPreset>(pIdx);
        auto& padBank = presetBanks[static_cast<size_t>(pIdx)];
        padBank.clear();

        const auto defs = getPresetPadDefinitions(preset);
        for (const auto& def : defs)
        {
            PresetBankEntry entry;
            entry.def = def;
            buildVelocityLayers(def.layers, entry.layers);
            padBank.push_back(std::move(entry));
        }

        auto& chromBank = chromaticBanks[static_cast<size_t>(pIdx)];
        chromBank.clear();
        if (isChromaticPreset(preset))
        {
            const auto zoneDefs = getChromaticZones(preset);
            for (const auto& zDef : zoneDefs)
            {
                ChromaticZoneRuntime zr;
                zr.rootMidiFloat = zDef.rootMidiFloat;
                zr.lowNote = zDef.lowNote;
                zr.highNote = zDef.highNote;
                zr.transposeSemitones = zDef.transposeSemitones;
                zr.isRollZone = zDef.isRollZone;
                buildVelocityLayers(zDef.layers, zr.layers);
                if (!zr.layers.empty())
                    chromBank.push_back(std::move(zr));
            }
        }
    }

    applyPresetLocked(activePreset, false);
}

void SamplerEngine::applyPreset(KitPreset preset, bool clearCustomSamples)
{
    const juce::SpinLock::ScopedLockType lock(sampleLock);
    applyPresetLocked(preset, clearCustomSamples);
}

void SamplerEngine::applyPresetLocked(KitPreset preset, bool clearCustomSamples)
{
    const int idx = juce::jlimit(0, kNumPresets - 1, static_cast<int>(preset));
    activePreset = static_cast<KitPreset>(idx);
    sustainPedalDown = false;

    const auto& padBank = presetBanks[static_cast<size_t>(idx)];
    for (size_t i = 0; i < padBank.size() && i < static_cast<size_t>(kNumTotalPads); ++i)
    {
        auto& slot = pads[i];
        slot.def = padBank[i].def;
        slot.defaultLayers = padBank[i].layers;
        slot.rrCursor = 0;

        if (clearCustomSamples || !slot.usingCustomSample)
        {
            slot.activeLayers = slot.defaultLayers;
            slot.usingCustomSample = false;
            slot.customSampleName.clear();
        }
    }

    activeChromaticZones = chromaticBanks[static_cast<size_t>(idx)];
}

bool SamplerEngine::loadCustomSampleForPad(int padIndex, const juce::File& file, juce::String& errorOut)
{
    if (padIndex < 0 || padIndex >= kNumTotalPads)
    {
        errorOut = "Pad invalido.";
        return false;
    }

    auto rawAsset = decodeAudioFile(file, errorOut);
    if (!rawAsset)
        return false;

    auto asset = std::make_shared<SampleAsset>(*rawAsset);
    const float peak = asset->buffer.getMagnitude(0, asset->buffer.getNumSamples());
    if (peak > 1e-5f)
        asset->buffer.applyGain(0.80f / peak);

    VelocityLayer customLayer;
    customLayer.minVelocity = 1;
    customLayer.maxVelocity = 127;
    customLayer.roundRobins.push_back(asset);

    const juce::SpinLock::ScopedLockType lock(sampleLock);
    retainedAssets.push_back(asset);
    auto& slot = pads[static_cast<size_t>(padIndex)];
    slot.activeLayers.clear();
    slot.activeLayers.push_back(std::move(customLayer));
    slot.usingCustomSample = true;
    slot.customSampleName = asset->name;
    slot.rrCursor = 0;
    return true;
}

bool SamplerEngine::resetPadToDefaultSamples(int padIndex)
{
    if (padIndex < 0 || padIndex >= kNumTotalPads)
        return false;

    const juce::SpinLock::ScopedLockType lock(sampleLock);
    auto& slot = pads[static_cast<size_t>(padIndex)];
    slot.activeLayers = slot.defaultLayers;
    slot.usingCustomSample = false;
    slot.customSampleName.clear();
    slot.rrCursor = 0;
    return true;
}

void SamplerEngine::prepare(double sampleRate, int maxBlockSize)
{
    currentSampleRate = sampleRate > 1000.0 ? sampleRate : 44100.0;
    currentBlockSize = std::max(64, maxBlockSize);

    juce::dsp::ProcessSpec spec;
    spec.sampleRate = currentSampleRate;
    spec.maximumBlockSize = static_cast<juce::uint32>(currentBlockSize);
    spec.numChannels = 2;

    reverb.prepare(spec);
    reverb.reset();
    reverbBuffer.setSize(2, currentBlockSize);
    reverbBuffer.clear();

    toneLpL = 0.0f;
    toneLpR = 0.0f;
    reset();
}

void SamplerEngine::reset()
{
    for (auto& v : voices)
        v.active = false;
    for (auto& act : padActivities)
        act.store(0.0f, std::memory_order_relaxed);
    for (auto& act : noteActivities)
        act.store(0.0f, std::memory_order_relaxed);
    sustainPedalDown = false;
    reverb.reset();
}

void SamplerEngine::setPadParams(int padIndex, const PadParams& params)
{
    if (padIndex >= 0 && padIndex < kNumTotalPads)
        pads[static_cast<size_t>(padIndex)].params = params;
}

PadParams SamplerEngine::getPadParams(int padIndex) const
{
    if (padIndex >= 0 && padIndex < kNumTotalPads)
        return pads[static_cast<size_t>(padIndex)].params;
    return {};
}

void SamplerEngine::setMasterParams(const MasterParams& params)
{
    masterParams = params;
    reverbSpec.roomSize = juce::jlimit(0.05f, 0.98f, 0.35f + params.reverbSize * 0.62f);
    reverbSpec.damping = 0.32f;
    reverbSpec.wetLevel = 1.0f;
    reverbSpec.dryLevel = 0.0f;
    reverbSpec.width = 0.92f;
    reverbSpec.freezeMode = 0.0f;
    reverb.setParameters(reverbSpec);
}

int SamplerEngine::findPadForMidiNote(int midiNote) const
{
    const auto mode = masterParams.midiMode;

    if (mode == MidiMappingMode::PadsOnly || mode == MidiMappingMode::Dual)
    {
        for (int i = 0; i < kNumTotalPads; ++i)
        {
            if (pads[static_cast<size_t>(i)].def.padMidiNote == midiNote)
                return i;
        }
    }

    if (mode == MidiMappingMode::GmOrchestral || mode == MidiMappingMode::Dual)
    {
        for (int i = 0; i < kNumTotalPads; ++i)
        {
            const auto& d = pads[static_cast<size_t>(i)].def;
            if (d.gmMidiNote == midiNote || d.gmAltMidiNote == midiNote)
                return i;
        }
    }

    return -1;
}

SampleAssetPtr SamplerEngine::selectSampleFromLayers(std::vector<VelocityLayer>& layers, int& rrCursor, int velocity127)
{
    if (layers.empty())
        return {};

    VelocityLayer* chosenLayer = &layers.back();
    for (auto& layer : layers)
    {
        if (velocity127 >= layer.minVelocity && velocity127 <= layer.maxVelocity)
        {
            chosenLayer = &layer;
            break;
        }
    }

    if (chosenLayer->roundRobins.empty())
        return {};

    const int rrIndex = rrCursor % static_cast<int>(chosenLayer->roundRobins.size());
    ++rrCursor;
    return chosenLayer->roundRobins[static_cast<size_t>(rrIndex)];
}

SamplerEngine::Voice* SamplerEngine::allocateVoiceLocked()
{
    Voice* target = nullptr;
    int oldestAge = -1;
    for (auto& v : voices)
    {
        if (!v.active)
        {
            target = &v;
            break;
        }
        if (v.ageSamples > oldestAge)
        {
            oldestAge = v.ageSamples;
            target = &v;
        }
    }
    return target;
}

void SamplerEngine::triggerMidiNote(int midiNote, float velocity01, int sampleOffset)
{
    const float vel01 = juce::jlimit(0.01f, 1.0f, velocity01);
    if (midiNote >= 0 && midiNote < 128)
        noteActivities[static_cast<size_t>(midiNote)].store(vel01, std::memory_order_relaxed);

    if (isChromaticMode())
    {
        const juce::SpinLock::ScopedLockType lock(sampleLock);
        triggerChromaticNoteLocked(midiNote, vel01, sampleOffset);
        return;
    }

    const int padIdx = findPadForMidiNote(midiNote);
    if (padIdx >= 0)
        triggerPad(padIdx, vel01, sampleOffset);
}

void SamplerEngine::releaseMidiNote(int midiNote, int /*sampleOffset*/)
{
    if (!isChromaticMode() || sustainPedalDown)
        return;

    const juce::SpinLock::ScopedLockType lock(sampleLock);
    releaseChromaticNoteLocked(midiNote);
}

void SamplerEngine::triggerChromaticNoteLocked(int midiNote, float velocity01, int sampleOffset)
{
    if (activeChromaticZones.empty())
        return;

    const int vel127 = juce::jlimit(1, 127, static_cast<int>(std::round(velocity01 * 127.0f)));
    ChromaticZoneRuntime* chosenZone = nullptr;

    for (auto& z : activeChromaticZones)
    {
        if (midiNote >= z.lowNote && midiNote <= z.highNote)
        {
            chosenZone = &z;
            break;
        }
    }

    // Clamp cleanly to nearest boundary zone if note is outside nominal range
    if (chosenZone == nullptr)
    {
        float bestDist = 1000.0f;
        for (auto& z : activeChromaticZones)
        {
            if (z.isRollZone)
                continue;
            const float d = std::abs(static_cast<float>(midiNote) - z.rootMidiFloat);
            if (d < bestDist)
            {
                bestDist = d;
                chosenZone = &z;
            }
        }
    }

    if (chosenZone == nullptr)
        return;

    auto asset = selectSampleFromLayers(chosenZone->layers, chosenZone->rrCursor, vel127);
    if (!asset || asset->buffer.getNumSamples() <= 0)
        return;

    Voice* target = allocateVoiceLocked();
    if (target == nullptr)
        return;

    // Use Pad 0's inspector parameters as the chromatic instrument's global controls
    const auto& instParams = pads[0].params;
    const auto info = getChromaticInstrumentInfo(activePreset);

    const double rateRatio = asset->sampleRate / currentSampleRate;
    const float targetPitch = static_cast<float>(midiNote + chosenZone->transposeSemitones) + instParams.tuneSemitones;
    const double pitchRatio = std::pow(2.0, static_cast<double>(targetPitch - chosenZone->rootMidiFloat) / 12.0);

    const float velCurve = 0.25f + 0.75f * std::pow(velocity01, 0.75f);
    const float gain = dbToGain(instParams.gainDb) * velCurve;

    const float panAngle = (juce::jlimit(-1.0f, 1.0f, instParams.pan) + 1.0f) * kPiOver4;
    const float panL = std::cos(panAngle);
    const float panR = std::sin(panAngle);

    target->active = true;
    target->padIndex = -1;
    target->midiNote = midiNote;
    target->chokeGroup = 0;
    target->isChromatic = true;
    target->isRoll = chosenZone->isRollZone;
    target->asset = std::move(asset);
    target->position = 0.0;
    target->increment = rateRatio * pitchRatio;
    target->startDelaySamples = std::max(0, sampleOffset);
    target->gainL = gain * panL;
    target->gainR = gain * panR;
    target->reverbSend = juce::jlimit(0.0f, 1.0f, instParams.reverbSend > 0.001f ? instParams.reverbSend : info.defaultReverbSend);
    target->envLevel = 1.0f;
    target->ageSamples = 0;
    target->choking = false;
    target->chokeGain = 1.0f;
    target->releasing = false;
    target->releaseFadeStep = 0.0f;

    const float decayParam = juce::jlimit(0.15f, 2.0f, instParams.decay);
    if (decayParam < 0.99f)
    {
        const double decayTimeSec = 0.14 + static_cast<double>(decayParam) * 2.2;
        const double totalDecaySamples = decayTimeSec * currentSampleRate;
        target->envDecayPerSample = static_cast<float>(std::pow(0.001, 1.0 / std::max(64.0, totalDecaySamples)));
    }
    else
    {
        target->envDecayPerSample = 1.0f;
    }
}

void SamplerEngine::releaseChromaticNoteLocked(int midiNote)
{
    // Rolls & sustained mallets (Vibraphone, Timpani Rolls) damp gently on Note-Off;
    // percussive mallets (Xylophone, Glockenspiel, Tubular Bells) ring out naturally unless decay is short.
    const bool dampOnRelease = (activePreset == KitPreset::Vibraphone || activePreset == KitPreset::TimpaniChromatic);
    for (auto& v : voices)
    {
        if (!v.active || !v.isChromatic || v.midiNote != midiNote)
            continue;
        if (v.isRoll || dampOnRelease)
        {
            v.releasing = true;
            const double releaseSec = v.isRoll ? 0.14 : 0.28;
            v.releaseFadeStep = 1.0f / static_cast<float>(std::max(32.0, currentSampleRate * releaseSec));
        }
    }
}

void SamplerEngine::triggerPad(int padIndex, float velocity01, int sampleOffset)
{
    if (padIndex < 0 || padIndex >= kNumTotalPads)
        return;

    const float vel01 = juce::jlimit(0.01f, 1.0f, velocity01);
    const int vel127 = juce::jlimit(1, 127, static_cast<int>(std::round(vel01 * 127.0f)));

    const juce::SpinLock::ScopedLockType lock(sampleLock);
    auto& slot = pads[static_cast<size_t>(padIndex)];

    if (isChromaticMode() && !slot.usingCustomSample)
    {
        // Trigger a musical audition note from the chromatic instrument when pads/UI click occurs
        const auto info = getChromaticInstrumentInfo(activePreset);
        const int span = std::max(1, info.rangeHighMidi - info.rangeLowMidi);
        const int note = info.rangeLowMidi + (padIndex * span) / std::max(1, kNumTotalPads - 1);
        triggerChromaticNoteLocked(note, vel01, sampleOffset);
        padActivities[static_cast<size_t>(padIndex)].store(vel01, std::memory_order_relaxed);
        return;
    }

    auto asset = selectSampleFromLayers(slot.activeLayers, slot.rrCursor, vel127);
    if (!asset || asset->buffer.getNumSamples() <= 0)
        return;

    // Choke any active voices sharing the same non-zero chokeGroup (Triangle Mute/Open, Piatti Choke, Snare, Tambourine)
    if (slot.def.chokeGroup > 0)
    {
        const float fadeStep = 1.0f / static_cast<float>(std::max(16.0, currentSampleRate * 0.014));
        for (auto& v : voices)
        {
            if (v.active && !v.choking && v.chokeGroup == slot.def.chokeGroup)
            {
                v.choking = true;
                v.chokeFadeStep = fadeStep;
            }
        }
    }

    Voice* target = allocateVoiceLocked();
    if (target == nullptr)
        return;

    const double rateRatio = asset->sampleRate / currentSampleRate;
    const double pitchRatio = std::pow(2.0, static_cast<double>(slot.params.tuneSemitones) / 12.0);
    const float velCurve = 0.25f + 0.75f * std::pow(vel01, 0.75f);
    const float gain = dbToGain(slot.params.gainDb) * velCurve;

    const float panAngle = (juce::jlimit(-1.0f, 1.0f, slot.params.pan) + 1.0f) * kPiOver4;
    const float panL = std::cos(panAngle);
    const float panR = std::sin(panAngle);

    target->active = true;
    target->padIndex = padIndex;
    target->midiNote = slot.def.padMidiNote;
    target->chokeGroup = slot.def.chokeGroup;
    target->isChromatic = false;
    target->isRoll = false;
    target->asset = std::move(asset);
    target->position = 0.0;
    target->increment = rateRatio * pitchRatio;
    target->startDelaySamples = std::max(0, sampleOffset);
    target->gainL = gain * panL;
    target->gainR = gain * panR;
    target->reverbSend = juce::jlimit(0.0f, 1.0f, slot.params.reverbSend);
    target->envLevel = 1.0f;
    target->ageSamples = 0;
    target->choking = false;
    target->chokeGain = 1.0f;
    target->releasing = false;
    target->releaseFadeStep = 0.0f;

    const float decayParam = juce::jlimit(0.15f, 2.0f, slot.params.decay);
    if (decayParam < 0.99f)
    {
        const double decayTimeSec = 0.08 + static_cast<double>(decayParam) * 1.65;
        const double totalDecaySamples = decayTimeSec * currentSampleRate;
        target->envDecayPerSample = static_cast<float>(std::pow(0.001, 1.0 / std::max(64.0, totalDecaySamples)));
    }
    else
    {
        target->envDecayPerSample = 1.0f;
    }

    padActivities[static_cast<size_t>(padIndex)].store(vel01, std::memory_order_relaxed);
}

void SamplerEngine::allNotesOff()
{
    for (auto& v : voices)
        v.active = false;
    sustainPedalDown = false;
}

void SamplerEngine::process(juce::AudioBuffer<float>& outputBuffer,
                            const juce::MidiBuffer& midiMessages,
                            int numSamples)
{
    const int numOutCh = outputBuffer.getNumChannels();
    if (numOutCh <= 0 || numSamples <= 0)
        return;

    outputBuffer.clear(0, numSamples);
    if (reverbBuffer.getNumSamples() < numSamples)
        reverbBuffer.setSize(2, numSamples, false, false, true);
    reverbBuffer.clear(0, numSamples);

    for (const auto metadata : midiMessages)
    {
        const auto msg = metadata.getMessage();
        const int pos = juce::jlimit(0, numSamples - 1, metadata.samplePosition);
        if (msg.isNoteOn())
        {
            triggerMidiNote(msg.getNoteNumber(), msg.getFloatVelocity(), pos);
        }
        else if (msg.isNoteOff())
        {
            releaseMidiNote(msg.getNoteNumber(), pos);
        }
        else if (msg.isController() && msg.getControllerNumber() == 64)
        {
            const bool down = msg.getControllerValue() >= 64;
            if (sustainPedalDown && !down && isChromaticMode())
            {
                const juce::SpinLock::ScopedLockType lock(sampleLock);
                for (auto& v : voices)
                {
                    if (v.active && v.isChromatic && !v.releasing)
                    {
                        v.releasing = true;
                        v.releaseFadeStep = 1.0f / static_cast<float>(std::max(32.0, currentSampleRate * 0.25));
                    }
                }
            }
            sustainPedalDown = down;
        }
        else if (msg.isAllNotesOff() || msg.isAllSoundOff())
        {
            allNotesOff();
        }
    }

    float* dryL = outputBuffer.getWritePointer(0);
    float* dryR = numOutCh > 1 ? outputBuffer.getWritePointer(1) : dryL;
    float* revL = reverbBuffer.getWritePointer(0);
    float* revR = reverbBuffer.getWritePointer(1);

    for (auto& v : voices)
    {
        if (!v.active || v.asset == nullptr)
            continue;

        const int len = v.asset->buffer.getNumSamples();
        const float* srcL = v.asset->buffer.getReadPointer(0);
        const float* srcR = v.asset->buffer.getReadPointer(1);

        for (int s = 0; s < numSamples; ++s)
        {
            if (v.startDelaySamples > 0)
            {
                --v.startDelaySamples;
                continue;
            }

            const int idx0 = static_cast<int>(v.position);
            if (idx0 >= len - 1)
            {
                v.active = false;
                break;
            }

            const float frac = static_cast<float>(v.position - static_cast<double>(idx0));
            float sampleL = srcL[idx0] + frac * (srcL[idx0 + 1] - srcL[idx0]);
            float sampleR = srcR[idx0] + frac * (srcR[idx0 + 1] - srcR[idx0]);

            float amp = v.envLevel;
            if (v.choking)
            {
                amp *= v.chokeGain;
                v.chokeGain -= v.chokeFadeStep;
                if (v.chokeGain <= 0.0f)
                {
                    v.active = false;
                    break;
                }
            }
            if (v.releasing)
            {
                amp *= v.chokeGain;
                v.chokeGain -= v.releaseFadeStep;
                if (v.chokeGain <= 0.0f)
                {
                    v.active = false;
                    break;
                }
            }

            const float outL = sampleL * v.gainL * amp;
            const float outR = sampleR * v.gainR * amp;

            dryL[s] += outL;
            if (numOutCh > 1)
                dryR[s] += outR;

            revL[s] += outL * v.reverbSend;
            revR[s] += outR * v.reverbSend;

            v.position += v.increment;
            v.envLevel *= v.envDecayPerSample;
            ++v.ageSamples;

            if (v.envLevel < 0.0005f)
            {
                v.active = false;
                break;
            }
        }
    }

    // Master Concert Hall Reverb
    const float revMix = juce::jlimit(0.0f, 1.0f, masterParams.reverbMix);
    if (revMix > 0.001f)
    {
        juce::dsp::AudioBlock<float> revBlock(reverbBuffer.getArrayOfWritePointers(), 2, static_cast<size_t>(numSamples));
        juce::dsp::ProcessContextReplacing<float> revCtx(revBlock);
        reverb.process(revCtx);
        for (int s = 0; s < numSamples; ++s)
        {
            dryL[s] += revL[s] * revMix;
            if (numOutCh > 1)
                dryR[s] += revR[s] * revMix;
        }
    }

    // Master Punch, Tone EQ, Gain, Soft Limiter & Peak Meters
    const float punchDrive = 1.0f + juce::jlimit(0.0f, 1.0f, masterParams.punch) * 1.4f;
    const float masterGain = dbToGain(masterParams.masterGainDb);
    const float tone = juce::jlimit(-1.0f, 1.0f, masterParams.tone);
    const float lpCoeff = static_cast<float>(1.0 - std::exp(-2.0 * 3.14159265359 * 2600.0 / currentSampleRate));

    float blockPeakL = 0.0f;
    float blockPeakR = 0.0f;

    for (int s = 0; s < numSamples; ++s)
    {
        float l = dryL[s];
        float r = numOutCh > 1 ? dryR[s] : l;

        if (punchDrive > 1.01f)
        {
            l = std::tanh(l * punchDrive) / std::tanh(punchDrive);
            r = std::tanh(r * punchDrive) / std::tanh(punchDrive);
        }

        if (std::abs(tone) > 0.01f)
        {
            toneLpL += lpCoeff * (l - toneLpL);
            toneLpR += lpCoeff * (r - toneLpR);
            const float hpL = l - toneLpL;
            const float hpR = r - toneLpR;
            if (tone > 0.0f)
            {
                l += hpL * tone * 0.45f;
                r += hpR * tone * 0.45f;
            }
            else
            {
                l = l + (toneLpL - l) * (-tone) * 0.65f;
                r = r + (toneLpR - r) * (-tone) * 0.65f;
            }
        }

        l = softLimit(l * masterGain);
        r = softLimit(r * masterGain);

        dryL[s] = l;
        if (numOutCh > 1)
            dryR[s] = r;

        blockPeakL = std::max(blockPeakL, std::abs(l));
        blockPeakR = std::max(blockPeakR, std::abs(r));
    }

    peakLeft.store(blockPeakL, std::memory_order_relaxed);
    peakRight.store(blockPeakR, std::memory_order_relaxed);
}

bool SamplerEngine::isPadLoaded(int padIndex) const
{
    if (padIndex < 0 || padIndex >= kNumTotalPads)
        return false;
    const juce::SpinLock::ScopedLockType lock(sampleLock);
    return !pads[static_cast<size_t>(padIndex)].activeLayers.empty();
}

int SamplerEngine::getLoadedSampleCountForPad(int padIndex) const
{
    if (padIndex < 0 || padIndex >= kNumTotalPads)
        return 0;
    const juce::SpinLock::ScopedLockType lock(sampleLock);
    int count = 0;
    for (const auto& layer : pads[static_cast<size_t>(padIndex)].activeLayers)
        count += static_cast<int>(layer.roundRobins.size());
    return count;
}

int SamplerEngine::getLoadedChromaticZoneCount() const
{
    const juce::SpinLock::ScopedLockType lock(sampleLock);
    return static_cast<int>(activeChromaticZones.size());
}

juce::String SamplerEngine::getCustomSampleName(int padIndex) const
{
    if (padIndex < 0 || padIndex >= kNumTotalPads)
        return {};
    const juce::SpinLock::ScopedLockType lock(sampleLock);
    return pads[static_cast<size_t>(padIndex)].customSampleName;
}

bool SamplerEngine::hasCustomSample(int padIndex) const
{
    if (padIndex < 0 || padIndex >= kNumTotalPads)
        return false;
    const juce::SpinLock::ScopedLockType lock(sampleLock);
    return pads[static_cast<size_t>(padIndex)].usingCustomSample;
}

float SamplerEngine::consumePadActivity(int padIndex)
{
    if (padIndex < 0 || padIndex >= kNumTotalPads)
        return 0.0f;
    return padActivities[static_cast<size_t>(padIndex)].exchange(0.0f, std::memory_order_relaxed);
}

float SamplerEngine::consumeNoteActivity(int midiNote)
{
    if (midiNote < 0 || midiNote >= 128)
        return 0.0f;
    return noteActivities[static_cast<size_t>(midiNote)].exchange(0.0f, std::memory_order_relaxed);
}

std::vector<PadDef> SamplerEngine::getPadDefinitions() const
{
    const juce::SpinLock::ScopedLockType lock(sampleLock);
    std::vector<PadDef> defs;
    defs.reserve(kNumTotalPads);
    for (const auto& p : pads)
        defs.push_back(p.def);
    return defs;
}

} // namespace donkey
