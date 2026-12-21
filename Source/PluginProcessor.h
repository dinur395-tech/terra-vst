#pragma once
#include <JuceHeader.h>
#include <array>
#include <vector>
#include <string>
#include <atomic>

enum TerraCategory
{
    CatBass = 0, CatPad, CatSynth, CatBell, CatLead, CatArp,
    CatTexture, CatPiano, CatChords, CatStrings, CatTrumpet, CatGuitar,
    NumCategories
};

// TERRA v2: every one of the 1024 presets is its own sound, not a small
// variation of one sound per category. Each category has 4 sub-engines
// (48 engines total, e.g. strings = ensemble / solo / pizzicato / tremolo)
// and every preset additionally gets a deterministic, wide-ranging
// configuration across oscillators, FM, additive partials, detune stack,
// noise, filter, envelope, vibrato/tremolo, FX and stereo width.
struct TerraPreset
{
    std::string name;
    int category = CatPad;
    int subEngine = 0; // 0..3 within the category
    // macros (0..1)
    float calor = 0.5f, brillo = 0.5f, movimiento = 0.4f, espacio = 0.4f;
    // oscillator mix
    float sawMix = 0.6f, triMix = 0.2f, squareMix = 0.0f, sineMix = 0.2f;
    float pulseWidth = 0.5f;              // square/pulse duty cycle
    float osc2Level = 0.45f;              // detuned second oscillator level
    int   osc2Interval = 0;               // semitones vs osc1 (-12..+12)
    int   stackCount = 2;                 // detune stack voices 1..4
    float stackSpread = 14.0f;            // cents across the stack
    float detuneCents = 8.0f, subLevel = 0.2f;
    float noiseLevel = 0.0f, noiseColor = 0.5f; // 0 = dark rumble, 1 = bright air
    float fmAmount = 0.0f, fmRatio = 2.0f;       // FM index / ratio
    float fmDecay = 1.5f;                        // FM index decay seconds
    std::array<float, 4> partials { 0.0f, 0.0f, 0.0f, 0.0f }; // additive harmonics 2..5
    float partialStretch = 1.0f;                 // >1 = inharmonic (bell/glass)
    float vibratoDepth = 0.0f, vibratoRate = 5.0f;
    float tremoloDepth = 0.0f, tremoloRate = 5.0f;
    float pitchEnv = 0.0f;                       // attack pitch blip/scoop
    float glideSemis = 0.0f;                     // start below/above, glide in
    // envelope (seconds / level)
    float attack = 0.01f, decay = 0.3f, sustain = 0.7f, release = 0.4f;
    // filter: 0 lowpass, 1 bandpass, 2 highpass, 3 lowpass+bandpass blend
    int   filterType = 0;
    float cutoffBase = 4000.0f, resonance = 0.2f, filterEnvAmt = 0.3f;
    // fx sends + character
    float chorusAmt = 0.3f, chorusRate = 0.6f;
    float delayMix = 0.15f, delayTime = 0.34f, delayFeedback = 0.38f;
    float reverbMix = 0.25f, reverbSize = 0.78f, reverbDamp = 0.25f;
    float drive = 0.2f;
    float width = 0.5f;                          // stereo spread 0..1
    // arp (ARP category)
    int arpPattern = 0;   // 0 up, 1 down, 2 up-down, 3 random
    int arpRateDiv = 4;   // steps per beat: 2 = 8ths, 3 = triplets, 4 = 16ths
    int arpOctaves = 2;   // 1..3
    float arpGate = 0.9f; // gate length as fraction of step
    int chordType = 0;    // CHORDS category voicing
    int octaveShift = 0;
};

class TerraAudioProcessor : public juce::AudioProcessor
{
public:
    TerraAudioProcessor();
    ~TerraAudioProcessor() override = default;
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 4.0; }
    int getNumPrograms() override { return (int) presets.size(); }
    int getCurrentProgram() override { return currentPreset.load(); }
    void setCurrentProgram (int index) override { applyPreset (index); }
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;
    juce::MidiKeyboardState keyboardState;
    static const std::vector<TerraPreset> presets;
    static const char* categoryName (int category);
    static const char* subEngineName (int category, int subEngine);
    void applyPreset (int index);
    int getCurrentPreset() const { return currentPreset.load(); }
    std::atomic<float> outPeak { 0.0f };
    std::atomic<int> editorWidth { 1400 }, editorHeight { 800 };
    // FX panel toggles (editor)
    std::atomic<bool> fxChorus { true }, fxDelay { true }, fxReverb { true }, fxDrive { true };

private:
    struct Voice
    {
        bool active = false, releasing = false;
        int note = -1, rootNote = -1;
        float velocity = 0.0f;
        double phase1 = 0, phase2 = 0, phaseSub = 0, phaseMod = 0;
        std::array<double, 2> phaseStack { 0.0, 0.0 }; // extra detune-stack oscs
        double freq = 440.0;       // target frequency
        double glideFreq = 440.0;  // current (gliding) frequency
        float env = 0.0f;
        int envStage = 0; // 0 attack 1 decay 2 sustain 3 release
        float a = 0.01f, d = 0.3f, s = 0.7f, r = 0.4f;
        float lp1 = 0, lp2 = 0;         // two one-pole filter states
        float noiseLp = 0;             // noise colour filter
        float panL = 0.707f, panR = 0.707f;
        double age = 0.0;      // seconds since note on (vibrato / pitch env)
        int gateSamples = -1;  // arp auto-release, -1 = held
        unsigned int noiseState = 22222;
    };
    static constexpr int numVoices = 32;
    std::array<Voice, numVoices> voices;
    double sr = 44100.0;
    std::atomic<int> currentPreset { 0 };
    double lfoPhase = 0.0;
    // arp state
    std::array<bool, 128> heldNotes {};
    int arpTimer = 0, arpStep = 0, arpNote = -1;
    // chorus delay lines
    static constexpr int chorusSize = 4096;
    std::array<float, chorusSize> chorusL {}, chorusR {};
    int chorusWrite = 0;
    // ping-pong delay
    std::vector<float> delayL, delayR;
    int delayWrite = 0;
    // Schroeder reverb
    struct Comb { std::vector<float> buf; int idx = 0; float lp = 0; };
    std::array<Comb, 4> combsL, combsR;
    struct Allpass { std::vector<float> buf; int idx = 0; };
    std::array<Allpass, 2> apsL, apsR;
    juce::Random rng;
    void noteOn (int note, float vel, int rootNote, int gateSamples = -1);
    void noteOff (int rootNote);
    void releaseVoice (Voice& v);
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TerraAudioProcessor)
};
