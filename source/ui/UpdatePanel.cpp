#include "UpdatePanel.h"

#include "ParagonLookAndFeel.h"

namespace
{
    using Stage = UpdateService::Stage;

    const juce::Colour boxColour { 0xff050405 };
    const juce::Colour lettering { 0xffe8e2dc };
    const juce::Colour letteringDim { 0xff9a8f96 };
}

UpdatePanel::UpdatePanel (UpdateService& serviceToShow)
    : service (serviceToShow)
{
    setInterceptsMouseClicks (true, true);   // (the controls under it stay out of reach)

    notes.setMultiLine (true, true);
    notes.setReadOnly (true);
    notes.setScrollbarsShown (true);
    notes.setCaretVisible (false);
    notes.setFont (juce::FontOptions (15.0f));
    notes.setColour (juce::TextEditor::backgroundColourId, juce::Colour (0xff0e0c0e));
    notes.setColour (juce::TextEditor::textColourId, lettering);
    notes.setColour (juce::TextEditor::outlineColourId, ParagonColours::panelEdge);
    notes.setColour (juce::TextEditor::focusedOutlineColourId, ParagonColours::panelEdge);
    notes.setColour (juce::TextEditor::highlightColourId, ParagonColours::accentDim);
    addChildComponent (notes);

    progressBar.setColour (juce::ProgressBar::backgroundColourId, juce::Colour (0xff141214));
    progressBar.setColour (juce::ProgressBar::foregroundColourId, ParagonColours::glow);
    addChildComponent (progressBar);

    const auto key = [this] (juce::TextButton& button, const juce::String& tooltip, std::function<void()> action)
    {
        button.getProperties().set (ParagonLookAndFeel::consoleButtonProperty, true);
        button.setTooltip (tooltip);
        button.onClick = std::move (action);
        addChildComponent (button);
    };
    key (updateKey, "Download the new version and install it when you close your DAW", [this] { service.download (true); });
    key (downloadKey, "Download and unpack the new version, to copy in by hand", [this] { service.download (false); });
    key (laterKey, "Not now. The gear stays lit while a new version is waiting", [this] { service.close(); });
    key (checkAgainKey, "Ask GitHub again", [this] { service.close(); service.checkNow(); });
    key (cancelKey, "Stop", [this] { service.cancel(); });
    key (openFolderKey, "Show the folder in Explorer / Finder", [this] { service.openFolder(); });
    key (closeKey, "Close this window", [this] { service.close(); });

    service.addChangeListener (this);
    refresh();
}

UpdatePanel::~UpdatePanel()
{
    service.removeChangeListener (this);
}

juce::Rectangle<int> UpdatePanel::boxArea (bool tall)
{
    return juce::Rectangle<int> (780, tall ? 600 : 330).withCentre ({ 1448 / 2, 1086 / 2 });
}

