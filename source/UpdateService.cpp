#include "UpdateService.h"

#include <juce_audio_processors/juce_audio_processors.h>

using namespace paragon::updates;

namespace
{
    constexpr auto bundleName = "Paragon PR7-C.vst3";
    constexpr juce::int64 dayMs = 24 * 60 * 60 * 1000;
    // The helper waits this long for the DAW to close, then gives up (its log
    // says so). A DAW can stay open for days; the studio's 60 s is for a
    // program that quits as soon as it starts the helper.
    constexpr int helperWaitSeconds = 7 * 24 * 60 * 60;

    // PR7-C's settings file, the same one the finish is kept in (Finish.cpp).
    juce::PropertiesFile::Options settingsOptions()
    {
        juce::PropertiesFile::Options options;
        options.applicationName = "Paragon PR7-C";
        options.folderName = "Paragon";
        options.filenameSuffix = "settings";
        options.osxLibrarySubFolder = "Application Support";
        return options;
    }
}

UpdateService::UpdateService()
    : settingsFile (settingsOptions().getDefaultFile())
{
}

UpdateService::~UpdateService() = default;

UpdateSource UpdateService::source()
{
    UpdateSource s;
    s.repository = "ARYEZ/Paragon-PR7-C";
    s.product = "Paragon PR7-C";
    s.currentVersion = JucePlugin_VersionString;
    // As the releases attach them: ParagonPR7-C-v0.5.0-Windows-VST3.zip...
    s.windowsAsset = "-Windows-VST3.zip";
    s.linuxAsset = "-Linux-VST3.zip";
    s.macAsset = "-macOS-VST3.zip";
    s.downloadFolder = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory)
                           .getChildFile ("Paragon").getChildFile ("Paragon PR7-C").getChildFile ("Updates");
    // (notesEndAt: the default "## Installing", where .github/release-install.md starts)
    return s;
}

juce::File UpdateService::bundleOfModule (const juce::File& module)
{
    for (auto folder = module.getParentDirectory(); folder != folder.getParentDirectory(); folder = folder.getParentDirectory())
        if (folder.hasFileExtension ("vst3"))
            return folder;
    return module.hasFileExtension ("vst3") ? module : juce::File();
}

juce::File UpdateService::loadedBundle()
{
    return bundleOfModule (juce::File::getSpecialLocation (juce::File::currentExecutableFile));
}

juce::File UpdateService::findFolderNamed (const juce::File& folder, const juce::String& name)
{
    if (folder.getChildFile (name).isDirectory())
        return folder.getChildFile (name);
    for (const auto& entry : juce::RangedDirectoryIterator (folder, true, "*", juce::File::findDirectories))
        if (entry.getFile().getFileName() == name)
            return entry.getFile();
    return {};
}

juce::String UpdateService::hostName()
{
    const juce::PluginHostType host;
    if (host.type != juce::PluginHostType::UnknownHost)
        return host.getHostDescription();
    const auto program = juce::File::getSpecialLocation (juce::File::hostApplicationPath).getFileNameWithoutExtension();
    return program.isNotEmpty() ? program : juce::String ("your DAW");
}

//==============================================================================
std::unique_ptr<juce::PropertiesFile> UpdateService::openSettings() const
{
    return std::make_unique<juce::PropertiesFile> (settingsFile, settingsOptions());
}

void UpdateService::setSettingsFileForTests (const juce::File& file)
{
    settingsFile = file;
    openFolders = false;
}

bool UpdateService::getAutoCheck() const { return openSettings()->getBoolValue (autoKey, true); }

void UpdateService::setAutoCheck (bool on)
{
    auto settings = openSettings();
    settings->setValue (autoKey, on);
    settings->saveIfNeeded();
    sendSynchronousChangeMessage();
}

juce::String UpdateService::getReadyVersion() const
{
    const auto version = answer.reached ? (answer.newer ? answer.newest : juce::String())
                                        : openSettings()->getValue (availableKey);
    return compareVersions (version, source().currentVersion) > 0 ? version : juce::String();
}

bool UpdateService::isUpdateReady() const { return getReadyVersion().isNotEmpty(); }

bool UpdateService::isBusy() const noexcept { return checking || stage == Stage::downloading; }

bool UpdateService::isQuietCheckDue (juce::Time now) const
{
    auto settings = openSettings();
    if (! settings->getBoolValue (autoKey, true))
        return false;
    const auto last = (juce::int64) settings->getValue (lastCheckKey, "0").getLargeIntValue();
    const auto since = now.toMilliseconds() - last;
    return since >= dayMs || since < 0;   // (< 0: the clock went back)
}

void UpdateService::setStage (Stage newStage, const juce::String& newMessage)
{
    checkFailed = false;
    stage = newStage;
    message = newMessage;
    sendSynchronousChangeMessage();
}

//==============================================================================
void UpdateService::editorOpened (bool inHost)
{
    if (! inHost)
        return;
    const auto current = source().currentVersion;
    {
        auto settings = openSettings();
        const auto last = settings->getValue (lastVersionKey);
        const auto pending = settings->getValue (pendingKey);
        // An UPDATE started in an earlier session (another process): did it happen?
        if (pending.isNotEmpty() && settings->getIntValue (pendingPidKey) != currentProcessId())
        {
            if (compareVersions (current, pending) < 0 && ! isBusy())
                setStage (Stage::notInstalled, pending);
            settings->removeValue (pendingKey);
            settings->removeValue (pendingPidKey);
        }
        // The version went up since a window last opened: say so, once.
        if (stage == Stage::closed && last.isNotEmpty() && compareVersions (current, last) > 0)
            setStage (Stage::installed);
        settings->setValue (lastVersionKey, current);
        if (compareVersions (settings->getValue (availableKey), current) <= 0)
            settings->removeValue (availableKey);
        settings->saveIfNeeded();
    }
    sendSynchronousChangeMessage();   // (the gear: a version found on an earlier day)
    if (isQuietCheckDue (juce::Time::getCurrentTime()))
        checkQuietly();
}

