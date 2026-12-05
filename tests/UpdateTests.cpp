// CHECK FOR UPDATES (0.5.1): engine/Updates.h (the studio's updater, PR7-S
// 0.299.1, copied unchanged; these tests adapted from PR7-S's UpdateTests),
// PR7-C's UpdateService and its window, all without a network: answers are
// handed in. `[.updates-live]` really asks GitHub (hidden: run it by hand).
#include <catch2/catch_test_macros.hpp>

#include <thread>

#include "PluginEditor.h"
#include "PluginProcessor.h"
#include "UpdateService.h"
#include "engine/Updates.h"
#include "ui/UpdatePanel.h"

using namespace paragon::updates;

namespace
{
    // Shaped like GitHub's answer for this repository (fields we don't read
    // left out), newest first as GitHub gives them: a draft and a prerelease
    // that mustn't count, one release with no macOS zip.
    const char* releasesJson = R"([
      { "tag_name": "v0.6.0", "name": "Paragon PR7-C v0.6.0", "draft": true, "prerelease": false,
        "body": "a draft", "html_url": "https://example.com/draft", "assets": [] },
      { "tag_name": "v0.5.3-beta", "name": "beta", "draft": false, "prerelease": true,
        "body": "a prerelease", "html_url": "https://example.com/beta", "assets": [] },
      { "tag_name": "v0.5.2", "name": "Paragon PR7-C v0.5.2", "draft": false, "prerelease": false,
        "html_url": "https://github.com/ARYEZ/Paragon-PR7-C/releases/tag/v0.5.2",
        "body": "**A new EQ curve.** The `HF` band and [a link](https://example.com).\n\n- one\n- two\n\n## Installing\n\nDownload the zip for your computer below.",
        "assets": [
          { "name": "ParagonPR7-C-v0.5.2-Linux-VST3.zip", "size": 4123456,
            "browser_download_url": "https://github.com/ARYEZ/Paragon-PR7-C/releases/download/v0.5.2/ParagonPR7-C-v0.5.2-Linux-VST3.zip" },
          { "name": "ParagonPR7-C-v0.5.2-macOS-VST3.zip", "size": 9123456,
            "browser_download_url": "https://github.com/ARYEZ/Paragon-PR7-C/releases/download/v0.5.2/ParagonPR7-C-v0.5.2-macOS-VST3.zip" },
          { "name": "ParagonPR7-C-v0.5.2-Windows-VST3.zip", "size": 3123456,
            "browser_download_url": "https://github.com/ARYEZ/Paragon-PR7-C/releases/download/v0.5.2/ParagonPR7-C-v0.5.2-Windows-VST3.zip" } ] },
      { "tag_name": "v0.5.1", "name": "Paragon PR7-C v0.5.1", "draft": false, "prerelease": false,
        "body": "**CHECK FOR UPDATES** in the gear.\n\n## Installing\nnot this", "html_url": "x",
        "assets": [ { "name": "ParagonPR7-C-v0.5.1-Windows-VST3.zip", "size": 10, "browser_download_url": "w" } ] },
      { "tag_name": "v0.5.0", "name": "Paragon PR7-C v0.5.0", "draft": false, "prerelease": false,
        "body": "ours", "html_url": "y", "assets": [] },
      { "tag_name": "v0.4.7", "name": "old", "draft": false, "prerelease": false, "body": "older", "html_url": "z", "assets": [] }
    ])";

    std::vector<Release> releases()
    {
        juce::String error;
        auto list = parseReleases (releasesJson, error);
        REQUIRE (error.isEmpty());
        return list;
    }

    UpdateSource sourceAt (const juce::String& version)
    {
        auto s = UpdateService::source();
        s.currentVersion = version;
        return s;
    }

    // A service on a settings file of its own, its daily check off (no network
    // in the tests) unless a test turns it on.
    struct TestService
    {
        TestService()
        {
            service.setSettingsFileForTests (file.getFile());
            service.setAutoCheck (false);
        }
        const juce::TemporaryFile file { ".settings" };
        UpdateService service;
    };
}

