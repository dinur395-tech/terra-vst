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

    std::vector<TerraPreset> buildPresets()
    {
        std::vector<TerraPreset> out;
        out.reserve (1024);
        // 1024 across 12 categories: first 4 get 86, rest 85
        for (int cat = 0; cat < NumCategories; ++cat)
        {
            const int count = (cat < 4) ? 86 : 85;
            for (int i = 0; i < count; ++i)
            {
                TerraPreset p = categoryBase (cat);
                const int seed = cat * 1000 + i * 17 + 3;
                p.name = std::string (firstNames[i % 32]) + " " + secondNames[(i / 32 + cat * 7) % 32];
                p.calor      = clampf (vary (p.calor, 0.18f, seed + 1), 0.02f, 0.98f);
                p.brillo     = clampf (vary (p.brillo, 0.2f, seed + 2), 0.02f, 0.98f);
                p.movimiento = clampf (vary (p.movimiento, 0.2f, seed + 3), 0.02f, 0.98f);
                p.espacio    = clampf (vary (p.espacio, 0.2f, seed + 4), 0.02f, 0.98f);
                p.detuneCents = clampf (vary (p.detuneCents, p.detuneCents * 0.5f, seed + 5), 0.0f, 40.0f);
                p.cutoffBase  = clampf (p.cutoffBase * (0.55f + hash01 (seed + 6) * 1.1f), 250.0f, 14000.0f);
                p.resonance   = clampf (vary (p.resonance, 0.15f, seed + 7), 0.0f, 0.85f);
                p.attack      = clampf (p.attack * (0.5f + hash01 (seed + 8)), 0.001f, 3.0f);
                p.decay       = clampf (p.decay * (0.55f + hash01 (seed + 9)), 0.05f, 4.0f);
                p.sustain     = clampf (vary (p.sustain, 0.15f, seed + 10), 0.0f, 0.95f);
                p.release     = clampf (p.release * (0.55f + hash01 (seed + 11)), 0.05f, 4.0f);
                p.drive       = clampf (vary (p.drive, 0.15f, seed + 12), 0.0f, 0.9f);
                p.delayMix    = clampf (vary (p.delayMix, 0.15f, seed + 13), 0.0f, 0.8f);
                p.reverbMix   = clampf (vary (p.reverbMix, 0.15f, seed + 14), 0.0f, 0.9f);
                p.chorusAmt   = clampf (vary (p.chorusAmt, 0.15f, seed + 15), 0.0f, 0.95f);
                p.subLevel    = clampf (vary (p.subLevel, 0.15f, seed + 16), 0.0f, 1.0f);
                if (p.fmAmount > 0.0f)
                    p.fmAmount = clampf (vary (p.fmAmount, p.fmAmount * 0.4f, seed + 17), 0.1f, 5.0f);
                if (p.vibratoDepth > 0.0f)
                {
                    p.vibratoDepth = clampf (vary (p.vibratoDepth, 0.15f, seed + 18), 0.05f, 0.8f);
                    p.vibratoRate  = clampf (vary (p.vibratoRate, 0.7f, seed + 19), 3.5f, 7.0f);
                }
                p.arpPattern = i % 4;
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
    v.a = clampf (0.001f * std::pow (3000.0f, atkParam), 0.001f, 3.0f);
    v.d = clampf (decParam * 4.0f, 0.03f, 4.0f);
    v.s = susParam;
    v.r = clampf (relParam * 4.0f, 0.03f, 4.0f);
    v.gateSamples = gateSamples;
    v.noiseState = (unsigned int) (playNote * 7919 + 22222);
    const float pan = clampf ((playNote - 60) / 48.0f, -0.6f, 0.6f);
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
                noteOn (n, msg.getFloatVelocity(), n);
                noteOn (n + 3, msg.getFloatVelocity() * 0.8f, n);
                noteOn (n + 7, msg.getFloatVelocity() * 0.8f, n);
                noteOn (n + 10, msg.getFloatVelocity() * 0.55f, n);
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
        const int stepSamples = juce::jmax (1, (int) (sr * 60.0 / bpm / 4.0));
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
                const int oct = (arpStep / juce::jmax (1, count)) % 2;
                arpNote = notes[idx] + oct * 12;
                noteOn (arpNote, 0.85f, -2, (int) (stepSamples * 0.9));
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
    const int delayTime = juce::jlimit (1, juce::jmax (1, delayLen - 1), (int) (sr * 0.34));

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

            // pitch: vibrato (strings/trumpet/lead) + pitch env (bass/trumpet)
            double freq = v.freq;
            if (p.vibratoDepth > 0.0f)
            {
                const double vibAmt = p.vibratoDepth * 0.012
                    * juce::jmin (1.0, juce::jmax (0.0, (v.age - 0.18) * 2.0));
                freq *= 1.0 + std::sin (juce::MathConstants<double>::twoPi * p.vibratoRate * v.age) * vibAmt;
            }
            if (p.pitchEnv != 0.0f)
                freq *= 1.0 + p.pitchEnv * std::exp (-v.age * 28.0);

            const double detune = std::pow (2.0, p.detuneCents / 1200.0);
            v.phase1 += freq / sr;
            v.phase2 += freq * detune / sr;
            v.phaseSub += freq * 0.5 / sr;
            v.phaseMod += freq * p.fmRatio / sr;
            if (v.phase1 >= 1.0) v.phase1 -= 1.0;
            if (v.phase2 >= 1.0) v.phase2 -= 1.0;
            if (v.phaseSub >= 1.0) v.phaseSub -= 1.0;
            if (v.phaseMod >= 1.0) v.phaseMod -= 1.0;

            const double fm = (p.fmAmount > 0.0f)
                ? std::sin (juce::MathConstants<double>::twoPi * v.phaseMod) * p.fmAmount * v.env * 0.35
                : 0.0;
            auto osc = [] (double ph, float saw, float tri, float square, float sine)
            {
                const double t = ph - std::floor (ph);
                const double sawV = 2.0 * t - 1.0;
                const double triV = 2.0 * std::abs (2.0 * t - 1.0) - 1.0;
                const double sqV = t < 0.5 ? 0.7 : -0.7;
                const double sinV = std::sin (juce::MathConstants<double>::twoPi * t);
                return (float) (sawV * saw + triV * tri + sqV * square + sinV * sine);
            };
            float sample = 0.55f * osc (v.phase1 + fm * 0.08, p.sawMix, p.triMix, p.squareMix, p.sineMix)
                         + 0.45f * osc (v.phase2 + fm * 0.08, p.sawMix, p.triMix, p.squareMix, p.sineMix);
            sample += p.subLevel * 0.6f * (float) std::sin (juce::MathConstants<double>::twoPi * v.phaseSub);
            if (p.noiseLevel > 0.0f)
            {
                v.noiseState = v.noiseState * 1664525u + 1013904223u;
                const float noise = (float) ((v.noiseState >> 9) & 0x7fff) / 16384.0f - 1.0f;
                sample += noise * p.noiseLevel * 0.5f;
            }

            // per-voice 2-pole lowpass with filter envelope
            const float fc = clampf (cutoffHz * (0.25f + p.filterEnvAmt * v.env * 1.6f), 60.0f, 16000.0f);
            const float g = clampf (1.0f - std::exp (-juce::MathConstants<float>::twoPi * fc / (float) sr), 0.0f, 1.0f);
            const float res = resoParam * 0.7f;
            v.lp1 += g * (sample - v.lp1 + res * (v.lp1 - v.lp2));
            v.lp2 += g * (v.lp1 - v.lp2);
            const float voiced = v.lp2 * v.env * v.velocity * 0.5f;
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
            const double modL = 0.007 + 0.004 * std::sin (juce::MathConstants<double>::twoPi * 0.6 * lfoPhase);
            const double modR = 0.007 + 0.004 * std::sin (juce::MathConstants<double>::twoPi * 0.6 * lfoPhase + 1.7);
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
            delayL[(size_t) delayWrite] = wetL + dOutR * 0.38f;
            delayR[(size_t) delayWrite] = wetR + dOutL * 0.38f;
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
            auto runReverb = [] (float in, std::array<Comb, 4>& combs, std::array<Allpass, 2>& aps)
            {
                float sum = 0.0f;
                for (auto& c : combs)
                {
                    if (c.buf.empty()) continue;
                    const float y = c.buf[(size_t) c.idx];
                    c.lp += 0.25f * (y - c.lp);
                    c.buf[(size_t) c.idx] = in + c.lp * 0.78f;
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
