#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cmath>

namespace
{
    float clampf (float v, float lo, float hi) { return juce::jlimit (lo, hi, v); }

    // deterministic variation 0..1
    float hash01 (int seed)
    {
        unsigned int x = (unsigned int) (seed * 2654435761u + 1013904223u);
        x ^= x >> 13; x *= 0x5bd1e995u; x ^= x >> 15;
        return (float) (x & 0xffffff) / 16777216.0f;
    }
    float vary (float base, float amount, int seed)
    {
        return base + (hash01 (seed) - 0.5f) * 2.0f * amount;
    }

    const char* firstNames[] = {
        "Luna", "Neon", "Medianoche", "Barrio", "Verano", "Fuego", "Arena", "Brisa",
        "Corazon", "Noche", "Playa", "Selva", "Rio", "Sol", "Mar", "Viento",
        "Palma", "Oro", "Cielo", "Tierra", "Isla", "Puerto", "Calle", "Fiesta",
        "Sabor", "Ritmo", "Calor", "Dulce", "Amor", "Vida", "Sueno", "Eterna"
    };
    const char* secondNames[] = {
        "Caliente", "Tropical", "Oscura", "Dorada", "Suave", "Profunda", "Lenta", "Viva",
        "Eterna", "Secreta", "Brillante", "Perdida", "Encendida", "Tranquila", "Salvaje", "Dulce",
        "Infinita", "Oculta", "Radiosa", "Silenciosa", "Ardiente", "Cristalina", "Lejana", "Cercana",
        "Magica", "Real", "Pura", "Libre", "Alta", "Baja", "Nueva", "Vieja"
    };

    TerraPreset categoryBase (int cat)
    {
        TerraPreset p;
        p.category = cat;
        switch (cat)
        {
            case CatBass: // sub-heavy, pitch blip, short
                p.sawMix = 0.35f; p.triMix = 0.1f; p.squareMix = 0.15f; p.sineMix = 0.4f;
                p.subLevel = 0.9f; p.detuneCents = 2.0f; p.pitchEnv = 0.6f;
                p.attack = 0.003f; p.decay = 0.35f; p.sustain = 0.55f; p.release = 0.18f;
                p.cutoffBase = 900.0f; p.resonance = 0.35f; p.filterEnvAmt = 0.7f;
                p.calor = 0.7f; p.brillo = 0.35f; p.movimiento = 0.1f; p.espacio = 0.12f;
                p.chorusAmt = 0.05f; p.delayMix = 0.05f; p.reverbMix = 0.08f; p.drive = 0.45f;
                p.octaveShift = -1;
                break;
            case CatPad: // slow attack, wide detune
                p.sawMix = 0.65f; p.triMix = 0.25f; p.squareMix = 0.0f; p.sineMix = 0.1f;
                p.subLevel = 0.15f; p.detuneCents = 18.0f;
                p.attack = 0.9f; p.decay = 1.2f; p.sustain = 0.8f; p.release = 1.8f;
                p.cutoffBase = 2600.0f; p.resonance = 0.15f; p.filterEnvAmt = 0.15f;
                p.calor = 0.65f; p.brillo = 0.45f; p.movimiento = 0.65f; p.espacio = 0.7f;
                p.chorusAmt = 0.7f; p.delayMix = 0.2f; p.reverbMix = 0.55f; p.drive = 0.12f;
                break;
            case CatSynth: // bright vintage synth
                p.sawMix = 0.55f; p.triMix = 0.15f; p.squareMix = 0.25f; p.sineMix = 0.05f;
                p.subLevel = 0.25f; p.detuneCents = 7.0f;
                p.attack = 0.008f; p.decay = 0.45f; p.sustain = 0.6f; p.release = 0.5f;
                p.cutoffBase = 5200.0f; p.resonance = 0.3f; p.filterEnvAmt = 0.5f;
                p.calor = 0.55f; p.brillo = 0.65f; p.movimiento = 0.35f; p.espacio = 0.4f;
                p.chorusAmt = 0.35f; p.delayMix = 0.25f; p.reverbMix = 0.35f; p.drive = 0.25f;
                break;
            case CatBell: // FM bell, long decay, no sustain
                p.sawMix = 0.0f; p.triMix = 0.1f; p.squareMix = 0.0f; p.sineMix = 0.9f;
                p.subLevel = 0.0f; p.detuneCents = 3.0f; p.fmAmount = 2.6f; p.fmRatio = 3.01f;
                p.attack = 0.002f; p.decay = 2.2f; p.sustain = 0.0f; p.release = 1.2f;
                p.cutoffBase = 9000.0f; p.resonance = 0.05f; p.filterEnvAmt = 0.2f;
                p.calor = 0.35f; p.brillo = 0.8f; p.movimiento = 0.25f; p.espacio = 0.6f;
                p.chorusAmt = 0.25f; p.delayMix = 0.35f; p.reverbMix = 0.5f; p.drive = 0.05f;
                p.octaveShift = 1;
                break;
            case CatLead: // expressive, vibrato
                p.sawMix = 0.6f; p.triMix = 0.1f; p.squareMix = 0.2f; p.sineMix = 0.1f;
                p.subLevel = 0.1f; p.detuneCents = 9.0f;
                p.vibratoDepth = 0.35f; p.vibratoRate = 5.2f;
                p.attack = 0.02f; p.decay = 0.3f; p.sustain = 0.75f; p.release = 0.45f;
                p.cutoffBase = 6500.0f; p.resonance = 0.25f; p.filterEnvAmt = 0.4f;
                p.calor = 0.5f; p.brillo = 0.7f; p.movimiento = 0.4f; p.espacio = 0.5f;
                p.chorusAmt = 0.3f; p.delayMix = 0.4f; p.reverbMix = 0.4f; p.drive = 0.3f;
                break;
            case CatArp: // plucky, sequenced
                p.sawMix = 0.4f; p.triMix = 0.2f; p.squareMix = 0.3f; p.sineMix = 0.1f;
                p.subLevel = 0.1f; p.detuneCents = 5.0f;
                p.attack = 0.003f; p.decay = 0.28f; p.sustain = 0.15f; p.release = 0.25f;
                p.cutoffBase = 6000.0f; p.resonance = 0.4f; p.filterEnvAmt = 0.6f;
                p.calor = 0.45f; p.brillo = 0.7f; p.movimiento = 0.5f; p.espacio = 0.55f;
                p.chorusAmt = 0.4f; p.delayMix = 0.45f; p.reverbMix = 0.4f; p.drive = 0.15f;
                break;
            case CatTexture: // noise + pad wash
                p.sawMix = 0.3f; p.triMix = 0.3f; p.squareMix = 0.0f; p.sineMix = 0.4f;
                p.subLevel = 0.1f; p.detuneCents = 24.0f; p.noiseLevel = 0.35f;
                p.attack = 1.6f; p.decay = 1.5f; p.sustain = 0.85f; p.release = 2.5f;
                p.cutoffBase = 1800.0f; p.resonance = 0.1f; p.filterEnvAmt = 0.1f;
                p.calor = 0.6f; p.brillo = 0.35f; p.movimiento = 0.8f; p.espacio = 0.85f;
                p.chorusAmt = 0.85f; p.delayMix = 0.3f; p.reverbMix = 0.7f; p.drive = 0.08f;
                break;
            case CatPiano: // FM piano-ish pluck
                p.sawMix = 0.05f; p.triMix = 0.35f; p.squareMix = 0.0f; p.sineMix = 0.6f;
                p.subLevel = 0.15f; p.detuneCents = 2.0f; p.fmAmount = 1.4f; p.fmRatio = 2.0f;
                p.attack = 0.002f; p.decay = 1.6f; p.sustain = 0.08f; p.release = 0.8f;
                p.cutoffBase = 7000.0f; p.resonance = 0.05f; p.filterEnvAmt = 0.45f;
                p.calor = 0.55f; p.brillo = 0.6f; p.movimiento = 0.15f; p.espacio = 0.45f;
                p.chorusAmt = 0.15f; p.delayMix = 0.15f; p.reverbMix = 0.4f; p.drive = 0.05f;
                break;
            case CatChords: // one-note minor chord stab/pad
                p.sawMix = 0.5f; p.triMix = 0.3f; p.squareMix = 0.1f; p.sineMix = 0.1f;
                p.subLevel = 0.2f; p.detuneCents = 12.0f;
                p.attack = 0.03f; p.decay = 0.8f; p.sustain = 0.65f; p.release = 1.0f;
                p.cutoffBase = 3400.0f; p.resonance = 0.2f; p.filterEnvAmt = 0.35f;
                p.calor = 0.65f; p.brillo = 0.5f; p.movimiento = 0.55f; p.espacio = 0.6f;
                p.chorusAmt = 0.55f; p.delayMix = 0.25f; p.reverbMix = 0.5f; p.drive = 0.15f;
                break;
            case CatStrings: // viori: saw ensemble, vibrato, slow bow
                p.sawMix = 0.8f; p.triMix = 0.15f; p.squareMix = 0.0f; p.sineMix = 0.05f;
                p.subLevel = 0.05f; p.detuneCents = 16.0f;
                p.vibratoDepth = 0.45f; p.vibratoRate = 5.6f;
                p.attack = 0.35f; p.decay = 0.6f; p.sustain = 0.85f; p.release = 0.9f;
                p.cutoffBase = 4200.0f; p.resonance = 0.08f; p.filterEnvAmt = 0.1f;
                p.calor = 0.6f; p.brillo = 0.55f; p.movimiento = 0.6f; p.espacio = 0.65f;
                p.chorusAmt = 0.65f; p.delayMix = 0.15f; p.reverbMix = 0.6f; p.drive = 0.05f;
                break;
            case CatTrumpet: // trompete: bright saw, vibrato, pitch scoop
                p.sawMix = 0.75f; p.triMix = 0.05f; p.squareMix = 0.15f; p.sineMix = 0.05f;
                p.subLevel = 0.0f; p.detuneCents = 4.0f; p.pitchEnv = -0.25f;
                p.vibratoDepth = 0.4f; p.vibratoRate = 5.0f;
                p.attack = 0.045f; p.decay = 0.25f; p.sustain = 0.8f; p.release = 0.3f;
                p.cutoffBase = 3800.0f; p.resonance = 0.3f; p.filterEnvAmt = 0.8f;
                p.calor = 0.55f; p.brillo = 0.65f; p.movimiento = 0.3f; p.espacio = 0.5f;
                p.chorusAmt = 0.2f; p.delayMix = 0.3f; p.reverbMix = 0.45f; p.drive = 0.18f;
                break;
            case CatGuitar: // chitari: pluck decay, body FM
                p.sawMix = 0.15f; p.triMix = 0.45f; p.squareMix = 0.05f; p.sineMix = 0.35f;
                p.subLevel = 0.1f; p.detuneCents = 3.0f; p.fmAmount = 0.9f; p.fmRatio = 1.0f;
                p.attack = 0.002f; p.decay = 1.1f; p.sustain = 0.05f; p.release = 0.5f;
                p.cutoffBase = 4800.0f; p.resonance = 0.15f; p.filterEnvAmt = 0.55f;
                p.calor = 0.6f; p.brillo = 0.55f; p.movimiento = 0.2f; p.espacio = 0.4f;
                p.chorusAmt = 0.2f; p.delayMix = 0.2f; p.reverbMix = 0.35f; p.drive = 0.1f;
                break;
            default: break;
        }
        return p;
    }

