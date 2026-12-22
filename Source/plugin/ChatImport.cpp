// Source/plugin/ChatImport.cpp: write_file (ChatAgent.h), and the program's files in and out through it. A file written
// whole (name, content); a sample added (path: an audio file on this Mac, decoded by ChatHost::chatAddAsset; an audio
// file's name is never a program file's); several written as one change, all or none (files); a file or a folder on
// this Mac that the user named brought into the program's files (from: the program files there, text, kMaxImportBytes
// each, names the editor takes, all or none, without the folder sync's read-only copies; its audio files are left out,
// said, as a sample comes in by its path); and the editor's files, with the program's samples, written to a folder of
// their own on this Mac (to: in exportsFolder(), the user's Music folder's <Company>/<Name>/Programs, a probe's sandbox
// under CTest), which only adds files: a name taken gets a number after it, and nothing there is replaced or deleted.
// Every write but the export and a sample goes into the editor as one change (one undo step there); an import reads,
// it never writes or moves the user's files.
#include "plugin/ChatAgent.h"
#include "plugin/FileReplace.h"
#include "plugin/ProjectExport.h"

#include "fminus/CirDoc.h"

#include "Library.h"
#include "Product.h"

#include <funkgui/widgets/TextEditor.h>

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <map>
#include <set>

namespace playground
{
    namespace
    {
        constexpr std::size_t kMaxImportBytes = 256 * 1024;   // a file brought in at most
        constexpr std::size_t kMaxFolderName = 64;            // an export's folder name at most
        // The disk that takes two names differing only in case as one (an export refuses such a pair everywhere, so that
        // the folder copies whole to any disk).
#if defined(__APPLE__)
        constexpr const char* kCaseBlindDisk = "this Mac's disk";
#elif defined(_WIN32)
        constexpr const char* kCaseBlindDisk = "this computer's disk";
#else
        constexpr const char* kCaseBlindDisk = "a disk that ignores case (macOS's and Windows' do)";
#endif

        int lineCount(const std::string& t)
        {
            if (t.empty())
                return 0;
            return static_cast<int>(std::count(t.begin(), t.end(), '\n')) + (t.back() == '\n' ? 0 : 1);
        }

        int layoutLines(const std::string& text)
        {
            int n = 0;
            std::size_t start = 0;
            while (start <= text.size())
            {
                const std::size_t end = std::min(text.find('\n', start), text.size());
                n += cir::isLayoutLine(std::string_view(text).substr(start, end - start)) ? 1 : 0;
                start = end + 1;
            }
            return n;
        }

        // A netlist written without its drawing keeps the old one (its *@ lines, put back before .end): the places the
        // user gave its parts stay; a line naming a part that is gone goes at the next drawing. `kept`: how many lines.
        std::string withOldDrawing(const std::string& name, const std::string& old, const std::string& content, int& kept)
        {
            kept = 0;
            if (!isCircuitFile(name) || layoutLines(content) != 0 || (kept = layoutLines(old)) == 0)
                return content;
            std::string block;
            std::size_t at = 0;
            while (at <= old.size())
            {
                const std::size_t end = std::min(old.find('\n', at), old.size());
                std::string_view line = std::string_view(old).substr(at, end - at);
                if (!line.empty() && line.back() == '\r')
                    line.remove_suffix(1);
                if (cir::isLayoutLine(line))
                    block += std::string(line) + "\n";
                at = end + 1;
            }
            return cir::withBlock(content, block);
        }

        std::string lowered(std::string s)
        {
            for (char& c : s)
                c = static_cast<char>(c >= 'A' && c <= 'Z' ? c - 'A' + 'a' : c);
            return s;
        }

        // A program file's name: one of the editor's kinds (dsp/Sources.h's isProgramFile: .fm, .cir, .gui, .sc, .sh),
        // as FolderSync and the headless renderer take them.
        bool programExtension(const std::string& name) { return isProgramFile(lowered(name)); }

