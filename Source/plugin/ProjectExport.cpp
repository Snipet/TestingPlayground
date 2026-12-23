// Source/plugin/ProjectExport.cpp: see ProjectExport.h.
#include "plugin/ProjectExport.h"

#include "Product.h"
#include "plugin/ChatAgent.h"
#include "plugin/EditorPort.h"
#include "plugin/FileReplace.h"
#include "plugin/XzDecode.h"
#include "text/Json.h"
#include "text/JuceText.h"

#include "fminus/Failure.h"

#include <juce_core/juce_core.h>

#include <algorithm>
#include <array>
#include <cerrno>
#include <cstdio>
#include <cstring>
#include <memory>
#include <string_view>
#include <system_error>

#if defined(__APPLE__)
#include <compression.h>
#endif
#if defined(_WIN32)
#include <windows.h>
#else
#include <fcntl.h>
#include <unistd.h>
#endif

namespace playground::projectexport
{
    namespace
    {
        constexpr const char* kSourceFormat = "funk-playground-source";
        constexpr const char* kProjectFormat = "funk-playground-project";
        constexpr int kSourceVersion = 1;
        constexpr std::size_t kMaxRaw = 256u * 1024u * 1024u;   // a package that says it holds more is no package
        constexpr juce::int64 kMaxFile = 128 * 1024 * 1024;   // its samples' files (ProjectStore.h) as they are

        constexpr std::array<uint32_t, 256> crcTable()
        {
            std::array<uint32_t, 256> t{};
            for (uint32_t i = 0; i < 256; ++i)
            {
                uint32_t c = i;
                for (int k = 0; k < 8; ++k)
                    c = (c & 1u) != 0u ? 0xEDB88320u ^ (c >> 1) : c >> 1;
                t[i] = c;
            }
            return t;
        }
        constexpr std::array<uint32_t, 256> kCrc = crcTable();

        juce::String str(const std::string& s) { return juceText(s); }

        void fail(std::string* why, const std::string& what)
        {
            if (why != nullptr)
                *why = what;
        }

        std::string kindName() { return product::kIsInstrument ? "instrument" : "effect"; }
        std::string when(int64_t ms) { return juce::Time(static_cast<juce::int64>(ms)).formatted("%Y-%m-%d %H:%M").toStdString(); }

        std::string joined(const std::vector<std::string>& v)
        {
            std::string out;
            for (const std::string& s : v)
                out += (out.empty() ? "" : ", ") + s;
            return out;
        }

        std::string number(float v)
        {
            juce::String s(static_cast<double>(v), 4);
            while (s.containsChar('.') && (s.endsWithChar('0') || s.endsWithChar('.')))
                s = s.dropLastCharacters(1);
            return s.toStdString();
        }

        std::filesystem::path pathOf(const juce::File& f) { return files::pathOf(f.getFullPathName().toStdString()); }

        // Written whole beside (FileReplace.h's writeWhole), then moved over (place: over a file there only when
        // `replace`): the file is never half written.
        bool writeFile(const juce::File& to, const void* data, std::size_t size, std::string* why, bool replace = true)
        {
            const juce::File dir = to.getParentDirectory();
            if (!dir.isDirectory() && !dir.createDirectory())
            {
                fail(why, "cannot make the folder " + dir.getFullPathName().toStdString());
                return false;
            }
            const juce::File temp = dir.getChildFile("." + to.getFileName() + ".writing");
            if (!files::writeWhole(pathOf(temp), std::string_view(static_cast<const char*>(data), size)))
            {
                fail(why, "cannot write " + to.getFullPathName().toStdString() + " (is the disk full?)");
                return false;
            }
            failure::at("export");                           // (probes: a throw with the temporary written)
            if (!place(temp, to, replace, why))
            {
                temp.deleteFile();
                return false;
            }
            return true;
        }

        // A name the source zip's folder keeps for itself, case aside (the Mac's and Windows' disks tell no case apart).
        bool zipsOwn(const std::string& name)
        {
            for (const char* own : { "README.md", "project.json", "samples", "versions" })
                if (projectstore::sameName(name, own))
                    return true;
            return false;
        }

