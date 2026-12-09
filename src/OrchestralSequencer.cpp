#include "OrchestralSequencer.h"
#include <algorithm>
#include <cmath>

namespace donkey
{

OrchestralSequencer::OrchestralSequencer()
{
    buildPatterns();
}

void OrchestralSequencer::prepare(double sr)
{
    sampleRate = sr > 1000.0 ? sr : 44100.0;
    reset();
}

void OrchestralSequencer::reset()
{
    currentStep = 0;
    samplesUntilNextStep = 0.0;
}

void OrchestralSequencer::setPlaying(bool shouldPlay)
{
    if (playing != shouldPlay)
    {
        playing = shouldPlay;
        if (playing)
            reset();
    }
}

void OrchestralSequencer::setPattern(AuditionPattern pattern)
{
    currentPattern = pattern;
}

void OrchestralSequencer::setKitPreset(KitPreset preset)
{
    currentPreset = preset;
}

void OrchestralSequencer::setBpm(double bpm)
{
    currentBpm = std::clamp(bpm, 50.0, 200.0);
}

void OrchestralSequencer::buildPatterns()
{
    // Pattern 0: Sinfonia Clasica (Timpani + Gran Cassa + Piatti + Triangle + Snare)
    fullKitPatterns[0] = {
        { 0, 4, 0.96f, false }, { 0, 0, 0.90f, false }, { 0, 11, 0.85f, false },
        { 4, 2, 0.78f, false }, { 4, 8, 0.65f, false },
        { 6, 0, 0.70f, false },
        { 8, 4, 0.88f, false }, { 8, 1, 0.84f, false }, { 8, 15, 0.68f, false },
        { 12, 6, 0.74f, false }, { 12, 9, 0.62f, false },
        { 14, 2, 0.78f, false },
        { 16, 4, 0.94f, false }, { 16, 0, 0.92f, false }, { 16, 8, 0.72f, false },
        { 20, 6, 0.72f, false }, { 20, 1, 0.76f, false },
        { 22, 2, 0.80f, false },
        { 24, 3, 0.82f, false }, { 24, 12, 0.72f, false },
        { 28, 10, 0.66f, false }, { 30, 0, 0.88f, false }, { 30, 6, 0.80f, false }
    };

    // Pattern 1: Marcha & Scherzo (Snare ostinato + Mallets + Triangle)
    fullKitPatterns[1] = {
        { 0, 6, 0.90f, false }, { 0, 4, 0.86f, false }, { 0, 17, 0.82f, false },
        { 2, 6, 0.55f, false }, { 3, 6, 0.62f, false },
        { 4, 6, 0.85f, false }, { 4, 18, 0.76f, false }, { 4, 8, 0.64f, false },
        { 6, 6, 0.58f, false }, { 7, 6, 0.64f, false },
        { 8, 6, 0.88f, false }, { 8, 4, 0.80f, false }, { 8, 17, 0.80f, false },
        { 10, 6, 0.54f, false }, { 12, 6, 0.86f, false }, { 12, 9, 0.66f, false },
        { 14, 6, 0.65f, false }, { 15, 6, 0.72f, false },
        { 16, 6, 0.92f, false }, { 16, 4, 0.88f, false }, { 16, 17, 0.84f, false },
        { 18, 6, 0.58f, false }, { 20, 6, 0.84f, false }, { 20, 18, 0.78f, false },
        { 22, 6, 0.60f, false }, { 24, 7, 0.82f, false }, { 24, 15, 0.70f, false },
        { 28, 6, 0.88f, false }, { 30, 11, 0.82f, false }
    };

    // Pattern 2: Fanfarria de Sala (Chimes + Tam-Tam + Sus Cymbal + Timpani)
    fullKitPatterns[2] = {
        { 0, 19, 0.92f, false }, { 0, 14, 0.82f, false }, { 0, 4, 0.88f, false },
        { 4, 18, 0.75f, false }, { 6, 8, 0.66f, false },
        { 8, 13, 0.78f, false }, { 8, 1, 0.82f, false },
        { 12, 19, 0.86f, false }, { 14, 2, 0.76f, false },
        { 16, 11, 0.88f, false }, { 16, 0, 0.90f, false }, { 16, 19, 0.90f, false },
        { 20, 18, 0.76f, false }, { 22, 8, 0.70f, false },
        { 24, 3, 0.84f, false }, { 26, 15, 0.72f, false },
        { 28, 16, 0.76f, false }, { 30, 2, 0.86f, false }
    };

    // Aux & Effects Kit audition
    auxEffectsPattern = {
        { 0, 0, 0.85f, false }, { 0, 4, 0.82f, false }, { 0, 12, 0.80f, false },
        { 4, 1, 0.75f, false }, { 4, 17, 0.76f, false },
        { 6, 13, 0.68f, false },
        { 8, 3, 0.82f, false }, { 8, 15, 0.84f, false },
        { 12, 12, 0.80f, false }, { 12, 16, 0.72f, false },
        { 16, 0, 0.86f, false }, { 16, 9, 0.78f, false },
        { 20, 1, 0.74f, false }, { 20, 18, 0.82f, false },
        { 24, 2, 0.76f, false }, { 24, 14, 0.75f, false },
        { 28, 19, 0.78f, false }, { 30, 11, 0.72f, false }
    };

    // Chromatic Timpani motif (C2-G2-C3 hits + C5 roll)
    timpaniMelodicPattern = {
        { 0, 36, 0.94f, true }, { 4, 43, 0.80f, true }, { 6, 48, 0.86f, true },
        { 8, 36, 0.90f, true }, { 12, 41, 0.82f, true }, { 14, 43, 0.86f, true },
        { 16, 48, 0.96f, true }, { 20, 43, 0.78f, true }, { 22, 41, 0.82f, true },
        { 24, 67, 0.84f, true }, // G2 Timpani Roll (G4=67 -> -24 = G2)
        { 30, 36, 0.95f, true }
    };

    // Xylophone playful orchestral Scherzo (C5-E5-G5-C6)
    malletArpeggioPattern = {
        { 0, 72, 0.88f, true }, { 2, 76, 0.78f, true }, { 4, 79, 0.84f, true }, { 6, 84, 0.92f, true },
        { 8, 83, 0.82f, true }, { 10, 79, 0.76f, true }, { 12, 76, 0.80f, true }, { 14, 74, 0.74f, true },
        { 16, 72, 0.90f, true }, { 18, 75, 0.80f, true }, { 20, 79, 0.85f, true }, { 22, 84, 0.94f, true },
        { 24, 86, 0.88f, true }, { 26, 84, 0.82f, true }, { 28, 79, 0.78f, true }, { 30, 72, 0.86f, true }
    };

    // Marimba rich 5-octave arpeggio (C2-G2-E3-C4-G4-E5)
    marimbaBassPattern = {
        { 0, 36, 0.90f, true }, { 2, 43, 0.76f, true }, { 4, 52, 0.82f, true }, { 6, 60, 0.86f, true },
        { 8, 67, 0.84f, true }, { 10, 64, 0.74f, true }, { 12, 60, 0.80f, true }, { 14, 55, 0.72f, true },
        { 16, 41, 0.88f, true }, { 18, 48, 0.76f, true }, { 20, 57, 0.82f, true }, { 22, 65, 0.86f, true },
        { 24, 67, 0.85f, true }, { 26, 62, 0.76f, true }, { 28, 59, 0.78f, true }, { 30, 48, 0.84f, true }
    };

    // Glockenspiel / Vibraphone motif
    glockVibesPattern = {
        { 0, 72, 0.84f, true }, { 4, 76, 0.78f, true }, { 8, 79, 0.86f, true },
        { 12, 84, 0.90f, true }, { 16, 83, 0.82f, true }, { 20, 79, 0.76f, true },
        { 24, 77, 0.80f, true }, { 28, 74, 0.75f, true }
    };

    // Tubular Bells cathedral chime progression (C4-G4-A4-F4)
    chimesFanfarePattern = {
        { 0, 60, 0.92f, true }, { 6, 67, 0.86f, true },
        { 12, 69, 0.88f, true }, { 16, 65, 0.90f, true },
        { 22, 64, 0.84f, true }, { 28, 60, 0.92f, true }
    };
}

void OrchestralSequencer::process(SamplerEngine& engine, int numSamples)
{
    if (!playing || numSamples <= 0)
        return;

    const double stepDurationSamples = (60.0 / currentBpm / 4.0) * sampleRate;

    const std::vector<StepHit>* activePattern = nullptr;
    switch (currentPreset)
    {
        case KitPreset::SymphonicFullKit:
            activePattern = &fullKitPatterns[static_cast<size_t>(std::clamp(static_cast<int>(currentPattern), 0, 2))];
            break;
        case KitPreset::AuxAndEffects:
            activePattern = &auxEffectsPattern;
            break;
        case KitPreset::TimpaniChromatic:
            activePattern = &timpaniMelodicPattern;
            break;
        case KitPreset::XylophoneHard:
        case KitPreset::XylophoneMed:
            activePattern = &malletArpeggioPattern;
            break;
        case KitPreset::MarimbaConcert:
            activePattern = &marimbaBassPattern;
            break;
        case KitPreset::Glockenspiel:
        case KitPreset::Vibraphone:
            activePattern = &glockVibesPattern;
            break;
        case KitPreset::TubularBells:
            activePattern = &chimesFanfarePattern;
            break;
    }

    if (activePattern == nullptr)
        return;

    int cursor = 0;
    while (cursor < numSamples)
    {
        if (samplesUntilNextStep <= 0.0)
        {
            for (const auto& hit : *activePattern)
            {
                if (hit.step == currentStep)
                {
                    if (hit.isMidiNote)
                        engine.triggerMidiNote(hit.padOrNote, hit.velocity, cursor);
                    else
                        engine.triggerPad(hit.padOrNote, hit.velocity, cursor);
                }
            }

            currentStep = (currentStep + 1) % kNumSteps;
            samplesUntilNextStep += stepDurationSamples;
        }

        const int remaining = numSamples - cursor;
        const int advance = std::max(1, std::min(remaining, static_cast<int>(std::ceil(samplesUntilNextStep))));
        cursor += advance;
        samplesUntilNextStep -= static_cast<double>(advance);
    }
}

} // namespace donkey
