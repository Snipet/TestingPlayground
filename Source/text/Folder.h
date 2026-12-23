// Source/text/Folder.h: the files in a folder the user names or fills, for every part of the source that uses JUCE. On
// Linux a file's name is any bytes, and JUCE's iterator there makes a juce::String of each as JuceText.h says not to: a
// name that is no UTF-8 (from another system, an old archive) runs past the String's buffer. So the names are read here
// and made text by juceText: such a file is listed under a name of its own that opens nothing.
#pragma once

#include "text/JuceText.h"

#include <juce_core/juce_core.h>

#include <filesystem>
#include <system_error>
#include <vector>

namespace playground
{
    // The files straight in `dir`, hidden ones too, whose names end in `ending` (case aside; "" for every one), in no
    // order. None when it is no folder or cannot be read.
    inline std::vector<juce::File> filesIn(const juce::File& dir, const juce::String& ending = {})
    {
        std::vector<juce::File> out;
#if defined(__linux__)
        const juce::String folder = juce::File::addTrailingSeparator(dir.getFullPathName());
        std::error_code ec;
        for (std::filesystem::directory_iterator it(folder.toStdString(), ec), end; !ec && it != end; it.increment(ec))
        {
            std::error_code unknown;
            const juce::String name = juceText(it->path().filename().string());
            if (name.endsWithIgnoreCase(ending) && !it->is_directory(unknown))
                out.emplace_back(folder + name);
        }
#else
        for (const juce::DirectoryEntry& e : juce::RangedDirectoryIterator(dir, false, "*" + ending, juce::File::findFiles))
            out.push_back(e.getFile());
#endif
        return out;
    }
}
