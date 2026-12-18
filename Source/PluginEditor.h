#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "UI/Theme.h"
#include "UI/UpdateChecker.h"

class RootView;

class MelodizerEditor : public juce::AudioProcessorEditor,
                        public juce::FileDragAndDropTarget,
                        private juce::ChangeListener,
                        private juce::Timer
{
public:
    explicit MelodizerEditor (MelodizerProcessor&);
    ~MelodizerEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

    bool isInterestedInFileDrag (const juce::StringArray& files) override;
    void fileDragEnter (const juce::StringArray&, int, int) override;
    void fileDragExit (const juce::StringArray&) override;
    void filesDropped (const juce::StringArray& files, int, int) override;

    static constexpr int designW = 1200, designH = 760;

    // Used by the screenshot tool: "prompt", "export", "help", "card0".."card7".
    void debugShow (const juce::String& what);

private:
    void changeListenerCallback (juce::ChangeBroadcaster*) override;
    void timerCallback() override;

    MelodizerProcessor& proc;
    theme::LookAndFeel lnf;
    std::unique_ptr<RootView> root;
    juce::TooltipWindow tooltipWindow { this, 700 };
    juce::SharedResourcePointer<UpdateChecker> updater;
    int deviceCheckCounter = 0;
    bool standaloneWindowSetUp = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MelodizerEditor)
};