        // `apart`: the newest version's files are in versions/v<N>/ too (sourceBytes).
        std::string readme(const projectstore::Project& p, int versions, bool apart)
        {
            const projectstore::Version& v = p.latest();
            const projectstore::Info& in = p.info;
            std::string s = "# " + p.name + "\n\n" + (in.description.empty() ? std::string("No description yet.") : in.description) + "\n\n";
            s += "| | |\n|---|---|\n";
            s += "| Plugin | " + std::string(product::kName) + " (an " + kindName() + ") |\n";
            if (!in.category.empty())
                s += "| Category | " + in.category + " |\n";
            if (!in.genres.empty())
                s += "| Genres | " + joined(in.genres) + " |\n";
            if (!in.tags.empty())
                s += "| Tags | " + joined(in.tags) + " |\n";
            if (!in.author.empty())
                s += "| Author | " + in.author + " |\n";
            s += "| Version | v" + std::to_string(v.number) + ", saved " + when(v.savedMs) + " (" + std::to_string(versions)
               + (versions == 1 ? " version" : " versions") + " in this zip) |\n";
            s += "| Exported | " + when(juce::Time::currentTimeMillis()) + " |\n\n";
            s += "## Files\n\nFMinus source, the program first ("
               + (apart ? "in `versions/v" + std::to_string(v.number) + "/`, as one has a name this folder keeps for itself"
                        : std::string("the folder's own copies are the newest version's"))
               + "):\n\n";
            for (const SourceFile& f : v.files)
                s += "- `" + f.name + "`\n";
            if (!v.samples.empty())
            {
                s += "\n## Samples\n\nThe audio files the program reads (`#pragma sample`), in `samples/`:\n\n";
                for (const projectstore::SampleRef& r : v.samples)
                    s += "- `" + r.name + "`\n";
            }
            if (!p.presets.empty())
            {
                s += "\n## Presets\n\nDial settings for the program:\n\n";
                for (const projectstore::Preset& pr : p.presets)
                {
                    std::string dials;
                    for (const projectstore::Dial& d : pr.dials)
                        dials += (dials.empty() ? "" : ", ") + d.name + " " + number(d.value);
                    s += "- **" + pr.name + "**" + (pr.from > 0 ? " (from v" + std::to_string(pr.from) + ")" : std::string()) + ": " + dials + "\n";
                }
            }
            if (versions > 1)
            {
                s += "\n## Versions\n\nThe newest first; each older one's files are in `versions/v<N>/`:\n\n";
                for (auto it = p.versions.rbegin(); it != p.versions.rend(); ++it)
                    s += "- v" + std::to_string(it->number) + ", " + when(it->savedMs) + ": " + it->note + "\n";
            }
            s += "\n## Open it again\n\nIn " + std::string(product::kName) + ": PROJECTS, Import..., and choose this .zip. `project.json` "
                 "keeps the dials, the presets and every version's place.\n";
            s += "\nThe project's chats with Claude are not in this zip: they stay on the computer they were had on.\n";
            return s;
        }
    }

    uint32_t crc32(const void* data, std::size_t size)
    {
        uint32_t c = 0xFFFFFFFFu;
        const auto* b = static_cast<const uint8_t*>(data);
        for (std::size_t i = 0; i < size; ++i)
            c = kCrc[(c ^ b[i]) & 0xFFu] ^ (c >> 8);
        return c ^ 0xFFFFFFFFu;
    }

    std::vector<uint8_t> compress(const std::string& raw, Method& method)
    {
        method = Method::stored;
        if (raw.empty())
            return {};
#if defined(__APPLE__)
        {
            std::vector<uint8_t> out(raw.size() + raw.size() / 8 + 4096);
            const std::size_t n = compression_encode_buffer(out.data(), out.size(), reinterpret_cast<const uint8_t*>(raw.data()),
                                                            raw.size(), nullptr, COMPRESSION_LZMA);
            if (n > 0)
            {
                out.resize(n);
                method = Method::xz;
                return out;
            }
        }
#endif
        juce::MemoryOutputStream mem;
        {
            juce::GZIPCompressorOutputStream z(mem, 9);
            z.write(raw.data(), raw.size());
            z.flush();
        }
        method = Method::zlib;
        const auto* d = static_cast<const uint8_t*>(mem.getData());
        return { d, d + mem.getDataSize() };
    }

    std::optional<std::string> decompress(const uint8_t* data, std::size_t size, Method method, std::size_t rawSize, std::string* why)
    {
        if (rawSize > kMaxRaw)
        {
            fail(why, "it says it holds more than a project can");
            return std::nullopt;
        }
        std::string out;
        switch (method)
        {
            case Method::stored:
                out.assign(reinterpret_cast<const char*>(data), size);
                break;
            case Method::zlib:
            {
                juce::MemoryInputStream in(data, size, false);
                juce::GZIPDecompressorInputStream z(&in, false, juce::GZIPDecompressorInputStream::zlibFormat);
                juce::MemoryOutputStream mem;
                mem.writeFromInputStream(z, static_cast<juce::int64>(rawSize) + 1);
                out.assign(static_cast<const char*>(mem.getData()), mem.getDataSize());
                break;
            }
            case Method::xz:
#if defined(__APPLE__)
                // Apple's decoder, as its encoder wrote it (plugin.export holds XzDecode to the same bytes).
                out.assign(rawSize, '\0');
                if (rawSize > 0
                    && compression_decode_buffer(reinterpret_cast<uint8_t*>(out.data()), rawSize, data, size, nullptr, COMPRESSION_LZMA)
                           != rawSize)
                    out.clear();
                break;
#else
                // XZ Embedded (plugin/XzDecode.h), into a buffer of exactly the header's size.
                out.assign(rawSize, '\0');
                if (!xzdecode::decode(data, size, reinterpret_cast<uint8_t*>(out.data()), rawSize, why))
                    return std::nullopt;
                break;
#endif
        }
        if (out.size() != rawSize)
        {
            fail(why, "it is damaged (its contents are not the size its header says)");
            return std::nullopt;
        }
        return out;
    }

