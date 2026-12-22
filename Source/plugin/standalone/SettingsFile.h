// Source/plugin/standalone/SettingsFile.h: where the Standalone app keeps its settings, in JUCE's own Standalone's
// file and keys: the plugin's state ("filterState"), the devices ("audioSetup", "shouldMuteInput"), the last state
// file and the window's place. The file is <Name>.settings: on macOS in ~/Library/Application Support, on Windows in
// %APPDATA%\<Name>, on Linux in the user's configuration folder ($XDG_CONFIG_HOME, else ~/.config: fminus/Xdg.h, where
// JUCE's app keeps its own). Here, apart from App.cpp, so that plugin.linux checks it.
#pragma once

#include "fminus/Xdg.h"

#include "Product.h"

#include <juce_data_structures/juce_data_structures.h>

#include <string>

namespace playground::standalone
{
    inline juce::PropertiesFile::Options settingsOptions()
    {
        juce::PropertiesFile::Options o;
        o.applicationName = juce::String::fromUTF8(product::kName);
        o.filenameSuffix = ".settings";
        o.osxLibrarySubFolder = "Application Support";
        o.folderName = "";
#if JUCE_LINUX || JUCE_BSD
        const std::string config = xdg::configHome();
        if (config.empty())
            return o;                                    // no home to be had: JUCE's default
        // A file an earlier build kept in JUCE's default place (~/.<Name>/) moves here once, and its folder goes when
        // nothing else is in it; one that cannot be moved is used where it is.
        const juce::PropertiesFile::Options before = o;
        o.folderName = juce::String::fromUTF8(config.c_str());
        const juce::File was = before.getDefaultFile(), now = o.getDefaultFile();
        if (was.existsAsFile() && !now.exists())
        {
            now.getParentDirectory().createDirectory();
            if (!was.moveFileTo(now))
                return before;
            was.getParentDirectory().deleteFile();       // a folder's: only an empty one
        }
#endif
        return o;
    }
}
