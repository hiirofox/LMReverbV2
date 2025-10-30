/*
  ==============================================================================

	This file contains the basic framework code for a JUCE plugin editor.

  ==============================================================================
*/

#include "PluginProcessor.h"
#include "PluginEditor.h"

//==============================================================================
LModelAudioProcessorEditor::LModelAudioProcessorEditor(LModelAudioProcessor& p)
	: AudioProcessorEditor(&p), audioProcessor(p)
{
	// Make sure that before the constructor has finished, you've set the
	// editor's size to whatever you need it to be.
	setResizable(true, true); // 允许窗口调整大小

	setOpaque(false);  // 允许在边框外面绘制

	//setResizeLimits(64 * 11, 64 * 5, 10000, 10000); // 设置最小宽高为300x200，最大宽高为800x600
	setSize(64 * 9, 64 * 3);
	setResizeLimits(64 * 9, 64 * 3, 64 * 13, 64 * 3);

	//constrainer.setFixedAspectRatio(11.0 / 4.0);  // 设置为16:9比例
	//setConstrainer(&constrainer);  // 绑定窗口的宽高限制

	K_Fb.setText("Time", "s");
	K_Fb.ParamLink(audioProcessor.GetParams(), "fb");
	addAndMakeVisible(K_Fb);
	K_Room.setText("Room", "%");
	K_Room.ParamLink(audioProcessor.GetParams(), "room");
	addAndMakeVisible(K_Room);
	K_Diff.setText("Diffusion");
	K_Diff.ParamLink(audioProcessor.GetParams(), "diff");
	addAndMakeVisible(K_Diff);
	K_LP.setText("LP-FB");
	K_LP.ParamLink(audioProcessor.GetParams(), "lpfb");
	addAndMakeVisible(K_LP);
	K_LPOut.setText("LP-OUT");
	K_LPOut.ParamLink(audioProcessor.GetParams(), "lpout");
	addAndMakeVisible(K_LPOut);
	K_Cross.setText("Wide");
	K_Cross.ParamLink(audioProcessor.GetParams(), "cross");
	addAndMakeVisible(K_Cross);
	K_Dry.setText("Dry");
	K_Dry.ParamLink(audioProcessor.GetParams(), "dry");
	addAndMakeVisible(K_Dry);
	K_Wet.setText("Wet");
	K_Wet.ParamLink(audioProcessor.GetParams(), "wet");
	addAndMakeVisible(K_Wet);

	K_PreDelay.setText("PreDelay", "ms");
	K_PreDelay.ParamLink(audioProcessor.GetParams(), "predelay");
	addAndMakeVisible(K_PreDelay);
	K_MRate.setText("ModRate", "Hz");
	K_MRate.ParamLink(audioProcessor.GetParams(), "modrate");
	addAndMakeVisible(K_MRate);
	K_MDeep.setText("ModDeep", "%");
	K_MDeep.ParamLink(audioProcessor.GetParams(), "moddeep");
	addAndMakeVisible(K_MDeep);

	//preset.setAPVTS(&audioProcessor.GetParams());
	//addAndMakeVisible(preset);

	/*
	K_Fb.SetDescription("混响的反馈，越大则尾音时长越长");
	K_Room.SetDescription("混响的房间大小，越大则尾音越宽广");
	K_Diff.SetDescription("混响的扩散");
	K_LP.SetDescription("混响反馈回路的低通");
	K_LPOut.SetDescription("混响输出的低通");
	K_Cross.SetDescription("混响的立体声宽度");
	K_Dry.SetDescription("干声的音量");
	K_Wet.SetDescription("湿声的音量");
	K_PreDelay.SetDescription("预延时，混响开始前的延时");
	K_MRate.SetDescription("调制房间特性的速率");
	K_MDeep.SetDescription("调制房间特性的深度");
	*/
	K_Fb.SetDescription("Feedback: Controls the amount of feedback in the reverb, longer tail with higher values.");
	K_Room.SetDescription("Room Size: Adjusts the size of the reverb room, larger values create a wider tail.");
	K_Diff.SetDescription("Diffusion: Controls the diffusion of the reverb.");
	K_LP.SetDescription("LP Feedback: Low-pass filter for the feedback loop.");
	K_LPOut.SetDescription("LP Output: Low-pass filter for the reverb output.");
	K_Cross.SetDescription("Pan Width: Adjusts the stereo width of the reverb.");
	K_Dry.SetDescription("Dry Level: Controls the volume of the dry signal.");
	K_Wet.SetDescription("Wet Level: Controls the volume of the wet signal.");
	K_PreDelay.SetDescription("Pre-Delay: Delay before the reverb starts.");
	K_MRate.SetDescription("Modulation Rate: Controls the rate of modulation for the room characteristics.");
	K_MDeep.SetDescription("Modulation Depth: Controls the depth of modulation for the room characteristics.");

	startTimerHz(30);
}

