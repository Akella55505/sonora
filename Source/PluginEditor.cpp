/*
  ==============================================================================

    This file contains the basic framework code for a JUCE plugin editor.

  ==============================================================================
*/

#include "PluginProcessor.h"
#include "PluginEditor.h"

//==============================================================================
SonoraAudioProcessorEditor::SonoraAudioProcessorEditor (SonoraAudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p)
{
    // Make sure that before the constructor has finished, you've set the
    // editor's size to whatever you need it to be.
	titleFont = juce::Font("Inter", 32.0f, juce::Font::plain);
	inscriptionFont = juce::Font("Inter", 20.0f, juce::Font::plain);
	labelFont = juce::Font("Inter", 16.0f, juce::Font::plain);

	fftSizeLabel.setFont(labelFont);
	fftSizeLabel.setText("FFT Size", juce::dontSendNotification);
	fftSizeBox.addItem("256", 1);
	fftSizeBox.addItem("512", 2);
	fftSizeBox.addItem("1024", 3);
	fftSizeBox.addItem("2048", 4);
	fftSizeBox.addItem("4096", 5);
	fftSizeBox.addItem("8192", 6);
	fftSizeBox.setSelectedId(4);
	thresholdLowLabel.setText("Threshold Low", juce::dontSendNotification);
	thresholdLowLabel.setFont(labelFont);
	thresholdMidLabel.setText("Threshold Mid", juce::dontSendNotification);
	thresholdMidLabel.setFont(labelFont);
	thresholdHighLabel.setText("Threshold High", juce::dontSendNotification);
	thresholdHighLabel.setFont(labelFont);
	invertLowButton.setButtonText("Invert Low");
	invertMidButton.setButtonText("Invert Mid");
	invertHighButton.setButtonText("Invert High");
	splitLMSlider.setTextValueSuffix(" Hz");
	splitLMLabel.setText("Split Low-Mid", juce::dontSendNotification);
	splitLMLabel.setFont(labelFont);
	splitMHSlider.setTextValueSuffix(" Hz");
	splitMHLabel.setText("Split Mid-High", juce::dontSendNotification);
	splitMHLabel.setFont(labelFont);

	setResizeLimits(400, 540, 600, 540);

    addAndMakeVisible(fftSizeBox);
	addAndMakeVisible(fftSizeLabel);
	addAndMakeVisible(thresholdLowSlider);
	addAndMakeVisible(thresholdLowLabel);
	addAndMakeVisible(thresholdMidSlider);
	addAndMakeVisible(thresholdMidLabel);
	addAndMakeVisible(thresholdHighSlider);
	addAndMakeVisible(thresholdHighLabel);
	addAndMakeVisible(invertLowButton);
	addAndMakeVisible(invertMidButton);
	addAndMakeVisible(invertHighButton);
	addAndMakeVisible(splitLMSlider);
	addAndMakeVisible(splitLMLabel);
    addAndMakeVisible(splitMHSlider);
	addAndMakeVisible(splitMHLabel);

	fftSizeBoxAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(audioProcessor.apvts, 
        "FFTSIZE", fftSizeBox);
	thresholdLowSliderAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(audioProcessor.apvts,
		"THRESHOLD_LOW", thresholdLowSlider);
	thresholdMidSliderAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(audioProcessor.apvts,
		"THRESHOLD_MID", thresholdMidSlider);
	thresholdHighSliderAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(audioProcessor.apvts,
		"THRESHOLD_HIGH", thresholdHighSlider);
	invertLowButtonAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(audioProcessor.apvts,
		"INVERT_LOW", invertLowButton);
	invertMidButtonAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(audioProcessor.apvts,
		"INVERT_MID", invertMidButton);
	invertHighButtonAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(audioProcessor.apvts,
		"INVERT_HIGH", invertHighButton);
	splitLMSliderAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(audioProcessor.apvts,
		"SPLIT_LM", splitLMSlider);
	splitMHSliderAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(audioProcessor.apvts,
		"SPLIT_MH", splitMHSlider);
}

SonoraAudioProcessorEditor::~SonoraAudioProcessorEditor()
{
}

//==============================================================================
void SonoraAudioProcessorEditor::paint (juce::Graphics& g)
{
    // (Our component is opaque, so we must completely fill the background with a solid colour)
    g.fillAll (juce::Colour(37, 39, 45));

    g.setColour (juce::Colour(242, 248, 247));
    
    g.setFont (titleFont);
    g.drawFittedText("Sonora", 20, 10, 200, 32, juce::Justification::topLeft, 1);
    
    g.setFont(inscriptionFont);
    g.drawFittedText("by Akella (linktr.ee/Akelych)", 20, 43, 350, 20, juce::Justification::topLeft, 1);
}

void SonoraAudioProcessorEditor::resized()
{
    // This is generally where you'll want to lay out the positions of any
    // subcomponents in your editor..
	fftSizeLabel.setBounds(20, 85, 100, 20);
	fftSizeBox.setBounds(105, 80, getWidth() - 125, 30);
	thresholdLowLabel.setBounds(20, 130, 150, 20);
	thresholdLowSlider.setBounds(20, 150, getWidth() - 40, 40);
	thresholdMidLabel.setBounds(20, 200, 150, 20);
	thresholdMidSlider.setBounds(20, 220, getWidth() - 40, 40);
	thresholdHighLabel.setBounds(20, 270, 150, 20);
	thresholdHighSlider.setBounds(20, 290, getWidth() - 40, 40);
	invertLowButton.setBounds(20, 340, getWidth() - 40, 30);
	invertMidButton.setBounds(140, 340, getWidth() - 40, 30);
	invertHighButton.setBounds(260, 340, getWidth() - 40, 30);
	splitLMLabel.setBounds(20, 380, 150, 20);
	splitLMSlider.setBounds(20, 400, getWidth() - 40, 40);
	splitMHLabel.setBounds(20, 450, 150, 20);
	splitMHSlider.setBounds(20, 470, getWidth() - 40, 40);
}