    bool packageBytes(const projectstore::Project& p, bool allVersions, std::vector<uint8_t>& file, Result& out, std::string*)
    {
        projectstore::Project q = p;
        q.id.clear();                                    // this Mac's: its chats stay here (ProjectExport.h)
        q.lastNumber = 0;
        if (!allVersions)
        {
            q.versions = { p.latest() };
            std::vector<projectstore::SampleFile> going;   // only the sample files the version that goes names
            for (const projectstore::SampleRef& r : p.latest().samples)
                if (const projectstore::SampleFile* f = p.sample(r.hash);
                    f != nullptr && std::none_of(going.begin(), going.end(), [&](const auto& g) { return g.hash == r.hash; }))
                    going.push_back(*f);
            q.samples = std::move(going);
        }
        const std::string json = projectstore::toJson(q);
        Method method = Method::stored;
        const std::vector<uint8_t> body = compress(json, method);
        file.assign(kHeaderBytes + body.size(), 0);
        std::memcpy(file.data(), "FMPK", 4);
        file[4] = static_cast<uint8_t>(kPackageFormat);
        file[5] = static_cast<uint8_t>(method);
        const uint64_t size = json.size();
        for (int i = 0; i < 8; ++i)
            file[static_cast<std::size_t>(8 + i)] = static_cast<uint8_t>(size >> (8 * i));
        const uint32_t crc = crc32(json.data(), json.size());
        for (int i = 0; i < 4; ++i)
            file[static_cast<std::size_t>(16 + i)] = static_cast<uint8_t>(crc >> (8 * i));
        std::copy(body.begin(), body.end(), file.begin() + kHeaderBytes);
        out = { static_cast<int64_t>(file.size()), static_cast<int64_t>(json.size()), method, static_cast<int>(q.versions.size()) };
        return true;
    }

    bool writePackage(const projectstore::Project& p, bool allVersions, const juce::File& to, Result& out, std::string* why,
                      bool replace)
    {
        std::vector<uint8_t> file;
        Result r;
        if (!packageBytes(p, allVersions, file, r, why) || !writeFile(to, file.data(), file.size(), why, replace))
            return false;
        out = r;
        return true;
    }

    bool sourceBytes(const projectstore::Project& p, bool allVersions, std::vector<uint8_t>& bytes, Result& out, std::string* why)
    {
        std::string root = offDevice(p.name);            // the zip's folder, one every system can make: no '.' at its end
        while (root.size() > 1 && root.back() == '.')
            root.pop_back();
        juce::ZipFile::Builder zip;
        int64_t raw = 0;
        const auto add = [&](const std::string& path, const std::string& text, int64_t ms, int level = 9) {
            raw += static_cast<int64_t>(text.size());
            zip.addEntry(new juce::MemoryInputStream(text.data(), text.size(), true), level, str(root + "/" + path),
                         juce::Time(static_cast<juce::int64>(ms)));
        };
        // The manifest: the project's JSON, each version's files by name only, and where they are; never its id.
        projectstore::Project q = p;
        q.id.clear();
        q.lastNumber = 0;
        if (!allVersions)
            q.versions = { p.latest() };
        // Its sample files (ProjectStore.h), each once in samples/ under the name its newest version naming it gives it
        // (a name two files would have: the older's hash before it), and only those the versions that go name.
        std::vector<std::pair<std::string, std::string>> sampleFiles;   // hash, path
        for (auto v = q.versions.rbegin(); v != q.versions.rend(); ++v)
            for (const projectstore::SampleRef& r : v->samples)
                if (q.sample(r.hash) != nullptr
                    && std::none_of(sampleFiles.begin(), sampleFiles.end(), [&](const auto& e) { return e.first == r.hash; }))
                {
                    std::string path = "samples/" + r.name;
                    if (std::any_of(sampleFiles.begin(), sampleFiles.end(), [&](const auto& e) { return e.second == path; }))
                        path = "samples/" + r.hash + "-" + r.name;
                    sampleFiles.emplace_back(r.hash, path);
                }
        {
            std::vector<projectstore::SampleFile> going;
            for (const auto& [hash, path] : sampleFiles)
                going.push_back(*q.sample(hash));
            q.samples = std::move(going);
        }
        juce::var manifest = juce::JSON::parse(str(projectstore::toJson(q)));
        juce::DynamicObject* m = manifest.getDynamicObject();
        if (m == nullptr)
        {
            fail(why, "cannot describe the project");
            return false;
        }
        m->setProperty("format", kSourceFormat);
        m->setProperty("version", kSourceVersion);
        m->setProperty("exported", static_cast<juce::int64>(juce::Time::currentTimeMillis()));
        // The newest version's files go at the top, each older one's in versions/v<N>/: the newest's there too when one of
        // them has a name the folder keeps for itself, so that no two entries have one name.
        const int newest = p.latest().number;
        const std::vector<SourceFile>& newestFiles = p.latest().files;
        const bool apart = std::any_of(newestFiles.begin(), newestFiles.end(), [](const SourceFile& f) { return zipsOwn(f.name); });
        const auto folderOf = [&](int n) { return n == newest && !apart ? std::string() : "versions/v" + std::to_string(n); };
        if (juce::Array<juce::var>* versions = manifest["versions"].getArray())
            for (juce::var& v : *versions)
            {
                v.getDynamicObject()->setProperty("folder", str(folderOf(static_cast<int>(v["number"]))));
                if (juce::Array<juce::var>* files = v["files"].getArray())
                    for (juce::var& f : *files)
                        f.getDynamicObject()->removeProperty("text");
            }
        if (juce::Array<juce::var>* files = manifest["sampleFiles"].getArray())
            for (juce::var& f : *files)
            {
                f.getDynamicObject()->removeProperty("data");
                for (const auto& [hash, path] : sampleFiles)
                    if (f["hash"].toString().toStdString() == hash)
                        f.getDynamicObject()->setProperty("file", str(path));
            }
        add("README.md", readme(q, static_cast<int>(q.versions.size()), apart), juce::Time::currentTimeMillis());
        add("project.json", (juce::JSON::toString(manifest, false) + "\n").toStdString(), juce::Time::currentTimeMillis());
        for (const projectstore::Version& v : q.versions)
        {
            const std::string folder = folderOf(v.number);
            for (const SourceFile& f : v.files)
                add((folder.empty() ? folder : folder + "/") + f.name, f.text, v.savedMs);
        }
        for (const auto& [hash, path] : sampleFiles)
            add(path, q.sample(hash)->bytes, p.latest().savedMs, 0);   // audio: stored, as deflate gains it little
        juce::MemoryOutputStream mem;
        if (!zip.writeToStream(mem, nullptr))
        {
            fail(why, "cannot make the zip");
            return false;
        }
        const auto* d = static_cast<const uint8_t*>(mem.getData());
        bytes.assign(d, d + mem.getDataSize());
        out = { static_cast<int64_t>(mem.getDataSize()), raw, Method::zlib, static_cast<int>(q.versions.size()) };
        return true;
    }

