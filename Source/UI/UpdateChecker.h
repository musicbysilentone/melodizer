#pragma once
#include <JuceHeader.h>

// Asks GitHub once per session whether a newer MELODIZER release exists.
// Shared by all open MELODIZER windows (juce::SharedResourcePointer).
class UpdateChecker : private juce::Thread
{
public:
    UpdateChecker() : juce::Thread ("MELODIZER update check") { startThread (juce::Thread::Priority::low); }
    ~UpdateChecker() override { stopThread (4000); }

    // Empty until a newer version has been found.
    juce::String getNewerVersion() const { const juce::ScopedLock sl (lock); return newerVersion; }
    juce::String getReleasePage() const { const juce::ScopedLock sl (lock); return releasePage; }

    static bool isNewer (const juce::String& a, const juce::String& b)
    {
        auto pa = juce::StringArray::fromTokens (a, ".", {}), pb = juce::StringArray::fromTokens (b, ".", {});
        for (int i = 0; i < juce::jmax (pa.size(), pb.size()); ++i)
        {
            const int x = pa[i].getIntValue(), y = pb[i].getIntValue();
            if (x != y) return x > y;
        }
        return false;
    }

private:
    void run() override
    {
        // Give the host a moment to finish loading before going online.
        for (int i = 0; i < 30 && ! threadShouldExit(); ++i) wait (100);
        if (threadShouldExit()) return;

        const juce::URL url ("https://api.github.com/repos/musicbysilentone/melodizer/releases/latest");
        auto options = juce::URL::InputStreamOptions (juce::URL::ParameterHandling::inAddress)
                           .withConnectionTimeoutMs (6000)
                           .withExtraHeaders ("User-Agent: MELODIZER\r\nAccept: application/vnd.github+json");
        auto stream = url.createInputStream (options);
        if (stream == nullptr || threadShouldExit()) return;

        const auto json = juce::JSON::parse (stream->readEntireStreamAsString());
        const auto tag = json.getProperty ("tag_name", {}).toString().trimCharactersAtStart ("vV");
        const auto page = json.getProperty ("html_url", {}).toString();
        if (tag.isNotEmpty() && isNewer (tag, JucePlugin_VersionString))
        {
            const juce::ScopedLock sl (lock);
            newerVersion = tag;
            releasePage = page.startsWith ("https://github.com/") ? page
                                                                  : juce::String ("https://github.com/musicbysilentone/melodizer/releases/latest");
        }
    }

    juce::CriticalSection lock;
    juce::String newerVersion, releasePage;
};