        std::string nameRule()
        {
            return "letters, digits, _, - and ., not starting with '.', at most " + std::to_string(kMaxNameLength) + " characters";
        }

        // Text: no NUL byte, and UTF-8 throughout (a binary file is neither).
        bool isText(std::string_view t)
        {
            for (std::size_t i = 0; i < t.size();)
            {
                const auto c = static_cast<unsigned char>(t[i]);
                if (c == 0)
                    return false;
                const int more = c < 0x80 ? 0 : (c & 0xE0) == 0xC0 ? 1 : (c & 0xF0) == 0xE0 ? 2 : (c & 0xF8) == 0xF0 ? 3 : -1;
                if (more < 0 || (more == 1 && c < 0xC2) || i + static_cast<std::size_t>(more) >= t.size() + (more == 0 ? 1 : 0))
                    return false;
                for (int k = 1; k <= more; ++k)
                    if ((static_cast<unsigned char>(t[i + static_cast<std::size_t>(k)]) & 0xC0) != 0x80)
                        return false;
                i += static_cast<std::size_t>(more) + 1;
            }
            return true;
        }

        // The characters the editor does not hold (TextEditor's rule: printable ASCII, tabs and line ends): what its
        // sanitise makes '?'. A character of UTF-8 is one, and so is a byte that begins or continues none (a file in
        // Latin-1 or Windows-1252).
        int outsideAscii(std::string_view t)
        {
            int n = 0, more = 0;                       // more: what the character under way still takes
            for (const char ch : t)
            {
                const auto c = static_cast<unsigned char>(ch);
                if (more > 0 && (c & 0xC0) == 0x80)
                {
                    --more;
                    continue;
                }
                more = (c & 0xE0) == 0xC0 ? 1 : (c & 0xF0) == 0xE0 ? 2 : (c & 0xF8) == 0xF0 ? 3 : 0;
                if ((c < 32 && c != '\t' && c != '\n' && c != '\r') || c >= 127)
                    ++n;
            }
            return n;
        }

        // The folder an export goes into (the user's Music folder's <Company>/<Name>/Programs, beside trace's Renders);
        // a probe's sandbox's programs/ under CTest, never the user's folder.
        juce::File exportsFolder()
        {
            const std::string sandbox = std::string(product::kEnvPrefix) + "PREFS_DIR";
            if (const char* dir = std::getenv(sandbox.c_str()); dir != nullptr && *dir != '\0')
                return juce::File(juce::String::fromUTF8(dir)).getChildFile("programs");
            return juce::File::getSpecialLocation(juce::File::userMusicDirectory)
                .getChildFile(product::kCompany)
                .getChildFile(product::kName)
                .getChildFile("Programs");
        }

        // The read-only copies a folder sync wrote (its manifest's copy lines; FolderSync.h): not the program's own.
        std::set<std::string> syncCopies(const juce::File& dir)
        {
            std::set<std::string> out;
            const juce::File manifest = dir.getChildFile(".fmsync");
            if (!manifest.existsAsFile() || manifest.getSize() > (1 << 20))
                return out;
            juce::StringArray lines;
            manifest.readLines(lines);
            if (lines.isEmpty() || !lines[0].startsWith("fmsync 1"))
                return out;
            for (const juce::String& l : lines)
            {
                const std::string line = l.toStdString();
                if (line.size() > 22 && line.rfind("copy ", 0) == 0 && line[21] == ' ')
                    out.insert(line.substr(22));
            }
            return out;
        }

        struct Incoming
        {
            std::string name, text;
            std::string held;                          // what the editor's rule changed (asEditorHolds), or ""
        };