    bool writeSource(const projectstore::Project& p, bool allVersions, const juce::File& to, Result& out, std::string* why,
                     bool replace)
    {
        std::vector<uint8_t> bytes;
        Result r;
        if (!sourceBytes(p, allVersions, bytes, r, why) || !writeFile(to, bytes.data(), bytes.size(), why, replace))
            return false;
        out = r;
        return true;
    }

    namespace
    {
        // An entry of a zip whole, taken off `room`, the bytes its reader still takes (an entry counts each time it is
        // read): false when there is none, or it does not read, or it holds more (`room` then below 0). The sizes a zip
        // declares are its own word, and a few KB can inflate to gigabytes.
        bool readEntry(juce::ZipFile& zip, int index, juce::int64& room, juce::MemoryBlock& data)
        {
            const std::unique_ptr<juce::InputStream> in(index >= 0 ? zip.createStreamForEntry(index) : nullptr);
            if (in == nullptr)
                return false;
            juce::MemoryOutputStream out(data, false);
            char block[16384];
            for (int n = 0; (n = in->read(block, static_cast<int>(sizeof block))) > 0;)
            {
                room -= n;
                if (room < 0 || !out.write(block, static_cast<std::size_t>(n)))
                    return false;
            }
            return true;
        }

        // One export's bytes (a .fmpack's or a source .zip's), `label` its file's name and `stem` the name it falls
        // back on; `room` what it may hold (readEntry's). `held` gets what the editor's rule changed in its files.
        std::optional<projectstore::Project> readBytes(const juce::MemoryBlock& bytes, const std::string& label, const std::string& stem,
                                                       juce::int64& room, std::string& held, std::string* why)
        {
            const auto tooMuch = [&] {
                fail(why, label + " holds more than a project can");
                return std::nullopt;
            };
            if (bytes.getSize() < 4)
            {
                fail(why, "cannot read " + label);
                return std::nullopt;
            }
            const auto* b = static_cast<const uint8_t*>(bytes.getData());
            const auto named = [&](const std::string& json) -> std::optional<projectstore::Project> {
                if (static_cast<juce::int64>(json.size()) > kMaxFile)
                    return tooMuch();
                int values = 0;
                std::optional<projectstore::Project> p = projectstore::fromJson(json, stem, why, &values);
                // Its values take time and memory however few its bytes: they count as the bytes a project of ours has for
                // so many, so that a bundle of small dense ones is no more work than one of large ones.
                room -= std::max<juce::int64>(0, values * kMaxFile / json::kMaxValues - static_cast<juce::int64>(json.size()));
                if (!p)
                    return p;
                if (!p->writtenAs.empty())
                    p->name = projectstore::tidyName(p->writtenAs);   // the name in its JSON, before its file's
                // Its files as the editor holds them (ChatAgent.h), so that the versions, the draft and the tabs are one
                // text and an edit elsewhere changes none of them.
                for (auto v = p->versions.rbegin(); v != p->versions.rend(); ++v)
                    if (const std::string what = asEditorHolds(v->files); held.empty())
                        held = what;
                return p;
            };
            if (std::memcmp(b, "FMPK", 4) == 0)
            {
                if (bytes.getSize() < static_cast<std::size_t>(kHeaderBytes))
                {
                    fail(why, label + " is damaged (its header is cut short)");
                    return std::nullopt;
                }
                if (b[4] > kPackageFormat)
                {
                    fail(why, label + " is from a newer version of the plugin");
                    return std::nullopt;
                }
                if (b[5] > static_cast<uint8_t>(Method::xz))
                {
                    fail(why, label + " is compressed in a way this plugin does not know");
                    return std::nullopt;
                }
                uint64_t size = 0;
                for (int i = 0; i < 8; ++i)
                    size |= static_cast<uint64_t>(b[8 + i]) << (8 * i);
                uint32_t crc = 0;
                for (int i = 0; i < 4; ++i)
                    crc |= static_cast<uint32_t>(b[16 + i]) << (8 * i);
                if (size > static_cast<uint64_t>(std::max<juce::int64>(0, room)))
                    return tooMuch();
                room -= static_cast<juce::int64>(size);
                std::string what;
                const std::optional<std::string> json = decompress(b + kHeaderBytes, bytes.getSize() - kHeaderBytes, static_cast<Method>(b[5]),
                                                                   static_cast<std::size_t>(std::min<uint64_t>(size, kMaxRaw + 1)), &what);
                if (!json)
                {
                    fail(why, label + ": " + what);
                    return std::nullopt;
                }
                if (crc32(json->data(), json->size()) != crc)
                {
                    fail(why, label + " is damaged (its check does not match)");
                    return std::nullopt;
                }
                return named(*json);
            }
            if (b[0] != 'P' || b[1] != 'K')
            {
                fail(why, label + " is neither a package (.fmpack) nor a zip");
                return std::nullopt;
            }
            // A zip: the manifest in its folder, each version's files beside it.
            juce::MemoryInputStream zipIn(bytes, false);
            juce::ZipFile zip(zipIn);
            int at = -1;
            juce::String folder;
            for (int i = 0; i < zip.getNumEntries(); ++i)
            {
                const juce::String n = zip.getEntry(i)->filename;
                if (n.endsWith("/project.json") && n.upToLastOccurrenceOf("/", false, false).indexOfChar('/') < 0)
                {
                    at = i;
                    folder = n.upToLastOccurrenceOf("/", true, false);
                    break;
                }
            }
            if (at < 0)
            {
                fail(why, label + " is not a project's zip (it has no project.json)");
                return std::nullopt;
            }
            const auto text = [&](const juce::String& path) -> std::optional<std::string> {
                juce::MemoryBlock data;
                if (!readEntry(zip, zip.getIndexOfFileName(path), room, data))
                    return std::nullopt;
                return juce::String::createStringFromData(data.getData(), static_cast<int>(data.getSize())).toStdString();
            };
            juce::MemoryBlock described;
            (void)readEntry(zip, at, room, described);
            if (room < 0)
                return tooMuch();
            // In UTF-8, or in UTF-16 when its byte order mark says so (another editor's save); other bytes are no JSON's.
            const std::string_view written(static_cast<const char*>(described.getData()), described.getSize());
            if (!isUtf8(written) && !written.starts_with("\xFF\xFE") && !written.starts_with("\xFE\xFF"))
            {
                fail(why, label + "'s project.json is damaged (it holds bytes that are no text)");
                return std::nullopt;
            }
            juce::var manifest = json::parse(juce::String::createStringFromData(described.getData(), static_cast<int>(described.getSize())));
            if (!manifest.isObject() || manifest["format"].toString() != kSourceFormat)
            {
                fail(why, label + "'s project.json is not a project's (or it is damaged)");
                return std::nullopt;
            }
            if (json::intOf(manifest["version"]) > kSourceVersion)
            {
                fail(why, label + " is from a newer version of the plugin");
                return std::nullopt;
            }
            // What it lists, at most what a project keeps: a name costs a few bytes here and an entry each time.
            constexpr std::size_t kMaxListed = static_cast<std::size_t>(projectstore::kMaxVersions) * kMaxFiles;
            const auto tooMany = [&] {
                fail(why, label + "'s project.json lists more files than a project has");
                return std::nullopt;
            };
            std::size_t listed = 0;
            if (juce::Array<juce::var>* versions = manifest["versions"].getArray())
                for (juce::var& v : *versions)
                {
                    juce::String place = v["folder"].toString();
                    if (place.isNotEmpty() && !place.endsWithChar('/'))
                        place += "/";
                    std::string changed;
                    if (juce::Array<juce::var>* files = v["files"].getArray())
                    {
                        listed += static_cast<std::size_t>(files->size());
                        if (files->size() > static_cast<int>(kMaxFiles) || listed > kMaxListed)
                            return tooMany();
                        for (juce::var& f : *files)
                        {
                            if (!f.isObject())
                            {
                                fail(why, label + "'s project.json is damaged (it lists a file that is none)");
                                return std::nullopt;
                            }
                            std::optional<std::string> t = text(folder + place + f["name"].toString());
                            if (room < 0)
                                return tooMuch();
                            if (!t)
                            {
                                fail(why, label + " lacks " + (folder + place + f["name"].toString()).toStdString());
                                return std::nullopt;
                            }
                            // As the editor holds it from here on: in the JSON a control character would be six bytes. A
                            // quote, a backslash, a tab and a line end are two there, the second counted here.
                            Sources one{ { f["name"].toString().toStdString(), std::move(*t) } };
                            if (const std::string what = asEditorHolds(one); !what.empty())
                                changed += (changed.empty() ? "" : "; ") + what;
                            const std::string& kept = one[0].text;
                            room -= std::count_if(kept.begin(), kept.end(), [](char c) { return c == '"' || c == '\\' || c == '\t' || c == '\n'; });
                            if (room < 0)
                                return tooMuch();
                            f.getDynamicObject()->setProperty("text", str(kept));
                        }
                    }
                    if (!changed.empty())
                        held = changed;                  // the newest version's to have any: they are listed oldest first
                }
            // Its sample files, each from the file the manifest names (one it lacks, or damaged, is left out: the versions
            // naming it then say so when opened).
            if (juce::Array<juce::var>* files = manifest["sampleFiles"].getArray())
            {
                if (static_cast<std::size_t>(files->size()) > kMaxListed)
                    return tooMany();
                for (juce::var& f : *files)
                {
                    if (!f.isObject())
                        continue;
                    juce::MemoryBlock data;
                    if (!readEntry(zip, zip.getIndexOfFileName(folder + f["file"].toString()), room, data))
                        data.reset();
                    if (room < 0)
                        return tooMuch();
                    f.getDynamicObject()->setProperty("data", juce::Base64::toBase64(data.getData(), data.getSize()));
                    f.getDynamicObject()->removeProperty("file");
                }
            }
            manifest.getDynamicObject()->setProperty("format", kProjectFormat);
            manifest.getDynamicObject()->setProperty("version", 1);
            const std::string json = juce::JSON::toString(manifest, true).toStdString();   // on one line: no indents to hold
            manifest = juce::var();                      // the texts are in `json` now
            return named(json);
        }
    }