TEST_CASE ("0.5.1: versions compare number by number, and PR7-C's update source", "[updates]")
{
    CHECK (compareVersions ("0.5.0", "0.5.1") < 0);
    CHECK (compareVersions ("0.9.10", "0.9.9") > 0);   // (not as text)
    CHECK (compareVersions ("v0.5.1", "0.5.1") == 0);
    CHECK (compareVersions ("1.2", "1.2.0") == 0);
    CHECK (versionOfTag ("v0.5.1") == "0.5.1");
    CHECK (versionNumbers ("garbage").empty());

    const auto s = UpdateService::source();
    CHECK (s.currentVersion == JucePlugin_VersionString);
    CHECK (s.product == "Paragon PR7-C");
    CHECK (s.releasesUrl() == "https://api.github.com/repos/ARYEZ/Paragon-PR7-C/releases?per_page=30");
    CHECK (s.assetEndingFor (Platform::windows) == "-Windows-VST3.zip");
    CHECK (s.assetEndingFor (Platform::mac) == "-macOS-VST3.zip");
    CHECK (s.assetEndingFor (Platform::linux) == "-Linux-VST3.zip");
    CHECK (s.downloadFolder == juce::File::getSpecialLocation (juce::File::userDocumentsDirectory)
                                   .getChildFile ("Paragon").getChildFile ("Paragon PR7-C").getChildFile ("Updates"));
    CHECK (s.notesEndAt == "## Installing");   // where .github/release-install.md starts
}

TEST_CASE ("0.5.1: GitHub's releases read, drafts and prereleases left out", "[updates]")
{
    const auto list = releases();
    REQUIRE (list.size() == 4);
    CHECK (list[0].version == "0.5.2");
    CHECK (list[3].version == "0.4.7");
    REQUIRE (list[0].assets.size() == 3);
    CHECK (list[0].assetEndingWith ("-Windows-VST3.zip")->name == "ParagonPR7-C-v0.5.2-Windows-VST3.zip");
    CHECK (list[0].assetEndingWith ("-Windows-VST3.zip")->size == 3123456);

    juce::String limited;
    CHECK (parseReleases (R"({ "message": "API rate limit exceeded" })", limited).empty());
    CHECK (limited.contains ("rate limit"));
    juce::String bad;
    CHECK (parseReleases ("<html>", bad).empty());
    CHECK (bad.isNotEmpty());
}

TEST_CASE ("0.5.1: the answer: newer or not, the notes since ours, the zip for each computer", "[updates]")
{
    const auto list = releases();
    const auto ours = answerFrom (sourceAt ("0.5.0"), list, Platform::windows);
    CHECK (ours.reached);
    CHECK (ours.newer);
    CHECK (ours.newest == "0.5.2");
    REQUIRE (ours.since.size() == 2);   // 0.5.2 and 0.5.1, not ours or older
    REQUIRE (ours.asset.has_value());
    CHECK (ours.asset->name == "ParagonPR7-C-v0.5.2-Windows-VST3.zip");
    CHECK (answerFrom (sourceAt ("0.5.0"), list, Platform::linux).asset->name.endsWith ("-Linux-VST3.zip"));
    CHECK (answerFrom (sourceAt ("0.5.0"), list, Platform::mac).asset->name.endsWith ("-macOS-VST3.zip"));

    const auto notes = ours.notesText (UpdateService::source().notesEndAt);
    CHECK (notes.startsWith ("0.5.2\nA new EQ curve. The HF band and a link."));
    CHECK (notes.contains ("- one\n- two"));
    CHECK (notes.contains ("0.5.1\nCHECK FOR UPDATES in the gear."));
    CHECK (! notes.contains ("Download the zip"));
    CHECK (! notes.contains ("not this"));

    const auto upToDate = answerFrom (sourceAt ("0.5.2"), list, Platform::windows);
    CHECK (! upToDate.newer);
    CHECK (upToDate.since.empty());
    CHECK (! answerFrom (sourceAt ("0.6.0"), list, Platform::windows).newer);   // (ahead of the releases: a build here)
}