        // The program files of `given` (a file, or a folder's), checked; "" or why none is taken. `left`: what a folder
        // holds that is no program file of its own.
        std::string readFrom(const std::string& given, std::vector<Incoming>& out, std::vector<std::string>& left, std::string& where)
        {
            std::string path = juce::String(given).trim().toStdString();
            if (path == "~" || path.rfind("~/", 0) == 0 || path.rfind("~\\", 0) == 0)   // as kWholePath shows it
                path = juce::File::getSpecialLocation(juce::File::userHomeDirectory).getFullPathName().toStdString() + path.substr(1);
            if (path.empty() || !juce::File::isAbsolutePath(juce::String::fromUTF8(path.c_str())))
                return std::string("from names a file or a folder on ") + kThisMachine + ", whole (" + kWholePath + "): '" + given
                     + "' is not one";
            const juce::File named(juce::String::fromUTF8(path.c_str()));
            where = named.getFullPathName().toStdString();
            std::vector<juce::File> files;
            std::set<std::string> copies;
            if (named.existsAsFile())
            {
                const std::string n = named.getFileName().toStdString();
                if (assets::isAudioName(n))
                    return n + " is an audio file: write_file's path adds it as a sample";
                if (!programExtension(n))
                    return n + " is not a program file (" + std::string(kProgramFileKinds) + ")";
                files.push_back(named);
            }
            else if (named.isDirectory())
            {
                copies = syncCopies(named);
                for (const juce::DirectoryEntry& e : juce::RangedDirectoryIterator(named, false, "*", juce::File::findFiles))
                {
                    const std::string n = e.getFile().getFileName().toStdString();
                    if (n.empty() || n[0] == '.')
                        continue;                      // hidden: the folder sync's own, an editor's
                    if (programExtension(n))
                        files.push_back(e.getFile());
                    else
                        left.push_back(assets::isAudioName(n) ? n + " (a sample: write_file's path adds it)" : n);
                }
                std::sort(files.begin(), files.end(), [](const juce::File& a, const juce::File& b) {
                    const bool pa = a.getFileName() == kProgramName, pb = b.getFileName() == kProgramName;
                    return pa != pb ? pa : a.getFileName() < b.getFileName();
                });
                std::sort(left.begin(), left.end());
                if (files.empty())
                    return "the folder " + where + " holds no program file (" + std::string(kProgramFileKinds) + ")";
            }
            else
                return "there is no file or folder " + where;

            std::string problems;
            for (const juce::File& f : files)
            {
                const std::string n = f.getFileName().toStdString();
                if (!validFileName(n))
                {
                    problems += "\n- '" + n + "' cannot name a file in the editor (" + nameRule() + ")";
                    continue;
                }
                const juce::int64 bytes = f.getSize();
                if (bytes < 0 || static_cast<std::size_t>(bytes) > kMaxImportBytes)
                {
                    problems += "\n- " + n + " is " + std::to_string(bytes / 1024) + " KB, past the " + std::to_string(kMaxImportBytes / 1024)
                              + " KB a file brought in may be";
                    continue;
                }
                juce::MemoryBlock mb;
                if (!f.loadFileAsData(mb))
                {
                    problems += "\n- " + n + " could not be read";
                    continue;
                }
                Incoming in{ n, std::string(static_cast<const char*>(mb.getData()), mb.getSize()), {} };
                if (!isText(in.text))
                {
                    problems += "\n- " + n + " is not text (it holds a NUL byte, or bytes that are not UTF-8)";
                    continue;
                }
                // The plugin's own text, as this build or a folder sync wrote it: not the program's.
                const LibraryFile* lib = findLibraryFile(n);
                const bool copy = copies.count(n) != 0;
                if ((n == "host.fm" && in.text == Patch::hostSource()) || (copy && lib != nullptr && in.text == lib->source))
                {
                    left.push_back(n + " (the plugin's own)");
                    continue;
                }
                if (copy)
                {
                    left.push_back(n + " (the folder sync's read-only copy)");
                    continue;
                }
                in.held = asEditorHolds(in.text);
                out.push_back(std::move(in));
            }
            if (!problems.empty())
            {
                out.clear();
                return "nothing was brought in:" + problems;
            }
            if (out.empty())
                return "nothing in " + where + " is the program's own: " + [&] {
                    std::string s;
                    for (const std::string& l : left)
                        s += (s.empty() ? "" : ", ") + l;
                    return s;
                }();
            return {};
        }
    }

