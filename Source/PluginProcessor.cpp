/*
  ==============================================================================

    This file contains the basic framework code for a JUCE plugin processor.

  ==============================================================================
*/

#include "PluginProcessor.h"
#include "PluginEditor.h"

//==============================================================================
SonoraAudioProcessor::SonoraAudioProcessor()
#ifndef JucePlugin_PreferredChannelConfigurations
     : AudioProcessor (BusesProperties()
                     #if ! JucePlugin_IsMidiEffect
                      #if ! JucePlugin_IsSynth
                       .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                      #endif
                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)
                     #endif
                       ),
	                   apvts(*this, &undoManager, "Parameters", createParameterLayout())
#endif
{
    apvts.addParameterListener("FFTSIZE", this);
    apvts.addParameterListener("THRESHOLD_LOW", this);
    apvts.addParameterListener("INVERT_LOW", this);
    apvts.addParameterListener("THRESHOLD_MID", this);
    apvts.addParameterListener("INVERT_MID", this);
    apvts.addParameterListener("THRESHOLD_HIGH", this);
    apvts.addParameterListener("INVERT_HIGH", this);
	apvts.addParameterListener("SPLIT_LM", this);
	apvts.addParameterListener("SPLIT_MH", this);

}

SonoraAudioProcessor::~SonoraAudioProcessor()
{
}

//==============================================================================
const juce::String SonoraAudioProcessor::getName() const
{
    return JucePlugin_Name;
}

bool SonoraAudioProcessor::acceptsMidi() const
{
   #if JucePlugin_WantsMidiInput
    return true;
   #else
    return false;
   #endif
}

bool SonoraAudioProcessor::producesMidi() const
{
   #if JucePlugin_ProducesMidiOutput
    return true;
   #else
    return false;
   #endif
}

bool SonoraAudioProcessor::isMidiEffect() const
{
   #if JucePlugin_IsMidiEffect
    return true;
   #else
    return false;
   #endif
}

double SonoraAudioProcessor::getTailLengthSeconds() const
{
    return 0.0;
}

int SonoraAudioProcessor::getNumPrograms()
{
    return 1;   // NB: some hosts don't cope very well if you tell them there are 0 programs,
                // so this should be at least 1, even if you're not really implementing programs.
}

int SonoraAudioProcessor::getCurrentProgram()
{
    return 0;
}

void SonoraAudioProcessor::setCurrentProgram (int index)
{
}

const juce::String SonoraAudioProcessor::getProgramName (int index)
{
    return {};
}

void SonoraAudioProcessor::changeProgramName (int index, const juce::String& newName)
{
}

//==============================================================================
void SonoraAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    // Use this method as the place to do any pre-playback
    // initialisation that you need..
	rebuildProcessor(fftSize);
}

void SonoraAudioProcessor::releaseResources()
{
    // When playback stops, you can use this as an opportunity to free up any
    // spare memory, etc.
}

#ifndef JucePlugin_PreferredChannelConfigurations
bool SonoraAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
  #if JucePlugin_IsMidiEffect
    juce::ignoreUnused (layouts);
    return true;
  #else
    // This is the place where you check if the layout is supported.
    // In this template code we only support mono or stereo.
    // Some plugin hosts, such as certain GarageBand versions, will only
    // load plugins that support stereo bus layouts.
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::mono()
     && layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;

    // This checks if the input layout matches the output layout
   #if ! JucePlugin_IsSynth
    if (layouts.getMainOutputChannelSet() != layouts.getMainInputChannelSet())
        return false;
   #endif

    return true;
  #endif
}
#endif

void SonoraAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;
    auto totalNumInputChannels  = getTotalNumInputChannels();
    auto totalNumOutputChannels = getTotalNumOutputChannels();

    if (fftRebuildNeeded.load(std::memory_order_acquire))
    {
        int newSize = pendingFftSize.load(std::memory_order_relaxed);
        rebuildProcessor(newSize);
        fftRebuildNeeded.store(false, std::memory_order_release);
    }

    for (auto channel = 0; channel < totalNumInputChannels; ++channel)
    {
		auto* channelData = buffer.getWritePointer(channel);

        for (int sample = 0; sample < buffer.getNumSamples(); ++sample) {
            float currentSample = channelData[sample];

            currentSample = processSample(currentSample, channel);

            channelData[sample] = currentSample;
        }
    }
}

