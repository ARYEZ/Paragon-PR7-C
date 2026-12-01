#include <catch2/catch_test_macros.hpp>

#include "PluginEditor.h"
#include "PluginProcessor.h"
#include "ui/Finish.h"

// Hidden test (the "[.]" tag): renders the editor to a PNG for reviewing the
// UI without a DAW. Run with:
//   PARAGON_SNAPSHOT=editor.png ./ParagonPR7CTests "[snapshot]"
// PARAGON_SNAPSHOT_WIDTH sets the window width (default: the canvas's 1448;
// 2896 for a 2x render). PARAGON_SNAPSHOT_FINISH=aurora (also neon or white)
// picks Aurora, anything else Obsidian (the default);
// PARAGON_SNAPSHOT_DEMO=1 switches some modules on to show them working;
// PARAGON_SNAPSHOT_PRESET=name loads a factory preset.
// PARAGON_SNAPSHOT_UPDATE=lit|ready|uptodate|downloading|pending|notwritable|installed
// shows CHECK FOR UPDATES (0.5.1) in that state, with a made-up newer release.
TEST_CASE ("Render the editor to a PNG", "[.][snapshot]")
{
    const auto path = juce::SystemStats::getEnvironmentVariable ("PARAGON_SNAPSHOT", "editor.png");
    const auto finish = juce::SystemStats::getEnvironmentVariable ("PARAGON_SNAPSHOT_FINISH", {});
    Finish::set (finish == "aurora" || finish == "neon" || finish == "white" ? Finish::Type::aurora : Finish::Type::obsidian, false);

    ParagonPR7CAudioProcessor processor;
    processor.prepareToPlay (48000.0, 256);

    // PARAGON_SNAPSHOT_DEMO=1: some modules switched on and set, to show
    // them working (the expander, the compressor squeezing with make-up, then the limiter, saturation, console colour and stereo tools).
    if (juce::SystemStats::getEnvironmentVariable ("PARAGON_SNAPSHOT_DEMO", {}) == "1")
    {
        for (const auto& [id, value] : { std::pair (ParamIDs::compOn, 1.0f), { ParamIDs::compThreshold, -32.0f }, { ParamIDs::compMakeUp, 6.0f },
                                         { ParamIDs::compAuto, 1.0f }, { ParamIDs::limitOn, 1.0f }, { ParamIDs::limitThreshold, -24.0f },
                                         { ParamIDs::limitMakeUp, 4.0f }, { ParamIDs::gateOn, 1.0f }, { ParamIDs::gateThreshold, 0.0f },
                                         { ParamIDs::gateExpander, 1.0f }, { ParamIDs::gateRatio, 1.5f }, { ParamIDs::gateHold, 0.0f },
                                         { ParamIDs::gateRelease, 5.0f }, { ParamIDs::scOn, 1.0f }, { ParamIDs::satOn, 1.0f },
                                         { ParamIDs::satDrive, 12.0f }, { ParamIDs::toneThd, 60.0f }, { ParamIDs::toneVGain, 30.0f },
                                         { ParamIDs::toneChannel, 28.0f }, { ParamIDs::monoOn, 1.0f }, { ParamIDs::monoFreq, 120.0f },
                                         { ParamIDs::widthOn, 1.0f }, { ParamIDs::width, 140.0f } })
        {
            auto* parameter = processor.getParameters().getParameter (id);
            parameter->setValueNotifyingHost (parameter->convertTo0to1 (value));
        }
    }

    // PARAGON_SNAPSHOT_PRESET=name: a factory preset loaded (its name and slot in the header).
    if (const auto presetName = juce::SystemStats::getEnvironmentVariable ("PARAGON_SNAPSHOT_PRESET", {}); presetName.isNotEmpty())
        for (int i = 0; i < PresetManager::getNumFactoryPresets(); ++i)
            if (PresetManager::getFactoryName (i) == presetName)
                processor.getPresets().loadFactory (i);

    std::unique_ptr<juce::AudioProcessorEditor> editor (processor.createEditor());
    const auto width = juce::SystemStats::getEnvironmentVariable ("PARAGON_SNAPSHOT_WIDTH", juce::String (MainView::width)).getIntValue();
    editor->setSize (width, width * MainView::height / MainView::width);

    // Play some signal and let the meters' timers pick it up, so they show.
    juce::AudioBuffer<float> buffer (2, 256);
    juce::MidiBuffer midi;
    for (int round = 0; round < 8; ++round)
    {
        for (int i = 0; i < 256; ++i)
        {
            buffer.setSample (0, i, 0.5f * std::sin ((float) i * 0.1f));
            buffer.setSample (1, i, 0.3f * std::sin ((float) i * 0.13f));
        }
        processor.processBlock (buffer, midi);
        juce::Timer::callPendingTimersSynchronously();
        juce::Thread::sleep (40);
    }

    if (const auto update = juce::SystemStats::getEnvironmentVariable ("PARAGON_SNAPSHOT_UPDATE", {}); update.isNotEmpty())
    {
        auto& view = *dynamic_cast<MainView*> (editor->getChildComponent (0));
        auto& updates = view.getUpdates();
        const juce::TemporaryFile settings (".settings");
        updates.setSettingsFileForTests (settings.getFile());
        const char* json = R"([
          { "tag_name": "v0.5.3", "draft": false, "prerelease": false, "html_url": "x",
            "body": "**A gentler SOFT ratio** on the compressor, as you asked after 0.5.2.\n\n- The knee starts 2 dB lower.\n- MODERN's 2+3 lever is a little cleaner at low reduction.\n\nThe presets are unchanged.\n\n## Installing\nDownload the zip.",
            "assets": [ { "name": "ParagonPR7-C-v0.5.3-Windows-VST3.zip", "size": 3123456, "browser_download_url": "w" },
                        { "name": "ParagonPR7-C-v0.5.3-Linux-VST3.zip", "size": 4123456, "browser_download_url": "l" },
                        { "name": "ParagonPR7-C-v0.5.3-macOS-VST3.zip", "size": 9123456, "browser_download_url": "m" } ] },
          { "tag_name": "v0.5.2", "draft": false, "prerelease": false, "html_url": "y",
            "body": "**The meters** fall back a little more slowly.\n\n## Installing\nDownload the zip.", "assets": [] },
          { "tag_name": "v0.5.1", "draft": false, "prerelease": false, "html_url": "z",
            "body": "**CHECK FOR UPDATES** in the settings gear.\n\n## Installing\nDownload the zip.", "assets": [] } ])";
        juce::String error;
        const auto source = UpdateService::source();   // (made-up releases newer than this build: 0.5.2 and 0.5.3)
        const auto answer = paragon::updates::answerFrom (source, paragon::updates::parseReleases (json, error));
        updates.answerArrived (answer, update == "lit");
        using Stage = UpdateService::Stage;
        if (update == "uptodate")
            updates.answerArrived (paragon::updates::answerFrom (UpdateService::source(), {}), false);
        else if (update == "downloading")
            updates.showForTests (Stage::downloading, {}, 0.42);
        else if (update == "pending")
            updates.showForTests (Stage::installPending);
        else if (update == "notwritable")
            updates.showForTests (Stage::notWritable, {}, 0.0, source.downloadFolder.getChildFile ("0.5.3"));
        else if (update == "installed")
            updates.showForTests (Stage::installed);
        for (int i = 0; i < 40; ++i)   // (the progress bar moves to its value over a few of its timer's ticks)
        {
            juce::Thread::sleep (20);
            juce::Timer::callPendingTimersSynchronously();
        }
    }

    const auto image = editor->createComponentSnapshot (editor->getLocalBounds());
    juce::File (juce::File::getCurrentWorkingDirectory().getChildFile (path)).deleteFile();
    juce::FileOutputStream stream (juce::File::getCurrentWorkingDirectory().getChildFile (path));
    REQUIRE (stream.openedOk());
    juce::PNGImageFormat png;
    REQUIRE (png.writeImageToStream (image, stream));
}
