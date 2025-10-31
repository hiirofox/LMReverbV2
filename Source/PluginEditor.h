/*
  ==============================================================================

	This file contains the basic framework code for a JUCE plugin editor.

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "ui/LM_slider.h"
#include "ui/PresetLoaderUI.h"
//==============================================================================
/**
*/
class LModelAudioProcessorEditor : public juce::AudioProcessorEditor, juce::Timer
{
public:
	LModelAudioProcessorEditor(LModelAudioProcessor&);
	~LModelAudioProcessorEditor() override;

	//==============================================================================
	void paint(juce::Graphics&) override;
	void resized() override;
	void timerCallback() override;//×¢Òâ£¬ÕâÀïÃæ²»¶¨ÆÚ»á¸øfftÌî¶«Î÷¡£

private:
	// This reference is provided as a quick way for your editor to
	// access the processor object that created it.
	LModelAudioProcessor& audioProcessor;

	LMKnob K_Fb;
	LMKnob K_Room;
	LMKnob K_Diff, K_DiffEarly;
	LMKnob K_LP;
	LMKnob K_LPOut;
	LMKnob K_Cross;
	LMKnob K_Attack;
	LMKnob K_Mix;

	LMKnob K_PreDelay;
	LMKnob K_MRate;
	LMKnob K_MDeep;

	PresetLoader preset;

	juce::ComponentBoundsConstrainer constrainer;  // ÓÃÓÚÉèÖÃ¿í¸ß±ÈÀý
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(LModelAudioProcessorEditor)
};