void UpdatePanel::refresh()
{
    const auto stage = service.getStage();
    const auto& answer = service.getAnswer();
    const auto current = UpdateService::source().currentVersion;
    const auto daw = UpdateService::hostName();
    const auto target = service.getInstalledTarget();
    const auto targetFolder = target != juce::File() ? target.getParentDirectory().getFullPathName() : juce::String ("PR7-C's VST3 folder");

    juce::Array<juce::TextButton*> shown;
    notes.setVisible (false);
    progressBar.setVisible (false);
    stopTimer();

    switch (stage)
    {
        case Stage::closed:
            break;
        case Stage::checking:
            title = "CHECKING FOR UPDATES";
            subtitle = "Asking GitHub for Paragon PR7-C's releases.";
            shown = { &cancelKey };
            break;
        case Stage::upToDate:
            title = "UP TO DATE: " + current;
            subtitle = "Paragon PR7-C " + current + " is the newest version.";
            shown = { &checkAgainKey, &closeKey };
            break;
        case Stage::ready:
            title = answer.newest + " IS READY";
            subtitle = "You have " + current + ". What's new:";
            if (! answer.asset.has_value())
                subtitle << "\n" << answer.noAsset;
            notes.setText (answer.notesText (UpdateService::source().notesEndAt), false);
            notes.setVisible (true);
            shown = answer.asset.has_value() ? juce::Array<juce::TextButton*> { &updateKey, &downloadKey, &laterKey }
                                             : juce::Array<juce::TextButton*> { &laterKey };
            break;
        case Stage::failed:
            title = service.didCheckFail() ? "COULDN'T CHECK FOR UPDATES" : "THE UPDATE DIDN'T WORK";
            subtitle = service.getMessage() + ".";
            shown = service.didCheckFail() ? juce::Array<juce::TextButton*> { &checkAgainKey, &closeKey } : juce::Array<juce::TextButton*> { &laterKey };
            if (! service.didCheckFail() && answer.asset.has_value())
                shown.insert (0, &updateKey);   // (try again)
            break;
        case Stage::downloading:
            title = "DOWNLOADING " + answer.newest;
            subtitle = (answer.asset.has_value() ? answer.asset->name : juce::String())
                       + "\ninto " + UpdateService::source().downloadFolder.getFullPathName();
            progressBar.setVisible (true);
            shownProgress = service.getProgress();
            startTimerHz (20);
            shown = { &cancelKey };
            break;
        case Stage::downloaded:
            title = answer.newest + " DOWNLOADED";
            subtitle = "It's unpacked in " + service.getUnpacked().getFullPathName() + ".\nTo install it, close " + daw
                       + ", then copy the Paragon PR7-C.vst3 folder from there over the one in " + targetFolder + ".";
            shown = { &openFolderKey, &closeKey };
            break;
        case Stage::installPending:
            title = "THE UPDATE INSTALLS WHEN YOU CLOSE " + daw.toUpperCase();
            subtitle = "Until then this is still " + current + ". When " + daw + " closes, " + answer.newest
                       + " is copied over it, ready the next time you open " + daw + ".";
           #if JUCE_WINDOWS
            subtitle << "\nA small black window waits for that: leave it open. It closes itself once it has copied.";
           #endif
            shown = { &closeKey };
            break;
        case Stage::notWritable:
            title = "CAN'T INSTALL IT FROM HERE";
            subtitle = targetFolder + " can't be changed without administrator rights. The new version is unpacked in the folder"
                       " that just opened: close " + daw + ", then copy the Paragon PR7-C.vst3 folder over the one in " + targetFolder + ".";
            shown = { &openFolderKey, &closeKey };
            break;
        case Stage::installed:
            title = "UPDATED TO " + current;
            subtitle = "Paragon PR7-C " + current + " is running.";
            shown = { &closeKey };
            break;
        case Stage::notInstalled:
            title = "THE UPDATE DIDN'T INSTALL";
            subtitle = "This is still " + current + ", not " + service.getMessage() + ". What happened is in update log.txt in "
                       + UpdateService::source().downloadFolder.getFullPathName() + ".";
            shown = { &openFolderKey, &closeKey };
            break;
    }

    for (auto* button : { &updateKey, &downloadKey, &laterKey, &checkAgainKey, &cancelKey, &openFolderKey, &closeKey })
        button->setVisible (shown.contains (button));

    // The keys along the bottom, from the right; UPDATE (the first) leftmost.
    box = boxArea (stage == Stage::ready);
    const auto inner = box.reduced (32, 28);
    auto row = inner.withTop (inner.getBottom() - 44);
    for (int i = shown.size(); --i >= 0;)
    {
        const auto width = shown[i]->getButtonText().length() > 8 ? 190 : 140;
        shown[i]->setBounds (row.removeFromRight (width));
        row.removeFromRight (16);
    }

    setVisible (stage != Stage::closed);
    resized();
    repaint();
}

void UpdatePanel::timerCallback()
{
    shownProgress = service.getProgress();
}

void UpdatePanel::resized()
{
    const auto inner = box.reduced (32, 28);
    notes.setBounds (inner.withTop (inner.getY() + 136).withBottom (inner.getBottom() - 64));
    progressBar.setBounds (inner.withTop (inner.getY() + 150).withHeight (28));
}

void UpdatePanel::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colours::black.withAlpha (0.6f));

    // A black box edged in the body's red-orange light.
    const auto area = box.toFloat();
    g.setColour (boxColour);
    g.fillRoundedRectangle (area, 12.0f);
    for (const auto& [alpha, thickness] : { std::pair (0.07f, 14.0f), { 0.16f, 7.0f }, { 0.4f, 3.5f }, { 0.9f, 1.4f } })
    {
        g.setColour (ParagonColours::glow.withAlpha (alpha));
        g.drawRoundedRectangle (area, 12.0f, thickness);
    }

    const auto inner = area.reduced (32.0f, 28.0f);
    g.setColour (letteringDim);
    g.setFont (juce::FontOptions (13.0f, juce::Font::bold));
    g.drawText ("PARAGON PR7-C   UPDATES", inner.withHeight (18.0f), juce::Justification::centredLeft, false);

    g.setColour (lettering);
    g.setFont (juce::FontOptions (30.0f, juce::Font::bold));
    g.drawFittedText (title, inner.withTrimmedTop (30.0f).withHeight (42.0f).toNearestInt(), juce::Justification::centredLeft, 1, 0.7f);

    g.setColour (lettering.withAlpha (0.85f));
    g.setFont (juce::FontOptions (16.0f));
    g.drawFittedText (subtitle, inner.withTrimmedTop (84.0f).withHeight (88.0f).toNearestInt(), juce::Justification::topLeft, 4, 0.9f);
}