    std::optional<projectstore::Project> read(const juce::File& from, std::string* why, std::string* held)
    {
        const std::string label = from.getFileName().toStdString();
        if (!from.existsAsFile())
        {
            fail(why, "there is no file " + from.getFullPathName().toStdString());
            return std::nullopt;
        }
        if (isBundle(from))
        {
            fail(why, label + " is a bundle of several projects: import it whole (each comes in as a project)");
            return std::nullopt;
        }
        if (from.getSize() > kMaxFile)
        {
            fail(why, label + " is too large to be a project");
            return std::nullopt;
        }
        juce::MemoryBlock bytes;
        if (!from.loadFileAsData(bytes))
        {
            fail(why, "cannot read " + label);
            return std::nullopt;
        }
        juce::int64 room = kMaxFile;
        std::string changed;
        std::optional<projectstore::Project> p = readBytes(bytes, label, from.getFileNameWithoutExtension().toStdString(), room, changed, why);
        if (held != nullptr)
            *held = changed;
        return p;
    }

    bool place(const juce::File& temp, const juce::File& to, bool replace, std::string* why)
    {
        const std::string target = to.getFullPathName().toStdString();
        if (replace)
        {
            std::error_code ec;
            if (files::replace(pathOf(temp), pathOf(to), ec))
                return true;
            fail(why, "cannot replace " + target);
            return false;
        }
        const auto taken = [&] {
            fail(why, target + " is there already (made meanwhile): it is left as it is");
            return false;
        };
#if defined(_WIN32)
        // Without MOVEFILE_REPLACE_EXISTING a file there fails the move; a temporary a scanner has open for a moment is
        // waited for (FileReplace.h).
        std::error_code ec;
        if (files::moveFile(pathOf(temp), pathOf(to), 0, ec))
            return true;
        if (ec.value() == ERROR_ALREADY_EXISTS || ec.value() == ERROR_FILE_EXISTS)
            return taken();
        fail(why, "cannot write " + target);
        return false;
#else
        const char* from = temp.getFullPathName().toRawUTF8();
        const std::string toPath = target;
        // One step that refuses a file there: renameat2's RENAME_NOREPLACE (Linux), renamex_np's RENAME_EXCL (macOS);
        // where the file system takes neither, a hard link (which refuses one too), then the temporary unlinked.
#if defined(__APPLE__)
        if (renamex_np(from, toPath.c_str(), RENAME_EXCL) == 0)
            return true;
#elif defined(RENAME_NOREPLACE)
        if (renameat2(AT_FDCWD, from, AT_FDCWD, toPath.c_str(), RENAME_NOREPLACE) == 0)
            return true;
#else
        errno = EINVAL;
#endif
        if (errno == EEXIST)
            return taken();
        if (::link(from, toPath.c_str()) == 0)
        {
            ::unlink(from);
            return true;
        }
        if (errno == EEXIST)
            return taken();
        // A file system with no hard links either (FAT): looked at, then moved; the one way a file made in between is
        // replaced.
        if (to.exists())
            return taken();
        if (std::rename(from, toPath.c_str()) == 0)
            return true;
        fail(why, "cannot write " + target);
        return false;
#endif
    }