    std::string asEditorHolds(std::string& text)
    {
        // A UTF-8 byte order mark, which some editors on Windows write first, is no character of the text's.
        const bool mark = text.compare(0, 3, "\xEF\xBB\xBF") == 0;
        if (mark)
            text.erase(0, 3);
        const std::size_t nul = text.find('\0');            // sanitise reads the text to its first NUL
        const std::string_view kept = std::string_view(text).substr(0, nul);
        const int replaced = outsideAscii(kept);
        const bool lineEnds = kept.find('\r') != std::string_view::npos;
        if (!mark && replaced == 0 && !lineEnds && nul == std::string::npos)
            return {};
        text = funkgui::TextEditor::sanitise(text);
        std::string out;
        if (mark)
            out = "a byte order mark left out";
        if (lineEnds)
            out += std::string(out.empty() ? "" : "; ") + "CR LF line ends read as LF";
        if (replaced > 0)
            out += (out.empty() ? "" : "; ") + std::to_string(replaced) + (replaced == 1 ? " character" : " characters")
                 + " outside ASCII became '?', as the editor holds ASCII";
        if (nul != std::string::npos)
            out += std::string(out.empty() ? "" : "; ") + "what followed a NUL character was left out";
        return out;
    }

    std::string asEditorHolds(Sources& files)
    {
        std::string out;
        for (SourceFile& f : files)
            if (const std::string what = asEditorHolds(f.text); !what.empty())
                out += (out.empty() ? "" : "; ") + f.name + ": " + what;
        return out;
    }

