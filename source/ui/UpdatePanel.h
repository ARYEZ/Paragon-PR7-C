#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include "UpdateService.h"

// CHECK FOR UPDATES' window (0.5.1): a black panel over the canvas, in the
// unit's own keys and lettering, showing what the UpdateService is doing:
// checking, UP TO DATE, "x.y.z IS READY" with the notes of every newer version
// and UPDATE / DOWNLOAD ONLY / LATER, the download's progress with CANCEL, and
// how the install went. It covers the whole canvas while shown, so the
// controls under it can't be touched by accident.
class UpdatePanel final : public juce::Component,
                          private juce::ChangeListener,
                          private juce::Timer
{
public:
    explicit UpdatePanel (UpdateService&);
    ~UpdatePanel() override;

    void paint (juce::Graphics&) override;
    void resized() override;

    // The box on the canvas (MainView's 1448 x 1086): tall with the notes,
    // shorter for the other messages.
    static juce::Rectangle<int> boxArea (bool tall = true);
    juce::Rectangle<int> getBox() const noexcept { return box; }

    // What's shown (for the tests).
    juce::String getTitle() const { return title; }
    juce::String getSubtitle() const { return subtitle; }
    juce::String getNotes() const { return notes.getText(); }
    juce::TextButton& getUpdateKey() noexcept { return updateKey; }
    juce::TextButton& getDownloadKey() noexcept { return downloadKey; }
    juce::TextButton& getLaterKey() noexcept { return laterKey; }
    juce::TextButton& getCheckAgainKey() noexcept { return checkAgainKey; }
    juce::TextButton& getCancelKey() noexcept { return cancelKey; }
    juce::TextButton& getOpenFolderKey() noexcept { return openFolderKey; }
    juce::TextButton& getCloseKey() noexcept { return closeKey; }
    bool isProgressShown() const { return progressBar.isVisible(); }

    // Follows the service (called on its changes; public for the tests).
    void refresh();

private:
    void changeListenerCallback (juce::ChangeBroadcaster*) override { refresh(); }
    void timerCallback() override;   // the download's progress

    UpdateService& service;
    juce::String title, subtitle;
    juce::Rectangle<int> box = boxArea();
    juce::TextEditor notes;
    double shownProgress = 0.0;
    juce::ProgressBar progressBar { shownProgress };
    juce::TextButton updateKey { "UPDATE" }, downloadKey { "DOWNLOAD ONLY" }, laterKey { "LATER" },
                     checkAgainKey { "CHECK AGAIN" }, cancelKey { "CANCEL" }, openFolderKey { "OPEN FOLDER" },
                     closeKey { "CLOSE" };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (UpdatePanel)
};