    // ---- v2 sub-engines: 4 genuinely different engines per category ----
    const char* subNames[NumCategories][4] = {
        { "Sub",      "Reese",    "FM Bass",  "Pluck"     }, // BASS
        { "Warm",     "Glass",    "Choir",    "Drone"     }, // PAD
        { "Prophet",  "Pulse",    "FM Synth", "Supersaw"  }, // SYNTH
        { "FM Bell",  "Glass",    "Metal",    "Music Box" }, // BELL
        { "Saw Lead", "Pulse",    "FM Lead",  "Glide"     }, // LEAD
        { "Pluck",    "Bell Arp", "Pulse",    "Bass Arp"  }, // ARP
        { "Wash",     "Shimmer",  "Air",      "Deep"      }, // TEXTURE
        { "Grand",    "Electric", "Toy",      "Dark"      }, // PIANO
        { "Stab",     "Warm",     "FM Chords","Pluck"     }, // CHORDS
        { "Ensemble", "Solo",     "Pizzicato","Tremolo"   }, // STRINGS
        { "Bright",   "Muted",    "Flugel",   "Section"   }, // TRUMPET
        { "Nylon",    "Steel",    "Muted",    "Electric"  }  // GUITAR
    };

    // Reshape the category base into one of its 4 sub-engines. This is where
    // sounds stop being variations of one sound: waveform family, FM,
    // partials, envelope behaviour and filter type all change per engine.
    void applySubEngine (TerraPreset& p, int sub)
    {
        p.subEngine = sub;
        switch (p.category)
        {
            case CatBass:
                if (sub == 0)      { p.sineMix = 0.75f; p.sawMix = 0.1f; p.squareMix = 0.0f; p.subLevel = 1.0f; p.cutoffBase = 550.0f; p.stackCount = 1; }
                else if (sub == 1) { p.sawMix = 0.85f; p.sineMix = 0.05f; p.stackCount = 4; p.stackSpread = 22.0f; p.detuneCents = 14.0f; p.drive = 0.55f; p.cutoffBase = 1400.0f; p.sustain = 0.8f; }
                else if (sub == 2) { p.sineMix = 0.8f; p.sawMix = 0.05f; p.fmAmount = 2.4f; p.fmRatio = 1.0f; p.fmDecay = 0.35f; p.stackCount = 1; p.cutoffBase = 1800.0f; }
                else               { p.squareMix = 0.65f; p.sawMix = 0.2f; p.decay = 0.16f; p.sustain = 0.15f; p.filterEnvAmt = 0.95f; p.cutoffBase = 2200.0f; }
                break;
            case CatPad:
                if (sub == 0)      { p.stackCount = 4; p.stackSpread = 20.0f; }
                else if (sub == 1) { p.sineMix = 0.55f; p.sawMix = 0.2f; p.fmAmount = 1.1f; p.fmRatio = 2.99f; p.fmDecay = 2.5f; p.partials = { 0.35f, 0.18f, 0.1f, 0.05f }; p.cutoffBase = 5200.0f; p.attack = 1.4f; }
                else if (sub == 2) { p.sawMix = 0.45f; p.triMix = 0.4f; p.filterType = 3; p.resonance = 0.45f; p.cutoffBase = 1100.0f; p.vibratoDepth = 0.3f; p.vibratoRate = 4.6f; p.attack = 0.7f; }
                else               { p.sineMix = 0.5f; p.sawMix = 0.25f; p.subLevel = 0.55f; p.noiseLevel = 0.18f; p.noiseColor = 0.15f; p.cutoffBase = 800.0f; p.attack = 2.2f; p.release = 3.2f; p.tremoloDepth = 0.25f; p.tremoloRate = 0.4f; }
                break;
            case CatSynth:
                if (sub == 0)      { p.stackCount = 2; }
                else if (sub == 1) { p.squareMix = 0.8f; p.sawMix = 0.1f; p.pulseWidth = 0.28f; p.cutoffBase = 3800.0f; }
                else if (sub == 2) { p.sineMix = 0.6f; p.sawMix = 0.15f; p.fmAmount = 2.0f; p.fmRatio = 2.0f; p.fmDecay = 0.8f; p.decay = 0.7f; p.sustain = 0.35f; }
                else               { p.sawMix = 0.9f; p.stackCount = 4; p.stackSpread = 30.0f; p.detuneCents = 18.0f; p.chorusAmt = 0.55f; p.width = 0.95f; }
                break;
            case CatBell:
                if (sub == 0)      { p.fmAmount = 3.0f; p.fmRatio = 3.01f; }
                else if (sub == 1) { p.fmAmount = 0.7f; p.fmRatio = 4.2f; p.partials = { 0.5f, 0.32f, 0.2f, 0.12f }; p.partialStretch = 1.38f; p.decay = 3.2f; }
                else if (sub == 2) { p.squareMix = 0.45f; p.sineMix = 0.4f; p.fmAmount = 3.8f; p.fmRatio = 5.43f; p.filterType = 1; p.cutoffBase = 3200.0f; p.decay = 1.4f; }
                else               { p.sineMix = 0.95f; p.fmAmount = 0.35f; p.fmRatio = 6.0f; p.decay = 0.9f; p.release = 0.6f; p.octaveShift = 2; p.tremoloDepth = 0.15f; p.tremoloRate = 6.5f; }
                break;
            case CatLead:
                if (sub == 0)      { p.stackCount = 2; }
                else if (sub == 1) { p.squareMix = 0.85f; p.sawMix = 0.05f; p.pulseWidth = 0.22f; p.cutoffBase = 4600.0f; }
                else if (sub == 2) { p.sineMix = 0.55f; p.sawMix = 0.25f; p.fmAmount = 1.8f; p.fmRatio = 1.0f; p.fmDecay = 1.2f; }
                else               { p.sawMix = 0.7f; p.glideSemis = 5.0f; p.vibratoDepth = 0.55f; p.attack = 0.06f; p.delayMix = 0.5f; }
                break;
            case CatArp:
                if (sub == 0)      { p.decay = 0.22f; }
                else if (sub == 1) { p.sineMix = 0.8f; p.sawMix = 0.05f; p.squareMix = 0.0f; p.fmAmount = 2.2f; p.fmRatio = 3.01f; p.decay = 0.8f; p.sustain = 0.05f; p.octaveShift = 1; }
                else if (sub == 2) { p.squareMix = 0.8f; p.sawMix = 0.1f; p.pulseWidth = 0.35f; p.decay = 0.18f; }
                else               { p.sineMix = 0.5f; p.sawMix = 0.3f; p.subLevel = 0.7f; p.octaveShift = -1; p.cutoffBase = 1600.0f; p.decay = 0.3f; }
                break;
            case CatTexture:
                if (sub == 0)      { p.noiseLevel = 0.45f; p.noiseColor = 0.35f; }
                else if (sub == 1) { p.sineMix = 0.6f; p.partials = { 0.45f, 0.3f, 0.18f, 0.1f }; p.partialStretch = 1.5f; p.osc2Interval = 12; p.reverbMix = 0.85f; p.noiseLevel = 0.12f; p.noiseColor = 0.8f; }
                else if (sub == 2) { p.noiseLevel = 0.6f; p.noiseColor = 0.9f; p.filterType = 2; p.cutoffBase = 2600.0f; p.sawMix = 0.1f; p.tremoloDepth = 0.35f; p.tremoloRate = 0.7f; }
                else               { p.sineMix = 0.65f; p.subLevel = 0.6f; p.noiseLevel = 0.2f; p.noiseColor = 0.05f; p.cutoffBase = 500.0f; p.attack = 2.6f; p.tremoloDepth = 0.4f; p.tremoloRate = 0.25f; }
                break;
            case CatPiano:
                if (sub == 0)      { p.partials = { 0.3f, 0.16f, 0.08f, 0.04f }; }
                else if (sub == 1) { p.fmAmount = 2.0f; p.fmRatio = 1.0f; p.fmDecay = 0.5f; p.tremoloDepth = 0.4f; p.tremoloRate = 4.8f; p.sustain = 0.25f; p.decay = 2.2f; }
                else if (sub == 2) { p.sineMix = 0.8f; p.fmAmount = 0.6f; p.fmRatio = 4.0f; p.partials = { 0.4f, 0.25f, 0.12f, 0.06f }; p.decay = 0.7f; p.octaveShift = 1; }
                else               { p.cutoffBase = 2400.0f; p.decay = 2.6f; p.drive = 0.18f; p.attack = 0.006f; p.reverbMix = 0.55f; }
                break;
            case CatChords:
                if (sub == 0)      { p.attack = 0.005f; p.decay = 0.45f; p.sustain = 0.3f; }
                else if (sub == 1) { p.attack = 0.5f; p.stackCount = 4; p.stackSpread = 18.0f; p.sustain = 0.8f; }
                else if (sub == 2) { p.sineMix = 0.55f; p.sawMix = 0.2f; p.fmAmount = 1.6f; p.fmRatio = 2.0f; p.fmDecay = 1.0f; p.decay = 1.4f; p.sustain = 0.2f; }
                else               { p.triMix = 0.55f; p.sawMix = 0.2f; p.attack = 0.003f; p.decay = 0.9f; p.sustain = 0.08f; }
                break;
            case CatStrings:
                if (sub == 0)      { p.stackCount = 4; p.stackSpread = 24.0f; }                       // ensemble
                else if (sub == 1) { p.stackCount = 1; p.detuneCents = 3.0f; p.vibratoDepth = 0.65f; p.cutoffBase = 5600.0f; p.attack = 0.18f; } // solo
                else if (sub == 2) { p.attack = 0.003f; p.decay = 0.32f; p.sustain = 0.0f; p.release = 0.25f; p.vibratoDepth = 0.0f; p.cutoffBase = 3400.0f; p.stackCount = 2; } // pizzicato
                else               { p.tremoloDepth = 0.75f; p.tremoloRate = 9.0f; p.stackCount = 4; p.stackSpread = 20.0f; p.attack = 0.5f; } // tremolo
                break;
            case CatTrumpet:
                if (sub == 0)      { p.cutoffBase = 5200.0f; }                                          // bright
                else if (sub == 1) { p.filterType = 3; p.cutoffBase = 1500.0f; p.resonance = 0.5f; p.vibratoDepth = 0.15f; p.attack = 0.03f; } // muted
                else if (sub == 2) { p.triMix = 0.5f; p.sawMix = 0.3f; p.sineMix = 0.2f; p.cutoffBase = 2200.0f; p.attack = 0.09f; p.vibratoDepth = 0.5f; } // flugelhorn-ish
                else               { p.stackCount = 4; p.stackSpread = 16.0f; p.detuneCents = 10.0f; p.cutoffBase = 6000.0f; p.decay = 0.18f; p.sustain = 0.85f; } // section
                break;
            case CatGuitar:
                if (sub == 0)      { p.triMix = 0.6f; p.sineMix = 0.3f; p.cutoffBase = 3200.0f; }       // nylon
                else if (sub == 1) { p.partials = { 0.35f, 0.2f, 0.1f, 0.05f }; p.cutoffBase = 6800.0f; p.decay = 1.8f; p.noiseLevel = 0.06f; p.noiseColor = 0.85f; } // steel
                else if (sub == 2) { p.decay = 0.35f; p.sustain = 0.0f; p.filterType = 3; p.cutoffBase = 1800.0f; p.resonance = 0.4f; } // muted pluck
                else               { p.sawMix = 0.45f; p.drive = 0.5f; p.sustain = 0.55f; p.decay = 1.6f; p.vibratoDepth = 0.35f; p.vibratoRate = 5.4f; } // electric-ish
                break;
            default: break;
        }
    }