    std::vector<std::string> bundleNames(const std::vector<std::string>& names, bool package)
    {
        std::vector<std::string> out;
        const std::string ext = package ? kPackageExtension : kSourceExtension;
        for (const std::string& n : names)
        {
            std::string base = offDevice(projectstore::tidyName(ownName(n)));
            if (base.empty())
                base = "Project";
            std::string file = base + ext;
            for (int k = 2; std::any_of(out.begin(), out.end(), [&](const std::string& o) { return projectstore::sameName(o, file); })
                            || projectstore::sameName(file, kBundleManifest);
                 ++k)
                file = base + " " + std::to_string(k) + ext;
            out.push_back(file);
        }
        return out;
    }

    namespace
    {
        // A zip of stored entries (each export is compressed already), written as it goes: each entry's local header
        // and bytes, then the central directory. Names in UTF-8 (bit 11). At most 4 GB in all (no zip64): a bundle is
        // kMaxBundleBytes of project files at most, and an export is no larger than its project's file but for a
        // source zip's README.
        class StoredZip
        {
        public:
            explicit StoredZip(juce::OutputStream& out) : out_(out)
            {
                const juce::Time t = juce::Time::getCurrentTime();
                time_ = static_cast<uint16_t>((t.getHours() << 11) | (t.getMinutes() << 5) | (t.getSeconds() / 2));
                date_ = static_cast<uint16_t>(((std::max(1980, t.getYear()) - 1980) << 9) | ((t.getMonth() + 1) << 5) | t.getDayOfMonth());
            }

