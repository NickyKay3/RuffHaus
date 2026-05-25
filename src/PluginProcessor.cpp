#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <array>

namespace
{
constexpr auto expressionParamId = "expression";
constexpr auto mixParamId = "mix";
constexpr auto levelParamId = "level";
constexpr auto smoothParamId = "smooth";
constexpr auto modeParamId = "mode";

constexpr float minSmoothMs = 25.0f;
constexpr float maxSmoothMs = 110.0f;
constexpr float maxDetuneCents = 18.0f;

float semitonesToRatio (float semitones) noexcept
{
    return std::pow (2.0f, semitones / 12.0f);
}

float centsToRatio (float cents) noexcept
{
    return std::pow (2.0f, cents / 1200.0f);
}
}

RuffHausPedalAudioProcessor::RuffHausPedalAudioProcessor()
    : AudioProcessor (BusesProperties()
        .withInput ("Input", juce::AudioChannelSet::stereo(), true)
        .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMETERS", createParameterLayout())
{
}

juce::AudioProcessorValueTreeState::ParameterLayout RuffHausPedalAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> parameters;

    parameters.push_back (std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { expressionParamId, 1 },
        "Expression",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f),
        0.0f,
        juce::AudioParameterFloatAttributes().withStringFromValueFunction (
            [] (float value, int)
            {
                return juce::String (juce::roundToInt (value * 100.0f)) + "%";
            })));

    parameters.push_back (std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { mixParamId, 1 },
        "Mix",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f),
        70.0f,
        juce::AudioParameterFloatAttributes()
            .withLabel ("%")
            .withStringFromValueFunction ([] (float value, int) { return juce::String (juce::roundToInt (value)) + "%"; })));

    parameters.push_back (std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { levelParamId, 1 },
        "Level",
        juce::NormalisableRange<float> (-24.0f, 12.0f, 0.1f),
        0.0f,
        juce::AudioParameterFloatAttributes()
            .withLabel ("dB")
            .withStringFromValueFunction ([] (float value, int) { return juce::String (value, 1) + " dB"; })));

    parameters.push_back (std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { smoothParamId, 1 },
        "Smooth",
        juce::NormalisableRange<float> (minSmoothMs, maxSmoothMs, 0.1f),
        58.0f,
        juce::AudioParameterFloatAttributes()
            .withLabel ("ms")
            .withStringFromValueFunction ([] (float value, int) { return juce::String (juce::roundToInt (value)) + " ms"; })));

    parameters.push_back (std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID { modeParamId, 1 },
        "Mode",
        getModeNames(),
        0));

    return { parameters.begin(), parameters.end() };
}

juce::StringArray RuffHausPedalAudioProcessor::getModeNames()
{
    return {
        "Octave Up",
        "Octave Down",
        "2 Octaves Up",
        "2 Octaves Down",
        "5th Up",
        "4th Up",
        "Dry + Octave Up",
        "Dry + Octave Down",
        "Detune"
    };
}

juce::String RuffHausPedalAudioProcessor::formatModeName (int modeIndex)
{
    return getModeNames()[juce::jlimit (0, getModeNames().size() - 1, modeIndex)];
}

const juce::String RuffHausPedalAudioProcessor::getName() const
{
    return JucePlugin_Name;
}

bool RuffHausPedalAudioProcessor::acceptsMidi() const
{
   #if JucePlugin_WantsMidiInput
    return true;
   #else
    return false;
   #endif
}

bool RuffHausPedalAudioProcessor::producesMidi() const
{
   #if JucePlugin_ProducesMidiOutput
    return true;
   #else
    return false;
   #endif
}

bool RuffHausPedalAudioProcessor::isMidiEffect() const
{
   #if JucePlugin_IsMidiEffect
    return true;
   #else
    return false;
   #endif
}

double RuffHausPedalAudioProcessor::getTailLengthSeconds() const
{
    return 0.15;
}

int RuffHausPedalAudioProcessor::getNumPrograms()
{
    return 1;
}

int RuffHausPedalAudioProcessor::getCurrentProgram()
{
    return 0;
}

void RuffHausPedalAudioProcessor::setCurrentProgram (int)
{
}

const juce::String RuffHausPedalAudioProcessor::getProgramName (int)
{
    return {};
}

void RuffHausPedalAudioProcessor::changeProgramName (int, const juce::String&)
{
}

void RuffHausPedalAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    stereoActive = getTotalNumInputChannels() > 1;

    leftVoice.prepare (sampleRate, samplesPerBlock, 1);
    rightVoice.prepare (sampleRate, samplesPerBlock, 1);

    mixSmoother.reset (sampleRate, 0.04);
    levelSmoother.reset (sampleRate, 0.04);
    smoothMsSmoother.reset (sampleRate, 0.08);
    semitoneSmoother.reset (sampleRate, 0.045);
    detuneSmoother.reset (sampleRate, 0.045);

    updateSmoothers();
    mixSmoother.setCurrentAndTargetValue (mixSmoother.getTargetValue());
    levelSmoother.setCurrentAndTargetValue (levelSmoother.getTargetValue());
    smoothMsSmoother.setCurrentAndTargetValue (smoothMsSmoother.getTargetValue());
    semitoneSmoother.setCurrentAndTargetValue (semitoneSmoother.getTargetValue());
    detuneSmoother.setCurrentAndTargetValue (detuneSmoother.getTargetValue());

    // A dual-window modulated delay is intentionally used here because it keeps
    // the expression sweep responsive and low-overhead for real-time instrument use.
    setLatencySamples (juce::roundToInt (sampleRate * 0.01));
}

void RuffHausPedalAudioProcessor::releaseResources()
{
}

#if ! JucePlugin_IsMidiEffect
bool RuffHausPedalAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto mainIn = layouts.getMainInputChannelSet();
    const auto mainOut = layouts.getMainOutputChannelSet();

    if (mainIn != mainOut)
        return false;

    return mainIn == juce::AudioChannelSet::mono()
        || mainIn == juce::AudioChannelSet::stereo();
}
#endif

void RuffHausPedalAudioProcessor::updateSmoothers()
{
    const auto expression = apvts.getRawParameterValue (expressionParamId)->load();
    const auto mix = apvts.getRawParameterValue (mixParamId)->load() * 0.01f;
    const auto levelDb = apvts.getRawParameterValue (levelParamId)->load();
    const auto smoothMs = apvts.getRawParameterValue (smoothParamId)->load();
    const auto modeIndex = juce::roundToInt (apvts.getRawParameterValue (modeParamId)->load());

    mixSmoother.setTargetValue (mix);
    levelSmoother.setTargetValue (juce::Decibels::decibelsToGain (levelDb));
    smoothMsSmoother.setTargetValue (smoothMs);

    if (modeIndex == 8)
    {
        detuneSmoother.setTargetValue (expression * maxDetuneCents);
        semitoneSmoother.setTargetValue (0.0f);
    }
    else
    {
        semitoneSmoother.setTargetValue (getTargetSemitones (expression, modeIndex));
        detuneSmoother.setTargetValue (0.0f);
    }
}

float RuffHausPedalAudioProcessor::getTargetSemitones (float expression, int modeIndex) const noexcept
{
    constexpr std::array<float, 9> modeSemitones { 12.0f, -12.0f, 24.0f, -24.0f, 7.0f, 5.0f, 12.0f, -12.0f, 0.0f };
    return expression * modeSemitones[static_cast<size_t> (juce::jlimit (0, 8, modeIndex))];
}

RuffHausPedalAudioProcessor::OutputVoicing RuffHausPedalAudioProcessor::renderWetSignal (float leftIn,
                                                                                          float rightIn,
                                                                                          float expression,
                                                                                          int modeIndex,
                                                                                          float smoothMs) noexcept
{
    OutputVoicing voicing;

    if (modeIndex == 8)
    {
        const auto cents = detuneSmoother.getNextValue();
        const auto ratioUp = centsToRatio (cents);
        const auto ratioDown = centsToRatio (-cents);

        const auto leftShift = leftVoice.processSample (0, leftIn, ratioUp, smoothMs);
        const auto rightShift = rightVoice.processSample (0, rightIn, ratioDown, smoothMs);

        if (stereoActive)
        {
            voicing.leftWet = leftShift;
            voicing.rightWet = rightShift;
        }
        else
        {
            const auto monoBlend = 0.5f * (leftShift + rightShift);
            voicing.leftWet = monoBlend;
            voicing.rightWet = monoBlend;
        }

        voicing.includeDryInWet = true;
        return voicing;
    }

    const auto semitones = semitoneSmoother.getNextValue();
    const auto ratio = expression <= 0.0001f ? 1.0f : semitonesToRatio (semitones);

    if (std::abs (ratio - 1.0f) < 0.0005f)
    {
        voicing.leftWet = leftIn;
        voicing.rightWet = rightIn;
    }
    else
    {
        voicing.leftWet = leftVoice.processSample (0, leftIn, ratio, smoothMs);
        voicing.rightWet = rightVoice.processSample (0, rightIn, ratio, smoothMs);
    }

    voicing.includeDryInWet = (modeIndex == 6 || modeIndex == 7);
    return voicing;
}

void RuffHausPedalAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;
    midiMessages.clear();

    const auto totalInputChannels = getTotalNumInputChannels();
    const auto totalOutputChannels = getTotalNumOutputChannels();

    for (auto channel = totalInputChannels; channel < totalOutputChannels; ++channel)
        buffer.clear (channel, 0, buffer.getNumSamples());

    auto* left = buffer.getWritePointer (0);
    auto* right = buffer.getWritePointer (juce::jmin (1, totalOutputChannels - 1));

    updateSmoothers();

    const auto expression = apvts.getRawParameterValue (expressionParamId)->load();
    const auto modeIndex = juce::roundToInt (apvts.getRawParameterValue (modeParamId)->load());

    for (int sample = 0; sample < buffer.getNumSamples(); ++sample)
    {
        const auto dryLeft = left[sample];
        const auto dryRight = stereoActive ? right[sample] : dryLeft;

        const auto mix = mixSmoother.getNextValue();
        const auto level = levelSmoother.getNextValue();
        const auto smoothMs = smoothMsSmoother.getNextValue();

        const auto wetSignal = renderWetSignal (dryLeft, dryRight, expression, modeIndex, smoothMs);
        const auto wetLeft = wetSignal.includeDryInWet ? dryLeft + wetSignal.leftWet : wetSignal.leftWet;
        const auto wetRight = wetSignal.includeDryInWet ? dryRight + wetSignal.rightWet : wetSignal.rightWet;

        left[sample] = ((1.0f - mix) * dryLeft + mix * wetLeft) * level;

        if (totalOutputChannels > 1)
            right[sample] = ((1.0f - mix) * dryRight + mix * wetRight) * level;
    }
}

void RuffHausPedalAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (const auto state = apvts.copyState(); state.isValid())
    {
        std::unique_ptr<juce::XmlElement> xml (state.createXml());
        copyXmlToBinary (*xml, destData);
    }
}

void RuffHausPedalAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState (getXmlFromBinary (data, sizeInBytes));

    if (xmlState != nullptr && xmlState->hasTagName (apvts.state.getType()))
        apvts.replaceState (juce::ValueTree::fromXml (*xmlState));
}

juce::AudioProcessorEditor* RuffHausPedalAudioProcessor::createEditor()
{
    return new RuffHausPedalAudioProcessorEditor (*this);
}

bool RuffHausPedalAudioProcessor::hasEditor() const
{
    return true;
}

juce::String RuffHausPedalAudioProcessor::describeExpression() const
{
    return "Expression " + juce::String (juce::roundToInt (apvts.getRawParameterValue (expressionParamId)->load() * 100.0f)) + "%";
}

juce::String RuffHausPedalAudioProcessor::describeExpressionSweep() const
{
    const auto expression = apvts.getRawParameterValue (expressionParamId)->load();
    const auto modeIndex = juce::roundToInt (apvts.getRawParameterValue (modeParamId)->load());

    if (modeIndex == 8)
        return juce::String (expression * maxDetuneCents, 1) + " cents";

    const auto semitones = getTargetSemitones (expression, modeIndex);
    if (std::abs (semitones) < 0.05f)
        return "Unison";

    const auto prefix = semitones > 0.0f ? "+" : "";
    return prefix + juce::String (semitones, 1) + " st";
}

juce::String RuffHausPedalAudioProcessor::describeMix() const
{
    return juce::String (juce::roundToInt (apvts.getRawParameterValue (mixParamId)->load())) + "%";
}

juce::String RuffHausPedalAudioProcessor::describeLevel() const
{
    return juce::String (apvts.getRawParameterValue (levelParamId)->load(), 1) + " dB";
}

juce::String RuffHausPedalAudioProcessor::describeSmooth() const
{
    return juce::String (juce::roundToInt (apvts.getRawParameterValue (smoothParamId)->load())) + " ms";
}