    std::vector<TerraPreset> buildPresets()
    {
        std::vector<TerraPreset> out;
        out.reserve (1024);
        // 1024 distinct sounds across 12 categories: first 4 get 86, rest 85.
        // Each preset picks one of 4 sub-engines, then a deterministic hash
        // seeds wide variation across ~30 synthesis parameters, so no two
        // presets share the same sound configuration.
        const float fmRatios[] = { 0.5f, 1.0f, 1.41f, 2.0f, 2.99f, 3.01f, 4.2f, 5.43f, 7.0f };
        const int osc2Intervals[] = { 0, 0, 0, 7, 12, -12, 5, -5 };
        for (int cat = 0; cat < NumCategories; ++cat)
        {
            const int count = (cat < 4) ? 86 : 85;
            for (int i = 0; i < count; ++i)
            {
                TerraPreset p = categoryBase (cat);
                const int sub = (i + cat) % 4;
                applySubEngine (p, sub);
                const int seed = cat * 100003 + i * 7919 + sub * 104729 + 13;
                auto h = [seed] (int k) { return hash01 (seed + k * 131); };
                p.name = std::string (firstNames[(i * 7 + cat * 3) % 32]) + " "
                       + secondNames[(i / 32 + cat * 7 + i % 5) % 32]
                       + " - " + subNames[cat][sub];

                // macros
                p.calor      = clampf (vary (p.calor, 0.22f, seed + 1), 0.02f, 0.98f);
                p.brillo     = clampf (vary (p.brillo, 0.25f, seed + 2), 0.02f, 0.98f);
                p.movimiento = clampf (vary (p.movimiento, 0.25f, seed + 3), 0.02f, 0.98f);
                p.espacio    = clampf (vary (p.espacio, 0.25f, seed + 4), 0.02f, 0.98f);

                // oscillator family: jitter mixes widely, keep engine identity
                p.sawMix    = clampf (p.sawMix    + (h (5)  - 0.5f) * 0.45f, 0.0f, 1.0f);
                p.triMix    = clampf (p.triMix    + (h (6)  - 0.5f) * 0.4f,  0.0f, 1.0f);
                p.squareMix = clampf (p.squareMix + (h (7)  - 0.5f) * 0.4f,  0.0f, 1.0f);
                p.sineMix   = clampf (p.sineMix   + (h (8)  - 0.5f) * 0.45f, 0.0f, 1.0f);
                const float mixSum = p.sawMix + p.triMix + p.squareMix + p.sineMix;
                if (mixSum > 0.01f)
                {
                    const float norm = 1.0f / mixSum;
                    p.sawMix *= norm; p.triMix *= norm; p.squareMix *= norm; p.sineMix *= norm;
                }
                p.pulseWidth = clampf (0.12f + h (9) * 0.76f, 0.08f, 0.92f);
                p.osc2Level  = clampf (0.15f + h (10) * 0.75f, 0.0f, 1.0f);
                if (p.osc2Interval == 0)
                    p.osc2Interval = osc2Intervals[(int) (h (11) * 8.0f) % 8];
                if (h (12) > 0.55f)
                    p.stackCount = 1 + (int) (h (13) * 4.0f) % 4;
                p.stackSpread = clampf (4.0f + h (14) * 34.0f, 0.0f, 45.0f);
                p.detuneCents = clampf (h (15) * 32.0f, 0.0f, 40.0f);
                p.subLevel    = clampf (p.subLevel + (h (16) - 0.5f) * 0.55f, 0.0f, 1.0f);
                p.noiseLevel  = clampf (p.noiseLevel + (h (17) - 0.62f) * 0.35f, 0.0f, 0.8f);
                p.noiseColor  = clampf (p.noiseColor + (h (18) - 0.5f) * 0.7f, 0.0f, 1.0f);

                // FM: engines with FM vary a lot; others sometimes gain a little
                if (p.fmAmount > 0.05f)
                {
                    p.fmAmount = clampf (p.fmAmount * (0.45f + h (19) * 1.5f), 0.05f, 5.5f);
                    if (h (20) > 0.45f)
                        p.fmRatio = fmRatios[(int) (h (21) * 9.0f) % 9];
                    p.fmDecay = clampf (0.08f + h (22) * 3.2f, 0.05f, 4.0f);
                }
                else if (h (19) > 0.72f)
                {
                    p.fmAmount = 0.25f + h (20) * 1.1f;
                    p.fmRatio = fmRatios[(int) (h (21) * 9.0f) % 9];
                    p.fmDecay = clampf (0.1f + h (22) * 2.0f, 0.05f, 3.0f);
                }

                // additive partials: every sound gets its own harmonic recipe
                for (int k = 0; k < 4; ++k)
                    p.partials[(size_t) k] = clampf (p.partials[(size_t) k]
                        + (h (23 + k) - 0.55f) * 0.4f / (float) (k + 1), 0.0f, 0.65f);
                if (p.partialStretch > 1.01f)
                    p.partialStretch = clampf (1.05f + h (27) * 0.75f, 1.0f, 1.9f);

                // modulation
                if (p.vibratoDepth > 0.0f || h (28) > 0.75f)
                {
                    p.vibratoDepth = clampf (p.vibratoDepth + (h (28) - 0.4f) * 0.5f, 0.0f, 0.85f);
                    p.vibratoRate  = clampf (3.8f + h (29) * 3.4f, 3.5f, 7.5f);
                }
                if (p.tremoloDepth > 0.0f || h (30) > 0.8f)
                {
                    p.tremoloDepth = clampf (p.tremoloDepth + (h (30) - 0.45f) * 0.55f, 0.0f, 0.9f);
                    p.tremoloRate  = clampf (0.2f + h (31) * h (31) * 11.0f, 0.15f, 12.0f);
                }
                if (p.glideSemis != 0.0f)
                    p.glideSemis = clampf (2.0f + h (32) * 9.0f, 1.0f, 12.0f);
                if (p.pitchEnv != 0.0f)
                    p.pitchEnv = clampf (p.pitchEnv * (0.4f + h (33) * 1.4f), -0.6f, 1.0f);

                // envelope: wide time variation, character preserved
                p.attack  = clampf (p.attack  * (0.35f + h (34) * 2.0f), 0.001f, 3.5f);
                p.decay   = clampf (p.decay   * (0.35f + h (35) * 2.0f), 0.04f, 4.5f);
                p.sustain = clampf (p.sustain + (h (36) - 0.5f) * 0.4f, 0.0f, 0.95f);
                if (p.decay < 0.5f && p.sustain < 0.1f)
                    p.sustain = clampf (p.sustain, 0.0f, 0.12f); // plucks stay plucks
                p.release = clampf (p.release * (0.35f + h (37) * 2.0f), 0.04f, 4.5f);

                // filter
                p.cutoffBase   = clampf (p.cutoffBase * std::pow (2.0f, (h (38) - 0.5f) * 2.6f), 180.0f, 15000.0f);
                p.resonance    = clampf (p.resonance + (h (39) - 0.5f) * 0.55f, 0.0f, 0.88f);
                p.filterEnvAmt = clampf (p.filterEnvAmt + (h (40) - 0.5f) * 0.6f, 0.0f, 1.0f);
                if (p.filterType == 0 && h (41) > 0.82f)
                    p.filterType = 1 + (int) (h (42) * 3.0f) % 3;

                // FX character
                p.chorusAmt     = clampf (p.chorusAmt + (h (43) - 0.5f) * 0.55f, 0.0f, 0.95f);
                p.chorusRate    = clampf (0.15f + h (44) * 1.6f, 0.1f, 2.0f);
                p.delayMix      = clampf (p.delayMix + (h (45) - 0.5f) * 0.5f, 0.0f, 0.85f);
                p.delayTime     = clampf (0.14f + h (46) * 0.5f, 0.08f, 0.7f);
                p.delayFeedback = clampf (0.12f + h (47) * 0.5f, 0.0f, 0.68f);
                p.reverbMix     = clampf (p.reverbMix + (h (48) - 0.5f) * 0.5f, 0.0f, 0.92f);
                p.reverbSize    = clampf (0.55f + h (49) * 0.38f, 0.45f, 0.93f);
                p.reverbDamp    = clampf (0.08f + h (50) * 0.55f, 0.03f, 0.7f);
                p.drive         = clampf (p.drive + (h (51) - 0.5f) * 0.5f, 0.0f, 0.92f);
                p.width         = clampf (0.1f + h (52) * 0.9f, 0.0f, 1.0f);

                // arp / chords behaviour
                p.arpPattern = (int) (h (53) * 4.0f) % 4;
                p.arpRateDiv = (h (54) < 0.55f) ? 4 : ((h (54) < 0.8f) ? 2 : 3);
                p.arpOctaves = 1 + (int) (h (55) * 3.0f) % 3;
                p.arpGate    = clampf (0.35f + h (56) * 0.65f, 0.2f, 1.0f);
                p.chordType  = (int) (h (57) * 5.0f) % 5;

                out.push_back (p);
            }
        }
        return out;
    }

