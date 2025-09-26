/*
  ==============================================================================

    This file contains the basic framework code for a JUCE plugin editor.

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"

//==============================================================================
/**
*/
class SonoraAudioProcessorEditor  : public juce::AudioProcessorEditor
{
public:
    SonoraAudioProcessorEditor (SonoraAudioProcessor&);
    ~SonoraAudioProcessorEditor() override;

    //==============================================================================
    void paint (juce::Graphics&) override;
    void resized() override;


private:
    // This reference is provided as a quick way for your editor to
    // access the processor object that created it.
    SonoraAudioProcessor& audioProcessor;

    juce::ComboBox fftSizeBox;
	juce::Label fftSizeLabel;
	juce::Slider thresholdLowSlider;
	juce::Label thresholdLowLabel;
	juce::Slider thresholdMidSlider;
	juce::Label thresholdMidLabel;
	juce::Slider thresholdHighSlider;
	juce::Label thresholdHighLabel;
	juce::ToggleButton invertLowButton;
	juce::ToggleButton invertMidButton;
	juce::ToggleButton invertHighButton;
	juce::Slider splitLMSlider;
	juce::Label splitLMLabel;
	juce::Slider splitMHSlider;
	juce::Label splitMHLabel;

	juce::Font titleFont;
	juce::Font inscriptionFont;
	juce::Font labelFont;

	std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> fftSizeBoxAttachment;
	std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> thresholdLowSliderAttachment;
	std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> thresholdMidSliderAttachment;
	std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> thresholdHighSliderAttachment;
	std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> invertLowButtonAttachment;
	std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> invertMidButtonAttachment;
	std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> invertHighButtonAttachment;
	std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> splitLMSliderAttachment;
	std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> splitMHSliderAttachment;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SonoraAudioProcessorEditor)
};