TEST_CASE ("0.5.1: the loaded .vst3 bundle found from the module's path", "[updates]")
{
    const juce::TemporaryFile temp;
    const auto vst3 = temp.getFile().getChildFile ("Common Files").getChildFile ("VST3");
    const auto bundle = vst3.getChildFile ("Paragon PR7-C.vst3");
    const auto contents = bundle.getChildFile ("Contents");

    // Windows: the module is a file named like the bundle, inside it.
    CHECK (UpdateService::bundleOfModule (contents.getChildFile ("x86_64-win").getChildFile ("Paragon PR7-C.vst3")) == bundle);
    // macOS and Linux.
    CHECK (UpdateService::bundleOfModule (contents.getChildFile ("MacOS").getChildFile ("Paragon PR7-C")) == bundle);
    CHECK (UpdateService::bundleOfModule (contents.getChildFile ("x86_64-linux").getChildFile ("Paragon PR7-C.so")) == bundle);
    // An old single-file .vst3 (no bundle): the file itself.
    CHECK (UpdateService::bundleOfModule (vst3.getChildFile ("Paragon PR7-C.vst3")) == vst3.getChildFile ("Paragon PR7-C.vst3"));
    // Not a plug-in at all: none (the tests' own program).
    CHECK (UpdateService::bundleOfModule (temp.getFile().getChildFile ("bin").getChildFile ("ParagonPR7CTests")) == juce::File());
    CHECK (UpdateService::loadedBundle() == juce::File());
}

TEST_CASE ("0.5.1: the helper scripts quote every path, wait for the DAW and start nothing", "[updates]")
{
   #if JUCE_WINDOWS
    HelperPlan plan;
    plan.copies.push_back ({ juce::File ("C:\\Users\\Me\\Documents\\Paragon\\Paragon PR7-C\\Updates\\0.5.2\\Paragon PR7-C.vst3"),
                             juce::File ("C:\\Program Files\\Common Files\\VST3\\Paragon PR7-C.vst3") });
    plan.waitForPid = 4321;
    plan.waitSeconds = 604800;
    plan.log = juce::File ("C:\\Users\\Me\\Documents\\Paragon\\Paragon PR7-C\\Updates\\update log.txt");
    const auto windows = helperScript (plan, Platform::windows);
    CHECK (windows.contains ("tasklist /FI \"PID eq 4321\""));
    CHECK (windows.contains ("robocopy \"C:\\Users\\Me\\Documents\\Paragon\\Paragon PR7-C\\Updates\\0.5.2\\Paragon PR7-C.vst3\" "
                             "\"C:\\Program Files\\Common Files\\VST3\\Paragon PR7-C.vst3\" /E"));
    CHECK (windows.contains ("GEQ 604800"));
    CHECK (! windows.contains ("start \"\""));   // (a plug-in: nothing to start again)
   #else
    HelperPlan plan;
    plan.copies.push_back ({ juce::File ("/home/me/Documents/Paragon/Paragon PR7-C/Updates/0.5.2/Paragon PR7-C.vst3"),
                             juce::File ("/home/me/.vst3/it's Paragon PR7-C.vst3") });
    plan.waitForPid = 4321;
    plan.log = juce::File ("/home/me/update log.txt");
    const auto sh = helperScript (plan, Platform::linux);
    CHECK (sh.startsWith ("#!/bin/sh"));
    CHECK (sh.contains ("while kill -0 4321"));
    CHECK (sh.contains ("cp -a '/home/me/Documents/Paragon/Paragon PR7-C/Updates/0.5.2/Paragon PR7-C.vst3'/. '/home/me/.vst3/it'\\''s Paragon PR7-C.vst3'/"));
    CHECK (! sh.contains ("nohup '"));   // (nothing started again)
   #endif
    // cmd /c takes away the outer pair of quotes, so a path with spaces needs two pairs (PR7-S 0.299.1).
    CHECK (helperCommandLine ("C:\\Users\\me\\Documents\\Paragon\\Paragon PR7-C\\Updates\\update.cmd")
           == "/d /c \"\"C:\\Users\\me\\Documents\\Paragon\\Paragon PR7-C\\Updates\\update.cmd\"\"");
}