    juce::AudioProcessorValueTreeState::ParameterLayout createLayout()
    {
        using P = juce::AudioParameterFloat;
        juce::AudioProcessorValueTreeState::ParameterLayout layout;
        auto add = [&layout] (const char* id, const char* name, float def)
        {
            layout.add (std::make_unique<P> (juce::ParameterID { id, 1 }, name,
                                             juce::NormalisableRange<float> (0.0f, 1.0f), def));
        };
        add ("calor", "CALOR", 0.6f);
        add ("brillo", "BRILLO", 0.5f);
        add ("movimiento", "MOVIMIENTO", 0.4f);
        add ("espacio", "ESPACIO", 0.4f);
        add ("master", "MASTER", 0.8f);
        add ("cutoff", "CUTOFF", 0.6f);
        add ("resonance", "RESONANCE", 0.25f);
        add ("attack", "ATTACK", 0.1f);
        add ("decay", "DECAY", 0.4f);
        add ("sustain", "SUSTAIN", 0.7f);
        add ("release", "RELEASE", 0.4f);
        add ("drive", "DRIVE", 0.2f);
        return layout;
    }
}

const std::vector<TerraPreset> TerraAudioProcessor::presets = buildPresets();

const char* TerraAudioProcessor::categoryName (int category)
{
    static const char* names[] = { "BASS", "PAD", "SYNTH", "BELL", "LEAD", "ARP",
                                   "TEXTURE", "PIANO", "CHORDS", "STRINGS", "TRUMPET", "GUITAR" };
    return (category >= 0 && category < NumCategories) ? names[category] : "";
}