LModelAudioProcessorEditor::~LModelAudioProcessorEditor()
{
}

//==============================================================================
void LModelAudioProcessorEditor::paint(juce::Graphics& g)
{
	g.fillAll(juce::Colour(0x00, 0x00, 0x00));

	g.fillAll();
	g.setFont(juce::Font("FIXEDSYS", 17.0, 1));
	g.setColour(juce::Colour(0xff00ff00));;

	int w = getBounds().getWidth(), h = getBounds().getHeight();

	g.drawText("L-MODEL LatticeReverb", juce::Rectangle<float>(32, 16, w, 16), 1);
}

void LModelAudioProcessorEditor::resized()
{
	juce::Rectangle<int> bound = getBounds();
	int x = bound.getX(), y = bound.getY(), w = bound.getWidth(), h = bound.getHeight();
	auto convXY = juce::Rectangle<int>::leftTopRightBottom;

	//preset.setBounds(32, 32, 240, h - 64);
	/*
	K_Fb.setBounds(48 + 256 + 64 * 0, 32 + 64 * 0, 64, 64);
	K_Room.setBounds(48 + 256 + 64 * 1, 32 + 64 * 0, 64, 64);
	K_Diff.setBounds(48 + 256 + 64 * 2, 32 + 64 * 0, 64, 64);
	K_LP.setBounds(48 + 256 + 64 * 3, 32 + 64 * 0, 64, 64);
	K_LPOut.setBounds(48 + 256 + 64 * 4, 32 + 64 * 0, 64, 64);
	K_Cross.setBounds(48 + 256 + 64 * 5, 32 + 64 * 0, 64, 64);
	K_Dry.setBounds(48 + 256 + 64 * 6, 32 + 64 * 0, 64, 64);
	K_Wet.setBounds(48 + 256 + 64 * 7, 32 + 64 * 0, 64, 64);

	K_PreDelay.setBounds(48 + 256 + 64 * 0, 32 + 64 * 1, 64, 64);
	K_MRate.setBounds(48 + 256 + 64 * 1, 32 + 64 * 1, 64, 64);
	K_MDeep.setBounds(48 + 256 + 64 * 2, 32 + 64 * 1, 64, 64);*/
	K_Fb.setBounds(32 + 64 * 0, 32 + 64 * 0, 64, 64);
	K_Room.setBounds(32 + 64 * 1, 32 + 64 * 0, 64, 64);
	K_Diff.setBounds(32 + 64 * 2, 32 + 64 * 0, 64, 64);
	K_LP.setBounds(32 + 64 * 3, 32 + 64 * 0, 64, 64);
	K_LPOut.setBounds(32 + 64 * 4, 32 + 64 * 0, 64, 64);
	K_Cross.setBounds(32 + 64 * 5, 32 + 64 * 0, 64, 64);
	K_Dry.setBounds(32 + 64 * 6, 32 + 64 * 0, 64, 64);
	K_Wet.setBounds(32 + 64 * 7, 32 + 64 * 0, 64, 64);

	K_PreDelay.setBounds(32 + 64 * 0, 32 + 64 * 1, 64, 64);
	K_MRate.setBounds(32 + 64 * 1, 32 + 64 * 1, 64, 64);
	K_MDeep.setBounds(32 + 64 * 2, 32 + 64 * 1, 64, 64);
}

void LModelAudioProcessorEditor::timerCallback()
{
	repaint();
}