TEST_CASE ("0.5.1: a release's zip unpacked and the bundle found in it", "[updates]")
{
    const juce::TemporaryFile temp;
    const auto folder = temp.getFile();
    REQUIRE (folder.createDirectory());
    CHECK (canWriteTo (folder));
    CHECK (folder.getNumberOfChildFiles (juce::File::findFilesAndDirectories) == 0);   // (the probe removed)
    CHECK (! canWriteTo (folder.getChildFile ("missing")));

    // Shaped as the Windows release's zip: the bundle, with a binary of the same name inside.
    const auto source = folder.getChildFile ("source");
    const auto binary = source.getChildFile ("Paragon PR7-C.vst3").getChildFile ("Contents").getChildFile ("x86_64-win").getChildFile ("Paragon PR7-C.vst3");
    REQUIRE (binary.getParentDirectory().createDirectory());
    binary.replaceWithText ("the plug-in");
    source.getChildFile ("Paragon PR7-C.vst3").getChildFile ("Contents").getChildFile ("Resources").getChildFile ("moduleinfo.json").create();
    juce::ZipFile::Builder builder;
    for (const auto& entry : juce::RangedDirectoryIterator (source, true, "*", juce::File::findFiles))
        builder.addFile (entry.getFile(), 6, entry.getFile().getRelativePathFrom (source).replaceCharacter ('\\', '/'));
    const auto zip = folder.getChildFile ("ParagonPR7-C-v0.5.2-Windows-VST3.zip");
    {
        juce::FileOutputStream out (zip);
        REQUIRE (builder.writeToStream (out, nullptr));
    }
    const auto into = folder.getChildFile ("0.5.2");
    into.getChildFile ("leftover.txt").create();   // (emptied first)
    juce::String error;
    REQUIRE (extractZip (zip, into, error));
    CHECK (! into.getChildFile ("leftover.txt").exists());
    const auto bundle = UpdateService::findFolderNamed (into, "Paragon PR7-C.vst3");
    CHECK (bundle == into.getChildFile ("Paragon PR7-C.vst3"));   // the folder, not the binary of the same name inside
    CHECK (bundle.isDirectory());
    CHECK (findFileNamed (into, "Paragon PR7-C.vst3").loadFileAsString() == "the plug-in");
    CHECK (UpdateService::findFolderNamed (into, "nothing") == juce::File());

    juce::String brokenError;
    folder.getChildFile ("broken.zip").replaceWithText ("not a zip");
    CHECK (! extractZip (folder.getChildFile ("broken.zip"), folder.getChildFile ("b"), brokenError));
    CHECK (brokenError.isNotEmpty());
}