const char* TerraAudioProcessor::subEngineName (int category, int subEngine)
{
    if (category < 0 || category >= NumCategories || subEngine < 0 || subEngine > 3)
        return "";
    return subNames[category][subEngine];
}

TerraAudioProcessor::TerraAudioProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "TERRA", createLayout())
{
    heldNotes.fill (false);
    applyPreset (0);
}

bool TerraAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo()
        || layouts.getMainOutputChannelSet() == juce::AudioChannelSet::mono();
}

const juce::String TerraAudioProcessor::getProgramName (int index)
{
    if (index >= 0 && index < (int) presets.size())
        return juce::String (presets[(size_t) index].name);
    return {};
}

void TerraAudioProcessor::applyPreset (int index)
{
    if (index < 0 || index >= (int) presets.size()) return;
    currentPreset.store (index);
    const auto& p = presets[(size_t) index];
    auto set = [this] (const char* id, float v)
    {
        if (auto* param = apvts.getParameter (id))
            param->setValueNotifyingHost (clampf (v, 0.0f, 1.0f));
    };
    set ("calor", p.calor);
    set ("brillo", p.brillo);
    set ("movimiento", p.movimiento);
    set ("espacio", p.espacio);
    set ("cutoff", clampf (std::log (p.cutoffBase / 250.0f) / std::log (14000.0f / 250.0f), 0.0f, 1.0f));
    set ("resonance", p.resonance);
    set ("attack", clampf (std::log (p.attack / 0.001f) / std::log (3000.0f), 0.0f, 1.0f));
    set ("decay", clampf (p.decay / 4.0f, 0.0f, 1.0f));
    set ("sustain", p.sustain);
    set ("release", clampf (p.release / 4.0f, 0.0f, 1.0f));
    set ("drive", p.drive);
}