//==============================================================================
bool SonoraAudioProcessor::hasEditor() const
{
    return true; // (change this to false if you choose to not supply an editor)
}

juce::AudioProcessorEditor* SonoraAudioProcessor::createEditor()
{
    return new SonoraAudioProcessorEditor (*this);
}

//==============================================================================
void SonoraAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    // You should use this method to store your parameters in the memory block.
    // You could do that either as raw data, or use the XML or ValueTree classes
    // as intermediaries to make it easy to save and load complex data.
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, destData);
}

void SonoraAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    // You should use this method to restore your parameters from this memory block,
    // whose contents will have been created by the getStateInformation() call.
    std::unique_ptr<juce::XmlElement> xmlState(getXmlFromBinary(data, sizeInBytes));
    if (xmlState.get() != nullptr)
        if (xmlState->hasTagName(apvts.state.getType()))
            apvts.replaceState(juce::ValueTree::fromXml(*xmlState));
}

float SonoraAudioProcessor::processSample(float sample, int channel)
{
    int& fifoIndex = fifoIndexPerChannel[channel];
    int& hopIndex = hopIndexPerChannel[channel];

    fifoIn[channel][fifoIndex] = sample;
    float outputSample = fifoOut[channel][fifoIndex];
    fifoOut[channel][fifoIndex] = 0.0f;

    fifoIndex = (fifoIndex + 1) % fftSize;

    hopIndex += 1;
    if (hopIndex == hopSize) {
        hopIndex = 0;
        processFrame(channel);
    }

    return outputSample;
}

void SonoraAudioProcessor::processFrame(int channel)
{
    int& fifoIndex = fifoIndexPerChannel[channel];

    const float* inputPtr = fifoIn[channel].data();
    float* fftPtr = fftData[channel].data();

    std::memcpy(fftPtr, inputPtr + fifoIndex, (fftSize - fifoIndex) * sizeof(float));
    if (fifoIndex > 0) {
        std::memcpy(fftPtr + fftSize - fifoIndex, inputPtr, fifoIndex * sizeof(float));
    }

    windowPtr->multiplyWithWindowingTable(fftData[channel].data(), fftSize);
    fftProcessorPtr->performRealOnlyForwardTransform(fftData[channel].data(), true);

    processSpectrum(fftData[channel].data());

    fftProcessorPtr->performRealOnlyInverseTransform(fftData[channel].data());
    windowPtr->multiplyWithWindowingTable(fftData[channel].data(), fftSize);

    juce::FloatVectorOperations::addWithMultiply(fifoOut[channel].data(), fftData[channel].data() + (fftSize - fifoIndex), 
        windowCorrection, fifoIndex);
    juce::FloatVectorOperations::addWithMultiply(fifoOut[channel].data() + fifoIndex, fftData[channel].data(), 
        windowCorrection, fftSize - fifoIndex);
}

void SonoraAudioProcessor::processSpectrum(float* data)
{
    auto thresholdSquareLow = thresholdLow * thresholdLow;
    auto thresholdSquareMid = thresholdMid * thresholdMid;
    auto thresholdSquareHigh = thresholdHigh * thresholdHigh;
	auto splitLMBin = static_cast<int>(splitLM / frequenciesPerBin);
	auto splitMHBin = static_cast<int>(splitMH / frequenciesPerBin);
    for (int i = 0; i <= binAmount; ++i) // IMPORTANT!!!
    {
		const auto index = 2 * i;
        float real = data[index];
        float imaginary = data[index + 1];
        float magnitudeSquare = real * real + imaginary * imaginary;
        float mod = 1;
        if (i < splitLMBin)
            mod = applyGate(magnitudeSquare, thresholdSquareLow, invertLow);
        else if (i < splitMHBin)
            mod = applyGate(magnitudeSquare, thresholdSquareMid, invertMid);
        else
            mod = applyGate(magnitudeSquare, thresholdSquareHigh, invertHigh);
        data[index] *= mod;
        data[index + 1] *= mod;
    }
}

float SonoraAudioProcessor::applyGate(float magnitudeSquare, float thresholdSquare, bool invert)
{
    return (invert ? (magnitudeSquare < thresholdSquare) : (magnitudeSquare >= thresholdSquare)) ? 1.0f : 0.0f;
}

