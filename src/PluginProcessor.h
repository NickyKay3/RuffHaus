#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>

class RuffHausPedalAudioProcessor final : public juce::AudioProcessor
{
public:
    RuffHausPedalAudioProcessor();
    ~RuffHausPedalAudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

   #if ! JucePlugin_IsMidiEffect
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
   #endif

    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;

    const juce::String getName() const override;
    bool acceptsMidi() const override;
    bool producesMidi() const override;
    bool isMidiEffect() const override;
    double getTailLengthSeconds() const override;

    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int index, const juce::String& newName) override;

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;

    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
    static juce::StringArray getModeNames();
    static juce::String formatModeName (int modeIndex);
    juce::String describeExpression() const;
    juce::String describeExpressionSweep() const;
    juce::String describeMix() const;
    juce::String describeLevel() const;
    juce::String describeSmooth() const;

private:
    struct PitchShifterVoice
    {
        void prepare (double newSampleRate, int maxBlockSize, int channelCount);
        void reset() noexcept;
        float processSample (int channel, float inputSample, float ratio, float smoothMs) noexcept;

    private:
        float readInterpolatedSample (int channel, float delaySamples) const noexcept;
        float renderHead (int channel, float phase, float ratio, float smoothMs) const noexcept;
        float wrapPhase (float phase) const noexcept;

        std::vector<std::vector<float>> delayBuffer;
        int delayBufferSize = 0;
        int writePosition = 0;
        double sampleRate = 44100.0;
        std::vector<float> phaseA;
        std::vector<float> phaseB;
    };

    struct OutputVoicing
    {
        float leftWet = 0.0f;
        float rightWet = 0.0f;
        bool includeDryInWet = false;
    };

    OutputVoicing renderWetSignal (float leftIn, float rightIn, float expression, int modeIndex, float smoothMs) noexcept;
    float getTargetSemitones (float expression, int modeIndex) const noexcept;
    void updateSmoothers();

    PitchShifterVoice leftVoice;
    PitchShifterVoice rightVoice;
    bool stereoActive = false;

    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> mixSmoother;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> levelSmoother;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> smoothMsSmoother;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> semitoneSmoother;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> detuneSmoother;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (RuffHausPedalAudioProcessor)
};