#if ! JUCE_WINDOWS
TEST_CASE ("0.5.1: the helper waits for the DAW's process, then copies the new bundle over the loaded one", "[updates]")
{
    const juce::TemporaryFile temp;
    const auto folder = temp.getFile();
    const auto from = folder.getChildFile ("0.5.2").getChildFile ("Paragon PR7-C.vst3");
    const auto to = folder.getChildFile ("VST3").getChildFile ("Paragon PR7-C.vst3");
    const auto newBinary = from.getChildFile ("Contents").getChildFile ("x86_64-linux").getChildFile ("Paragon PR7-C.so");
    const auto oldBinary = to.getChildFile ("Contents").getChildFile ("x86_64-linux").getChildFile ("Paragon PR7-C.so");
    newBinary.getParentDirectory().createDirectory();
    newBinary.replaceWithText ("new");
    oldBinary.getParentDirectory().createDirectory();
    oldBinary.replaceWithText ("old");

    juce::ChildProcess daw;   // (stands in for the DAW: says its own id, then runs a second)
    REQUIRE (daw.start (juce::StringArray { "/bin/sh", "-c", "echo $$; exec sleep 1" }));
    juce::String said;
    char buffer[1];   // (one byte at a time: JUCE reads the pipe with fread, which waits for a whole buffer)
    for (int i = 0; i < 100 && ! said.containsChar ('\n'); ++i)
    {
        const auto got = daw.readProcessOutput (buffer, (int) sizeof (buffer));
        if (got > 0)
            said += juce::String::fromUTF8 (buffer, got);
        else
            juce::Thread::sleep (10);
    }
    const auto dawId = said.trim().getIntValue();
    REQUIRE (dawId > 0);

    HelperPlan plan;
    plan.copies.push_back ({ from, to });
    plan.waitForPid = dawId;
    plan.log = folder.getChildFile ("update log.txt");
    const auto script = folder.getChildFile ("update.sh");
    script.replaceWithText (helperScript (plan, Platform::linux), false, false, "\n");
    std::thread reaper ([&daw] { daw.waitForProcessToFinish (10000); });   // (a finished child nobody waits for is a zombie: kill -0 still finds it)
    juce::ChildProcess helper;
    REQUIRE (helper.start (juce::StringArray { "/bin/sh", script.getFullPathName() }));
    // While the "DAW" runs, nothing is copied.
    juce::Thread::sleep (300);
    CHECK (oldBinary.loadFileAsString() == "old");
    helper.waitForProcessToFinish (20000);
    reaper.join();
    INFO (script.loadFileAsString() + "\n---\n" + plan.log.loadFileAsString());
    CHECK (helper.getExitCode() == 0);
    CHECK (oldBinary.loadFileAsString() == "new");
    CHECK (plan.log.loadFileAsString().contains ("Copied."));
}
#endif

TEST_CASE ("0.5.1: UPDATED TO once after the version goes up, and an update that didn't happen", "[updates]")
{
    TestService t;
    auto& service = t.service;
    const juce::String current = JucePlugin_VersionString;

    // Not in a host (the tests, a snapshot): nothing at all.
    service.editorOpened (false);
    CHECK (service.openSettings()->getValue (UpdateService::lastVersionKey).isEmpty());

    // The first load ever: nothing to say; the version noted.
    service.editorOpened (true);
    CHECK (service.getStage() == UpdateService::Stage::closed);
    CHECK (service.openSettings()->getValue (UpdateService::lastVersionKey) == current);

    // The version went up since: "UPDATED TO", once.
    {
        auto settings = service.openSettings();
        settings->setValue (UpdateService::lastVersionKey, "0.4.7");
        settings->saveIfNeeded();
    }
    service.editorOpened (true);
    CHECK (service.getStage() == UpdateService::Stage::installed);
    service.close();
    service.editorOpened (true);
    CHECK (service.getStage() == UpdateService::Stage::closed);

    // UPDATE started in an earlier session for a newer version, and this is still the old one.
    {
        auto settings = service.openSettings();
        settings->setValue (UpdateService::pendingKey, "9.9.9");
        settings->setValue (UpdateService::pendingPidKey, currentProcessId() + 1);
        settings->saveIfNeeded();
    }
    service.editorOpened (true);
    CHECK (service.getStage() == UpdateService::Stage::notInstalled);
    CHECK (service.getMessage() == "9.9.9");
    CHECK (service.openSettings()->getValue (UpdateService::pendingKey).isEmpty());
    service.close();

    // ...but not in the same session (this process started it: the DAW hasn't closed yet).
    {
        auto settings = service.openSettings();
        settings->setValue (UpdateService::pendingKey, "9.9.9");
        settings->setValue (UpdateService::pendingPidKey, currentProcessId());
        settings->saveIfNeeded();
    }
    service.editorOpened (true);
    CHECK (service.getStage() == UpdateService::Stage::closed);
    CHECK (service.openSettings()->getValue (UpdateService::pendingKey) == "9.9.9");
}