void TerraAudioProcessor::prepareToPlay (double sampleRate, int)
{
    sr = sampleRate;
    for (auto& v : voices) v = Voice {};
    heldNotes.fill (false);
    arpTimer = 0; arpStep = 0; arpNote = -1;
    chorusL.fill (0.0f); chorusR.fill (0.0f); chorusWrite = 0;
    const int delayLen = (int) (sr * 0.75);
    delayL.assign ((size_t) delayLen, 0.0f);
    delayR.assign ((size_t) delayLen, 0.0f);
    delayWrite = 0;
    const int combLens[4] = { 1557, 1617, 1491, 1422 };
    const int apLens[2] = { 225, 556 };
    const double scale = sr / 44100.0;
    for (int i = 0; i < 4; ++i)
    {
        combsL[(size_t) i].buf.assign ((size_t) (combLens[i] * scale), 0.0f);
        combsR[(size_t) i].buf.assign ((size_t) (combLens[i] * scale * 1.03), 0.0f);
        combsL[(size_t) i].idx = combsR[(size_t) i].idx = 0;
        combsL[(size_t) i].lp = combsR[(size_t) i].lp = 0.0f;
    }
    for (int i = 0; i < 2; ++i)
    {
        apsL[(size_t) i].buf.assign ((size_t) (apLens[i] * scale), 0.0f);
        apsR[(size_t) i].buf.assign ((size_t) (apLens[i] * scale * 1.03), 0.0f);
        apsL[(size_t) i].idx = apsR[(size_t) i].idx = 0;
    }
}

void TerraAudioProcessor::releaseVoice (Voice& v)
{
    if (v.active && ! v.releasing)
    {
        v.releasing = true;
        v.envStage = 3;
    }
}

void TerraAudioProcessor::noteOn (int note, float vel, int rootNote, int gateSamples)
{
    const auto& p = presets[(size_t) currentPreset.load()];
    const int playNote = juce::jlimit (0, 127, note + p.octaveShift * 12);
    // steal: free voice, else oldest releasing, else oldest
    Voice* target = nullptr;
    for (auto& v : voices) if (! v.active) { target = &v; break; }
    if (target == nullptr)
    {
        double oldest = -1.0;
        for (auto& v : voices)
            if (v.releasing && v.age > oldest) { oldest = v.age; target = &v; }
    }
    if (target == nullptr)
    {
        double oldest = -1.0;
        for (auto& v : voices)
            if (v.age > oldest) { oldest = v.age; target = &v; }
    }
    if (target == nullptr) return;
    auto& v = *target;
    const float atkParam = apvts.getRawParameterValue ("attack")->load();
    const float decParam = apvts.getRawParameterValue ("decay")->load();
    const float susParam = apvts.getRawParameterValue ("sustain")->load();
    const float relParam = apvts.getRawParameterValue ("release")->load();
    v = Voice {};
    v.active = true;
    v.note = playNote;
    v.rootNote = rootNote;
    v.velocity = vel;
    v.freq = juce::MidiMessage::getMidiNoteInHertz (playNote);
    v.glideFreq = v.freq * std::pow (2.0, -p.glideSemis / 12.0);
    v.a = clampf (0.001f * std::pow (3000.0f, atkParam), 0.001f, 3.0f);
    v.d = clampf (decParam * 4.0f, 0.03f, 4.0f);
    v.s = susParam;
    v.r = clampf (relParam * 4.0f, 0.03f, 4.0f);
    v.gateSamples = gateSamples;
    v.noiseState = (unsigned int) (playNote * 7919 + 22222);
    const float pan = clampf ((playNote - 60) / 48.0f * (0.15f + p.width * 1.15f), -0.85f, 0.85f);
    v.panL = std::sqrt (0.5f * (1.0f - pan));
    v.panR = std::sqrt (0.5f * (1.0f + pan));
}

void TerraAudioProcessor::noteOff (int rootNote)
{
    for (auto& v : voices)
        if (v.active && v.rootNote == rootNote)
            releaseVoice (v);
}

void TerraAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int numSamples = buffer.getNumSamples();
    const int numCh = buffer.getNumChannels();
    buffer.clear();
    if (numCh == 0) return;
    float* outL = buffer.getWritePointer (0);
    float* outR = numCh > 1 ? buffer.getWritePointer (1) : outL;

    const auto& p = presets[(size_t) currentPreset.load()];
    const float calor = apvts.getRawParameterValue ("calor")->load();
    const float brillo = apvts.getRawParameterValue ("brillo")->load();
    const float movimiento = apvts.getRawParameterValue ("movimiento")->load();
    const float espacio = apvts.getRawParameterValue ("espacio")->load();
    const float master = apvts.getRawParameterValue ("master")->load();
    const float cutoffParam = apvts.getRawParameterValue ("cutoff")->load();
    const float resoParam = apvts.getRawParameterValue ("resonance")->load();
    const float driveParam = apvts.getRawParameterValue ("drive")->load();

    keyboardState.processNextMidiBuffer (midi, 0, numSamples, true);
    for (const auto meta : midi)
    {
        const auto msg = meta.getMessage();
        if (msg.isNoteOn())
        {
            const int n = msg.getNoteNumber();
            heldNotes[(size_t) n] = true;
            if (p.category == CatArp)
            {
                // arp sequencer below triggers voices
            }
            else if (p.category == CatChords)
            {
                static const int voicings[5][4] = {
                    { 0, 3, 7, 10 }, { 0, 3, 7, 14 }, { 0, 4, 7, 11 },
                    { 0, 5, 7, 10 }, { 0, 3, 6, 10 }
                };
                const float vels[4] = { 1.0f, 0.8f, 0.8f, 0.55f };
                for (int k = 0; k < 4; ++k)
                    noteOn (n + voicings[p.chordType % 5][k],
                            msg.getFloatVelocity() * vels[k], n);
            }
            else
            {
                noteOn (n, msg.getFloatVelocity(), n);
            }
        }
        else if (msg.isNoteOff())
        {
            const int n = msg.getNoteNumber();
            heldNotes[(size_t) n] = false;
            if (p.category != CatArp)
                noteOff (n);
        }
        else if (msg.isAllNotesOff() || msg.isAllSoundOff())
        {
            heldNotes.fill (false);
            for (auto& v : voices) releaseVoice (v);
        }
    }

    // ---- ARP sequencer (16ths at host BPM, fallback 95) ----
    if (p.category == CatArp)
    {
        double bpm = 95.0;
        if (auto* ph = getPlayHead())
            if (auto pos = ph->getPosition())
                if (auto b = pos->getBpm()) bpm = *b;
        const int stepSamples = juce::jmax (1, (int) (sr * 60.0 / bpm / juce::jmax (1, p.arpRateDiv)));
        arpTimer -= numSamples;
        if (arpTimer <= 0)
        {
            arpTimer += stepSamples;
            int notes[128]; int count = 0;
            for (int n = 0; n < 128; ++n)
                if (heldNotes[(size_t) n]) notes[count++] = n;
            if (count > 0)
            {
                int idx = 0;
                const int cycle = juce::jmax (1, count * 2 - 2);
                switch (p.arpPattern)
                {
                    case 0: idx = arpStep % count; break;
                    case 1: idx = count - 1 - (arpStep % count); break;
                    case 2: { int s = arpStep % cycle; idx = s < count ? s : cycle - s; } break;
                    default: idx = rng.nextInt (count); break;
                }
                const int oct = (arpStep / juce::jmax (1, count)) % juce::jmax (1, p.arpOctaves);
                arpNote = notes[idx] + oct * 12;
                noteOn (arpNote, 0.85f, -2, juce::jmax (1, (int) (stepSamples * p.arpGate)));
                ++arpStep;
            }
        }
    }

    const float cutoffHz = clampf (250.0f * std::pow (14000.0f / 250.0f, cutoffParam)
                                   * (0.35f + brillo * 1.5f), 80.0f, 16000.0f);
    const float driveAmt = fxDrive.load() ? clampf (driveParam * 0.7f + calor * 0.35f, 0.0f, 1.0f) : 0.0f;
    const float chorusMix = fxChorus.load() ? p.chorusAmt * (0.25f + movimiento * 0.9f) : 0.0f;
    const float delayMix = fxDelay.load() ? p.delayMix * (0.2f + espacio * 1.1f) : 0.0f;
    const float reverbMix = fxReverb.load() ? p.reverbMix * (0.2f + espacio * 1.1f) : 0.0f;
    const int delayLen = (int) delayL.size();
    const int delayTime = juce::jlimit (1, juce::jmax (1, delayLen - 1), (int) (sr * p.delayTime));

    const double osc2Factor = std::pow (2.0, (p.detuneCents / 100.0 + p.osc2Interval) / 12.0);
    const double stackUpFactor = std::pow (2.0, p.stackSpread / 1200.0);
    const double stackDownFactor = std::pow (2.0, -p.stackSpread / 1200.0);
    float peak = 0.0f;
    for (int i = 0; i < numSamples; ++i)
    {
        lfoPhase += 1.0 / sr;
        float mixL = 0.0f, mixR = 0.0f;

        for (auto& v : voices)
        {
            if (! v.active) continue;
            v.age += 1.0 / sr;
            if (v.gateSamples > 0 && --v.gateSamples == 0)
                releaseVoice (v);

            // envelope
            switch (v.envStage)
            {
                case 0: v.env += (float) (1.0 / (v.a * sr));
                        if (v.env >= 1.0f) { v.env = 1.0f; v.envStage = 1; } break;
                case 1: v.env += (v.s - v.env) * (float) (1.0 - std::exp (-3.0 / (v.d * sr)));
                        if (std::abs (v.env - v.s) < 0.002f) v.envStage = 2; break;
                case 2: v.env = v.s; break;
                default: v.env -= (float) (1.0 / (v.r * sr));
                         if (v.env <= 0.0f) { v.env = 0.0f; v.active = false; } break;
            }
            if (! v.active) continue;

            // pitch: glide + vibrato + pitch env (bass/trumpet)
            const double glideCoeff = 1.0 - std::exp (-1.0 / (sr * (0.02 + std::abs (p.glideSemis) * 0.012)));
            v.glideFreq += (v.freq - v.glideFreq) * glideCoeff;
            double freq = v.glideFreq;
            if (p.vibratoDepth > 0.0f)
            {
                const double vibAmt = p.vibratoDepth * 0.012
                    * juce::jmin (1.0, juce::jmax (0.0, (v.age - 0.18) * 2.0));
                freq *= 1.0 + std::sin (juce::MathConstants<double>::twoPi * p.vibratoRate * v.age) * vibAmt;
            }
            if (p.pitchEnv != 0.0f)
                freq *= 1.0 + p.pitchEnv * std::exp (-v.age * 28.0);

            v.phase1 += freq / sr;
            v.phase2 += freq * osc2Factor / sr;
            v.phaseStack[0] += freq * stackUpFactor / sr;
            v.phaseStack[1] += freq * stackDownFactor / sr;
            v.phaseSub += freq * 0.5 / sr;
            v.phaseMod += freq * p.fmRatio / sr;
            if (v.phase1 > 1000000.0) // keep double precision on very long notes
            {
                const double whole = std::floor (v.phase1);
                v.phase1 -= whole; v.phase2 -= whole; v.phaseSub -= whole;
                v.phaseMod -= whole; v.phaseStack[0] -= whole; v.phaseStack[1] -= whole;
            }

            // FM with its own decaying index envelope
            double fmOffset = 0.0;
            if (p.fmAmount > 0.001f)
            {
                const double index = p.fmAmount * 0.06
                    * std::exp (-v.age / juce::jmax (0.03f, p.fmDecay))
                    * (0.3 + 0.7 * v.env);
                fmOffset = std::sin (juce::MathConstants<double>::twoPi * v.phaseMod) * index;
            }
            auto osc = [&p] (double ph)
            {
                const double t = ph - std::floor (ph);
                const double sawV = 2.0 * t - 1.0;
                const double triV = 2.0 * std::abs (2.0 * t - 1.0) - 1.0;
                const double sqV = (t < p.pulseWidth ? 0.7 : -0.7)
                                 - 0.7 * (2.0 * p.pulseWidth - 1.0); // remove DC
                const double sinV = std::sin (juce::MathConstants<double>::twoPi * t);
                return (float) (sawV * p.sawMix + triV * p.triMix
                              + sqV * p.squareMix + sinV * p.sineMix);
            };
            float sample = osc (v.phase1 + fmOffset)
                         + p.osc2Level * osc (v.phase2 + fmOffset);
            float stackNorm = 1.0f + p.osc2Level;
            if (p.stackCount >= 3) { sample += 0.4f * osc (v.phaseStack[0] + fmOffset); stackNorm += 0.4f; }
            if (p.stackCount >= 4) { sample += 0.4f * osc (v.phaseStack[1] + fmOffset); stackNorm += 0.4f; }
            sample /= stackNorm;

            // additive harmonic partials (own recipe per sound)
            float partialSum = 0.0f;
            for (int k = 0; k < 4; ++k)
            {
                const float lvl = p.partials[(size_t) k];
                if (lvl > 0.003f)
                    partialSum += lvl * (float) std::sin (juce::MathConstants<double>::twoPi
                        * (double) (k + 2) * p.partialStretch * (v.phase1 + fmOffset));
            }
            sample += partialSum * 0.55f;
            sample += p.subLevel * 0.6f * (float) std::sin (juce::MathConstants<double>::twoPi * v.phaseSub);
            if (p.noiseLevel > 0.003f)
            {
                v.noiseState = v.noiseState * 1664525u + 1013904223u;
                const float white = (float) ((v.noiseState >> 9) & 0x7fff) / 16384.0f - 1.0f;
                const float coeff = 0.015f + p.noiseColor * p.noiseColor * 0.9f;
                v.noiseLp += coeff * (white - v.noiseLp);
                const float coloured = v.noiseLp * (1.0f - p.noiseColor) * 2.2f
                                     + (white - v.noiseLp) * p.noiseColor;
                sample += coloured * p.noiseLevel * 0.5f;
            }

            // per-voice filter (LP / BP / HP / blend) with filter envelope
            const float fc = clampf (cutoffHz * (0.25f + p.filterEnvAmt * v.env * 1.6f), 60.0f, 16000.0f);
            const float g = clampf (1.0f - std::exp (-juce::MathConstants<float>::twoPi * fc / (float) sr), 0.0f, 1.0f);
            const float res = resoParam * 0.65f;
            v.lp1 += g * (sample - v.lp1 + res * (v.lp1 - v.lp2));
            v.lp2 += g * (v.lp1 - v.lp2);
            float filtered = v.lp2;
            if (p.filterType == 1)      filtered = (v.lp1 - v.lp2) * 2.2f;
            else if (p.filterType == 2) filtered = (sample - v.lp1) * 0.9f;
            else if (p.filterType == 3) filtered = v.lp2 + (v.lp1 - v.lp2) * 1.4f;

            float tremoloGain = 1.0f;
            if (p.tremoloDepth > 0.003f)
                tremoloGain = 1.0f - p.tremoloDepth * 0.75f
                    * (0.5f + 0.5f * (float) std::sin (juce::MathConstants<double>::twoPi
                                                       * p.tremoloRate * v.age));
            const float voiced = filtered * v.env * v.velocity * 0.5f * tremoloGain;
            mixL += voiced * v.panL;
            mixR += voiced * v.panR;
        }

        // calor saturation
        if (driveAmt > 0.001f)
        {
            const float k = 1.0f + driveAmt * 5.0f;
            mixL = std::tanh (mixL * k) / std::tanh (k * 0.6f) * 0.85f;
            mixR = std::tanh (mixR * k) / std::tanh (k * 0.6f) * 0.85f;
        }

        // chorus (movimiento)
        float wetL = mixL, wetR = mixR;
        if (chorusMix > 0.001f)
        {
            chorusL[(size_t) chorusWrite] = mixL;
            chorusR[(size_t) chorusWrite] = mixR;
            const double modL = 0.007 + 0.004 * std::sin (juce::MathConstants<double>::twoPi * p.chorusRate * lfoPhase);
            const double modR = 0.007 + 0.004 * std::sin (juce::MathConstants<double>::twoPi * p.chorusRate * lfoPhase + 1.7);
            const int dL = juce::jlimit (1, chorusSize - 1, (int) (modL * sr));
            const int dR = juce::jlimit (1, chorusSize - 1, (int) (modR * sr));
            const float cL = chorusL[(size_t) ((chorusWrite - dL + chorusSize) % chorusSize)];
            const float cR = chorusR[(size_t) ((chorusWrite - dR + chorusSize) % chorusSize)];
            chorusWrite = (chorusWrite + 1) % chorusSize;
            wetL += cL * chorusMix * 0.6f;
            wetR += cR * chorusMix * 0.6f;
        }

        // ping-pong delay (espacio)
        if (delayLen > 0 && delayMix > 0.001f)
        {
            const int read = (delayWrite - delayTime + delayLen) % delayLen;
            const float dOutL = delayL[(size_t) read];
            const float dOutR = delayR[(size_t) read];
            delayL[(size_t) delayWrite] = wetL + dOutR * p.delayFeedback;
            delayR[(size_t) delayWrite] = wetR + dOutL * p.delayFeedback;
            delayWrite = (delayWrite + 1) % delayLen;
            wetL += dOutL * delayMix;
            wetR += dOutR * delayMix;
        }
        else if (delayLen > 0)
        {
            delayL[(size_t) delayWrite] = wetL;
            delayR[(size_t) delayWrite] = wetR;
            delayWrite = (delayWrite + 1) % delayLen;
        }

        // Schroeder reverb (espacio)
        if (reverbMix > 0.001f)
        {
            auto runReverb = [&p] (float in, std::array<Comb, 4>& combs, std::array<Allpass, 2>& aps)
            {
                float sum = 0.0f;
                for (auto& c : combs)
                {
                    if (c.buf.empty()) continue;
                    const float y = c.buf[(size_t) c.idx];
                    c.lp += p.reverbDamp * (y - c.lp);
                    c.buf[(size_t) c.idx] = in + c.lp * p.reverbSize;
                    c.idx = (c.idx + 1) % (int) c.buf.size();
                    sum += y;
                }
                sum *= 0.25f;
                for (auto& a : aps)
                {
                    if (a.buf.empty()) continue;
                    const float y = a.buf[(size_t) a.idx];
                    const float out = -sum + y;
                    a.buf[(size_t) a.idx] = sum + y * 0.5f;
                    a.idx = (a.idx + 1) % (int) a.buf.size();
                    sum = out;
                }
                return sum;
            };
            wetL += runReverb (wetL, combsL, apsL) * reverbMix * 0.7f;
            wetR += runReverb (wetR, combsR, apsR) * reverbMix * 0.7f;
        }

        // master + limiter
        const float gain = master * 1.1f;
        float oL = std::tanh (wetL * gain);
        float oR = std::tanh (wetR * gain);
        outL[i] = oL;
        if (numCh > 1) outR[i] = oR;
        peak = juce::jmax (peak, juce::jmax (std::abs (oL), std::abs (oR)));
    }
    outPeak.store (peak);
}

void TerraAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("preset", currentPreset.load(), nullptr);
    state.setProperty ("editorWidth", editorWidth.load(), nullptr);
    state.setProperty ("editorHeight", editorHeight.load(), nullptr);
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void TerraAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
    {
        auto state = juce::ValueTree::fromXml (*xml);
        if (state.isValid())
        {
            apvts.replaceState (state);
            const int preset = (int) state.getProperty ("preset", 0);
            if (preset >= 0 && preset < (int) presets.size())
                currentPreset.store (preset);
            editorWidth.store (juce::jlimit (980, 2100, (int) state.getProperty ("editorWidth", 1400)));
            editorHeight.store (juce::jlimit (560, 1200, (int) state.getProperty ("editorHeight", 800)));
        }
    }
}

juce::AudioProcessorEditor* TerraAudioProcessor::createEditor()
{
    return new TerraAudioProcessorEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new TerraAudioProcessor();
}