            bool add(const std::string& name, const uint8_t* data, std::size_t size, std::string* why)
            {
                const uint64_t at = static_cast<uint64_t>(out_.getPosition());
                if (at + size + name.size() + 64 > 0xFFFFFFFFull || size > 0xFFFFFFFFull)
                {
                    fail(why, "the bundle would be larger than 4 GB");
                    return false;
                }
                Entry e{ name, crc32(data, size), static_cast<uint32_t>(size), static_cast<uint32_t>(at) };
                bool ok = u32(0x04034b50) && u16(20) && u16(0x0800) && u16(0) && u16(time_) && u16(date_) && u32(e.crc)
                          && u32(e.size) && u32(e.size) && u16(static_cast<uint16_t>(name.size())) && u16(0)
                          && out_.write(name.data(), name.size()) && (size == 0 || out_.write(data, size));
                entries_.push_back(std::move(e));
                if (!ok)
                    fail(why, "cannot write the bundle");
                return ok;
            }

            bool finish(std::string* why)
            {
                const uint64_t start = static_cast<uint64_t>(out_.getPosition());
                bool ok = true;
                for (const Entry& e : entries_)
                    ok = ok && u32(0x02014b50) && u16(20) && u16(20) && u16(0x0800) && u16(0) && u16(time_) && u16(date_)
                         && u32(e.crc) && u32(e.size) && u32(e.size) && u16(static_cast<uint16_t>(e.name.size())) && u16(0)
                         && u16(0) && u16(0) && u16(0) && u32(0) && u32(e.offset) && out_.write(e.name.data(), e.name.size());
                const uint64_t end = static_cast<uint64_t>(out_.getPosition());
                if (end > 0xFFFFFFFFull)
                    ok = false;
                ok = ok && u32(0x06054b50) && u16(0) && u16(0) && u16(static_cast<uint16_t>(entries_.size()))
                     && u16(static_cast<uint16_t>(entries_.size())) && u32(static_cast<uint32_t>(end - start))
                     && u32(static_cast<uint32_t>(start)) && u16(0);
                out_.flush();
                if (!ok)
                    fail(why, "cannot write the bundle");
                return ok;
            }

        private:
            struct Entry
            {
                std::string name;
                uint32_t crc = 0, size = 0, offset = 0;
            };
            bool u16(uint16_t v) { return out_.writeShort(static_cast<short>(v)); }
            bool u32(uint32_t v) { return out_.writeInt(static_cast<int>(v)); }

            juce::OutputStream& out_;
            std::vector<Entry> entries_;
            uint16_t time_ = 0, date_ = 0;
        };
    }

    bool writeBundle(const std::vector<std::string>& names, const Loader& load, bool package, bool allVersions, const juce::File& to,
                     bool replace, const BundleProgress& progress, BundleResult& out, std::string* why)
    {
        out = {};
        const auto cancelled = [&] { return progress.cancelled && progress.cancelled(); };
        if (names.empty())
        {
            fail(why, "there is no project to export");
            return false;
        }
        if (static_cast<int>(names.size()) > kMaxBundleProjects)
        {
            fail(why, std::to_string(names.size()) + " projects are more than one bundle takes (" + std::to_string(kMaxBundleProjects) + ")");
            return false;
        }
        const juce::File dir = to.getParentDirectory();
        if (!dir.isDirectory() && !dir.createDirectory())
        {
            fail(why, "cannot make the folder " + dir.getFullPathName().toStdString());
            return false;
        }
        const juce::File temp = dir.getChildFile("." + to.getFileName() + ".writing");
        bool ok = true;
        juce::int64 written = 0;
        {
            temp.deleteFile();
            juce::FileOutputStream stream(temp);
            if (!stream.openedOk())
            {
                fail(why, "cannot write " + to.getFullPathName().toStdString());
                return false;
            }
            StoredZip zip(stream);
            const std::vector<std::string> files = bundleNames(names, package);
            juce::Array<juce::var> listed;
            int64_t raw = 0;
            for (std::size_t i = 0; i < names.size() && ok; ++i)
            {
                if (cancelled())
                {
                    out.cancelled = true;
                    ok = false;
                    break;
                }
                std::string whyNot;
                std::optional<projectstore::Project> p = load(names[i], &whyNot);
                std::vector<uint8_t> bytes;
                Result r;
                if (p)
                {
                    p->name = ownName(p->name);          // a factory project's: its own name, as a single export
                    if (!(package ? packageBytes(*p, allVersions, bytes, r, &whyNot) : sourceBytes(*p, allVersions, bytes, r, &whyNot)))
                        p.reset();
                }
                if (p)
                {
                    if (!zip.add(files[i], bytes.data(), bytes.size(), why))
                    {
                        ok = false;
                        break;
                    }
                    auto* o = new juce::DynamicObject();
                    o->setProperty("name", str(p->name));
                    o->setProperty("file", str(files[i]));
                    listed.add(juce::var(o));
                    ++out.projects;
                    out.file.versions += r.versions;
                    raw += r.raw;
                }
                else
                    out.failed.push_back(ownName(names[i]) + ": " + whyNot);
                if (progress.step)
                    progress.step(names[i], p.has_value(), whyNot);
            }
            if (ok && out.projects == 0)
            {
                fail(why, out.failed.empty() ? std::string("no project was exported") : out.failed.front());
                ok = false;
            }
            if (ok)
            {
                auto* m = new juce::DynamicObject();
                m->setProperty("format", kBundleFormat);
                m->setProperty("version", kBundleVersion);
                m->setProperty("plugin", product::kName);
                m->setProperty("kind", str(kindName()));
                m->setProperty("projects", listed);
                const std::string json = (juce::JSON::toString(juce::var(m), false) + "\n").toStdString();
                ok = zip.add(kBundleManifest, reinterpret_cast<const uint8_t*>(json.data()), json.size(), why) && zip.finish(why);
                raw += static_cast<int64_t>(json.size());
            }
            out.file.raw = raw;
            out.file.method = Method::stored;
            written = stream.getStatus().wasOk() ? stream.getPosition() : -1;
        }
        // The last of it goes to the disk as the stream closes: a write cut short there (a full disk) says nothing but
        // by the file's size.
        if (ok && temp.getSize() != written)
        {
            fail(why, "cannot write " + to.getFullPathName().toStdString() + " (is the disk full?)");
            ok = false;
        }
        if (ok && cancelled())
        {
            out.cancelled = true;
            ok = false;
        }
        if (out.cancelled)
            fail(why, "cancelled");
        failure::at("export");                               // (probes: a throw with the temporary written)
        if (!ok || !place(temp, to, replace, why))
        {
            temp.deleteFile();
            return false;
        }
        out.file.bytes = static_cast<int64_t>(to.getSize());
        return true;
    }