    std::string ChatAgent::writeFileText(const juce::var& input, bool& isError)
    {
        const auto fail = [&](std::string why) {
            isError = true;
            return why;
        };
        const auto note = [this](std::string t) {
            const std::lock_guard<std::mutex> lock(mutex_);
            addEntry(ChatEntry::Kind::tool, std::move(t));
        };
        const auto has = [&](const char* k) { return !input.getProperty(k, juce::var()).isVoid(); };
        const bool sample = has("path");             // a sample: name, if given, is the sample's
        const int forms = (has("files") ? 1 : 0) + (has("from") ? 1 : 0) + (has("to") ? 1 : 0) + (sample ? 1 : 0);
        if (forms > 1 || (forms == 1 && (has("content") || (has("name") && !sample))))
            return fail("write_file takes one of: name and content, path (a sample, with its name if you like), files, "
                        "from or to");
        const auto findIn = [](const Draft& d, const std::string& n) {
            for (std::size_t i = 0; i < d.files.size(); ++i)
                if (d.files[i].name == n)
                    return static_cast<int>(i);
            return -1;
        };
        // An audio file's name is a sample's, never a program file's (dsp/Assets.h): its path adds it.
        const auto audioRefusal = [](const std::string& n) {
            return n + " names an audio file: give its path (path) to add it as a sample, not its content";
        };

        // ---- path: a sample (dsp/Assets.h), the audio file decoded here, on this thread (ChatHost::chatAddAsset) -----------
        if (sample)
        {
            const juce::var p = input.getProperty("path", juce::var()), n = input.getProperty("name", juce::var());
            if (!p.isString() || p.toString().trim().isEmpty() || (!n.isVoid() && !n.isString()))
                return fail(std::string("path is an audio file on ") + kThisMachine
                            + " (WAV, AIFF or FLAC), and name, if given, the sample's name");
            std::string done, why;
            setActivity("Adding a sample");
            if (!host_.chatAddAsset(p.toString().toStdString(), n.isString() ? n.toString().toStdString() : std::string(), done, why))
                return fail(why);
            note(std::string(1, static_cast<char>(std::tolower(static_cast<unsigned char>(done.front())))) + done.substr(1));
            return done + ". #pragma sample <field> \"<its name>\" reads it into a Sample field (sample.fm); "
                          "run_program to hear it.";
        }

        // ---- to: the editor's files, out to a folder of their own ------------------------------------------------------
        if (has("to"))
        {
            const juce::var toVar = input.getProperty("to", juce::var());
            const std::string to = juce::String(toVar.toString()).trim().toStdString();
            bool good = toVar.isString() && !to.empty() && to.size() <= kMaxFolderName && to[0] != '.';
            for (const char c : to)
                good = good && ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == ' ' || c == '_'
                                || c == '-' || c == '.');
            if (!good)
                return fail("to is the export's folder name: letters, digits, spaces, _, - and ., not starting with '.', at most "
                            + std::to_string(kMaxFolderName) + " characters (a name, not a path: it goes in the plugin's "
                              "Programs folder on " + kThisMachine + ")");
            const Draft d = host_.chatDraft();
            if (d.files.empty())
                return fail("The editor has no file to export.");
            // The program's files, then its samples (dsp/Assets.h: each file as it was added), as a project's source
            // export carries them; a write_file `from` of the folder brings the program's files back (a sample's path
            // adds one).
            struct Out
            {
                const std::string& name;
                const std::string& bytes;
                bool sample;
            };
            std::vector<Out> outs;
            for (const SourceFile& f : d.files)
                outs.push_back({ f.name, f.text, false });
            const Assets samples = host_.chatAssets();
            if (samples != nullptr)
                for (const std::shared_ptr<const assets::Asset>& a : samples->items)
                    outs.push_back({ a->name(), a->bytes(), true });
            // Two names that differ only in case are one file on this Mac's disk (APFS ignores case by default): the
            // second would replace the first.
            {
                std::map<std::string, std::string> seen;
                for (const Out& f : outs)
                    if (const auto [it, added] = seen.emplace(lowered(f.name), f.name); !added)
                        return fail(it->second + " and " + f.name + " differ only in case, which " + kCaseBlindDisk
                                    + " takes as one name: rename one (rename_file) and export again. Nothing was exported.");
            }
            const juce::File base = exportsFolder();
            if (!base.isDirectory() && !base.createDirectory().wasOk())
                return fail("Could not make the folder " + base.getFullPathName().toStdString() + ".");
            std::string stem = to;
            for (int k = 2; base.getChildFile(juce::String::fromUTF8(stem.c_str())).exists(); ++k)
                stem = to + " " + std::to_string(k);
            const juce::File dir = base.getChildFile(juce::String::fromUTF8(stem.c_str()));
            if (!dir.createDirectory().wasOk())
                return fail("Could not make the folder " + dir.getFullPathName().toStdString() + ".");
            std::string listed;
            for (const Out& f : outs)
            {
                const juce::File target = dir.getChildFile(juce::String::fromUTF8(f.name.c_str()));
                // Written whole beside (an empty file too), then moved in by a move that refuses a file there: another of
                // its name, as this disk compares names, is never replaced.
                const std::filesystem::path temp = files::besideFor(files::pathOf(target.getFullPathName().toStdString()));
                const juce::File tempFile(juce::String::fromUTF8(files::utf8Of(temp).c_str()));
                const bool there = target.exists();
                const bool wrote = !there && files::writeWhole(temp, f.bytes) && projectexport::place(tempFile, target, false);
                if (!wrote)
                {
                    dir.deleteRecursively();           // the folder this export made, and nothing else
                    return fail("Writing " + f.name + " into " + dir.getFullPathName().toStdString() + " failed ("
                                + (there ? "this disk holds a file of that name there already" : "is the disk full?")
                                + "): nothing was exported.");
                }
                const int lines = lineCount(f.bytes);
                listed += "\n- " + f.name + (f.sample ? " (a sample, " + assets::sizeText(f.bytes.size()) + ")"
                                                       : " (" + std::to_string(lines) + (lines == 1 ? " line)" : " lines)"));
            }
            const std::size_t sampled = outs.size() - d.files.size();
            note("exported the files to " + stem);
            return "Exported the editor's " + std::to_string(d.files.size()) + (d.files.size() == 1 ? " file" : " files")
                 + (sampled == 0 ? std::string() : " and the program's " + std::to_string(sampled) + (sampled == 1 ? " sample" : " samples"))
                 + " as they are now, on " + kThisMachine + " (the user can open them), to " + dir.getFullPathName().toStdString()
                 + (stem != to ? " (\"" + to + "\" was taken, and nothing is replaced)" : std::string()) + ":" + listed
                 + "\nIt changed nothing in the plugin.";
        }