TEST_CASE ("0.5.1: the quiet check: at most once a day, and it can be turned off", "[updates]")
{
    TestService t;
    auto& service = t.service;
    const auto now = juce::Time::getCurrentTime();
    CHECK (! service.isQuietCheckDue (now));   // (off)
    service.setAutoCheck (true);
    CHECK (service.getAutoCheck());
    CHECK (service.isQuietCheckDue (now));     // (never checked)
    {
        auto settings = service.openSettings();
        settings->setValue (UpdateService::lastCheckKey, juce::String (now.toMilliseconds() - 3 * 60 * 60 * 1000));
        settings->saveIfNeeded();
    }
    CHECK (! service.isQuietCheckDue (now));   // three hours ago
    CHECK (service.isQuietCheckDue (now + juce::RelativeTime::hours (21.5)));
    service.setAutoCheck (false);
    CHECK (! service.isQuietCheckDue (now + juce::RelativeTime::days (3)));
    CHECK (! service.openSettings()->getBoolValue (UpdateService::autoKey, true));
}

TEST_CASE ("0.5.1: the window: UP TO DATE, x.y.z IS READY with the notes and three choices, LATER", "[updates][ui]")
{
    TestService t;
    auto& service = t.service;
    UpdatePanel panel (service);
    panel.setBounds (0, 0, MainView::width, MainView::height);
    CHECK (! panel.isVisible());
    const auto list = releases();

    // A quiet check finding a newer one: nothing shown, but it's known (the gear lights).
    service.answerArrived (answerFrom (sourceAt (JucePlugin_VersionString), list), true);
    const auto newer = compareVersions ("0.5.2", JucePlugin_VersionString) > 0;
    CHECK (! panel.isVisible());
    CHECK (service.isUpdateReady() == newer);

    // Asked: the window, with every newer version's notes.
    service.answerArrived (answerFrom (sourceAt ("0.5.0"), list), false);
    CHECK (panel.isVisible());
    CHECK (panel.getTitle() == "0.5.2 IS READY");
    CHECK (panel.getNotes().contains ("A new EQ curve."));
    CHECK (panel.getNotes().contains ("CHECK FOR UPDATES in the gear."));
    CHECK (panel.getUpdateKey().isVisible());
    CHECK (panel.getDownloadKey().isVisible());
    CHECK (panel.getLaterKey().isVisible());
    CHECK (! panel.getCancelKey().isVisible());
    CHECK (UpdatePanel::boxArea().contains (panel.getUpdateKey().getBounds()));
    CHECK (! panel.getUpdateKey().getBounds().intersects (panel.getLaterKey().getBounds()));
    CHECK (panel.getUpdateKey().getTooltip().isNotEmpty());
    // The newest known stays known after LATER (the gear stays lit).
    panel.getLaterKey().onClick();
    CHECK (! panel.isVisible());
    CHECK (service.getReadyVersion() == (newer ? "0.5.2" : ""));

    // Up to date; a check that failed.
    service.answerArrived (answerFrom (sourceAt ("0.5.2"), list), false);
    CHECK (panel.getTitle() == "UP TO DATE: " + juce::String (JucePlugin_VersionString));
    CHECK (! panel.getUpdateKey().isVisible());
    CHECK (panel.getCheckAgainKey().isVisible());
    Answer failed;
    failed.error = "Couldn't reach GitHub (no internet, or it's blocked)";
    service.answerArrived (failed, false);
    CHECK (panel.getTitle() == "COULDN'T CHECK FOR UPDATES");
    CHECK (panel.getSubtitle().contains ("Couldn't reach GitHub"));
    panel.getCloseKey().onClick();
    CHECK (! panel.isVisible());
}