juce::AudioProcessorValueTreeState::ParameterLayout SonoraAudioProcessor::createParameterLayout()
{
	std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;
    const juce::StringArray fftSizes = { "256", "512", "1024", "2048", "4096", "8192" };

    params.push_back(std::make_unique<juce::AudioParameterChoice>("FFTSIZE", "FFT Size", fftSizes, 3));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("THRESHOLD_LOW", "Threshold - L",
        juce::NormalisableRange<float>(0.0f, 550.0f, 0.001f, 0.2f), 0.0f));
    params.push_back(std::make_unique<juce::AudioParameterBool>("INVERT_LOW", "Invert - L", false));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("THRESHOLD_MID", "Threshold - M",
        juce::NormalisableRange<float>(0.0f, 550.0f, 0.001f, 0.2f), 0.0f));
    params.push_back(std::make_unique<juce::AudioParameterBool>("INVERT_MID", "Invert - M", false));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("THRESHOLD_HIGH", "Threshold - H",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.001f, 0.5f), 0.0f));
	params.push_back(std::make_unique<juce::AudioParameterBool>("INVERT_HIGH", "Invert - H", false));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("SPLIT_LM", "Split L-M",
        juce::NormalisableRange<float>(0.0f, 600.0f , 1.0f, 0.5f), 250.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("SPLIT_MH", "Split M-H",
        juce::NormalisableRange<float>(700.0f, 22000.0f, 1.0f, 0.5f), 4000.0f));

	return { params.begin(), params.end() };
}

void SonoraAudioProcessor::rebuildProcessor(int newFftSize)
{
    fftSize = newFftSize;
    setLatencySamples(fftSize);
    auto inputChannels = getTotalNumInputChannels();
    fifoIn.resize(inputChannels);
    fifoOut.resize(inputChannels);
    fftData.resize(inputChannels);
    fifoIndexPerChannel.assign(inputChannels, 0);
    hopIndexPerChannel.assign(inputChannels, 0);
    hopSize = fftSize / overlap;
    binAmount = fftSize / 2;
    frequenciesPerBin = getSampleRate() / fftSize;
    for (auto channel = 0; channel < inputChannels; ++channel)
    {
		fifoIndexPerChannel[channel] %= fftSize;
		hopIndexPerChannel[channel] %= hopSize;
        fifoIn[channel].resize(fftSize, 0.0f);
        fifoOut[channel].resize(fftSize, 0.0f);
        fftData[channel].resize(fftSize * 2, 0.0f);
    }
	fftProcessorPtr = std::make_unique<juce::dsp::FFT>(static_cast<int>(std::log2(fftSize)));
    windowPtr = std::make_unique<juce::dsp::WindowingFunction<float>>(fftSize + 1, juce::dsp::WindowingFunction<float>::hann, false);
}

void SonoraAudioProcessor::parameterChanged(const juce::String& parameterID, float newValue)
{
    if (parameterID == "FFTSIZE")
    {
        const juce::StringArray fftSizes = { "256", "512", "1024", "2048", "4096", "8192" };
        auto newFftSize = fftSizes[static_cast<int>(newValue)].getIntValue();
        pendingFftSize.store(newFftSize, std::memory_order_relaxed);
        fftRebuildNeeded.store(true, std::memory_order_release);
	}
    if (parameterID == "THRESHOLD_LOW")
    {
		thresholdLow = newValue;
    }
    if (parameterID == "INVERT_LOW")
    {
        invertLow = newValue;
    }
    if (parameterID == "THRESHOLD_MID")
    {
        thresholdMid = newValue;
    }
    if (parameterID == "INVERT_MID")
    {
        invertMid = newValue;
    }
    if (parameterID == "THRESHOLD_HIGH")
    {
        thresholdHigh = newValue;
    }
    if (parameterID == "INVERT_HIGH")
    {
        invertHigh = newValue;
    }
    if (parameterID == "SPLIT_LM")
    {
        splitLM = newValue;
    }
    if (parameterID == "SPLIT_MH")
    {
        splitMH = newValue;
    }
}

//==============================================================================
// This creates new instances of the plugin..
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new SonoraAudioProcessor();
}
