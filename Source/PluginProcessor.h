/*
  ==============================================================================

    This file contains the basic framework code for a JUCE plugin processor.

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

//==============================================================================
/**
*/
class SonoraAudioProcessor : public juce::AudioProcessor, public juce::AudioProcessorValueTreeState::Listener
{
public:
    //==============================================================================
    SonoraAudioProcessor();
    ~SonoraAudioProcessor() override;

    //==============================================================================
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

   #ifndef JucePlugin_PreferredChannelConfigurations
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
   #endif

    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    //==============================================================================
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;

    //==============================================================================
    const juce::String getName() const override;

    bool acceptsMidi() const override;
    bool producesMidi() const override;
    bool isMidiEffect() const override;
    double getTailLengthSeconds() const override;

    //==============================================================================
    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int index, const juce::String& newName) override;

    //==============================================================================
    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    //==============================================================================
    float processSample(float sample, int channel);
	void processFrame(int channel);
    void processSpectrum(float* data);
    float applyGate(float magnitudeSquare, float thresholdSquare, bool invert);

	//==============================================================================
	juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
    void rebuildProcessor(int newFftSize);

    juce::AudioProcessorValueTreeState apvts;
	juce::UndoManager undoManager;
private:
    int fftSize = 2048;
    static const int overlap = 4;
    int hopSize = fftSize / overlap;

    static constexpr float windowCorrection = 2.0f / 3.0f;

    int binAmount = fftSize / 2;
    int frequenciesPerBin = getSampleRate() / fftSize;

    std::unique_ptr<juce::dsp::FFT> fftProcessorPtr;
    std::unique_ptr < juce::dsp::WindowingFunction<float>> windowPtr;
	std::vector<std::vector<float>> fifoIn;
    std::vector<std::vector<float>> fifoOut;
    std::vector<std::vector<float>> fftData;
    std::vector<int> fifoIndexPerChannel;
    std::vector<int> hopIndexPerChannel;

    float thresholdLow = 0.0f;
    bool invertLow = false;
    float thresholdMid = 0.0f;
    bool invertMid = false;
    float thresholdHigh = 0.0f;
    bool invertHigh = false;
    int splitLM = 250;
	int splitMH = 4000;

    std::atomic<bool> fftRebuildNeeded{ false };
    std::atomic<int> pendingFftSize{ 2048 };
    //==============================================================================
    void parameterChanged(const juce::String& parameterID, float newValue) override;

    //==============================================================================
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SonoraAudioProcessor)
};