TEST_CASE ("0.5.1: the gear lights when a newer version is known, and its menu checks", "[updates][ui]")
{
    ParagonPR7CAudioProcessor processor;
    std::unique_ptr<juce::AudioProcessorEditor> editor (processor.createEditor());
    auto* view = dynamic_cast<MainView*> (editor->getChildComponent (0));
    REQUIRE (view != nullptr);
    const juce::TemporaryFile file (".settings");
    view->getUpdates().setSettingsFileForTests (file.getFile());
    view->getUpdates().close();   // (the gear refreshed from that file, not this computer's settings)

    CHECK (! view->isGearLit());
    CHECK (! view->getUpdatePanel().isVisible());
    CHECK (view->getUpdatePanel().getBounds() == view->getLocalBounds());
    CHECK (view->getChildComponent (view->getNumChildComponents() - 1) == &view->getUpdatePanel());   // on top

    auto answer = answerFrom (sourceAt ("0.0.1"), releases());
    answer.newest = "99.0.0";   // (newer than any build)
    view->getUpdates().answerArrived (answer, true);
    CHECK (view->isGearLit());
    CHECK (! view->getUpdatePanel().isVisible());   // quiet: only the gear
    CHECK (dynamic_cast<juce::Button*> (view->findControl ("settings"))->getTooltip().contains ("99.0.0 is ready"));

    view->getUpdates().checkNow();   // (known: shown at once, no network)
    CHECK (view->getUpdatePanel().isVisible());
    CHECK (view->getUpdatePanel().getTitle() == "99.0.0 IS READY");
}

TEST_CASE ("0.5.1: GitHub really asked (needs the internet)", "[.updates-live]")
{
    auto source = UpdateService::source();
    source.currentVersion = "0.1.0";
    const auto answer = checkReleases (source);
    INFO (answer.error);
    REQUIRE (answer.reached);
    CHECK (answer.newer);
    REQUIRE (answer.asset.has_value());
    CHECK (answer.asset->size > 100000);
    std::printf ("Newest: %s, %d newer releases, this computer's zip: %s (%lld bytes)\n", answer.newest.toRawUTF8(),
                 (int) answer.since.size(), answer.asset->name.toRawUTF8(), (long long) answer.asset->size);
}

TEST_CASE ("0.5.1: a real release downloaded and unpacked, its bundle found (needs the internet)", "[.updates-live]")
{
    auto source = UpdateService::source();
    source.currentVersion = "0.1.0";
    const auto answer = checkReleases (source);
    INFO (answer.error);
    REQUIRE (answer.asset.has_value());
    const juce::TemporaryFile temp;
    juce::String error;
    double lastProgress = 0.0;
    const auto zip = downloadAsset (*answer.asset, temp.getFile(), source, error, nullptr, [&] (double p) { lastProgress = p; });
    INFO (error);
    REQUIRE (zip.existsAsFile());
    CHECK (zip.getSize() == answer.asset->size);
    CHECK (lastProgress == 1.0);
    CHECK (! zip.withFileExtension ("zip.part").exists());
    REQUIRE (extractZip (zip, temp.getFile().getChildFile (answer.newest), error));
    const auto bundle = UpdateService::findFolderNamed (temp.getFile().getChildFile (answer.newest), "Paragon PR7-C.vst3");
    CHECK (bundle.getChildFile ("Contents").isDirectory());
    std::printf ("Downloaded %s (%lld bytes), unpacked: %s\n", zip.getFileName().toRawUTF8(), (long long) zip.getSize(),
                 bundle.getFullPathName().toRawUTF8());
}

