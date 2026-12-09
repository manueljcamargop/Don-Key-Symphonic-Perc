#include "../src/OrchestralSequencer.h"
#include "../src/SamplerEngine.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <iostream>

using namespace donkey;

namespace
{

float computeRms(const juce::AudioBuffer<float>& buf)
{
    double sumSq = 0.0;
    const int n = buf.getNumSamples();
    const int chs = buf.getNumChannels();
    for (int c = 0; c < chs; ++c)
    {
        const float* p = buf.getReadPointer(c);
        for (int i = 0; i < n; ++i)
        {
            assert(std::isfinite(p[i]));
            assert(std::abs(p[i]) <= 1.01f);
            sumSq += static_cast<double>(p[i]) * static_cast<double>(p[i]);
        }
    }
    return static_cast<float>(std::sqrt(sumSq / std::max(1, n * chs)));
}

void testAllPresetsAndSamples()
{
    SamplerEngine engine;
    engine.loadEmbeddedSamples();
    engine.prepare(44100.0, 512);

    MasterParams mp;
    mp.midiMode = MidiMappingMode::Dual;
    engine.setMasterParams(mp);

    const auto presetNames = getPresetNames();
    for (int pIdx = 0; pIdx < kNumPresets; ++pIdx)
    {
        const auto preset = static_cast<KitPreset>(pIdx);
        engine.applyPreset(preset, true);

        if (!isChromaticPreset(preset))
        {
            const auto defs = engine.getPadDefinitions();
            assert(static_cast<int>(defs.size()) == kNumTotalPads);

            for (int i = 0; i < kNumTotalPads; ++i)
            {
                assert(engine.isPadLoaded(i));
                assert(engine.getLoadedSampleCountForPad(i) > 0);

                engine.reset();
                juce::AudioBuffer<float> buf(2, 2048);
                juce::MidiBuffer midi;
                engine.triggerPad(i, 0.9f, 0);
                engine.process(buf, midi, 2048);
                const float rms = computeRms(buf);
                if (rms <= 0.0004f)
                {
                    std::cerr << "FAIL: Preset '" << presetNames[static_cast<size_t>(pIdx)]
                              << "' Pad " << i << " (" << defs[static_cast<size_t>(i)].displayName
                              << ") rendered silent audio (rms=" << rms << ")\n";
                    std::abort();
                }
            }
        }
        else
        {
            const int zones = engine.getLoadedChromaticZoneCount();
            assert(zones > 0);
            const auto info = getChromaticInstrumentInfo(preset);

            // Test low, mid, high notes + roll range if present
            std::vector<int> testNotes = {
                info.rangeLowMidi,
                (info.rangeLowMidi + info.rangeHighMidi) / 2,
                info.rangeHighMidi
            };
            if (info.rollLowMidi >= 0)
                testNotes.push_back((info.rollLowMidi + info.rollHighMidi) / 2);

            for (int note : testNotes)
            {
                engine.reset();
                juce::AudioBuffer<float> buf(2, 2048);
                juce::MidiBuffer midi;
                engine.triggerMidiNote(note, 0.85f, 0);
                engine.process(buf, midi, 2048);
                const float rms = computeRms(buf);
                if (rms <= 0.0004f)
                {
                    std::cerr << "FAIL: Chromatic Preset '" << presetNames[static_cast<size_t>(pIdx)]
                              << "' MIDI note " << note << " rendered silent audio (rms=" << rms << ")\n";
                    std::abort();
                }
            }
        }
    }

    std::cout << "[PASS] All " << kNumPresets << " symphonic presets (pads + chromatic zones) loaded CC0 FLAC samples and rendered valid audio.\n";
}

void testMidiMappingModes()
{
    SamplerEngine engine;
    engine.loadEmbeddedSamples();
    engine.applyPreset(KitPreset::SymphonicFullKit, true);
    engine.prepare(44100.0, 512);

    MasterParams mp;
    mp.midiMode = MidiMappingMode::Dual;
    engine.setMasterParams(mp);

    assert(engine.findPadForMidiNote(36) == 0);  // Pad 0 (Timbal Grave)
    assert(engine.findPadForMidiNote(44) == 8);  // Pad 8 (Triangulo Abierto)
    assert(engine.findPadForMidiNote(57) == 11); // GM Crash 2 -> Piatti
    assert(engine.findPadForMidiNote(81) == 8);  // GM Open Triangle -> Triangulo Abierto
    assert(engine.findPadForMidiNote(80) == 9);  // GM Mute Triangle -> Triangulo Apagado

    mp.midiMode = MidiMappingMode::PadsOnly;
    engine.setMasterParams(mp);
    assert(engine.findPadForMidiNote(36) == 0);
    assert(engine.findPadForMidiNote(81) == -1);

    mp.midiMode = MidiMappingMode::GmOrchestral;
    engine.setMasterParams(mp);
    assert(engine.findPadForMidiNote(36) == 4);  // GM Bass Drum -> Gran Cassa
    assert(engine.findPadForMidiNote(38) == 6);  // GM Snare -> Caja Sinfonica
    assert(engine.findPadForMidiNote(81) == 8);  // GM Open Triangle

    std::cout << "[PASS] MIDI mapping modes (Dual / PadsOnly / GmOrchestral) behave as expected.\n";
}

void testChokeGroupSilencesOpenTriangle()
{
    auto renderSequence = [](bool sendTriangleMute) {
        SamplerEngine engine;
        engine.loadEmbeddedSamples();
        engine.applyPreset(KitPreset::SymphonicFullKit, true);
        engine.prepare(44100.0, 512);
        MasterParams mp;
        mp.reverbMix = 0.0f;
        engine.setMasterParams(mp);

        engine.triggerPad(8, 1.0f, 0); // Triangulo Abierto (choke group 1)

        juce::AudioBuffer<float> block(2, 512);
        juce::MidiBuffer emptyMidi;
        for (int b = 0; b < 4; ++b)
            engine.process(block, emptyMidi, 512);

        if (sendTriangleMute)
        {
            auto pp = engine.getPadParams(9); // Triangulo Apagado (choke group 1)
            pp.gainDb = -60.0f;
            engine.setPadParams(9, pp);
            engine.triggerPad(9, 0.5f, 0);
        }

        for (int b = 0; b < 4; ++b)
            engine.process(block, emptyMidi, 512);

        return computeRms(block);
    };

    const float openTailRms = renderSequence(false);
    const float chokedTailRms = renderSequence(true);
    assert(openTailRms > 0.005f);
    assert(chokedTailRms < openTailRms * 0.1f);
    std::cout << "[PASS] Choke group silences open triangle (openRms=" << openTailRms
              << ", chokedRms=" << chokedTailRms << ").\n";
}

void testOrchestralSequencerAllPresets()
{
    SamplerEngine engine;
    engine.loadEmbeddedSamples();
    engine.prepare(44100.0, 512);

    OrchestralSequencer seq;
    seq.prepare(44100.0);
    seq.setBpm(120.0);
    seq.setPlaying(true);

    for (int pIdx = 0; pIdx < kNumPresets; ++pIdx)
    {
        const auto preset = static_cast<KitPreset>(pIdx);
        engine.applyPreset(preset, true);
        seq.setKitPreset(preset);
        seq.reset();

        double totalRms = 0.0;
        juce::AudioBuffer<float> block(2, 512);
        juce::MidiBuffer midi;
        for (int b = 0; b < 90; ++b)
        {
            seq.process(engine, 512);
            engine.process(block, midi, 512);
            totalRms += computeRms(block);
        }
        assert(totalRms > 0.2);
    }

    std::cout << "[PASS] OrchestralSequencer renders valid audio across all " << kNumPresets << " presets.\n";
}

} // namespace

int main()
{
    testAllPresetsAndSamples();
    testMidiMappingModes();
    testChokeGroupSilencesOpenTriangle();
    testOrchestralSequencerAllPresets();
    std::cout << "ALL DON-KEY SYMPHONIC PERC TESTS PASSED.\n";
    return 0;
}
