// Source/dsp/Sources.h: a program's files, the editor's tabs (JUCE-free).
//
// The first file is the program the plugin plays (its main module, Patch.h); the others are files it may include by
// name, `#include "filters.fm"`, as may they each other. FMinus reads a file where its first #include is and never
// again (as if every file began with #pragma once), so two files may both include a third. A name is what the
// messages call the file ("filters.fm:3:12: error: ...").
#pragma once

#include <algorithm>
#include <cstddef>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace playground
{
    struct SourceFile
    {
        std::string name;
        std::string text;

        friend bool operator==(const SourceFile&, const SourceFile&) = default;
    };

    using Sources = std::vector<SourceFile>;

    inline constexpr std::size_t kMaxFiles = 16;          // the tabs the editor has room for (they narrow to fit)
    inline constexpr std::size_t kMaxNameLength = 24;
    inline constexpr const char* kProgramName = "program.fm";

    // Whether Windows takes `name` for a device, whatever its folder and whatever follows its first '.': one of
    // kDeviceNames, any case. No disk there holds a file of such a name, and projects travel, so on no system does the
    // plugin give one to a file, a sample or a new project.
    inline constexpr const char* kDeviceNames = "CON, PRN, AUX, NUL, COM1 to COM9 or LPT1 to LPT9";
    inline bool isDeviceName(std::string_view name)
    {
        std::string_view stem = name.substr(0, name.find('.'));
        while (!stem.empty() && stem.back() == ' ')
            stem.remove_suffix(1);
        const bool port = stem.size() == 4 && stem.back() >= '1' && stem.back() <= '9';
        if (port)
            stem.remove_suffix(1);
        const auto is = [stem](std::string_view device) {
            return std::equal(stem.begin(), stem.end(), device.begin(), device.end(),
                              [](char a, char b) { return (a >= 'a' && a <= 'z' ? static_cast<char>(a - 'a' + 'A') : a) == b; });
        };
        return port ? is("COM") || is("LPT") : is("CON") || is("PRN") || is("AUX") || is("NUL");
    }
    // Such a name with a '_' after the device's ("aux.fm": "aux_.fm"); any other as it is.
    inline std::string offDevice(std::string name)
    {
        if (isDeviceName(name))
            name.insert(std::min(name.find('.'), name.size()), 1, '_');
        return name;
    }

    // Whether `name` may name a file: 1 to kMaxNameLength letters, digits, '_', '-' and '.', neither starting nor ending
    // with '.', and no device's name on Windows, whose disks would hold it under another name, or not at all.
    inline bool validFileName(std::string_view name)
    {
        if (name.empty() || name.size() > kMaxNameLength || name.front() == '.' || name.back() == '.' || isDeviceName(name))
            return false;
        for (const char c : name)
        {
            const bool ok = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_'
                         || c == '-' || c == '.';
            if (!ok)
                return false;
        }
        return true;
    }

    // Whether `name` is a circuit netlist (a SPICE-style .cir file, any case: fminus/Circuits.h): the program's
    // #include reads the FMinus module FMinus's circuit compiler generates from it, never its text. Here, apart from
    // Circuits.h, since the language service and the editor (no FMinus) tell the files apart too.
    inline bool isCircuitFile(std::string_view name)
    {
        if (name.size() < 5)
            return false;
        const std::string_view ext = name.substr(name.size() - 4);
        const auto lower = [](char c) { return c >= 'A' && c <= 'Z' ? static_cast<char>(c - 'A' + 'a') : c; };
        return ext[0] == '.' && lower(ext[1]) == 'c' && lower(ext[2]) == 'i' && lower(ext[3]) == 'r';
    }

    // Whether `name` is a file of the program's panel alone: its .gui file (fminus/GuiSpec.h), a shader's .sc
    // (fminus/Shaders.h) or a shader's .sh, which FMinus never reads (unless the program #includes one). A RUN that
    // changes only such files applies them to the program that plays, without compiling it (Compiler.h, "A panel's
    // edit").
    inline bool isPanelFile(std::string_view name)
    {
        const auto ends = [name](std::string_view tail) {
            return name.size() > tail.size() && name.substr(name.size() - tail.size()) == tail;
        };
        return ends(".gui") || ends(".sc") || ends(".sh");
    }

    // Whether `name` is one of the editor's kinds of file (editor/Items.h's FileKind): an FMinus .fm, a netlist
    // (isCircuitFile) or a file of the panel's (isPanelFile: .gui, .sc, .sh). The one list of them: what FolderSync
    // mirrors, write_file's `from` brings in and the headless renderer reads from a folder (each lowers the name's case
    // first). kProgramFileKinds says them in a message.
    inline bool isProgramFile(std::string_view name)
    {
        return (name.size() > 3 && name.substr(name.size() - 3) == ".fm") || isCircuitFile(name) || isPanelFile(name);
    }
    inline constexpr const char* kProgramFileKinds = ".fm, .cir, .gui, .sc or .sh";

    // The read-only copies the editor's folder sync (plugin/FolderSync.h) writes beside a program's files (host.fm,
    // which the plugin provides, and the library files its #includes read that the program has not), by the text of
    // its manifest (.fmsync: the line "fmsync 1", then "copy <16 hex digits> <name>" a copy among its "base" lines).
    // What reads a folder as a program (the headless renderer, the GUI sandbox) leaves them out, as the plugin does.
    inline std::vector<std::string> syncCopies(std::string_view manifest)
    {
        std::vector<std::string> out;
        bool first = true;
        while (!manifest.empty())
        {
            const std::size_t end = manifest.find('\n');
            std::string_view line = manifest.substr(0, end);
            manifest = end == std::string_view::npos ? std::string_view() : manifest.substr(end + 1);
            if (!line.empty() && line.back() == '\r')
                line.remove_suffix(1);
            if (first)
            {
                if (line.substr(0, 8) != "fmsync 1")
                    return out;
                first = false;
            }
            else if (line.size() > 22 && line.substr(0, 5) == "copy " && line[21] == ' ')
                out.emplace_back(line.substr(22));
        }
        return out;
    }

    // `names` (a folder's program files) in the order a program's files go: kProgramName first, the rest by name.
    inline void programFirst(std::vector<std::string>& names)
    {
        std::sort(names.begin(), names.end(), [](const std::string& a, const std::string& b) {
            const bool pa = a == kProgramName, pb = b == kProgramName;
            return pa != pb ? pa : a < b;
        });
    }

    // The configuration a netlist was generated with in a compile, when the netlist leaves it to the self-test
    // (fminus/Circuits.h): its self-test key, and the answer it read (fminus::circuit::Choice::text()), or "" for the
    // provisional configuration. A compile given a program's pins generates its netlists so again, whatever the
    // self-test's store holds by then: a recording's replay (plugin/CaptureReplay.h) plays what played.
    struct CircuitPin
    {
        std::string key;
        std::string answer;

        friend bool operator==(const CircuitPin&, const CircuitPin&) = default;
    };

    using CircuitPins = std::vector<CircuitPin>;

    // The file named `name`, or nullptr.
    inline const SourceFile* findFile(const Sources& files, std::string_view name)
    {
        for (const SourceFile& f : files)
            if (f.name == name)
                return &f;
        return nullptr;
    }

    // A name no file has: "file2.fm", "file3.fm", ...
    inline std::string freshFileName(const Sources& files)
    {
        for (int n = 2;; ++n)
        {
            std::string name = "file" + std::to_string(n) + ".fm";
            if (findFile(files, name) == nullptr)
                return name;
        }
    }

    // A program of one file.
    inline Sources singleFile(std::string text, std::string name = kProgramName)
    {
        return { SourceFile{ std::move(name), std::move(text) } };
    }

    // `from` in quotes made `to` in every text: what names a file or a sample that goes by another name now (#include
    // "aux.fm", shader "con.sc", #pragma sample s "aux.wav").
    inline void renameQuoted(Sources& files, const std::string& from, const std::string& to)
    {
        const std::string was = '"' + from + '"', now = '"' + to + '"';
        for (SourceFile& f : files)
            for (std::size_t at = 0; (at = f.text.find(was, at)) != std::string::npos; at += now.size())
                f.text.replace(at, was.size(), now);
    }

    // The name beside `name`, which Windows keeps for a device or which ends with '.', and which no file of `files` has:
    // offDevice's, without the '.' at its end, its extension kept (so its kind) and the rest cut to fit kMaxNameLength
    // ("aux.fm": "aux_.fm"), a number after it while a file has it ("aux_-2.fm"). It may still be no valid file name, when
    // `name` was wrong in another way too.
    inline std::string nameBeside(const std::string& name, const Sources& files)
    {
        const auto undotted = [](std::string s) {
            while (!s.empty() && s.back() == '.')
                s.pop_back();
            return s;
        };
        std::string stem = undotted(name), ext;
        if (const std::size_t dot = stem.rfind('.'); dot != std::string::npos && stem.size() - dot <= kMaxNameLength / 2)
        {
            ext = stem.substr(dot);
            stem.resize(dot);
        }
        stem = offDevice(std::move(stem));
        for (int n = 1;; ++n)
        {
            const std::string tail = (n > 1 ? "-" + std::to_string(n) : std::string()) + ext;
            std::string to = undotted(stem.substr(0, kMaxNameLength - tail.size())) + tail;
            if (findFile(files, to) == nullptr)
                return to;
        }
    }

    // The netlist `text` with the name its module takes from its file's, `fileName` (FMinus's rule: what stands before the
    // extension, its first letter a capital), written as a .title before its first line that is no comment; as it is when
    // it has a .title, no line that says anything, or a file's name that names no module. So one that goes by another file
    // name keeps its module's.
    inline std::string withTitle(std::string text, std::string_view fileName)
    {
        std::string module(fileName.substr(0, fileName.rfind('.')));
        const auto letter = [](char c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z'); };
        if (module.empty() || !letter(module[0])
            || !std::all_of(module.begin(), module.end(), [&](char c) { return letter(c) || (c >= '0' && c <= '9'); }))
            return text;
        if (module[0] >= 'a')
            module[0] = static_cast<char>(module[0] - 'a' + 'A');
        const auto is = [](std::string_view word, std::string_view directive) {
            return std::equal(word.begin(), word.end(), directive.begin(), directive.end(),
                              [](char a, char b) { return (a >= 'A' && a <= 'Z' ? static_cast<char>(a - 'A' + 'a') : a) == b; });
        };
        std::size_t first = std::string::npos;
        for (std::size_t start = 0, end = 0; start < text.size(); start = end + 1)
        {
            end = std::min(text.find('\n', start), text.size());
            std::string_view line = std::string_view(text).substr(start, end - start);
            line = line.substr(0, line.find_first_of(";\r"));
            const std::size_t i = line.find_first_not_of(" \t");
            if (i == std::string_view::npos || line[i] == '*')
                continue;
            const std::string_view word = line.substr(i, line.find_first_of(" \t", i) - i);
            if (is(word, ".title"))
                return text;
            if (first == std::string::npos)
                first = start;
            if (is(word, ".end"))
                break;
        }
        if (first != std::string::npos)
            text.insert(first, ".title " + module + "\n");
        return text;
    }

    // `files` as the editor can show them (a session's, which may be damaged or crafted): at most kMaxFiles, each name
    // valid and none twice (the program's, when it is not, kProgramName; another's a fresh one), the texts as they
    // are. Empty stays empty. One of a name that was a file's before Windows' devices were refused, or that ends with '.',
    // goes by the name beside it instead (nameBeside: its kind stays), and so do the files that name it, a netlist keeping
    // its module's name (withTitle), so that the program is the one it was.
    inline Sources tidyFiles(Sources files)
    {
        if (files.size() > kMaxFiles)
            files.resize(kMaxFiles);
        for (std::size_t i = 0; i < files.size(); ++i)
        {
            const std::string was = files[i].name;
            if (!isDeviceName(was) && (was.empty() || was.back() != '.'))
                continue;
            const std::string to = nameBeside(was, files);
            if (!validFileName(to))
                continue;
            if (isCircuitFile(was))
                files[i].text = withTitle(std::move(files[i].text), was);
            files[i].name = to;
            renameQuoted(files, was, to);
        }
        Sources out;
        for (std::size_t i = 0; i < files.size(); ++i)
        {
            SourceFile f = std::move(files[i]);
            if (!validFileName(f.name) || findFile(out, f.name) != nullptr)
                f.name = i == 0 ? std::string(kProgramName) : freshFileName(out);
            out.push_back(std::move(f));
        }
        return out;
    }
}
