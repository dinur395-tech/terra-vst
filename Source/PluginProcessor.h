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

struct TerraPreset
{
    std::string name;
    int category = CatPad;
    // macros (0..1)
    float calor = 0.5f, brillo = 0.5f, movimiento = 0.4f, espacio = 0.4f;
    // oscillator mix
    float sawMix = 0.6f, triMix = 0.2f, squareMix = 0.0f, sineMix = 0.2f;
    float detuneCents = 8.0f, subLevel = 0.2f, noiseLevel = 0.0f;
    float fmAmount = 0.0f, fmRatio = 2.0f;          // bell / piano / guitar body
    float vibratoDepth = 0.0f, vibratoRate = 5.0f;  // strings / trumpet / lead
    float pitchEnv = 0.0f;                          // bass / trumpet attack blip
    // envelope (seconds / level)
    float attack = 0.01f, decay = 0.3f, sustain = 0.7f, release = 0.4f;
    // filter
    float cutoffBase = 4000.0f, resonance = 0.2f, filterEnvAmt = 0.3f;
    // fx sends
    float chorusAmt = 0.3f, delayMix = 0.15f, reverbMix = 0.25f, drive = 0.2f;
    int arpPattern = 0; // 0 up, 1 down, 2 up-down, 3 random (ARP category)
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
        double freq = 440.0;
        float env = 0.0f;
        int envStage = 0; // 0 attack 1 decay 2 sustain 3 release
        float a = 0.01f, d = 0.3f, s = 0.7f, r = 0.4f;
        float lp1 = 0, lp2 = 0;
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