void RuffHausPedalAudioProcessor::PitchShifterVoice::prepare (double newSampleRate, int maxBlockSize, int channelCount)
{
    sampleRate = newSampleRate;
    delayBufferSize = juce::nextPowerOfTwo (juce::roundToInt (sampleRate * 0.25) + maxBlockSize + 8);
    delayBuffer.assign (static_cast<size_t> (channelCount), std::vector<float> (static_cast<size_t> (delayBufferSize), 0.0f));
    phaseA.assign (static_cast<size_t> (channelCount), 0.0f);
    phaseB.assign (static_cast<size_t> (channelCount), 0.5f);
    reset();
}

void RuffHausPedalAudioProcessor::PitchShifterVoice::reset() noexcept
{
    writePosition = 0;

    for (auto& channel : delayBuffer)
        std::fill (channel.begin(), channel.end(), 0.0f);

    std::fill (phaseA.begin(), phaseA.end(), 0.0f);
    std::fill (phaseB.begin(), phaseB.end(), 0.5f);
}

float RuffHausPedalAudioProcessor::PitchShifterVoice::wrapPhase (float phase) const noexcept
{
    while (phase >= 1.0f)
        phase -= 1.0f;

    while (phase < 0.0f)
        phase += 1.0f;

    return phase;
}

float RuffHausPedalAudioProcessor::PitchShifterVoice::readInterpolatedSample (int channel, float delaySamples) const noexcept
{
    auto readPosition = static_cast<float> (writePosition) - delaySamples;

    while (readPosition < 0.0f)
        readPosition += static_cast<float> (delayBufferSize);

    const auto indexA = static_cast<int> (readPosition) & (delayBufferSize - 1);
    const auto indexB = (indexA + 1) & (delayBufferSize - 1);
    const auto frac = readPosition - static_cast<float> (static_cast<int> (readPosition));
    const auto sampleA = delayBuffer[static_cast<size_t> (channel)][static_cast<size_t> (indexA)];
    const auto sampleB = delayBuffer[static_cast<size_t> (channel)][static_cast<size_t> (indexB)];

    return sampleA + frac * (sampleB - sampleA);
}

float RuffHausPedalAudioProcessor::PitchShifterVoice::renderHead (int channel, float phase, float ratio, float smoothMs) const noexcept
{
    const auto minDelaySamples = juce::jmax (8.0f, 0.01f * static_cast<float> (sampleRate));
    const auto sweepSamples = juce::jmax (32.0f, smoothMs * 0.001f * static_cast<float> (sampleRate));
    const auto pitchUp = ratio >= 1.0f;
    const auto delaySamples = pitchUp ? (minDelaySamples + (1.0f - phase) * sweepSamples)
                                      : (minDelaySamples + phase * sweepSamples);
    const auto window = 0.5f - 0.5f * std::cos (juce::MathConstants<float>::twoPi * phase);

    return readInterpolatedSample (channel, delaySamples) * window;
}

float RuffHausPedalAudioProcessor::PitchShifterVoice::processSample (int channel, float inputSample, float ratio, float smoothMs) noexcept
{
    auto& channelBuffer = delayBuffer[static_cast<size_t> (channel)];
    channelBuffer[static_cast<size_t> (writePosition)] = inputSample;

    if (std::abs (ratio - 1.0f) < 0.0005f)
    {
        writePosition = (writePosition + 1) & (delayBufferSize - 1);
        return inputSample;
    }

    const auto sweepSamples = juce::jmax (32.0f, smoothMs * 0.001f * static_cast<float> (sampleRate));
    const auto phaseStep = juce::jlimit (0.00001f, 0.5f, std::abs (1.0f - ratio) / sweepSamples);

    phaseA[static_cast<size_t> (channel)] = wrapPhase (phaseA[static_cast<size_t> (channel)] + phaseStep);
    phaseB[static_cast<size_t> (channel)] = wrapPhase (phaseB[static_cast<size_t> (channel)] + phaseStep);

    const auto a = renderHead (channel, phaseA[static_cast<size_t> (channel)], ratio, smoothMs);
    const auto b = renderHead (channel, phaseB[static_cast<size_t> (channel)], ratio, smoothMs);

    writePosition = (writePosition + 1) & (delayBufferSize - 1);
    return (a + b) * 0.9f;
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new RuffHausPedalAudioProcessor();
}
