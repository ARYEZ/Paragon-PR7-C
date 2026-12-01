#pragma once

#include <juce_data_structures/juce_data_structures.h>

#include "engine/Updates.h"

// CHECK FOR UPDATES (0.5.1, the owner's ask for every PR7): PR7-C's side of
// engine/Updates.h, the studio's updater (PR7-S 0.299.1, copied unchanged).
//
// One per process (a SharedResourcePointer: every PR7-C processor holds it),
// so a download carries on while the window is closed and every open window
// shows the same thing. Message thread only; the network and the disk work run
// on a Job's thread of their own.
//
// A plug-in can't replace itself while the DAW has it loaded (Windows locks
// the file), so UPDATE downloads and unpacks the zip, then starts the helper
// script: it waits for the DAW's process (ours: the plug-in lives inside it)
// to end, then copies the new Paragon PR7-C.vst3 over the loaded one. It
// restarts nothing.
class UpdateService final : public juce::ChangeBroadcaster
{
public:
    UpdateService();
    ~UpdateService() override;

    // PR7-C's product, repository, version, zips and download folder
    // (Documents/Paragon/Paragon PR7-C/Updates).
    static paragon::updates::UpdateSource source();

    // The plug-in bundle (".../Paragon PR7-C.vst3") a module path is inside:
    // the nearest folder up from it named *.vst3 (on Windows the module itself
    // is "...vst3/Contents/x86_64-win/Paragon PR7-C.vst3", a file, so it starts
    // above it). A single-file .vst3 (no bundle) is itself; anything else none.
    static juce::File bundleOfModule (const juce::File& module);
    // The bundle this code was loaded from.
    static juce::File loadedBundle();
    // The folder called `name` in `folder` or below it (the bundle in an unpacked zip).
    static juce::File findFolderNamed (const juce::File& folder, const juce::String& name);
    // The DAW's name for the install message: JUCE's name for it, else its program's name.
    static juce::String hostName();

    // What the window shows. Quiet checks change none of these: they only
    // light the gear (isUpdateReady).
    enum class Stage
    {
        closed,          // nothing shown
        checking,        // CHECK FOR UPDATES asked
        upToDate,
        ready,           // "x.y.z IS READY": notes, UPDATE / DOWNLOAD ONLY / LATER
        failed,          // the check, download or install couldn't be done (message says why)
        downloading,     // progress, CANCEL
        downloaded,      // DOWNLOAD ONLY done: where it is, OPEN FOLDER
        installPending,  // the helper waits: "THE UPDATE INSTALLS WHEN YOU CLOSE <DAW>"
        notWritable,     // the VST3 folder can't be written: copy it by hand, OPEN FOLDER
        installed,       // "UPDATED TO x.y.z", once after the next load
        notInstalled     // the version didn't go up after an UPDATE: the helper's log
    };
    Stage getStage() const noexcept { return stage; }
    const paragon::updates::Answer& getAnswer() const noexcept { return answer; }
    juce::String getMessage() const { return message; }    // the line under the title (failed, notWritable...)
    bool didCheckFail() const noexcept { return checkFailed; }   // failed: the check (else the download or install)
    double getProgress() const noexcept { return progress.load(); }   // 0..1 while downloading, -1 size unknown
    juce::File getUnpacked() const { return unpacked; }    // the unpacked folder (downloaded, notWritable, installPending)
    juce::File getInstalledTarget() const { return target; }

    // A newer version is known (from a check, now or on an earlier day).
    bool isUpdateReady() const;
    juce::String getReadyVersion() const;

    // The window opened. Only in a real plug-in (`inHost`), never in the
    // tests: says "UPDATED TO" once if the version went up since the last
    // load (or that the update didn't happen), and checks quietly when due.
    void editorOpened (bool inHost);

    void checkNow();                          // CHECK FOR UPDATES (shows a known answer at once)
    void checkQuietly();                      // the daily check: lights the gear, shows nothing
    bool isQuietCheckDue (juce::Time now) const;   // auto on, and a day since the last
    bool isBusy() const noexcept;
    void download (bool install);             // UPDATE (true) / DOWNLOAD ONLY (false)
    void cancel();                            // CANCEL: stops the check or download
    void close();                             // LATER / CLOSE
    void openFolder() const;                  // shows the unpacked bundle in Explorer / Finder

    // The daily check's setting (on by default), in PR7-C's settings file.
    bool getAutoCheck() const;
    void setAutoCheck (bool);

    // A check's answer, as the Job hands it in (the tests give their own).
    void answerArrived (const paragon::updates::Answer&, bool quiet);

    // For tests and snapshots: any stage shown (with its message, the answer
    // and unpacked folder as they are), without doing it.
    void showForTests (Stage s, const juce::String& newMessage = {}, double newProgress = 0.0, const juce::File& newUnpacked = {})
    {
        progress = newProgress;
        unpacked = newUnpacked;
        setStage (s, newMessage);
    }

    // For tests: another settings file, and no folders opened.
    void setSettingsFileForTests (const juce::File&);
    std::unique_ptr<juce::PropertiesFile> openSettings() const;

    // The settings' keys.
    static constexpr const char* autoKey = "updateCheckAuto";
    static constexpr const char* lastCheckKey = "updateLastCheck";       // ms since 1970
    static constexpr const char* availableKey = "updateAvailable";       // the newest version a check found
    static constexpr const char* lastVersionKey = "updateLastVersion";   // the version the window last opened with
    static constexpr const char* pendingKey = "updatePendingVersion";    // UPDATE started for this version...
    static constexpr const char* pendingPidKey = "updatePendingPid";     // ...by this process

private:
    struct Downloaded
    {
        juce::String error;
        juce::File unpacked;
    };
    void downloadFinished (const Downloaded&, bool install);
    void install (const juce::File& newBundle);
    void setStage (Stage, const juce::String& newMessage = {});

    Stage stage = Stage::closed;
    paragon::updates::Answer answer;
    juce::String message;
    juce::File unpacked, target;
    std::shared_ptr<std::atomic<double>> progressShared = std::make_shared<std::atomic<double>> (0.0);
    std::atomic<double>& progress = *progressShared;
    juce::File settingsFile;
    bool openFolders = true;
    bool checking = false;
    bool checkFailed = false;

    // Last, so they're destroyed first: cancelled, and their threads joined,
    // before anything they'd call back into goes.
    std::unique_ptr<paragon::updates::Job<paragon::updates::Answer>> checkJob;
    std::unique_ptr<paragon::updates::Job<Downloaded>> downloadJob;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (UpdateService)
};