    bool isBundle(const juce::File& from)
    {
        juce::FileInputStream in(from);
        char head[2] = {};
        if (!in.openedOk() || in.read(head, 2) != 2 || head[0] != 'P' || head[1] != 'K')
            return false;
        juce::ZipFile zip(from);
        return zip.getIndexOfFileName(kBundleManifest) >= 0;
    }

    bool readAll(const juce::File& from, const std::function<void(Item&)>& take, std::string* why, int64_t most)
    {
        const std::string label = from.getFileName().toStdString();
        if (!from.existsAsFile())
        {
            fail(why, "there is no file " + from.getFullPathName().toStdString());
            return false;
        }
        if (!isBundle(from))
        {
            Item one;
            one.project = read(from, why, &one.held);
            if (!one.project)
                return false;
            one.name = one.project->name;
            one.file = label;
            take(one);
            return true;
        }
        juce::ZipFile zip(from);
        juce::MemoryBlock manifestBytes;
        juce::int64 manifestRoom = 1024 * 1024;
        if (!readEntry(zip, zip.getIndexOfFileName(kBundleManifest), manifestRoom, manifestBytes))
        {
            fail(why, label + "'s bundle.json cannot be read");
            return false;
        }
        const std::string_view text(static_cast<const char*>(manifestBytes.getData()), manifestBytes.getSize());
        const juce::var m = isUtf8(text) ? json::parse(juceText(text)) : juce::var();
        if (!m.isObject() || m["format"].toString() != kBundleFormat)
        {
            fail(why, label + "'s bundle.json is not a bundle's (or it is damaged)");
            return false;
        }
        if (json::intOf(m["version"]) > kBundleVersion)
        {
            fail(why, label + " is from a newer version of the plugin");
            return false;
        }
        // What its exports and what they hold may come to, each at most the project files'; `reading` gets a project's
        // room of it at most, and is false past that.
        juce::int64 room = most;
        const auto within = [&room](const auto& reading) {
            const juce::int64 mine = std::min(room, kMaxFile);
            juce::int64 left = mine;
            reading(left);
            room -= mine - left;
            return left >= 0;
        };
        std::vector<int> entries;                        // the exports read, one an item (writeBundle's names are unique)
        int items = 0;
        if (const juce::Array<juce::var>* projects = m["projects"].getArray())
            for (const juce::var& v : *projects)
            {
                if (++items > kMaxBundleProjects)
                    break;
                Item item;
                item.file = v["file"].toString().toStdString();
                item.name = v["name"].toString().toStdString();
                if (item.name.empty())
                    item.name = juce::File::createLegalFileName(str(item.file)).upToLastOccurrenceOf(".", false, false).toStdString();
                const int i = item.file.empty() || item.file.find('/') != std::string::npos ? -1 : zip.getIndexOfFileName(str(item.file));
                juce::MemoryBlock data;
                bool whole = false;
                if (i < 0)
                    item.why = label + " lacks " + item.file;
                else if (std::find(entries.begin(), entries.end(), i) != entries.end())
                    item.why = label + " lists " + item.file + " more than once";
                else if (zip.getEntry(i)->uncompressedSize > kMaxFile
                         || !within([&](juce::int64& left) { whole = readEntry(zip, i, left, data); }))
                    item.why = room > 0 ? item.file + " is too large to be a project" : label + " holds more than a bundle can";
                else if (!whole)
                    item.why = "cannot read " + item.file;
                else
                    within([&](juce::int64& left) { item.project = readBytes(data, item.file, item.name, left, item.held, &item.why); });
                if (i >= 0)
                    entries.push_back(i);
                data.reset();                            // the project alone in memory while it is taken
                take(item);
            }
        if (items == 0)
        {
            fail(why, label + " holds no project");
            return false;
        }
        return true;
    }
}
