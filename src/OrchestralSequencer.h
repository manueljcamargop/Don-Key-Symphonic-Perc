#pragma once

#include "SamplerEngine.h"
#include <array>
#include <vector>

namespace donkey
{

enum class AuditionPattern : int
{
    SinfoniaClasica = 0,
    MarchaScherzo = 1,
    FanfarriaSala = 2
};

class OrchestralSequencer
{
public:
    static constexpr int kNumSteps = 32; // 2 bars of 16th-notes

    OrchestralSequencer();

    void prepare(double sampleRate);
    void reset();

    void setPlaying(bool shouldPlay);
    bool isPlaying() const { return playing; }

    void setPattern(AuditionPattern pattern);
    AuditionPattern getPattern() const { return currentPattern; }

    void setKitPreset(KitPreset preset);

    void setBpm(double bpm);
    double getBpm() const { return currentBpm; }

    void process(SamplerEngine& engine, int numSamples);

private:
    struct StepHit
    {
        int step = 0;
        int padOrNote = 0;
        float velocity = 0.8f;
        bool isMidiNote = false;
    };

    void buildPatterns();

    double sampleRate = 44100.0;
    bool playing = false;
    AuditionPattern currentPattern = AuditionPattern::SinfoniaClasica;
    KitPreset currentPreset = KitPreset::SymphonicFullKit;
    double currentBpm = 116.0;

    int currentStep = 0;
    double samplesUntilNextStep = 0.0;

    std::array<std::vector<StepHit>, 3> fullKitPatterns;
    std::vector<StepHit> auxEffectsPattern;
    std::vector<StepHit> timpaniMelodicPattern;
    std::vector<StepHit> malletArpeggioPattern;
    std::vector<StepHit> marimbaBassPattern;
    std::vector<StepHit> glockVibesPattern;
    std::vector<StepHit> chimesFanfarePattern;
};

} // namespace donkey
