#pragma once

#include <JuceHeader.h>

class PresetLoaderUI : public juce::Component,
    public juce::FileDragAndDropTarget,
    public juce::DragAndDropContainer
{
public:
    PresetLoaderUI() = default;
    virtual ~PresetLoaderUI() = default;

    void setAPVTS(juce::AudioProcessorValueTreeState* state)
    {
        apvts = state;
        jassert(apvts != nullptr);
    }

    virtual juce::String getPresetSectionName() const = 0;

protected:
    static juce::String generatePresetFilename()
    {
        auto now = juce::Time::getCurrentTime();
        return "LatticeReverb_" +
            juce::String::formatted("%02d", now.getMonth() + 1) +
            juce::String::formatted("%02d", now.getDayOfMonth()) + "_" +
            juce::String::formatted("%02d", now.getHours()) + "-" +
            juce::String::formatted("%02d", now.getMinutes()) + "-" +
            juce::String::formatted("%02d", now.getSeconds()) + ".ini";
    }

    void savePresetToFile(const juce::File& file)
    {
        if (apvts == nullptr) {
            jassertfalse;
            return;
        }

        juce::StringArray lines;
        lines.add("[" + getPresetSectionName() + "]");

        // ÐÞÕý£ºÍ¨¹ý²ÎÊýID±éÀúËùÓÐ²ÎÊý  
        for (const auto& param : apvts->state) {
            auto paramID = param.getProperty(juce::Identifier("id")).toString();
            if (auto* rangedParam = dynamic_cast<juce::RangedAudioParameter*>(apvts->getParameter(paramID))) {
                // Ê¹ÓÃ²ÎÊýID×÷Îª¼ü  
                const float value = rangedParam->convertFrom0to1(apvts->getParameterAsValue(paramID).getValue());
                lines.add(paramID + " = " + juce::String(value));
            }
        }

        lines.add("[End]");
        file.replaceWithText(lines.joinIntoString("\n"));
    }

    void loadPresetFromFile(const juce::File& file)
    {
        if (apvts == nullptr) {
            jassertfalse;
            return;
        }

        juce::StringArray lines;
        file.readLines(lines);
        bool inSection = false;
        const juce::String targetSection = "[" + getPresetSectionName() + "]";

        for (auto& line : lines) {
            line = line.trim();

            if (line == targetSection) {
                inSection = true;
                continue;
            }
            if (line == "[End]") break;

            if (inSection && line.contains("=")) {
                auto tokens = juce::StringArray::fromTokens(line, "=", "");
                if (tokens.size() < 2) continue;

                auto paramID = tokens[0].trim();
                auto value = tokens[1].getFloatValue();

                if (auto* param = apvts->getParameter(paramID)) {
                    // Ö±½ÓÊ¹ÓÃ²ÎÊý¶ÔÏó½øÐÐ×ª»»
                    float normalizedValue = param->convertTo0to1(value);
                    param->setValueNotifyingHost(normalizedValue);
                }
            }
        }
    }

    void mouseDown(const juce::MouseEvent&) override
    {
        if (apvts == nullptr) return;

        // ´´½¨ÁÙÊ±ÎÄ¼þ£¨Ê¹ÓÃÔ¤ÉèÎÄ¼þÃû£©
        auto tempDir = juce::File::getSpecialLocation(juce::File::tempDirectory);
        auto presetFile = tempDir.getChildFile(generatePresetFilename());
        savePresetToFile(presetFile);

        // Ê¹ÓÃÍâ²¿ÎÄ¼þÍÏ×§
        juce::StringArray files;
        files.add(presetFile.getFullPathName());

        // Æô¶¯ÍÏ×§²¢ÔÚÍê³ÉºóÉ¾³ýÁÙÊ±ÎÄ¼þ
        juce::DragAndDropContainer::performExternalDragDropOfFiles(files,true);
        //presetFile.deleteFile();
    }

    bool isInterestedInFileDrag(const juce::StringArray&) override { return true; }

    void filesDropped(const juce::StringArray& files, int, int) override
    {
        for (const auto& f : files) {
            juce::File file(f);
            if (file.hasFileExtension(".ini")) {
                loadPresetFromFile(file);
                break;
            }
        }
    }

private:
    juce::AudioProcessorValueTreeState* apvts = nullptr;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PresetLoaderUI)
};

class PresetLoader : public PresetLoaderUI
{
public:
    juce::String getPresetSectionName() const override {
        return "LatticeReverb";
    }

    void paint(juce::Graphics& g) override
    {
        auto w = getWidth();
        auto h = getHeight();
        g.setColour(juce::Colour(0xff00ff00));
        g.drawLine(0, 0, w, 0, 4);
        g.drawLine(0, 0, 0, h, 4);
        g.drawLine(w, h, w, 0, 4);
        g.drawLine(w, h, 0, h, 4);

        // ÉèÖÃÎÄ×ÖÊôÐÔ
        g.setColour(juce::Colour(0xff00ff00)); // ÂÌÉ«ÎÄ×Ö
        juce::Font font("Fixedsys", 24.0f, 1); // ´´½¨Fixedsys×ÖÌå

        // ´´½¨°üº¬ÎÄ×ÖµÄ¾ØÐÎÇøÓò£¨Õû¸ö¿Ø¼þ·¶Î§£©
        juce::Rectangle<float> textArea(0, 0, w, h);

        // ÔÚÇøÓòÖÐÐÄ»æÖÆÎÄ×Ö£¨×Ô¶¯»»ÐÐ£©
        g.setFont(font);
        g.drawText("Preset Loader",
            textArea,
            juce::Justification::centred,
            true); // true±íÊ¾ÔÊÐí×Ô¶¯»»ÐÐ
    }
};