        // ---- files and from: into the editor, as one change --------------------------------------------------------------
        if (has("files") || has("from"))
        {
            std::vector<Incoming> incoming;
            std::vector<std::string> left;
            std::string where;
            const bool fromDisk = has("from");
            if (fromDisk)
            {
                const juce::var f = input.getProperty("from", juce::var());
                if (!f.isString())
                    return fail(std::string("from is a path: a file or a folder on ") + kThisMachine + " that the user named");
                if (const std::string why = readFrom(f.toString().toStdString(), incoming, left, where); !why.empty())
                    return fail(where.empty() ? "Nothing was brought in: " + why : "From " + where + ": " + why);
            }
            else
            {
                const juce::Array<juce::var>* list = input.getProperty("files", juce::var()).getArray();
                if (list == nullptr || list->isEmpty() || list->size() > static_cast<int>(kMaxFiles))
                    return fail("files is a list of 1 to " + std::to_string(kMaxFiles) + " files, [{name, content}]");
                for (int k = 0; k < list->size(); ++k)
                {
                    const juce::var& e = list->getReference(k);
                    const juce::var n = e.getProperty("name", juce::var()), c = e.getProperty("content", juce::var());
                    if (!n.isString() || !c.isString())
                        return fail("files[" + std::to_string(k) + "] needs a name and the content");
                    incoming.push_back({ n.toString().toStdString(), c.toString().toStdString(), {} });
                    incoming.back().held = asEditorHolds(incoming.back().text);
                    if (assets::isAudioName(incoming.back().name))
                        return fail("files[" + std::to_string(k) + "]: " + audioRefusal(incoming.back().name) + ". Nothing was written");
                    if (!validFileName(incoming.back().name))
                        return fail("files[" + std::to_string(k) + "]: '" + incoming.back().name + "' cannot name a file: use "
                                    + nameRule() + ". Nothing was written");
                }
            }
            std::set<std::string> names;
            for (const Incoming& in : incoming)
                if (!names.insert(in.name).second)
                    return fail(in.name + " comes twice. Nothing was written");
            const Draft read = host_.chatDraft();
            Draft d = read;
            std::size_t added = 0;
            for (const Incoming& in : incoming)
                added += findIn(d, in.name) < 0 ? 1 : 0;
            if (d.files.size() + added > kMaxFiles)
                return fail("The editor would hold " + std::to_string(d.files.size() + added) + " files, past its "
                            + std::to_string(kMaxFiles) + ": delete some first. Nothing was written");
            std::string listed;
            int shown = -1;
            std::vector<std::pair<std::string, std::string>> written;   // name, text
            std::set<std::string> before;
            for (const SourceFile& f : d.files)
                before.insert(f.name);
            for (const Incoming& in : incoming)
            {
                int i = findIn(d, in.name);
                int kept = 0;
                std::string text = in.text;
                if (i < 0)
                {
                    d.files.push_back({ in.name, text });
                    i = static_cast<int>(d.files.size()) - 1;
                }
                else
                {
                    if (!fromDisk)
                        text = withOldDrawing(in.name, d.files[static_cast<std::size_t>(i)].text, in.text, kept);
                    d.files[static_cast<std::size_t>(i)].text = text;
                }
                if (shown < 0)
                    shown = i;
                written.emplace_back(in.name, text);
                const int lines = lineCount(text);
                listed += "\n- " + in.name + " (" + std::to_string(lines) + (lines == 1 ? " line" : " lines") + "; "
                        + (before.count(in.name) == 0 ? "new" : "replaced");
                if (kept > 0)
                    listed += "; kept the drawing's " + std::to_string(kept) + " *@ lines";
                if (!in.held.empty())
                    listed += "; " + in.held;
                listed += ")";
            }
            d.active = shown;
            setActivity(fromDisk ? "Bringing files in" : "Writing files");
            host_.chatSetDraft(d, read);
            std::string versions;
            {
                const std::lock_guard<std::mutex> lock(mutex_);
                for (const auto& [n, t] : written)
                {
                    if (!fromDisk)
                        markSeen(n, t);                // Claude wrote it; a file from disk goes whole with the next state
                    versions += (versions.empty() ? "" : ", ") + n + " " + keepVersion(n, t);
                }
            }
            std::string out;
            if (fromDisk)
            {
                note("brought in " + std::to_string(written.size()) + (written.size() == 1 ? " file" : " files") + " from "
                     + juce::File(juce::String::fromUTF8(where.c_str())).getFileName().toStdString());
                out = "Brought " + std::to_string(written.size()) + (written.size() == 1 ? " file" : " files") + " into the editor from "
                    + where + ", as one change the user can undo:" + listed;
                if (!left.empty())
                {
                    out += "\nLeft out:";
                    for (const std::string& l : left)
                        out += " " + l + ",";
                    out.back() = '.';
                    out += " (Only program files come in: " + std::string(kProgramFileKinds) + ".)";
                }
                out += "\nRead them before you edit them (read_file); call run_program to hear them.";
            }
            else
            {
                note("wrote " + std::to_string(written.size()) + " files");
                out = "Wrote " + std::to_string(written.size()) + " files as one change the user can undo:" + listed
                    + "\nA write does not play anything: call run_program after the files are ready.";
            }
            return out + "\nVersions: " + versions + ".";
        }

