#pragma once

#include <array>
#include <vector>

namespace donkey
{

constexpr int kNumMainPads = 16;
constexpr int kNumExtraPads = 4;
constexpr int kNumTotalPads = kNumMainPads + kNumExtraPads;
constexpr int kNumPresets = 9;

enum class MidiMappingMode : int
{
    Dual = 0,         // Responds to Pads (C1-G2 / 36-55) AND GM Orchestral Percussion (57-84)
    PadsOnly = 1,     // Chromatic pads C1-G2 (36-55)
    GmOrchestral = 2  // General MIDI Orchestral Percussion standard (35-84)
};

enum class KitPreset : int
{
    SymphonicFullKit = 0,
    AuxAndEffects = 1,
    TimpaniChromatic = 2,
    XylophoneHard = 3,
    XylophoneMed = 4,
    MarimbaConcert = 5,
    Glockenspiel = 6,
    Vibraphone = 7,
    TubularBells = 8
};

inline bool isChromaticPreset(KitPreset p)
{
    return static_cast<int>(p) >= static_cast<int>(KitPreset::TimpaniChromatic);
}

enum class PadSection : int
{
    Timpani = 0,
    Drums = 1,
    Cymbals = 2,
    Triangles = 3,
    Mallets = 4,
    Aux = 5
};

struct SampleLayerDef
{
    int minVelocity = 1;
    int maxVelocity = 127;
    std::vector<const char*> filenames;
};

struct PadDef
{
    int index = 0;
    const char* id = "";
    const char* displayName = "";
    const char* noteLabel = "";
    PadSection section = PadSection::Drums;
    int padMidiNote = 36;
    int gmMidiNote = -1;
    int gmAltMidiNote = -1;
    int chokeGroup = 0;
    float defaultGainDb = 0.0f;
    float defaultPan = 0.0f;
    float defaultPitchSemitones = 0.0f;
    float defaultDecay = 1.0f;
    float defaultReverbSend = 0.28f;
    std::vector<SampleLayerDef> layers;
};

struct ChromaticZoneDef
{
    float rootMidiFloat = 60.0f;
    int lowNote = 0;
    int highNote = 127;
    int transposeSemitones = 0;
    bool isRollZone = false;
    std::vector<SampleLayerDef> layers;
};

struct ChromaticInstrumentInfo
{
    const char* title = "";
    const char* subtitle = "";
    int rangeLowMidi = 36;
    int rangeHighMidi = 96;
    int rollLowMidi = -1;
    int rollHighMidi = -1;
    float defaultReverbSend = 0.28f;
    float defaultDecay = 1.0f;
    PadSection accentSection = PadSection::Mallets;
};

inline std::vector<const char*> getPresetNames()
{
    return {
        "1. Orquesta Sinfonica (Kit)",
        "2. Triangulos, Platillos y Efectos",
        "3. Timbales Sinfonicos (Timpani)",
        "4. Xilofono (Baqueta Dura)",
        "5. Xilofono (Baqueta Media)",
        "6. Marimba Sinfonica",
        "7. Glockenspiel (Carillon)",
        "8. Vibrafono Sinfonico",
        "9. Campanas Tubulares (Chimes)"
    };
}

inline ChromaticInstrumentInfo getChromaticInstrumentInfo(KitPreset preset)
{
    switch (preset)
    {
        case KitPreset::TimpaniChromatic:
            return {
                "Timbales Sinfonicos (Timpani)",
                "Golpes C2-C4 (3 capas x 2 RR)  |  Redobles C#4-C6",
                36, 60, 61, 84, 0.30f, 1.0f, PadSection::Timpani
            };
        case KitPreset::XylophoneHard:
            return {
                "Xilofono de Concierto (Baqueta Dura)",
                "Registro sinfonico F3-C7  |  Ataque brillante VCSL CC0",
                53, 96, -1, -1, 0.26f, 0.95f, PadSection::Mallets
            };
        case KitPreset::XylophoneMed:
            return {
                "Xilofono (Baqueta Media)",
                "Registro sinfonico F3-C7  |  Timbre calido y articulado",
                53, 96, -1, -1, 0.26f, 0.95f, PadSection::Mallets
            };
        case KitPreset::MarimbaConcert:
            return {
                "Marimba Sinfonica (5 Octavas)",
                "Registro F1-C6  |  3 capas dinamicas (soft / med / loud)",
                29, 84, -1, -1, 0.28f, 1.0f, PadSection::Mallets
            };
        case KitPreset::Glockenspiel:
            return {
                "Glockenspiel (Carillon Orquestal)",
                "Registro G4-C7  |  3 capas dinamicas cristalinas",
                67, 96, -1, -1, 0.32f, 1.0f, PadSection::Triangles
            };
        case KitPreset::Vibraphone:
            return {
                "Vibrafono Sinfonico",
                "Registro F2-E5  |  Baqueta suave (pp-mp) / dura (mf-ff)",
                41, 76, -1, -1, 0.34f, 1.0f, PadSection::Aux
            };
        case KitPreset::TubularBells:
            return {
                "Campanas Tubulares (Chimes)",
                "Registro C3-F5  |  Resonancia de catedral (2 capas)",
                48, 77, -1, -1, 0.38f, 1.0f, PadSection::Cymbals
            };
        case KitPreset::SymphonicFullKit:
        case KitPreset::AuxAndEffects:
        default:
            return {};
    }
}

inline std::vector<ChromaticZoneDef> getChromaticZones(KitPreset preset)
{
    if (preset == KitPreset::TimpaniChromatic)
    {
        return {
            // Timpani Hits (C2=36 .. C4=60) with measured exact pitch roots
            { 41.53f, 36, 44, 0, false, {
                { 1, 48,   { "timp1_hit_v1_rr1.flac", "timp1_hit_v1_rr2.flac" } },
                { 49, 92,  { "timp1_hit_v2_rr1.flac", "timp1_hit_v2_rr2.flac" } },
                { 93, 127, { "timp1_hit_v3_rr1.flac", "timp1_hit_v3_rr2.flac" } }
            }},
            { 46.86f, 45, 48, 0, false, {
                { 1, 48,   { "timp2_hit_v1_rr1.flac", "timp2_hit_v1_rr2.flac" } },
                { 49, 92,  { "timp2_hit_v2_rr1.flac", "timp2_hit_v2_rr2.flac" } },
                { 93, 127, { "timp2_hit_v3_rr1.flac", "timp2_hit_v3_rr2.flac" } }
            }},
            { 49.48f, 49, 50, 0, false, {
                { 1, 48,   { "timp3_hit_v1_rr1.flac", "timp3_hit_v1_rr2.flac" } },
                { 49, 92,  { "timp3_hit_v2_rr1.flac", "timp3_hit_v2_rr2.flac" } },
                { 93, 127, { "timp3_hit_v3_rr1.flac", "timp3_hit_v3_rr2.flac" } }
            }},
            { 52.43f, 51, 53, 0, false, {
                { 1, 48,   { "timp4_hit_v1_rr1.flac", "timp4_hit_v1_rr2.flac" } },
                { 49, 92,  { "timp4_hit_v2_rr1.flac", "timp4_hit_v2_rr2.flac" } },
                { 93, 127, { "timp4_hit_v3_rr1.flac", "timp4_hit_v3_rr2.flac" } }
            }},
            { 54.55f, 54, 60, 0, false, {
                { 1, 48,   { "timp5_hit_v1_rr1.flac", "timp5_hit_v1_rr2.flac" } },
                { 49, 92,  { "timp5_hit_v2_rr1.flac", "timp5_hit_v2_rr2.flac" } },
                { 93, 127, { "timp5_hit_v3_rr1.flac", "timp5_hit_v3_rr2.flac" } }
            }},
            // Timpani Rolls key-zone (C#4=61 .. C6=84, transposed -24 semitones -> C#2..C4)
            { 41.53f, 61, 68, -24, true, {
                { 1, 74,   { "timp1_roll_v1.flac" } },
                { 75, 127, { "timp1_roll_v2.flac" } }
            }},
            { 46.86f, 69, 72, -24, true, {
                { 1, 74,   { "timp2_roll_v1.flac" } },
                { 75, 127, { "timp2_roll_v2.flac" } }
            }},
            { 49.48f, 73, 74, -24, true, {
                { 1, 74,   { "timp3_roll_v1.flac" } },
                { 75, 127, { "timp3_roll_v2.flac" } }
            }},
            { 52.43f, 75, 77, -24, true, {
                { 1, 74,   { "timp4_roll_v1.flac" } },
                { 75, 127, { "timp4_roll_v2.flac" } }
            }},
            { 54.55f, 78, 84, -24, true, {
                { 1, 74,   { "timp5_roll_v1.flac" } },
                { 75, 127, { "timp5_roll_v2.flac" } }
            }}
        };
    }

    if (preset == KitPreset::XylophoneHard || preset == KitPreset::XylophoneMed)
    {
        const bool hard = (preset == KitPreset::XylophoneHard);
        auto makeLayer = [hard](const char* hardPp, const char* hardFf, const char* medPp, const char* medFf) {
            return std::vector<SampleLayerDef> {
                { 1, 68,   { hard ? hardPp : medPp } },
                { 69, 127, { hard ? hardFf : medFf } }
            };
        };
        return {
            { 55.0f, 53, 57, 0, false, makeLayer("xylo_hard_G3_pp.flac", "xylo_hard_G3_ff.flac", "xylo_med_G3_pp.flac", "xylo_med_G3_ff.flac") },
            { 60.0f, 58, 63, 0, false, makeLayer("xylo_hard_C4_pp.flac", "xylo_hard_C4_ff.flac", "xylo_med_C4_pp.flac", "xylo_med_C4_ff.flac") },
            { 67.0f, 64, 69, 0, false, makeLayer("xylo_hard_G4_pp.flac", "xylo_hard_G4_ff.flac", "xylo_med_G4_pp.flac", "xylo_med_G4_ff.flac") },
            { 72.0f, 70, 75, 0, false, makeLayer("xylo_hard_C5_pp.flac", "xylo_hard_C5_ff.flac", "xylo_med_C5_pp.flac", "xylo_med_C5_ff.flac") },
            { 79.0f, 76, 81, 0, false, makeLayer("xylo_hard_G5_pp.flac", "xylo_hard_G5_ff.flac", "xylo_med_G5_pp.flac", "xylo_med_G5_ff.flac") },
            { 84.0f, 82, 87, 0, false, makeLayer("xylo_hard_C6_pp.flac", "xylo_hard_C6_ff.flac", "xylo_med_C6_pp.flac", "xylo_med_C6_ff.flac") },
            { 91.0f, 88, 93, 0, false, makeLayer("xylo_hard_G6_pp.flac", "xylo_hard_G6_ff.flac", "xylo_med_G6_pp.flac", "xylo_med_G6_ff.flac") },
            { 96.0f, 94, 96, 0, false, makeLayer("xylo_hard_C7_pp.flac", "xylo_hard_C7_ff.flac", "xylo_med_C7_pp.flac", "xylo_med_C7_ff.flac") }
        };
    }

    if (preset == KitPreset::MarimbaConcert)
    {
        return {
            { 29.0f, 29, 32, 0, false, { { 1, 46, {"marimba_F1_soft.flac"} }, { 47, 92, {"marimba_F1_med.flac"} }, { 93, 127, {"marimba_F1_loud.flac"} } } },
            { 36.0f, 33, 39, 0, false, { { 1, 46, {"marimba_C2_soft.flac"} }, { 47, 92, {"marimba_C2_med.flac"} }, { 93, 127, {"marimba_C2_loud.flac"} } } },
            { 43.0f, 40, 45, 0, false, { { 1, 46, {"marimba_G2_soft.flac"} }, { 47, 92, {"marimba_G2_med.flac"} }, { 93, 127, {"marimba_G2_loud.flac"} } } },
            { 47.0f, 46, 49, 0, false, { { 1, 46, {"marimba_B2_soft.flac"} }, { 47, 92, {"marimba_B2_med.flac"} }, { 93, 127, {"marimba_B2_loud.flac"} } } },
            { 53.0f, 50, 56, 0, false, { { 1, 46, {"marimba_F3_soft.flac"} }, { 47, 92, {"marimba_F3_med.flac"} }, { 93, 127, {"marimba_F3_loud.flac"} } } },
            { 60.0f, 57, 63, 0, false, { { 1, 46, {"marimba_C4_soft.flac"} }, { 47, 92, {"marimba_C4_med.flac"} }, { 93, 127, {"marimba_C4_loud.flac"} } } },
            { 67.0f, 64, 69, 0, false, { { 1, 46, {"marimba_G4_soft.flac"} }, { 47, 92, {"marimba_G4_med.flac"} }, { 93, 127, {"marimba_G4_loud.flac"} } } },
            { 71.0f, 70, 74, 0, false, { { 1, 46, {"marimba_B4_soft.flac"} }, { 47, 92, {"marimba_B4_med.flac"} }, { 93, 127, {"marimba_B4_loud.flac"} } } },
            { 77.0f, 75, 80, 0, false, { { 1, 46, {"marimba_F5_soft.flac"} }, { 47, 92, {"marimba_F5_med.flac"} }, { 93, 127, {"marimba_F5_loud.flac"} } } },
            { 84.0f, 81, 84, 0, false, { { 1, 46, {"marimba_C6_soft.flac"} }, { 47, 92, {"marimba_C6_med.flac"} }, { 93, 127, {"marimba_C6_loud.flac"} } } }
        };
    }

    if (preset == KitPreset::Glockenspiel)
    {
        return {
            { 67.0f, 67, 69, 0, false, { { 1, 46, {"glock_G4_soft.flac"} }, { 47, 92, {"glock_G4_med.flac"} }, { 93, 127, {"glock_G4_loud.flac"} } } },
            { 72.0f, 70, 75, 0, false, { { 1, 46, {"glock_C5_soft.flac"} }, { 47, 92, {"glock_C5_med.flac"} }, { 93, 127, {"glock_C5_loud.flac"} } } },
            { 79.0f, 76, 81, 0, false, { { 1, 46, {"glock_G5_soft.flac"} }, { 47, 92, {"glock_G5_med.flac"} }, { 93, 127, {"glock_G5_loud.flac"} } } },
            { 84.0f, 82, 87, 0, false, { { 1, 46, {"glock_C6_soft.flac"} }, { 47, 92, {"glock_C6_med.flac"} }, { 93, 127, {"glock_C6_loud.flac"} } } },
            { 91.0f, 88, 92, 0, false, { { 1, 46, {"glock_G6_soft.flac"} }, { 47, 127, {"glock_G6_med.flac"} } } },
            { 92.0f, 92, 93, 0, false, { { 1, 127, {"glock_Gs6_loud.flac"} } } },
            { 96.0f, 94, 96, 0, false, { { 1, 46, {"glock_C7_soft.flac"} }, { 47, 92, {"glock_C7_med.flac"} }, { 93, 127, {"glock_C7_loud.flac"} } } }
        };
    }

    if (preset == KitPreset::Vibraphone)
    {
        return {
            { 41.0f, 41, 43, 0, false, { { 1, 68, {"vibes_F2_soft.flac"} }, { 69, 127, {"vibes_F2_hard.flac"} } } },
            { 45.0f, 44, 46, 0, false, { { 1, 68, {"vibes_A2_soft.flac"} }, { 69, 127, {"vibes_A2_hard.flac"} } } },
            { 48.0f, 47, 50, 0, false, { { 1, 68, {"vibes_C3_soft.flac"} }, { 69, 127, {"vibes_C3_hard.flac"} } } },
            { 52.0f, 51, 53, 0, false, { { 1, 68, {"vibes_E3_soft.flac"} }, { 69, 127, {"vibes_E3_hard.flac"} } } },
            { 55.0f, 54, 57, 0, false, { { 1, 68, {"vibes_G3_soft.flac"} }, { 69, 127, {"vibes_G3_hard.flac"} } } },
            { 59.0f, 58, 60, 0, false, { { 1, 68, {"vibes_B3_soft.flac"} }, { 69, 127, {"vibes_B3_hard.flac"} } } },
            { 62.0f, 61, 63, 0, false, { { 1, 68, {"vibes_D4_soft.flac"} }, { 69, 127, {"vibes_D4_hard.flac"} } } },
            { 65.0f, 64, 67, 0, false, { { 1, 68, {"vibes_F4_soft.flac"} }, { 69, 127, {"vibes_F4_hard.flac"} } } },
            { 69.0f, 68, 70, 0, false, { { 1, 68, {"vibes_A4_soft.flac"} }, { 69, 127, {"vibes_A4_hard.flac"} } } },
            { 72.0f, 71, 74, 0, false, { { 1, 68, {"vibes_C5_soft.flac"} }, { 69, 127, {"vibes_C5_hard.flac"} } } },
            { 76.0f, 75, 76, 0, false, { { 1, 68, {"vibes_E5_soft.flac"} }, { 69, 127, {"vibes_E5_hard.flac"} } } }
        };
    }

    if (preset == KitPreset::TubularBells)
    {
        return {
            { 48.0f, 48, 48, 0, false, { { 1, 68, {"chimes_C3_pp.flac"} },  { 69, 127, {"chimes_C3_ff.flac"} } } },
            { 50.0f, 49, 50, 0, false, { { 1, 68, {"chimes_D3_pp.flac"} },  { 69, 127, {"chimes_D3_ff.flac"} } } },
            { 52.0f, 51, 52, 0, false, { { 1, 68, {"chimes_E3_pp.flac"} },  { 69, 127, {"chimes_E3_ff.flac"} } } },
            { 54.0f, 53, 54, 0, false, { { 1, 68, {"chimes_Fs3_pp.flac"} }, { 69, 127, {"chimes_Fs3_ff.flac"} } } },
            { 56.0f, 55, 56, 0, false, { { 1, 68, {"chimes_Gs3_pp.flac"} }, { 69, 127, {"chimes_Gs3_ff.flac"} } } },
            { 58.0f, 57, 59, 0, false, { { 1, 68, {"chimes_As3_pp.flac"} }, { 69, 127, {"chimes_As3_ff.flac"} } } },
            { 60.0f, 60, 61, 0, false, { { 1, 68, {"tb_C4_v1.flac"} }, { 69, 127, {"tb_C4_v2.flac"} } } },
            { 62.0f, 62, 63, 0, false, { { 1, 68, {"tb_D4_v1.flac"} }, { 69, 127, {"tb_D4_v2.flac"} } } },
            { 64.0f, 64, 64, 0, false, { { 1, 68, {"tb_E4_v1.flac"} }, { 69, 127, {"tb_E4_v2.flac"} } } },
            { 65.0f, 65, 66, 0, false, { { 1, 68, {"tb_F4_v1.flac"} }, { 69, 127, {"tb_F4_v2.flac"} } } },
            { 67.0f, 67, 68, 0, false, { { 1, 68, {"tb_G4_v1.flac"} }, { 69, 127, {"tb_G4_v2.flac"} } } },
            { 69.0f, 69, 70, 0, false, { { 1, 68, {"tb_A4_v1.flac"} }, { 69, 127, {"tb_A4_v2.flac"} } } },
            { 71.0f, 71, 71, 0, false, { { 1, 68, {"tb_B4_v1.flac"} }, { 69, 127, {"tb_B4_v2.flac"} } } },
            { 72.0f, 72, 73, 0, false, { { 1, 68, {"tb_C5_v1.flac"} }, { 69, 127, {"tb_C5_v2.flac"} } } },
            { 74.0f, 74, 75, 0, false, { { 1, 68, {"tb_D5_v1.flac"} }, { 69, 127, {"tb_D5_v2.flac"} } } },
            { 76.0f, 76, 76, 0, false, { { 1, 68, {"tb_E5_v1.flac"} }, { 69, 127, {"tb_E5_v2.flac"} } } },
            { 77.0f, 77, 77, 0, false, { { 1, 68, {"tb_F5_v1.flac"} }, { 69, 127, {"tb_F5_v2.flac"} } } }
        };
    }

    return {};
}

inline std::vector<PadDef> getPresetPadDefinitions(KitPreset preset)
{
    const std::vector<SampleLayerDef> timp1HitLayers = {
        { 1, 48,   { "timp1_hit_v1_rr1.flac", "timp1_hit_v1_rr2.flac" } },
        { 49, 92,  { "timp1_hit_v2_rr1.flac", "timp1_hit_v2_rr2.flac" } },
        { 93, 127, { "timp1_hit_v3_rr1.flac", "timp1_hit_v3_rr2.flac" } }
    };
    const std::vector<SampleLayerDef> timp2HitLayers = {
        { 1, 48,   { "timp2_hit_v1_rr1.flac", "timp2_hit_v1_rr2.flac" } },
        { 49, 92,  { "timp2_hit_v2_rr1.flac", "timp2_hit_v2_rr2.flac" } },
        { 93, 127, { "timp2_hit_v3_rr1.flac", "timp2_hit_v3_rr2.flac" } }
    };
    const std::vector<SampleLayerDef> timp3HitLayers = {
        { 1, 48,   { "timp3_hit_v1_rr1.flac", "timp3_hit_v1_rr2.flac" } },
        { 49, 92,  { "timp3_hit_v2_rr1.flac", "timp3_hit_v2_rr2.flac" } },
        { 93, 127, { "timp3_hit_v3_rr1.flac", "timp3_hit_v3_rr2.flac" } }
    };
    const std::vector<SampleLayerDef> timp4HitLayers = {
        { 1, 48,   { "timp4_hit_v1_rr1.flac", "timp4_hit_v1_rr2.flac" } },
        { 49, 92,  { "timp4_hit_v2_rr1.flac", "timp4_hit_v2_rr2.flac" } },
        { 93, 127, { "timp4_hit_v3_rr1.flac", "timp4_hit_v3_rr2.flac" } }
    };
    const std::vector<SampleLayerDef> timp5HitLayers = {
        { 1, 48,   { "timp5_hit_v1_rr1.flac", "timp5_hit_v1_rr2.flac" } },
        { 49, 92,  { "timp5_hit_v2_rr1.flac", "timp5_hit_v2_rr2.flac" } },
        { 93, 127, { "timp5_hit_v3_rr1.flac", "timp5_hit_v3_rr2.flac" } }
    };
    const std::vector<SampleLayerDef> timp2RollLayers = {
        { 1, 74,   { "timp2_roll_v1.flac" } },
        { 75, 127, { "timp2_roll_v2.flac" } }
    };

    const std::vector<SampleLayerDef> granCassaLayers = {
        { 1, 30,   { "grancassa_pp1.flac" } },
        { 31, 60,  { "grancassa_mp1.flac" } },
        { 61, 88,  { "grancassa_mf1.flac" } },
        { 89, 110, { "grancassa_f.flac" } },
        { 111, 127,{ "grancassa_ff.flac" } }
    };
    const std::vector<SampleLayerDef> granCassaRollLayers = {
        { 1, 74,   { "grancassa_roll_mf.flac" } },
        { 75, 127, { "grancassa_roll_ff.flac" } }
    };
    const std::vector<SampleLayerDef> granCassaCrescLayers = {
        { 1, 127,  { "grancassa_cresc.flac" } }
    };

    const std::vector<SampleLayerDef> snareOnLayers = {
        { 1, 48,   { "snare_on_v1_rr1.flac", "snare_on_v1_rr2.flac" } },
        { 49, 92,  { "snare_on_v2_rr1.flac", "snare_on_v2_rr2.flac" } },
        { 93, 127, { "snare_on_v3_rr1.flac", "snare_on_v3_rr2.flac" } }
    };
    const std::vector<SampleLayerDef> snareOffLayers = {
        { 1, 48,   { "snare_off_v1.flac" } },
        { 49, 92,  { "snare_off_v2.flac" } },
        { 93, 127, { "snare_off_v3.flac" } }
    };
    const std::vector<SampleLayerDef> snareRollLayers = {
        { 1, 52,   { "snare_roll_v1.flac" } },
        { 53, 95,  { "snare_roll_v2.flac" } },
        { 96, 127, { "snare_roll_v3.flac" } }
    };
    const std::vector<SampleLayerDef> snareTapLayers = {
        { 1, 127,  { "snare_tap_rr1.flac", "snare_tap_rr2.flac" } }
    };

    const std::vector<SampleLayerDef> triOpenLayers = {
        { 1, 68,   { "tri_open_v1_rr1.flac", "tri_open_v1_rr2.flac" } },
        { 69, 127, { "tri_open_v2_rr1.flac", "tri_open_v2_rr2.flac" } }
    };
    const std::vector<SampleLayerDef> tri6OpenLayers = {
        { 1, 68,   { "tri6_open_v1.flac" } },
        { 69, 127, { "tri6_open_v2.flac" } }
    };
    const std::vector<SampleLayerDef> triMuteLayers = {
        { 1, 68,   { "tri_mute_v1_rr1.flac", "tri_mute_v1_rr2.flac" } },
        { 69, 127, { "tri_mute_v2_rr1.flac", "tri_mute_v2_rr2.flac" } }
    };
    const std::vector<SampleLayerDef> triRollLayers = {
        { 1, 127,  { "tri_roll_1.flac", "tri_roll_3.flac" } }
    };

    const std::vector<SampleLayerDef> piattiLayers = {
        { 1, 38,   { "piatti_pp.flac" } },
        { 39, 68,  { "piatti_mp.flac" } },
        { 69, 98,  { "piatti_mf.flac" } },
        { 99, 127, { "piatti_ff_rr1.flac", "piatti_ff_rr2.flac" } }
    };
    const std::vector<SampleLayerDef> piattiShortLayers = {
        { 1, 127,  { "piatti_short_rr1.flac", "piatti_short_rr2.flac" } }
    };

    const std::vector<SampleLayerDef> susCymbHitLayers = {
        { 1, 38,   { "suscymb_pp.flac" } },
        { 39, 68,  { "suscymb_mp.flac" } },
        { 69, 98,  { "suscymb_f.flac" } },
        { 99, 127, { "suscymb_fff.flac" } }
    };
    const std::vector<SampleLayerDef> susCymbBellLayers = {
        { 1, 127,  { "suscymb_bell.flac" } }
    };
    const std::vector<SampleLayerDef> susCymbCrescLayers = {
        { 1, 68,   { "suscymb_cresc2s.flac" } },
        { 69, 127, { "suscymb_cresc4s.flac" } }
    };

    const std::vector<SampleLayerDef> gongLayers = {
        { 1, 42,   { "gong_p.flac" } },
        { 43, 74,  { "gong_mf.flac" } },
        { 75, 104, { "gong_f.flac" } },
        { 105, 127,{ "gong_fff.flac" } }
    };
    const std::vector<SampleLayerDef> gongScrapeLayers = {
        { 1, 127,  { "gong_scrape.flac" } }
    };

    const std::vector<SampleLayerDef> tambHitLayers = {
        { 1, 68,   { "tamb_hit_v1.flac" } },
        { 69, 127, { "tamb_hit_v2.flac" } }
    };
    const std::vector<SampleLayerDef> tambShakeLayers = {
        { 1, 127,  { "tamb_shake_rr1.flac", "tamb_shake_rr2.flac" } }
    };
    const std::vector<SampleLayerDef> tambRollLayers = {
        { 1, 68,   { "tamb_roll_v1.flac" } },
        { 69, 127, { "tamb_roll_v2.flac" } }
    };

    const std::vector<SampleLayerDef> slapstickLayers = {
        { 1, 56,   { "slapstick_v1.flac" } },
        { 57, 127, { "slapstick_v2_rr1.flac", "slapstick_v2_rr2.flac" } }
    };
    const std::vector<SampleLayerDef> sleighHitLayers = {
        { 1, 127,  { "sleigh_hit_rr1.flac", "sleigh_hit_rr2.flac" } }
    };
    const std::vector<SampleLayerDef> sleighShakeLayers = {
        { 1, 127,  { "sleigh_shake.flac" } }
    };
    const std::vector<SampleLayerDef> woodLayers = {
        { 1, 38,   { "wood_pp.flac" } },
        { 39, 72,  { "wood_mp.flac" } },
        { 73, 104, { "wood_f.flac" } },
        { 105, 127,{ "wood_ff.flac" } }
    };
    const std::vector<SampleLayerDef> bellTreeLayers = {
        { 1, 56,   { "belltree_1.flac" } },
        { 57, 96,  { "belltree_2.flac" } },
        { 97, 127, { "belltree_3.flac" } }
    };
    const std::vector<SampleLayerDef> anvilLayers = {
        { 1, 48,   { "anvil_v1.flac" } },
        { 49, 92,  { "anvil_v2.flac" } },
        { 93, 127, { "anvil_v3.flac" } }
    };
    const std::vector<SampleLayerDef> fingCymbLayers = {
        { 1, 127,  { "fing_cymb.flac" } }
    };

    // Quick mallet highlights for Full Kit
    const std::vector<SampleLayerDef> xyloC5Layers = {
        { 1, 68,   { "xylo_hard_C5_pp.flac" } },
        { 69, 127, { "xylo_hard_C5_ff.flac" } }
    };
    const std::vector<SampleLayerDef> chimesC4Layers = {
        { 1, 68,   { "tb_C4_v1.flac" } },
        { 69, 127, { "tb_C4_v2.flac" } }
    };
    const std::vector<SampleLayerDef> glockG5Layers = {
        { 1, 46,   { "glock_G5_soft.flac" } },
        { 47, 92,  { "glock_G5_med.flac" } },
        { 93, 127, { "glock_G5_loud.flac" } }
    };

    if (preset == KitPreset::AuxAndEffects)
    {
        return {
            { 0,  "tri_3_open",  "Triangulo 3\" Abierto",   "C1 / GM 81",  PadSection::Triangles, 36, 81, -1, 1, 0.0f,  0.15f, 0.0f, 1.0f, 0.34f, triOpenLayers },
            { 1,  "tri_3_mute",  "Triangulo Apagado",       "C#1 / GM 80", PadSection::Triangles, 37, 80, -1, 1, 0.0f,  0.15f, 0.0f, 1.0f, 0.25f, triMuteLayers },
            { 2,  "tri_3_roll",  "Triangulo Redoble",       "D1",          PadSection::Triangles, 38, -1, -1, 1, 0.0f,  0.15f, 0.0f, 1.0f, 0.35f, triRollLayers },
            { 3,  "tri_6_open",  "Triangulo 6\" Grande",    "D#1",         PadSection::Triangles, 39, -1, -1, 1, 0.0f,  0.18f, 0.0f, 1.0f, 0.35f, tri6OpenLayers },

            { 4,  "piatti_open", "Platillos Piatti",        "E1 / GM 57",  PadSection::Cymbals,   40, 57, 49, 2, -1.0f, -0.22f, 0.0f, 1.0f, 0.36f, piattiLayers },
            { 5,  "piatti_mute", "Piatti Corto / Choke",    "F1",          PadSection::Cymbals,   41, -1, -1, 2, -1.0f, -0.22f, 0.0f, 1.0f, 0.28f, piattiShortLayers },
            { 6,  "sus_hit",     "Platillo Suspendido",     "F#1 / GM 59", PadSection::Cymbals,   42, 59, 51, 3, -1.0f,  0.22f, 0.0f, 1.0f, 0.35f, susCymbHitLayers },
            { 7,  "sus_cresc",   "Platillo Crescendo",      "G1",          PadSection::Cymbals,   43, -1, -1, 3, 0.0f,   0.22f, 0.0f, 1.0f, 0.38f, susCymbCrescLayers },

            { 8,  "sus_bell",    "Campana Platillo",        "G#1",         PadSection::Cymbals,   44, -1, -1, 0, -1.0f,  0.24f, 0.0f, 1.0f, 0.32f, susCymbBellLayers },
            { 9,  "gong_hit",    "Tam-Tam / Gong",          "A1 / GM 52",  PadSection::Cymbals,   45, 52, -1, 0, 0.0f,  -0.28f, 0.0f, 1.0f, 0.42f, gongLayers },
            { 10, "gong_scrape", "Gong Frotado (FX)",       "A#1",         PadSection::Cymbals,   46, -1, -1, 0, 0.0f,  -0.25f, 0.0f, 1.0f, 0.40f, gongScrapeLayers },
            { 11, "fing_cymb",   "Crótalos / Finger Cymb",  "B1",          PadSection::Triangles, 47, -1, -1, 0, -1.5f,  0.20f, 0.0f, 1.0f, 0.36f, fingCymbLayers },

            { 12, "tamb_hit",    "Pandereta Golpe",         "C2 / GM 54",  PadSection::Aux,       48, 54, -1, 4, 0.0f,   0.25f, 0.0f, 1.0f, 0.26f, tambHitLayers },
            { 13, "tamb_shake",  "Pandereta Agitada",       "C#2",         PadSection::Aux,       49, -1, -1, 4, -1.0f,  0.25f, 0.0f, 1.0f, 0.28f, tambShakeLayers },
            { 14, "tamb_roll",   "Pandereta Redoble",       "D2",          PadSection::Aux,       50, -1, -1, 4, 0.0f,   0.25f, 0.0f, 1.0f, 0.30f, tambRollLayers },
            { 15, "slapstick",   "Latigo / Slapstick",      "D#2 / GM 58", PadSection::Aux,       51, 58, -1, 0, 0.0f,  -0.15f, 0.0f, 1.0f, 0.28f, slapstickLayers },

            { 16, "sleigh_hit",  "Cascabeles Trineo",       "E2 / GM 83",  PadSection::Aux,       52, 83, -1, 0, -1.0f,  0.18f, 0.0f, 1.0f, 0.30f, sleighHitLayers },
            { 17, "woodblock",   "Caja China / Woodblock",  "F2 / GM 76",  PadSection::Mallets,   53, 76, 77, 0, 0.0f,  -0.12f, 0.0f, 1.0f, 0.24f, woodLayers },
            { 18, "belltree",    "Arbol de Campanas",       "F#2 / GM 84", PadSection::Triangles, 54, 84, -1, 0, -1.0f,  0.22f, 0.0f, 1.0f, 0.38f, bellTreeLayers },
            { 19, "anvil",       "Yunque Sinfonico",        "G2",          PadSection::Aux,       55, -1, -1, 0, -1.5f, -0.18f, 0.0f, 1.0f, 0.32f, anvilLayers }
        };
    }

    // Default 20-pad layout for SymphonicFullKit (and quick-pad reference in chromatic presets)
    return {
        { 0,  "timp_1",      "Timbal Grave (F#2)",      "C1 / GM 41",  PadSection::Timpani,   36, 41, -1, 0, 0.5f,  -0.30f, -0.53f, 1.0f, 0.30f, timp1HitLayers },
        { 1,  "timp_2",      "Timbal Medio (B2)",       "C#1 / GM 45", PadSection::Timpani,   37, 45, -1, 0, 0.5f,  -0.12f,  0.14f, 1.0f, 0.30f, timp2HitLayers },
        { 2,  "timp_3",      "Timbal Agudo (E3)",       "D1 / GM 48",  PadSection::Timpani,   38, 48, -1, 0, 0.5f,   0.14f, -0.43f, 1.0f, 0.30f, timp4HitLayers },
        { 3,  "timp_roll",   "Timbales Redoble",        "D#1 / GM 47", PadSection::Timpani,   39, 47, -1, 0, 0.0f,  -0.05f,  0.14f, 1.0f, 0.34f, timp2RollLayers },

        { 4,  "gran_cassa",  "Bombo Gran Cassa",        "E1 / GM 36",  PadSection::Drums,     40, 36, 35, 0, 1.0f,  -0.25f, 0.0f, 1.0f, 0.32f, granCassaLayers },
        { 5,  "cassa_roll",  "Bombo Redoble",           "F1",          PadSection::Drums,     41, -1, -1, 0, 0.5f,  -0.25f, 0.0f, 1.0f, 0.34f, granCassaRollLayers },
        { 6,  "snare_on",    "Caja Sinfonica",          "F#1 / GM 38", PadSection::Drums,     42, 38, -1, 5, 0.0f,   0.10f, 0.0f, 1.0f, 0.28f, snareOnLayers },
        { 7,  "snare_roll",  "Caja Redoble",            "G1 / GM 40",  PadSection::Drums,     43, 40, -1, 5, 0.0f,   0.10f, 0.0f, 1.0f, 0.30f, snareRollLayers },

        { 8,  "tri_open",    "Triangulo Abierto",       "G#1 / GM 81", PadSection::Triangles, 44, 81, -1, 1, -0.5f,  0.20f, 0.0f, 1.0f, 0.35f, triOpenLayers },
        { 9,  "tri_mute",    "Triangulo Apagado",       "A1 / GM 80",  PadSection::Triangles, 45, 80, -1, 1, -0.5f,  0.20f, 0.0f, 1.0f, 0.24f, triMuteLayers },
        { 10, "tri_roll",    "Triangulo Redoble",       "A#1",         PadSection::Triangles, 46, -1, -1, 1, -0.5f,  0.20f, 0.0f, 1.0f, 0.35f, triRollLayers },
        { 11, "piatti",      "Platillos Piatti",        "B1 / GM 57",  PadSection::Cymbals,   47, 57, 49, 2, -1.0f, -0.22f, 0.0f, 1.0f, 0.38f, piattiLayers },

        { 12, "sus_hit",     "Platillo Suspendido",     "C2 / GM 59",  PadSection::Cymbals,   48, 59, 51, 3, -1.0f,  0.24f, 0.0f, 1.0f, 0.36f, susCymbHitLayers },
        { 13, "sus_cresc",   "Platillo Crescendo",      "C#2",         PadSection::Cymbals,   49, -1, -1, 3, 0.0f,   0.24f, 0.0f, 1.0f, 0.40f, susCymbCrescLayers },
        { 14, "gong_hit",    "Tam-Tam / Gong",          "D2 / GM 52",  PadSection::Cymbals,   50, 52, -1, 0, 0.0f,  -0.30f, 0.0f, 1.0f, 0.42f, gongLayers },
        { 15, "tamb_hit",    "Pandereta Sinfonica",     "D#2 / GM 54", PadSection::Aux,       51, 54, -1, 4, 0.0f,   0.26f, 0.0f, 1.0f, 0.26f, tambHitLayers },

        { 16, "tamb_roll",   "Pandereta Redoble",       "E2",          PadSection::Aux,       52, -1, -1, 4, 0.0f,   0.26f, 0.0f, 1.0f, 0.28f, tambRollLayers },
        { 17, "xylo_hit",    "Xilofono (C5)",           "F2 / GM 76",  PadSection::Mallets,   53, 76, -1, 0, 0.0f,   0.08f, 0.0f, 1.0f, 0.28f, xyloC5Layers },
        { 18, "glock_hit",   "Glockenspiel (G5)",       "F#2 / GM 83", PadSection::Mallets,   54, 83, -1, 0, -1.0f, -0.08f, 0.0f, 1.0f, 0.34f, glockG5Layers },
        { 19, "chimes_hit",  "Campana Tubular (C4)",    "G2 / GM 84",  PadSection::Mallets,   55, 84, -1, 0, 0.0f,   0.00f, 0.0f, 1.0f, 0.40f, chimesC4Layers }
    };
}

} // namespace donkey