//==============================================================================
// GitHub's web pages when its API says no (Updates.cpp, the family's copy): the API answers 60 requests an hour
// per internet address, shared by every family app on the computer and PR7-U, which asks for all of them at once.
TEST_CASE ("Updates: the web pages stand in when GitHub's API says no", "[updates]")
{
    using namespace paragon::updates;
    const juce::String repo = "ARYEZ/Paragon-Example";

    // The latest release's page names its tag; a repository without one shows its releases list instead.
    REQUIRE (tagFromReleasePage ("<head><meta property=\"og:url\" content=\"/ARYEZ/Paragon-Example/releases/tag/v1.4.0\" />")
             == "v1.4.0");
    REQUIRE (tagFromReleasePage ("<meta property=\"og:url\" content=\"/ARYEZ/Paragon-Example/releases\" />").isEmpty());
    REQUIRE (tagFromReleasePage ("<html>nothing</html>").isEmpty());

    // The files list: every download link once (sizes aren't on the page).
    const auto files = assetsFromFilesList (
        "<a href=\"/ARYEZ/Paragon-Example/releases/download/v1.4.0/Example-v1.4.0-Windows-VST3.zip\" rel=\"nofollow\">"
        "<a href=\"/ARYEZ/Paragon-Example/releases/download/v1.4.0/Example-v1.4.0-Windows-VST3.zip\">"
        "<a href=\"/ARYEZ/Paragon-Example/archive/refs/tags/v1.4.0.zip\">"
        "<a href=\"/ARYEZ/Paragon-Example/releases/download/v1.4.0/Example-v1.4.0-Linux-VST3.zip\">");
    REQUIRE (files.size() == 2);
    CHECK (files[0].name == "Example-v1.4.0-Windows-VST3.zip");
    CHECK (files[0].url == "https://github.com/ARYEZ/Paragon-Example/releases/download/v1.4.0/Example-v1.4.0-Windows-VST3.zip");
    CHECK (files[0].size == 0);

    // The tag's CHANGELOG.md: each version's notes; nothing newer than the tag; the files on the tag's release.
    const juce::String changelog = "# Changelog\n\n## 1.5.0\n\n- Not out yet\n\n## 1.4.0\n\n- **New** sound\n- A fix\n\n"
                                   "## 1.3.2\n\n- Older\n\n## 1.2.0\n\n- Oldest\n";
    const auto releases = releasesFromChangelog (changelog, "v1.4.0", files, repo);
    REQUIRE (releases.size() == 3);
    CHECK (releases[0].version == "1.4.0");
    CHECK (releases[0].notes == "- **New** sound\n- A fix");
    CHECK (releases[0].page == "https://github.com/ARYEZ/Paragon-Example/releases/tag/v1.4.0");
    CHECK (releases[0].assets.size() == 2);
    CHECK (releases[1].version == "1.3.2");
    CHECK (releases[1].assets.empty());

    // The answer from them is the API's: every newer version's notes, the zip for this computer.
    UpdateSource source;
    source.repository = repo;
    source.product = "Paragon Example";
    source.currentVersion = "1.3.0";
    source.windowsAsset = "-Windows-VST3.zip";
    source.linuxAsset = "-Linux-VST3.zip";
    const auto answer = answerFrom (source, releases, Platform::windows);
    CHECK (answer.reached);
    CHECK (answer.newer);
    CHECK (answer.newest == "1.4.0");
    CHECK (answer.since.size() == 2);
    REQUIRE (answer.asset.has_value());
    CHECK (answer.asset->name == "Example-v1.4.0-Windows-VST3.zip");
    CHECK (answer.notesText().contains ("1.3.2"));

    // A CHANGELOG without the tag's section (or none at all): the release is still offered, without notes.
    const auto bare = releasesFromChangelog ({}, "v2.0.0", files, repo);
    REQUIRE (bare.size() == 1);
    CHECK (bare[0].version == "2.0.0");
    CHECK (bare[0].assets.size() == 2);

    CHECK (source.latestPageUrl() == "https://github.com/ARYEZ/Paragon-Example/releases/latest");
    CHECK (source.filesListUrl ("v1.4.0") == "https://github.com/ARYEZ/Paragon-Example/releases/expanded_assets/v1.4.0");
    CHECK (source.changelogUrl ("v1.4.0") == "https://raw.githubusercontent.com/ARYEZ/Paragon-Example/v1.4.0/CHANGELOG.md");
}