void UpdateService::checkNow()
{
    if (stage == Stage::downloading)
        return;
    if (answer.reached && answer.newer)   // (known already, from a quiet check or a LATER)
    {
        setStage (Stage::ready);
        return;
    }
    if (! checking)
        checkQuietly();
    setStage (Stage::checking);
}

void UpdateService::checkQuietly()
{
    if (isBusy())
        return;
    {
        auto settings = openSettings();
        settings->setValue (lastCheckKey, juce::String (juce::Time::currentTimeMillis()));
        settings->saveIfNeeded();
    }
    checking = true;
    checkJob.reset();
    checkJob = std::make_unique<Job<Answer>> ([s = source()] (const std::atomic<bool>& cancelled) { return checkReleases (s, &cancelled); },
                                              [this] (Answer a) { answerArrived (a, stage != Stage::checking); });
}

void UpdateService::answerArrived (const Answer& a, bool quiet)
{
    checking = false;
    if (a.reached)
    {
        answer = a;
        auto settings = openSettings();
        if (a.newer)
            settings->setValue (availableKey, a.newest);
        else
            settings->removeValue (availableKey);
        settings->saveIfNeeded();
    }
    if (quiet)
    {
        sendSynchronousChangeMessage();   // lights the gear, if newer; nothing shown
        return;
    }
    if (! a.reached)
    {
        setStage (Stage::failed, a.error);
        checkFailed = true;
        sendSynchronousChangeMessage();
    }
    else
        setStage (a.newer ? Stage::ready : Stage::upToDate);
}

void UpdateService::download (bool installIt)
{
    if (isBusy() || ! answer.asset.has_value())
        return;
    downloadJob.reset();   // (a cancelled one finished first: it deletes its own .part)
    progress = 0.0;
    unpacked = target = juce::File();
    setStage (Stage::downloading);
    downloadJob = std::make_unique<Job<Downloaded>> (
        [asset = *answer.asset, version = answer.newest, s = source(), shared = progressShared] (const std::atomic<bool>& cancelled)
        {
            Downloaded result;
            const auto zip = downloadAsset (asset, s.downloadFolder, s, result.error, &cancelled,
                                            [shared] (double p) { shared->store (p); });
            if (result.error.isEmpty())
            {
                const auto into = s.downloadFolder.getChildFile (version);
                if (extractZip (zip, into, result.error))
                    result.unpacked = into;
            }
            return result;
        },
        [this, installIt] (Downloaded d) { downloadFinished (d, installIt); });
}

void UpdateService::downloadFinished (const Downloaded& result, bool installIt)
{
    if (result.error.isNotEmpty())
    {
        setStage (Stage::failed, result.error);
        return;
    }
    unpacked = result.unpacked;
    const auto newBundle = findFolderNamed (unpacked, bundleName);
    if (! newBundle.isDirectory())
    {
        setStage (Stage::failed, "The zip has no " + juce::String (bundleName) + " in it");
        return;
    }
    if (! installIt)
    {
        target = loadedBundle();
        setStage (Stage::downloaded);
        return;
    }
    install (newBundle);
}

void UpdateService::install (const juce::File& newBundle)
{
    target = loadedBundle();
    const auto writable = target.isDirectory() ? canWriteTo (target)
                                               : target.existsAsFile() && canWriteTo (target.getParentDirectory());
    if (! writable)
    {
        setStage (Stage::notWritable);
        openFolder();
        return;
    }
    HelperPlan plan;
    if (target.isDirectory())
        plan.copies.push_back ({ newBundle, target });   // the bundle's contents over the loaded one's
    else                                                 // (a single-file .vst3: the new bundle's own binary onto it)
        plan.copies.push_back ({ findFileNamed (newBundle.getChildFile ("Contents"), target.getFileName()), target });
    plan.waitForPid = currentProcessId();   // the DAW's: the plug-in lives in its process
    plan.waitSeconds = helperWaitSeconds;
    plan.log = source().downloadFolder.getChildFile ("update log.txt");
    juce::String error;
    if (! startHelper (plan, source().downloadFolder, error))
    {
        setStage (Stage::failed, error);
        return;
    }
    {
        auto settings = openSettings();
        settings->setValue (pendingKey, answer.newest);
        settings->setValue (pendingPidKey, currentProcessId());
        settings->saveIfNeeded();
    }
    setStage (Stage::installPending);
}

void UpdateService::cancel()
{
    if (stage == Stage::downloading && downloadJob != nullptr)
    {
        downloadJob->cancel();   // (its thread ends at its next read, deleting the .part)
        setStage (Stage::ready);
    }
    else if (stage == Stage::checking)
    {
        if (checkJob != nullptr)
            checkJob->cancel();
        checking = false;
        setStage (Stage::closed);
    }
}

void UpdateService::close()
{
    if (stage == Stage::downloading || stage == Stage::checking)
        cancel();
    setStage (Stage::closed);
}

void UpdateService::openFolder() const
{
    if (! openFolders)
        return;
    if (stage == Stage::notInstalled)
    {
        source().downloadFolder.getChildFile ("update log.txt").revealToUser();
        return;
    }
    const auto bundle = findFolderNamed (unpacked, bundleName);
    if (bundle.isDirectory())
        bundle.revealToUser();   // the folder, with the new bundle picked out
    else if (unpacked.isDirectory())
        unpacked.startAsProcess();
}