        // ---- name and content: one file written whole ------------------------------------------------------------------
        std::string file, content;
        {
            const juce::var n = input.getProperty("name", juce::var()), c = input.getProperty("content", juce::var());
            if (!n.isString() || !c.isString())
                return fail("write_file needs a name and the content (or a path, for a sample)");
            file = n.toString().toStdString();
            content = c.toString().toStdString();
        }
        const std::string held = asEditorHolds(content);
        if (assets::isAudioName(file))
            return fail(audioRefusal(file));
        if (!validFileName(file))
            return fail("'" + file + "' cannot name a file: use " + nameRule());
        const Draft read = host_.chatDraft();
        Draft d = read;
        int i = findIn(d, file);
        int keptLines = 0;
        if (i < 0)
        {
            if (d.files.size() >= kMaxFiles)
                return fail("The editor holds at most " + std::to_string(kMaxFiles) + " files; delete one first");
            d.files.push_back({ file, content });
            i = static_cast<int>(d.files.size()) - 1;
        }
        else
        {
            content = withOldDrawing(file, d.files[static_cast<std::size_t>(i)].text, content, keptLines);
            d.files[static_cast<std::size_t>(i)].text = content;
        }
        d.active = i;
        setActivity("Writing " + file);
        host_.chatSetDraft(d, read);
        std::string version;
        {
            const std::lock_guard<std::mutex> lock(mutex_);
            markSeen(file, content);
            version = keepVersion(file, content);
        }
        const int lines = lineCount(content);
        const std::string count = std::to_string(lines) + (lines == 1 ? " line" : " lines");
        note("wrote " + file + " (" + count + ")");
        std::string out = "Wrote " + file + " (" + count + (held.empty() ? "" : "; " + held) + "; version " + version + ").";
        if (keptLines > 0)
            out += " Kept the drawing's " + std::to_string(keptLines) + " *@ lines; send edit_circuit 'layout' to redraw it.";
        bool included = i == 0;
        for (const SourceFile& f : d.files)
            if (f.text.find("#include \"" + file + "\"") != std::string::npos)
                included = true;
        if (!included)
            out += " No file #includes it yet.";
        return out;
    }
}
