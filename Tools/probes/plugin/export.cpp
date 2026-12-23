// PROBE name=plugin.export timeout=180
//
// plugin.export: a project's info and its two exports (plugin/ProjectExport.h) through the processor's EditorPort, in a
// folder of the probe's own:
//   INFO     setProjectInfo keeps a description, an author, a category, tags and genres, tidied (the tags split at
//            commas, each once case aside, a long description cut), and the project file holds them
//   PACKAGE  a project of 30 versions exported as a .fmpack: "FMPK", format 1, xz on macOS (the body an .xz stream,
//            its magic) and zlib elsewhere, the header's size and CRC-32 the JSON's, far smaller than its text
//   IMPORT   the package imported: a project of its own ("<name> 2", the name being taken), its versions, presets and
//            info the same; opened, the newest version's files and dials
//   NEWEST   exported with the newest version only: one version, numbered as it was
//   SOURCE   a .zip: <Name>/README.md (the description, the tags, the presets), <Name>/project.json (the source
//            format), the newest version's files at the top and each older one's under versions/v<N>/; imported, the
//            same versions and files
//   NAMES    a project whose newest version has tabs named README.md and project.json: a source .zip with no two entries
//            of one name (its files in versions/v<N>/), read back the same; its README says where they are
//   ZLIB     a package whose body is zlib (as a build without xz writes) imports
//   REFUSE   a package of the other kind (the why names it), one with a byte changed (its check), one cut short, a file
//            that is no export, a zip with no project.json, one that says xz and holds plain JSON (damaged), one of a
//            method byte no build knows: refused, nothing added
//   OUTSIDE  files no export writes: a zip whose manifest lists a file or a sample that is no object (refused; read
//            without the sample), a package nested 200,000 deep (refused), a zip of a few KB whose one entry, named four
//            times, comes to more than a project can hold (refused as it is read, and one of a bundle's the same, the
//            bundle's other project taken), one whose text does only as JSON (quotes), one whose version lists 17 files
//            (refused), a bundle that lists one export three times (one project comes in, the rest refused by name)
//   BYTES    JSON that is no UTF-8 (an overlong NUL with 200 KB after it; a Latin-1 letter), in a package, a source zip's
//            project.json and a bundle.json: refused as damaged, nothing added
//   WIDE     packages of a few hundred KB whose JSON is past Json.h's bounds (one object of 120,000 members, 6,900 of
//            1,000, 60,000 different names, 8 million empty objects) or a project's (60,000 presets): refused, each in
//            little time; the largest a project comes to is within them (100 versions of 16 files and 64 dials with names,
//            2,000 presets of 64), and what the plugin writes takes more bytes a value than a file at its largest over the
//            bound; within them, a zip whose project.json has 1.2 million values deep in lists is read as a package of
//            the same is; of a bundle's projects of a million values in 2 MB, only as many as its room has at our
//            projects' bytes a value
//   PATHS    a package whose version has files named by paths, twice and past sixteen: read under names a file may
//            have, each once, sixteen at most, the program the first
//   ODD      projects in the folder that no build wrote, exported and read back as they read: two versions of one number
//            and one numbered 2147483647 (each its own number, in order), seventeen files (sixteen)
//   HELD     a source .zip and a package whose files hold a comment outside ASCII and CR LF: imported as the editor
//            holds them, and Imported::held says which file and how many characters
//   XZ       packages in xz (Tools/probes/fixtures/fmpack-xz: made by XZ Utils, each check type) read on every
//            platform to the exact JSON, by its reader (Apple's on macOS, XZ Embedded elsewhere) and by the vendored
//            decoder (plugin/XzDecode.h), and this kind's import with its versions, files, dials and presets; damaged
//            streams (cut short, a byte changed in the header, the body and the footer, a size other than they hold, a
//            filter it lacks, a reserved check, bytes after the stream) refused by the vendored decoder in words, stream
//            padding read; damaged packages refused on import, nothing added; on macOS the writer's own package read
//            by Apple's decoder and by the vendored one, the same bytes; a bundle carrying an xz package imported
//   THROWN   an export that throws with its temporary written (fminus/Failure.h's seam), one project and a bundle:
//            fails in words, the folder holding nothing new, and the next export is taken
//   FULL     a package, a source zip and a bundle of two onto a full disk (DiskFaults.h: the last bytes cut short):
//            refused in words, no file and no temporary left; over a file there (`replace`), that one as it was
//   BUNDLE   several projects as one bundle (startExport, off the message thread): held before its store's work
//            (setExportGate), the export says it is in flight and no project's file is read on the message thread
//            (parses() still across startExport and exporting()); once let go it writes a .zip of stored entries:
//            bundle.json (its format, kind and each project's name and file) and each project's own .fmpack, a factory
//            project under its own name, two names that differ by case made unique case aside, one that Windows keeps for
//            a device ("Aux") made another; each member alone a
//            package read() takes; read() refuses the bundle, saying so; imported (importProjects), every project
//            comes in with its versions, presets, info and samples the same; a hand-made bundle with one of the other
//            kind and one of this kind: that one taken, the other refused, naming the kind; a cancel (held, then let
//            go) leaves no file and no temporary; a file is never replaced: one made at the target meanwhile (a bundle,
//            and one project) is left as it is, the export failing in words, and one there as it starts refuses it at
//            once (one project and several), the file untouched; a single export through the job writes the bytes
//            exportProject wrote; 257 projects and a path not full refused at once, 2 GB of project files in all (a
//            sparse file) refused on the job's thread, no file written; a processor that goes with an export held
//            cancels it and waits for it, no file left
#include "DiskFaults.h"
#include "FactorySet.h"
#include "Probe.h"

#include "fminus/Failure.h"
#include "plugin/EditorPort.h"
#include "text/Json.h"
#include "plugin/ProjectExport.h"
#include "plugin/ProjectStore.h"
#include "plugin/Processor.h"
#include "plugin/XzDecode.h"

#include "dsp/Assets.h"

#include "Product.h"

#include <funkgui/panel/HeadlessGuiScope.h>

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace pg = playground;

namespace
{
    constexpr bool kInstrument = pg::product::kIsInstrument;

    pg::Sources twoFiles(int edit)
    {
        const std::string params = "    param float level [[fminus::range(0, 1)]] [[fminus::default(0.5)]];\n"
                                   "    param float tone [[fminus::range(100, 10000)]] [[fminus::default(1000)]];\n";
        const std::string program = kInstrument
            ? "#include \"gain.fm\"\nmodule Voice\n{\n" + params
                  + "    bool held;\n    void start(float n, float v) { held = true; }\n    void stop() { held = false; }\n"
                    "    bool process(float* restrict left, float* restrict right, int n)\n    {\n"
                    "        for (int i = 0; i < n; ++i) { left[i] += half(level[i]); right[i] += half(level[i]); }\n"
                    "        return held;\n    }\n};\n"
            : "#include \"gain.fm\"\nmodule Effect\n{\n" + params
                  + "    void process(float* restrict left, float* restrict right, int n)\n    {\n"
                    "        for (int i = 0; i < n; ++i) { left[i] = half(left[i]) * level[i]; right[i] = half(right[i]) * level[i]; }\n"
                    "    }\n};\n";
        return { { pg::kProgramName, program + "// edit " + std::to_string(edit) + "\n" },
                 { "gain.fm", "float half(float x) { return 0.5f * x; }\n" } };
    }

    float dial(pg::Processor& p, int slot) { return pg::plainOf(p.control(slot), p.getParameters()[slot]->getValue()); }

    void setDial(pg::Processor& p, int slot, float plain)
    {
        p.getParameters()[slot]->setValueNotifyingHost(pg::normOf(p.control(slot), plain));
    }

    std::vector<uint8_t> bytesOf(const juce::File& f)
    {
        juce::MemoryBlock b;
        f.loadFileAsData(b);
        const auto* d = static_cast<const uint8_t*>(b.getData());
        return { d, d + b.getSize() };
    }

    void writeBytes(const juce::File& f, const std::vector<uint8_t>& b) { f.replaceWithData(b.data(), b.size()); }

    // A package of `json`, its body compressed by `method` (stored or zlib only).
    std::vector<uint8_t> packageOf(const std::string& json, pg::projectexport::Method method)
    {
        std::vector<uint8_t> body;
        if (method == pg::projectexport::Method::zlib)
        {
            juce::MemoryOutputStream mem;
            {
                juce::GZIPCompressorOutputStream z(mem, 9);
                z.write(json.data(), json.size());
            }
            const auto* d = static_cast<const uint8_t*>(mem.getData());
            body.assign(d, d + mem.getDataSize());
        }
        else
            body.assign(json.begin(), json.end());
        std::vector<uint8_t> out(20, 0);
        std::memcpy(out.data(), "FMPK", 4);
        out[4] = 1;
        out[5] = static_cast<uint8_t>(method);
        for (int i = 0; i < 8; ++i)
            out[static_cast<std::size_t>(8 + i)] = static_cast<uint8_t>(static_cast<uint64_t>(json.size()) >> (8 * i));
        const uint32_t crc = pg::projectexport::crc32(json.data(), json.size());
        for (int i = 0; i < 4; ++i)
            out[static_cast<std::size_t>(16 + i)] = static_cast<uint8_t>(crc >> (8 * i));
        out.insert(out.end(), body.begin(), body.end());
        return out;
    }

    bool sameVersions(const pg::projectstore::Project& a, const pg::projectstore::Project& b)
    {
        if (a.versions.size() != b.versions.size())
            return false;
        for (std::size_t i = 0; i < a.versions.size(); ++i)
        {
            const auto& x = a.versions[i];
            const auto& y = b.versions[i];
            if (x.number != y.number || x.files != y.files || x.active != y.active || x.note != y.note || x.dials.size() != y.dials.size())
                return false;
        }
        return true;
    }
}

PROBE(plugin, export)
{
    probe::useFactorySet();                          // the made-up factory set (a plugin has none until fetched)
    const funkgui::HeadlessGuiScope gui;
    namespace ps = pg::projectstore;
    namespace px = pg::projectexport;
    const juce::File dir = juce::File::getSpecialLocation(juce::File::tempDirectory)
                               .getChildFile(juce::String(pg::product::kEnvPrefix) + "export-probe-" + juce::String(juce::Time::currentTimeMillis()));
    dir.deleteRecursively();
    const juce::File out = dir.getChildFile("out");
    ps::setDirectoryForTests(dir.getChildFile("projects"));

    // A project of 30 versions, each a line more, and two presets.
    pg::Processor a;
    pg::EditorPort& pa = a.editorPort();
    std::string why;
    pg::SavedVersion saved;
    pa.setDraft({ twoFiles(0), 1 });
    pa.run(twoFiles(0));
    a.settle();
    bool all = true;
    for (int k = 1; k <= 30 && all; ++k)
    {
        pa.setDraft({ twoFiles(k), 1 });
        setDial(a, 0, 0.01f * static_cast<float>(k));
        all = pa.saveVersion("Glass Bloom", saved, why);
    }
    P.eq("setup.versions", all && pa.versions("Glass Bloom").size() == 30 ? 1 : 0, 1);
    setDial(a, 1, 2500.0f);
    P.eq("setup.presets", pa.savePreset("Bright", why) && pa.savePreset("Dark", why) ? 1 : 0, 1);

    // INFO
    pg::ProjectInfo info;
    info.description = "A pad of glass,   slow to open. " + std::string(700, 'x');
    info.author = "Probe";
    info.category = kInstrument ? "Pad" : "Reverb";
    info.tags = { " warm ", "analog", "Warm", "" };
    info.genres = { "Ambient", "Cinematic" };
    P.eq("info.kept", pa.setProjectInfo("Glass Bloom", info, why) ? 1 : 0, 1);
    const pg::ProjectInfo back = pa.projectInfo("Glass Bloom");
    std::printf("info: %zu characters, author %s, category %s, %zu tags, %zu genres\n", back.description.size(), back.author.c_str(),
                back.category.c_str(), back.tags.size(), back.genres.size());
    P.eq("info.tidied", back.description.rfind("A pad of glass, slow to open. x", 0) == 0 && back.description.size() == ps::kMaxDescription
                            && back.tags == std::vector<std::string>{ "warm", "analog" } && back.genres == info.genres && back.author == "Probe"
                            ? 1 : 0, 1);
    {
        const juce::var root = juce::JSON::parse(dir.getChildFile("projects").getChildFile("Glass Bloom.fmproject").loadFileAsString());
        P.eq("info.in_file", root["info"]["category"].toString() == juce::String(info.category) && root["info"]["tags"].size() == 2 ? 1 : 0, 1);
    }
    const std::optional<ps::Project> original = ps::load("Glass Bloom");
    P.eq("setup.loaded", original.has_value() ? 1 : 0, 1);

    // PACKAGE
    const juce::File pack = out.getChildFile("Glass Bloom.fmpack");
    pg::Exported ex;
    P.eq("package.written", pa.exportProject("Glass Bloom", true, true, pack.getFullPathName().toStdString(), ex, why) ? 1 : 0, 1);
    if (!why.empty())
        std::printf("package: %s\n", why.c_str());
    const std::vector<uint8_t> pb = bytesOf(pack);
    std::printf("package: %lld bytes of %lld (%s), %d versions\n", static_cast<long long>(ex.bytes), static_cast<long long>(ex.raw),
                ex.method.c_str(), ex.versions);
    P.eq("package.header", pb.size() > 26 && std::memcmp(pb.data(), "FMPK", 4) == 0 && pb[4] == 1 ? 1 : 0, 1);
#if defined(__APPLE__)
    P.eq("package.xz", pb.size() > 26 && pb[5] == 2 && ex.method == "xz" && pb[20] == 0xFD && pb[21] == '7' && pb[22] == 'z' && pb[23] == 'X'
                           && pb[24] == 'Z' && pb[25] == 0 ? 1 : 0, 1);
#else
    // No xz here (Apple's Compression framework writes it): zlib, its stream's first byte deflate's (0x78).
    P.eq("package.zlib", pb.size() > 26 && pb[5] == 1 && ex.method == "zlib" && pb[20] == 0x78 ? 1 : 0, 1);
#endif
    {
        uint64_t size = 0;
        for (int i = 0; i < 8 && pb.size() >= 20; ++i)
            size |= static_cast<uint64_t>(pb[static_cast<std::size_t>(8 + i)]) << (8 * i);
        uint32_t crc = 0;
        for (int i = 0; i < 4 && pb.size() >= 20; ++i)
            crc |= static_cast<uint32_t>(pb[static_cast<std::size_t>(16 + i)]) << (8 * i);
        const std::optional<std::string> json = pb.size() >= 20 ? px::decompress(pb.data() + 20, pb.size() - 20, static_cast<px::Method>(pb[5]),
                                                                                  static_cast<std::size_t>(size))
                                                                : std::nullopt;
        P.eq("package.size_and_check", json && json->size() == static_cast<std::size_t>(ex.raw) && px::crc32(json->data(), json->size()) == crc
                                           ? 1 : 0, 1);
        P.eq("package.is_the_project", json && json->find("\"funk-playground-project\"") != std::string::npos ? 1 : 0, 1);
    }
    P.le("package.compressed", static_cast<double>(ex.bytes), static_cast<double>(ex.raw) / 8.0);
    P.eq("package.versions", ex.versions, 30);

    // IMPORT
    std::string name;
    P.eq("import.package", pa.importProject(pack.getFullPathName().toStdString(), name, why) ? 1 : 0, 1);
    std::printf("imported as %s\n", name.c_str());
    P.eq("import.own_name", name == "Glass Bloom 2" ? 1 : 0, 1);
    {
        const std::optional<ps::Project> copy = ps::load(name);
        P.eq("import.same", copy && original && sameVersions(*copy, *original) && copy->presets.size() == 2 && copy->info == original->info ? 1 : 0, 1);
        pg::Processor b;
        P.eq("import.opens", b.editorPort().openProject(name, 0, why) ? 1 : 0, 1);
        b.settle();
        P.eq("import.files", b.editorPort().draft().files == twoFiles(30) && b.editorPort().draft().active == 1 ? 1 : 0, 1);
        P.near("import.dial", static_cast<double>(dial(b, 0)), 0.30, 1e-4);
    }

    // NEWEST
    {
        const juce::File newest = out.getChildFile("Newest.fmpack");
        P.eq("newest.written", pa.exportProject("Glass Bloom", true, false, newest.getFullPathName().toStdString(), ex, why) ? 1 : 0, 1);
        const std::optional<ps::Project> p = px::read(newest, &why);
        P.eq("newest.one", p && p->versions.size() == 1 && p->versions[0].number == 30 && ex.versions == 1 ? 1 : 0, 1);
    }

    // SOURCE
    {
        const juce::File zipFile = out.getChildFile("Glass Bloom.zip");
        P.eq("source.written", pa.exportProject("Glass Bloom", false, true, zipFile.getFullPathName().toStdString(), ex, why) ? 1 : 0, 1);
        std::printf("source: %lld bytes of %lld\n", static_cast<long long>(ex.bytes), static_cast<long long>(ex.raw));
        juce::ZipFile zip(zipFile);
        const auto entry = [&](const juce::String& path) -> std::string {
            const int i = zip.getIndexOfFileName(path);
            if (i < 0)
                return {};
            const std::unique_ptr<juce::InputStream> in(zip.createStreamForEntry(i));
            return in != nullptr ? in->readEntireStreamAsString().toStdString() : std::string();
        };
        const std::string readme = entry("Glass Bloom/README.md");
        const std::string manifest = entry("Glass Bloom/project.json");
        P.eq("source.readme", readme.rfind("# Glass Bloom", 0) == 0 && readme.find("A pad of glass") != std::string::npos
                                  && readme.find("warm, analog") != std::string::npos && readme.find("**Bright**") != std::string::npos
                                  ? 1 : 0, 1);
        P.eq("source.manifest", manifest.find("\"funk-playground-source\"") != std::string::npos ? 1 : 0, 1);
        P.eq("source.newest_on_top", entry("Glass Bloom/program.fm") == twoFiles(30)[0].text && entry("Glass Bloom/gain.fm") == twoFiles(30)[1].text
                                         ? 1 : 0, 1);
        P.eq("source.older_in_folders", entry("Glass Bloom/versions/v1/program.fm") == twoFiles(1)[0].text
                                            && entry("Glass Bloom/versions/v29/program.fm") == twoFiles(29)[0].text ? 1 : 0, 1);
        P.eq("source.entries", zip.getNumEntries(), 2 + 30 * 2);
        P.eq("source.import", pa.importProject(zipFile.getFullPathName().toStdString(), name, why) ? 1 : 0, 1);
        if (!why.empty())
            std::printf("source import: %s\n", why.c_str());
        const std::optional<ps::Project> copy = ps::load(name);
        P.eq("source.same", name == "Glass Bloom 3" && copy && original && sameVersions(*copy, *original) && copy->presets.size() == 2
                                && copy->info == original->info ? 1 : 0, 1);
    }

    // NAMES
    {
        ps::Project p = *original;
        p.name = "Named";
        p.versions = { original->versions[0], original->latest() };
        p.versions[1].files.push_back({ "README.md", "my own notes\n" });
        p.versions[1].files.push_back({ "Project.json", "{ \"mine\": 1 }\n" });
        const juce::File zipFile = out.getChildFile("Named.zip");
        px::Result r;
        P.eq("names.written", px::writeSource(p, true, zipFile, r, &why) ? 1 : 0, 1);
        std::vector<std::string> entries;
        std::string readme;
        {
            juce::ZipFile zip(zipFile);
            for (int i = 0; i < zip.getNumEntries(); ++i)
                entries.push_back(zip.getEntry(i)->filename.toLowerCase().toStdString());
            if (const std::unique_ptr<juce::InputStream> in(zip.createStreamForEntry(zip.getIndexOfFileName("Named/README.md"))); in != nullptr)
                readme = in->readEntireStreamAsString().toStdString();
        }
        std::sort(entries.begin(), entries.end());
        P.eq("names.each_once", entries.size() == 2 + 2 + 4 && std::adjacent_find(entries.begin(), entries.end()) == entries.end() ? 1 : 0, 1);
        P.eq("names.readme_says", readme.find("in `versions/v30/`") != std::string::npos ? 1 : 0, 1);
        const std::optional<ps::Project> back2 = px::read(zipFile, &why);
        P.eq("names.same", back2 && sameVersions(*back2, p) ? 1 : 0, 1);
    }

    // ZLIB
    {
        const juce::File z = out.getChildFile("Zlib.fmpack");
        ps::Project p = *original;
        p.name = "Zlib One";
        writeBytes(z, packageOf(ps::toJson(p), px::Method::zlib));
        P.eq("zlib.imports", pa.importProject(z.getFullPathName().toStdString(), name, why) && name == "Zlib One" ? 1 : 0, 1);
    }

    // REFUSE
    {
        const std::size_t before = ps::list().size();
        const auto refused = [&](const juce::File& f, const char* says) {
            why.clear();
            std::string n;
            const bool no = !pa.importProject(f.getFullPathName().toStdString(), n, why);
            std::printf("refused %s: %s\n", f.getFileName().toRawUTF8(), why.c_str());
            return no && why.find(says) != std::string::npos;
        };
        ps::Project other = *original;
        std::string json = ps::toJson(other);
        const std::string mine = std::string("\"kind\": \"") + (kInstrument ? "instrument" : "effect") + "\"";
        const std::size_t at = json.find(mine);
        if (at != std::string::npos)
            json.replace(at, mine.size(), std::string("\"kind\": \"") + (kInstrument ? "effect" : "instrument") + "\"");
        const juce::File kind = out.getChildFile("Other.fmpack");
        writeBytes(kind, packageOf(json, px::Method::stored));
        P.eq("refuse.other_kind", at != std::string::npos && refused(kind, kInstrument ? "effect" : "instrument") ? 1 : 0, 1);
        std::vector<uint8_t> bad = pb;
        bad[bad.size() / 2] ^= 0x40;
        const juce::File damaged = out.getChildFile("Damaged.fmpack");
        writeBytes(damaged, bad);
        P.eq("refuse.damaged", refused(damaged, "damaged") ? 1 : 0, 1);
        const juce::File cut = out.getChildFile("Cut.fmpack");
        writeBytes(cut, { pb.begin(), pb.begin() + 12 });
        P.eq("refuse.cut_short", refused(cut, "cut short") ? 1 : 0, 1);
        const juce::File junk = out.getChildFile("Junk.fmpack");
        junk.replaceWithText("not an export at all");
        P.eq("refuse.not_an_export", refused(junk, "neither") ? 1 : 0, 1);
        const juce::File bare = out.getChildFile("Bare.zip");
        {
            juce::ZipFile::Builder zb;
            zb.addEntry(new juce::MemoryInputStream("x", 1, true), 9, "Bare/program.fm", juce::Time::getCurrentTime());
            juce::FileOutputStream os(bare);
            zb.writeToStream(os, nullptr);
        }
        P.eq("refuse.no_manifest", refused(bare, "project.json") ? 1 : 0, 1);
        // A package that says xz and holds plain JSON: damaged, on every platform.
        std::vector<uint8_t> notXz = packageOf(ps::toJson(*original), px::Method::stored);
        notXz[5] = static_cast<uint8_t>(px::Method::xz);
        const juce::File plain = out.getChildFile("NotXz.fmpack");
        writeBytes(plain, notXz);
        P.eq("refuse.xz_not_xz", refused(plain, "damaged") ? 1 : 0, 1);
        // A method byte no build knows (3): still refused, the why saying so.
        std::vector<uint8_t> unknown = packageOf(ps::toJson(*original), px::Method::stored);
        unknown[5] = 3;
        const juce::File odd = out.getChildFile("Unknown.fmpack");
        writeBytes(odd, unknown);
        P.eq("refuse.unknown_method", refused(odd, "does not know") ? 1 : 0, 1);
        P.eq("refuse.nothing_added", ps::list().size() == before ? 1 : 0, 1);
    }

    // OUTSIDE, HELD
    {
        const auto zipOf = [&](const char* fileName, const std::vector<std::pair<std::string, std::string>>& entries) {
            juce::ZipFile::Builder zb;
            for (const auto& [path, text] : entries)
                zb.addEntry(new juce::MemoryInputStream(text.data(), text.size(), true), 9, juce::String(path), juce::Time::getCurrentTime());
            const juce::File f = out.getChildFile(fileName);
            f.deleteFile();
            juce::FileOutputStream os(f);
            zb.writeToStream(os, nullptr);
            return f;
        };
        // A source zip's manifest of one version: its files' list and what else is given.
        const auto manifest = [&](const std::string& files, const std::string& more) {
            return "{\"format\": \"funk-playground-source\", \"version\": 1, \"kind\": \"" + std::string(kInstrument ? "instrument" : "effect")
                 + "\", \"name\": \"Outside\", \"versions\": [{\"number\": 1, \"files\": " + files + "}]" + more + "}";
        };
        const std::string program = twoFiles(1)[0].text;
        const std::string one = "[{\"name\": \"program.fm\"}]";

        // A file that is no object, in a zip with an entry for its folder (as a folder zipped again has).
        why.clear();
        const std::optional<ps::Project> strings = px::read(zipOf("Strings.zip", { { "Outside/", "" }, { "Outside/program.fm", program },
                                                                                 { "Outside/project.json", manifest("[\"program.fm\"]", "") } }), &why);
        std::printf("outside: a file that is a string: %s\n", why.c_str());
        P.eq("outside.file_no_object", !strings && why.find("damaged") != std::string::npos ? 1 : 0, 1);
        const std::optional<ps::Project> numbers = px::read(zipOf("Numbers.zip", { { "Outside/program.fm", program },
                                                                                 { "Outside/project.json", manifest(one, ", \"sampleFiles\": [1]") } }), &why);
        P.eq("outside.sample_no_object", numbers && numbers->latest().files[0].text == program && numbers->samples.empty() ? 1 : 0, 1);

        const juce::File nested = out.getChildFile("Nested.fmpack");
        writeBytes(nested, packageOf("{\"name\": \"Nested\", \"versions\": " + std::string(200000, '['), px::Method::zlib));
        why.clear();
        P.eq("outside.nested", !px::read(nested, &why) && why.find("damaged") != std::string::npos ? 1 : 0, 1);

        // 33 MB of one byte is a zip of a few KB, and named four times it is more than a project's 128 MB.
        std::vector<std::pair<std::string, std::string>> big = { { "Outside/big.fm", std::string(33u << 20, ' ') } };
        big.push_back({ "Outside/project.json", manifest("[{\"name\": \"big.fm\"}, {\"name\": \"big.fm\"}, {\"name\": \"big.fm\"}, {\"name\": \"big.fm\"}]", "") });
        const juce::File bomb = zipOf("Inflates.zip", big);
        why.clear();
        const bool refusedBig = !px::read(bomb, &why);
        std::printf("outside: %lld bytes naming 132 MB: %s\n", static_cast<long long>(bomb.getSize()), why.c_str());
        P.le("outside.big_file_bytes", static_cast<double>(bomb.getSize()), 100000.0);
        P.eq("outside.big_refused", refusedBig && why.find("holds more than a project can") != std::string::npos ? 1 : 0, 1);
        {
            const std::vector<uint8_t> inner = bytesOf(bomb), good = packageOf(ps::toJson(*original), px::Method::stored);
            const juce::File bundle = zipOf("BigBundle.zip", {
                { "bundle.json", "{\"format\": \"funk-playground-bundle\", \"version\": 1, \"projects\": [{\"name\": \"Big\", \"file\": "
                                 "\"Big.zip\"}, {\"name\": \"Good\", \"file\": \"Good.fmpack\"}]}" },
                { "Big.zip", std::string(inner.begin(), inner.end()) }, { "Good.fmpack", std::string(good.begin(), good.end()) } });
            std::vector<px::Item> items;
            const bool any = px::readAll(bundle, [&](px::Item& item) { items.push_back(std::move(item)); }, &why);
            P.eq("outside.big_in_bundle", any && items.size() == 2 && !items[0].project
                                              && items[0].why.find("holds more than a project can") != std::string::npos
                                              && items[1].project && sameVersions(*items[1].project, *original) ? 1 : 0, 1);
            const juce::File thrice = zipOf("Thrice.zip", {
                { "bundle.json", "{\"format\": \"funk-playground-bundle\", \"version\": 1, \"projects\": [{\"name\": \"One\", \"file\": "
                                 "\"Good.fmpack\"}, {\"name\": \"Two\", \"file\": \"Good.fmpack\"}, {\"name\": \"Three\", \"file\": \"Good.fmpack\"}]}" },
                { "Good.fmpack", std::string(good.begin(), good.end()) } });
            pg::Imported in;
            const bool came = pa.importProjects(thrice.getFullPathName().toStdString(), in, why);
            std::printf("outside: listed three times: %zu in, %s\n", in.names.size(), in.refused.empty() ? "none refused" : in.refused[0].c_str());
            P.eq("outside.listed_again", came && in.names.size() == 1 && in.refused.size() == 2
                                             && in.refused[0] == "Two: Thrice.zip lists Good.fmpack more than once"
                                             && in.refused[1].rfind("Three: ", 0) == 0 ? 1 : 0, 1);
        }
        // A quote is two bytes in a project's JSON: 33 MB of them named twice is within 128 MB as text, and past it there.
        why.clear();
        const bool refusedQuotes = !px::read(zipOf("Quotes.zip", { { "Outside/q.fm", std::string(33u << 20, '"') },
                                                                   { "Outside/project.json", manifest("[{\"name\": \"q.fm\"}, {\"name\": \"q.fm\"}]", "") } }), &why);
        P.eq("outside.quotes_refused", refusedQuotes && why.find("holds more than a project can") != std::string::npos ? 1 : 0, 1);
        {
            std::string many = one.substr(0, one.size() - 1);
            for (std::size_t i = 1; i <= pg::kMaxFiles; ++i)
                many += ", {\"name\": \"program.fm\"}";
            why.clear();
            const bool refusedMany = !px::read(zipOf("Many.zip", { { "Outside/program.fm", program }, { "Outside/project.json", manifest(many + "]", "") } }), &why);
            P.eq("outside.many_files_refused", refusedMany && why.find("lists more files than a project has") != std::string::npos ? 1 : 0, 1);
        }

        // BYTES
        {
            const std::size_t before = ps::list().size();
            const std::string kind = kInstrument ? "instrument" : "effect";
            const std::string note = "\xC0\x80" + std::string(200000, 'A');
            const std::string json = "{\"format\": \"funk-playground-project\", \"version\": 1, \"kind\": \"" + kind
                                   + "\", \"name\": \"Bytes\", \"versions\": [{\"number\": 1, \"note\": \"" + note
                                   + "\", \"files\": [{\"name\": \"program.fm\", \"text\": \"x\"}]}]}";
            const juce::File package = out.getChildFile("Bytes.fmpack");
            writeBytes(package, packageOf(json, px::Method::zlib));
            const juce::File source = zipOf("Bytes.zip", { { "Outside/program.fm", program },
                                                           { "Outside/project.json", manifest(one, ", \"note\": \"caf\xE9\"") } });
            const juce::File bundle = zipOf("BytesBundle.zip", {
                { "bundle.json", "{\"format\": \"funk-playground-bundle\", \"version\": 1, \"projects\": [{\"name\": \"" + note
                                     + "\", \"file\": \"a.fmpack\"}]}" } });
            int refused = 0;
            for (const juce::File& f : { package, source, bundle })
            {
                pg::Imported in;
                why.clear();
                const bool came = pa.importProjects(f.getFullPathName().toStdString(), in, why);
                std::printf("bytes: %s: %s\n", f.getFileName().toRawUTF8(), why.c_str());
                refused += !came && in.names.empty() && why.find("damaged") != std::string::npos ? 1 : 0;
            }
            P.eq("bytes.refused", refused, 3);
            P.eq("bytes.nothing_added", ps::list().size() == before ? 1 : 0, 1);
        }

        // WIDE: each refused before it is parsed, or before its presets are looked through.
        {
            const std::string head = "{\"format\": \"funk-playground-project\", \"version\": 1, \"kind\": \""
                                   + std::string(kInstrument ? "instrument" : "effect")
                                   + "\", \"versions\": [{\"number\": 1, \"files\": [{\"name\": \"program.fm\", \"text\": \"x\"}]}], ";
            std::string members = head + "\"x\": {", names = head + "\"x\": [{", objects = head + "\"x\": [", presets = head + "\"presets\": [";
            std::string rows = head + "\"x\": [", row = "{\"k0\":0";
            for (int k = 1; k < 1000; ++k)
                row += ",\"k" + std::to_string(k) + "\":0";
            for (int k = 0; k < 6900; ++k)
                rows += row + "},";
            for (int k = 0; k < 120000; ++k)
                members += (k > 0 ? ",\"k" : "\"k") + std::to_string(k) + "\":0";
            for (int k = 0; k < 60000; ++k)
                names += (k == 0 ? "\"k" : k % 20 == 0 ? "},{\"k" : ",\"k") + std::to_string(k * 7919 % 60000) + "\":0";
            for (int k = 0; k < 60000; ++k)
                presets += (k > 0 ? ",{\"name\":\"n" : "{\"name\":\"n") + std::to_string(k) + "\"}";
            for (int k = 0; k < 8000000; ++k)
                objects += "{},";
            const std::vector<std::pair<const char*, std::string>> wide{
                { "members", members + "}}" }, { "rows", rows + "0]}" }, { "names", names + "}]}" }, { "presets", presets + "]}" },
                { "objects", objects + "0]}" } };
            int refused = 0;
            double slowest = 0.0;
            for (const auto& [what, json] : wide)
            {
                const juce::File f = out.getChildFile("Wide.fmpack");
                writeBytes(f, packageOf(json, px::Method::zlib));
                why.clear();
                const double t0 = probe::threadMs();
                const bool came = px::read(f, &why).has_value();
                const double ms = probe::threadMs() - t0;
                std::printf("wide: %s, a file of %.1f KB: %s, %.0f ms\n", what, static_cast<double>(f.getSize()) / 1024.0, why.c_str(), ms);
                refused += came ? 0 : 1;
                slowest = std::max(slowest, ms);
            }
            P.eq("wide.refused", refused, 5);
            P.le("wide.slowest_ms", slowest, 3000.0);   // 17 s and 33 s when they are parsed and looked through whole

            // The most a project comes to, in names as short as they get (the most values for the bytes).
            ps::Project large;
            large.name = "Large";
            std::vector<ps::Dial> dials;
            for (int d = 0; d < 64; ++d)
                dials.push_back({ std::string(1, static_cast<char>('0' + d)), 1.0f, "On" });
            ps::Version v;
            v.savedMs = 1;
            v.dials = dials;
            for (std::size_t k = 0; k < pg::kMaxFiles; ++k)
                v.files.push_back({ "f" + std::to_string(k) + ".fm", "// x\n" });
            for (v.number = 1; v.number <= ps::kMaxVersions; ++v.number)
                large.versions.push_back(v);
            for (ps::Dial& d : dials)
                d.label.clear();
            for (int k = 0; k < 2000; ++k)
                large.presets.push_back({ "n" + std::to_string(k), 1, 1, dials });
            const std::string json = ps::toJson(large);
            const auto values = std::count_if(json.begin(), json.end(), [](char c) { return c == ',' || c == '{' || c == '['; });
            const double each = static_cast<double>(json.size()) / static_cast<double>(values);
            std::printf("wide: a large project: %.1f MB, %lld values, %.1f bytes each\n", static_cast<double>(json.size()) / 1048576.0,
                        static_cast<long long>(values), each);
            P.eq("wide.large_project_reads", ps::fromJson(json, "Large", &why).has_value() ? 1 : 0, 1);
            P.ge("wide.bytes_a_value", each, 128.0 * 1048576.0 / pg::json::kMaxValues);

            const auto zeros = [](int n) {
                std::string s;
                for (int k = 1; k < n; ++k)
                    s += "0,";
                return s + "0";
            };
            const std::string deep = "\"x\": " + std::string(55, '[') + zeros(1200000) + std::string(55, ']');
            const juce::File package = out.getChildFile("Deep.fmpack");
            writeBytes(package, packageOf(head + deep + "}", px::Method::zlib));
            const juce::File source = zipOf("Deep.zip", { { "Outside/program.fm", program }, { "Outside/project.json", manifest(one, ", " + deep) } });
            why.clear();
            const bool asPackage = px::read(package, &why).has_value(), asZip = px::read(source, &why).has_value();
            std::printf("wide: 1.2 million values 55 deep: a package %s, a zip %s %s\n", asPackage ? "read" : "refused",
                        asZip ? "read" : "refused", why.c_str());
            P.eq("wide.zip_as_package", asPackage && asZip ? 1 : 0, 1);

            const std::vector<uint8_t> dense = packageOf(head + "\"x\": [" + zeros(1000000) + "]}", px::Method::zlib);
            std::vector<std::pair<std::string, std::string>> entries;
            std::string list;
            for (int k = 0; k < 6; ++k)
            {
                const std::string file = "Dense " + std::to_string(k) + ".fmpack";
                entries.push_back({ file, std::string(dense.begin(), dense.end()) });
                list += (k > 0 ? ", " : "") + std::string("{\"name\": \"Dense\", \"file\": \"") + file + "\"}";
            }
            entries.push_back({ "bundle.json", "{\"format\": \"funk-playground-bundle\", \"version\": 1, \"projects\": [" + list + "]}" });
            int came = 0, left = 0;
            const bool any = px::readAll(zipOf("Dense.zip", entries), [&](px::Item& item) {
                came += item.project ? 1 : 0;
                left += item.why.find("more than a bundle can") != std::string::npos ? 1 : 0;
            }, &why, int64_t{ 64 } << 20);
            std::printf("wide: six projects of a million values, room for 64 MB: %d in, %d refused\n", came, left);
            P.eq("wide.bundle_room", any && came == 4 && left == 2 ? 1 : 0, 1);
        }

        // PATHS
        {
            ps::Project p = *original;
            p.name = "Paths";
            p.versions = { original->latest() };
            p.versions[0].files = { { "program.fm", program }, { "/tmp/away.sh", "// 1\n" }, { "../../away.sh", "// 2\n" },
                                    { "program.fm", "// 3\n" }, { "samples/x.fm", "// 4\n" }, { ".hidden.fm", "// 5\n" } };
            for (std::size_t k = 0; k < pg::kMaxFiles; ++k)
                p.versions[0].files.push_back({ "f" + std::to_string(k) + ".fm", "// x\n" });
            const juce::File f = out.getChildFile("Paths.fmpack");
            writeBytes(f, packageOf(ps::toJson(p), px::Method::zlib));
            const std::optional<ps::Project> read = px::read(f, &why);
            const pg::Sources files = read ? read->latest().files : pg::Sources{};
            bool each = files.size() == pg::kMaxFiles;
            for (std::size_t k = 0; k < files.size(); ++k)
            {
                each = each && pg::validFileName(files[k].name) && pg::findFile(files, files[k].name) == &files[k];
                std::printf("%s%s", files[k].name.c_str(), k + 1 < files.size() ? ", " : "\n");
            }
            P.eq("paths.names_a_file_may_have", each && files[0].name == "program.fm" && files[0].text == program && files[1].text == "// 1\n" ? 1 : 0, 1);
        }

        // ODD
        {
            const auto put = [&](const char* as, const std::string& versions) {
                dir.getChildFile("projects").getChildFile(juce::String(as) + ".fmproject")
                    .replaceWithText(juce::String("{\"format\": \"funk-playground-project\", \"version\": 1, \"kind\": \""
                                                  + std::string(kInstrument ? "instrument" : "effect") + "\", \"versions\": [" + versions + "]}"));
            };
            const auto version = [](const std::string& number, const std::string& text) {
                return "{\"number\": " + number + ", \"files\": [{\"name\": \"program.fm\", \"text\": \"" + text + "\"}]}";
            };
            put("Twice", version("2147483647", "last") + "," + version("1", "first") + "," + version("1", "second") + "," + version("2", "third"));
            std::string many;
            for (std::size_t k = 0; k <= pg::kMaxFiles; ++k)
                many += (k > 0 ? "," : "") + std::string("{\"name\": \"f") + std::to_string(k) + ".fm\", \"text\": \"x\"}";
            put("Seventeen", "{\"number\": 1, \"files\": [" + many + "]}");
            const std::optional<ps::Project> twice = ps::load("Twice"), seventeen = ps::load("Seventeen");
            std::string order;
            for (const ps::Version& v : twice ? twice->versions : std::vector<ps::Version>{})
                order += std::to_string(v.number) + " " + v.files[0].text + " ";
            std::printf("odd: %s\n", order.c_str());
            P.eq("odd.numbers_each_its_own", order == "1 first 2 second 3 third 4 last " ? 1 : 0, 1);
            P.eq("odd.sixteen_files", seventeen && seventeen->latest().files.size() == pg::kMaxFiles ? 1 : 0, 1);
            int same = 0;
            for (const std::optional<ps::Project>* p : { &twice, &seventeen })
            {
                const juce::File z = out.getChildFile("Odd.zip");
                px::Result r;
                const std::optional<ps::Project> again = *p && px::writeSource(**p, true, z, r, &why) ? px::read(z, &why) : std::nullopt;
                same += again && sameVersions(*again, **p) ? 1 : 0;
            }
            P.eq("odd.zip_the_same", same, 2);
            for (const char* made : { "Twice", "Seventeen" })
                (void)ps::remove(made);
        }

        // HELD: two characters outside ASCII and a CR LF.
        const std::string raw = "// Gr\xC3\xB6\xC3\x9F" "e\r\nfloat half(float x) { return 0.5f * x; }\n";
        const std::string kept = "// Gr??e\nfloat half(float x) { return 0.5f * x; }\n";
        ps::Project q = *original;
        q.name = "Held";
        q.versions = { original->latest() };
        q.versions[0].files[1].text = raw;
        const juce::File zipped = out.getChildFile("Held.zip"), packed = out.getChildFile("Held.fmpack");
        px::Result r;
        (void)px::writeSource(q, true, zipped, r, &why);
        writeBytes(packed, packageOf(ps::toJson(q), px::Method::zlib));
        int asHeld = 0;
        for (const juce::File& f : { zipped, packed })
        {
            pg::Imported in;
            const bool ok = pa.importProjects(f.getFullPathName().toStdString(), in, why);
            const std::optional<ps::Project> p = in.names.size() == 1 ? ps::load(in.names[0]) : std::nullopt;
            std::printf("held: %s\n", in.held.empty() ? "nothing said" : in.held[0].c_str());
            asHeld += ok && p && p->latest().files[0].text == q.versions[0].files[0].text && p->latest().files[1].text == kept
                          && in.held.size() == 1 && in.held[0].rfind(in.names[0] + ": gain.fm: ", 0) == 0
                          && in.held[0].find("2 characters") != std::string::npos && in.held[0].find("CR LF") != std::string::npos
                        ? 1 : 0;
        }
        P.eq("held.as_the_editor", asHeld, 2);
    }

    // XZ: packages in xz (as macOS writes them) read on every platform: Tools/probes/fixtures/fmpack-xz/ (its README).
    {
        const juce::File fx = juce::File(PROBE_SOURCE_DIR).getChildFile("Tools/probes/fixtures/fmpack-xz");
        const char* const kinds[] = { "effect", "instrument" };
        const char* const checks[] = { "crc64-6", "crc32", "sha256", "none" };
        const std::string mine = kInstrument ? "instrument" : "effect";
        const auto sizeOf = [](const std::vector<uint8_t>& b) {
            uint64_t n = 0;
            for (int i = 0; i < 8 && b.size() >= 20; ++i)
                n |= static_cast<uint64_t>(b[static_cast<std::size_t>(8 + i)]) << (8 * i);
            return static_cast<std::size_t>(n);
        };
        // The vendored decoder (plugin/XzDecode.h) on a stream, into a buffer of exactly `size` bytes.
        const auto vendored = [](const std::vector<uint8_t>& body, std::size_t size, std::string& text, std::string& said) {
            text.assign(size, '\0');
            said.clear();
            return pg::xzdecode::decode(body.data(), body.size(), reinterpret_cast<uint8_t*>(text.data()), size, &said);
        };
        int platformRead = 0;
        int vendoredRead = 0;
        int fixtures = 0;
        for (const char* kind : kinds)
        {
            const juce::String json = fx.getChildFile(juce::String(kind) + ".json").loadFileAsString();
            const std::string want = json.toStdString();
            for (const char* check : checks)
            {
                const std::vector<uint8_t> pkg = bytesOf(fx.getChildFile(juce::String(kind) + "-" + check + ".fmpack"));
                ++fixtures;
                if (pkg.size() <= 20 || pkg[5] != 2 || sizeOf(pkg) != want.size() || want.empty())
                    continue;
                const std::vector<uint8_t> body(pkg.begin() + 20, pkg.end());
                std::string w;
                const std::optional<std::string> got = px::decompress(body.data(), body.size(), px::Method::xz, want.size(), &w);
                platformRead += got && *got == want ? 1 : 0;
                std::string text, said;
                vendoredRead += vendored(body, want.size(), text, said) && text == want ? 1 : 0;
                if (!got || *got != want)
                    std::printf("xz: %s-%s not read here: %s\n", kind, check, w.c_str());
            }
        }
        std::printf("xz: %d fixtures, %d read by this platform's reader, %d by the vendored decoder\n", fixtures, platformRead, vendoredRead);
        P.eq("xz.fixtures_read", platformRead, 8);
        P.eq("xz.vendored_read", vendoredRead, 8);

        // Each check's package of this kind imports: its versions, files and presets as the JSON has them.
        int imported = 0;
        for (const char* check : checks)
        {
            std::string n;
            why.clear();
            const juce::File f = fx.getChildFile(juce::String(mine) + "-" + check + ".fmpack");
            if (!pa.importProject(f.getFullPathName().toStdString(), n, why))
            {
                std::printf("xz: %s refused: %s\n", f.getFileName().toRawUTF8(), why.c_str());
                continue;
            }
            const std::optional<ps::Project> p = ps::load(n);
            const juce::var root = juce::JSON::parse(fx.getChildFile(juce::String(mine) + ".json").loadFileAsString());
            const juce::var v3 = root["versions"][2];
            imported += p && n.rfind("Xz Fixture", 0) == 0 && p->versions.size() == 3 && p->presets.size() == 1
                                && p->versions.back().files.size() == 2
                                && p->versions.back().files[0].text == v3["files"][0]["text"].toString().toStdString()
                                && p->versions.back().dials.size() == 9
                            ? 1 : 0;
        }
        P.eq("xz.imports", imported, 4);

        // Damaged streams, from the CRC64 one: the vendored decoder's why, then the import's, on every platform.
        const std::string json = fx.getChildFile(juce::String(mine) + ".json").loadFileAsString().toStdString();
        const std::vector<uint8_t> good = bytesOf(fx.getChildFile(juce::String(mine) + "-crc64-6.fmpack"));
        const std::vector<uint8_t> body = good.size() > 40 ? std::vector<uint8_t>(good.begin() + 20, good.end()) : std::vector<uint8_t>(40, 0);
        const auto refusedAs = [&](const char* key, const std::vector<uint8_t>& b, std::size_t size, const char* says) {
            std::string text, said;
            const bool ok = vendored(b, size, text, said);
            std::printf("xz: %s: %s\n", key, ok ? "read" : said.c_str());
            P.eq(key, !ok && said.find(says) != std::string::npos ? 1 : 0, 1);
        };
        std::vector<uint8_t> b = body;
        b.resize(b.size() - 30);
        refusedAs("xz.cut_short", b, json.size(), "cut short");
        refusedAs("xz.cut_to_header", { body.begin(), body.begin() + 12 }, json.size(), "cut short");
        b = body;
        b[1] ^= 0x01;   // the magic
        refusedAs("xz.header_magic", b, json.size(), "not xz data");
        b = body;
        b[7] ^= 0x01;   // the check's ID, its header's CRC32 left as it was
        refusedAs("xz.header_flags", b, json.size(), "changed");
        b = body;
        b[b.size() / 2] ^= 0x10;
        refusedAs("xz.body_byte", b, json.size(), "changed");
        b = body;
        b[b.size() - 8] ^= 0x01;   // the footer's backward size, under its CRC32
        refusedAs("xz.footer_byte", b, json.size(), "changed");
        refusedAs("xz.size_smaller", body, json.size() - 1, "holds more than its header says");
        refusedAs("xz.size_larger", body, json.size() + 1, "not the size its header says");
        refusedAs("xz.size_zero", body, 0, "holds more than its header says");
        const std::vector<uint8_t> x86 = bytesOf(fx.getChildFile("effect-x86.fmpack"));
        refusedAs("xz.filter", x86.size() > 20 ? std::vector<uint8_t>(x86.begin() + 20, x86.end()) : body,
                  fx.getChildFile("effect.json").getSize() > 0 ? static_cast<std::size_t>(fx.getChildFile("effect.json").getSize()) : 1,
                  "filter");
        b = body;
        b[7] = 0x02;   // a check ID xz's format reserves, its header's CRC32 made again (over the two flag bytes)
        {
            const uint32_t c = px::crc32(b.data() + 6, 2);
            for (int i = 0; i < 4; ++i)
                b[static_cast<std::size_t>(8 + i)] = static_cast<uint8_t>(c >> (8 * i));
        }
        refusedAs("xz.reserved_check", b, json.size(), "integrity check");
        b = body;
        b.insert(b.end(), { 'j', 'u', 'n', 'k' });
        refusedAs("xz.trailing", b, json.size(), "follows");
        b = body;
        b.insert(b.end(), { 0, 0, 0, 0 });
        {
            std::string text, said;
            P.eq("xz.padding_reads", vendored(b, json.size(), text, said) && text == json ? 1 : 0, 1);
        }

        // The same damage as packages: refused on import, saying damaged, nothing added (Apple's decoder on macOS).
        const std::size_t before = ps::list().size();
        const auto importRefused = [&](const char* key, std::vector<uint8_t> pkg) {
            const juce::File f = out.getChildFile(juce::String(key) + ".fmpack");
            writeBytes(f, pkg);
            std::string n;
            why.clear();
            const bool no = !pa.importProject(f.getFullPathName().toStdString(), n, why);
            std::printf("xz: %s: %s\n", key, no ? why.c_str() : "imported");
            P.eq(key, no && why.find("damaged") != std::string::npos ? 1 : 0, 1);
        };
        const auto withBody = [&](const std::vector<uint8_t>& nb) {
            std::vector<uint8_t> p(good.begin(), good.begin() + std::min<std::ptrdiff_t>(20, static_cast<std::ptrdiff_t>(good.size())));
            p.insert(p.end(), nb.begin(), nb.end());
            return p;
        };
        b = body;
        b.resize(b.size() - 30);
        importRefused("xz.import_cut_short", withBody(b));
        b = body;
        b[1] ^= 0x01;
        importRefused("xz.import_header", withBody(b));
        b = body;
        b[b.size() / 2] ^= 0x10;
        importRefused("xz.import_body", withBody(b));
        b = body;
        b[b.size() - 8] ^= 0x01;
        importRefused("xz.import_footer", withBody(b));
        {
            std::vector<uint8_t> p = good;
            if (p.size() > 20)
                p[8] = static_cast<uint8_t>(p[8] - 1);   // the size one less: the CRC-32 is the JSON's whole
            importRefused("xz.import_size", p);
        }
        P.eq("xz.import_nothing_added", ps::list().size() == before ? 1 : 0, 1);

        // What macOS's writer wrote (PACKAGE), read by Apple's decoder and by the vendored one: the same bytes. Only
        // macOS writes xz; elsewhere the fixtures stand for it (xz.fixtures_read, xz.vendored_read).
#if defined(__APPLE__)
        {
            const std::size_t size = sizeOf(pb);
            const std::vector<uint8_t> pbody = pb.size() > 20 ? std::vector<uint8_t>(pb.begin() + 20, pb.end()) : std::vector<uint8_t>{};
            std::string w;
            const std::optional<std::string> apple = px::decompress(pbody.data(), pbody.size(), px::Method::xz, size, &w);
            std::string text, said;
            const bool ours = vendored(pbody, size, text, said);
            std::printf("xz: the writer's package, %zu bytes: Apple's %s, the vendored %s\n", size, apple ? "read" : w.c_str(),
                        ours ? "read" : said.c_str());
            P.eq("xz.apple_and_vendored_same", pb.size() > 20 && pb[5] == 2 && apple && ours && *apple == text && size > 0 ? 1 : 0, 1);
        }
#else
        probe::skip(P, "xz.apple_and_vendored_same", "only macOS writes xz (Apple's encoder): the fixtures stand for it here");
#endif

        // A bundle that carries an xz package (as a Mac's bundle does): importProjects (readAll) takes it.
        {
            const std::vector<uint8_t> member = good;
            const std::string manifest = std::string("{\"format\": \"funk-playground-bundle\", \"version\": 1, \"kind\": \"") + mine
                                         + "\", \"projects\": [{\"name\": \"Xz Fixture\", \"file\": \"Xz Fixture.fmpack\"}]}";
            juce::ZipFile::Builder zb;
            zb.addEntry(new juce::MemoryInputStream(manifest.data(), manifest.size(), true), 9, "bundle.json", juce::Time::getCurrentTime());
            zb.addEntry(new juce::MemoryInputStream(member.data(), member.size(), true), 0, "Xz Fixture.fmpack", juce::Time::getCurrentTime());
            const juce::File xb = out.getChildFile("XzBundle.zip");
            {
                juce::FileOutputStream os(xb);
                zb.writeToStream(os, nullptr);
            }
            pg::Imported in;
            const bool ok = pa.importProjects(xb.getFullPathName().toStdString(), in, why);
            const std::optional<ps::Project> p = in.names.size() == 1 ? ps::load(in.names[0]) : std::nullopt;
            std::printf("xz: bundle: %s, %zu refused\n", in.names.empty() ? why.c_str() : in.names[0].c_str(), in.refused.size());
            P.eq("xz.bundle_imports", ok && in.refused.empty() && p && p->versions.size() == 3 && p->presets.size() == 1 ? 1 : 0, 1);
        }
    }

    // FULL
    if (const std::string no = probe::noFullDisk(); no.empty())
    {
        const juce::File full = dir.getChildFile("full");
        const px::Loader load = [](const std::string& n, std::string* w) { return ps::load(n, w); };
        ps::Project small = *original;
        small.versions.erase(small.versions.begin(), small.versions.end() - 1);   // under JUCE's 16 KB buffer
        // Each written once to know its size, then onto a disk with 40 bytes less.
        const auto refused = [&](const char* row, const char* file, const std::function<bool(const juce::File&, std::string*)>& write) {
            const juce::File to = full.getChildFile(file);
            std::string w;
            const bool first = write(to, &w);
            const std::vector<uint8_t> was = bytesOf(to);
            to.deleteFile();
            bool made = true;
            {
                const probe::FullDisk disk(was.size() - 40);
                made = write(to, &w);
            }
            std::printf("full: %s, %zu bytes: %s\n", file, was.size(), w.c_str());
            P.eq(std::string("full.") + row, first && was.size() > 100 && !made && w.find("cannot write") != std::string::npos
                                                 && full.findChildFiles(juce::File::findFiles, false).isEmpty() ? 1 : 0, 1);
            // Over a file there (written now: a zip holds its time): it stays.
            (void)write(to, &w);
            const std::vector<uint8_t> there = bytesOf(to);
            {
                const probe::FullDisk disk(was.size() - 40);
                made = write(to, &w);
            }
            P.eq(std::string("full.") + row + "_old_kept", !made && there.size() > 100 && bytesOf(to) == there ? 1 : 0, 1);
            to.deleteFile();
        };
        px::Result r;
        refused("package", "Small.fmpack", [&](const juce::File& to, std::string* w) { return px::writePackage(small, true, to, r, w); });
        refused("source", "Small.zip", [&](const juce::File& to, std::string* w) { return px::writeSource(small, true, to, r, w); });
        px::BundleResult b;
        refused("bundle", "Two.zip", [&](const juce::File& to, std::string* w) {
            return px::writeBundle({ "Glass Bloom", name }, load, true, false, to, true, {}, b, w);
        });
    }
    else
        for (const char* row : { "package", "package_old_kept", "source", "source_old_kept", "bundle", "bundle_old_kept" })
            probe::skip(P, std::string("full.") + row, no);

    // BUNDLE
    {
        const auto waitExport = [&](pg::Processor& proc) {
            for (int k = 0; k < 6000; ++k)
            {
                proc.poll();
                if (!proc.editorPort().exporting().busy)
                    return true;
                juce::Thread::sleep(5);
            }
            return false;
        };
        // A project with a sample, added as an import would add it.
        const std::string sampleBytes = "RIFF....WAVEfmt sample bytes for the bundle probe";
        const std::string sampleHash = pg::assets::hashOf(sampleBytes);
        {
            ps::Project s = *original;
            s.name = "Sampled";
            s.versions = { original->latest() };
            s.versions[0].samples = { { "kick.wav", sampleHash } };
            s.samples = { { sampleHash, sampleBytes } };
            P.eq("bundle.sampled_added", ps::add(s, &why).value_or("") == "Sampled" ? 1 : 0, 1);
        }
        const std::vector<ps::Entry> factory = ps::factoryList();
        const std::string factoryOne = factory.empty() ? std::string() : factory.front().name;
        const std::string factoryOwn = pg::ownName(factoryOne);
        // A project of the user's whose name is the factory one's own but for its case.
        std::string caseTwin;
        for (const char c : factoryOwn)
            caseTwin += static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        if (!factoryOne.empty())
        {
            ps::Project t = *original;
            t.name = caseTwin;
            t.versions = { original->latest() };
            t.presets.clear();
            (void)ps::add(t, &why);
        }
        std::vector<std::string> names = { "Glass Bloom", "Sampled" };
        if (!factoryOne.empty())
        {
            names.push_back(factoryOne);
            names.push_back(caseTwin);
        }
        const std::vector<std::string> files = px::bundleNames(names, true);
        P.eq("bundle.names_unique", px::bundleNames({ "Pad", "pad", "PAD" }, true)
                                        == std::vector<std::string>{ "Pad.fmpack", "pad 2.fmpack", "PAD 3.fmpack" }
                                        ? 1 : 0, 1);
        P.eq("bundle.names_no_device", px::bundleNames({ "Aux", "Con.2", "Auxiliary" }, false)
                                           == std::vector<std::string>{ "Aux_.zip", "Con_.2.zip", "Auxiliary.zip" }
                                           ? 1 : 0, 1);
        const juce::File bundle = out.getChildFile("Several.zip");
        const int parsesBefore = ps::parses();
        a.setExportGate(true);
        const bool started = pa.startExport(names, true, true, bundle.getFullPathName().toStdString(), why);
        const pg::ExportState held = pa.exporting();
        P.eq("bundle.started", started && held.busy && !held.finished && held.total == static_cast<int>(names.size()) && held.done == 0 ? 1 : 0, 1);
        P.eq("bundle.no_parse_on_message_thread", ps::parses() - parsesBefore, 0);
        std::string busyWhy;
        P.eq("bundle.one_at_a_time", pa.startExport(names, true, true, out.getChildFile("Second.zip").getFullPathName().toStdString(), busyWhy)
                                         ? 0 : 1, 1);
        a.setExportGate(false);
        P.eq("bundle.ended", waitExport(a) ? 1 : 0, 1);
        const pg::ExportState done = pa.exporting();
        std::printf("bundle: %s, %d of %d done, %d failed, %lld bytes (%s) %s\n", done.ok ? "written" : "not written", done.done, done.total,
                    done.failed, static_cast<long long>(done.out.bytes), done.out.method.c_str(), done.why.c_str());
        P.eq("bundle.written", done.ok && done.finished && done.done == static_cast<int>(names.size()) && done.failed == 0 && bundle.existsAsFile()
                                   && done.out.method == "bundle" && done.out.bytes == bundle.getSize() ? 1 : 0, 1);
        P.eq("bundle.parsed_on_its_thread", ps::parses() - parsesBefore >= 2 ? 1 : 0, 1);
        {
            juce::ZipFile zip(bundle);
            const auto entry = [&](const juce::String& path) -> std::string {
                const int i = zip.getIndexOfFileName(path);
                if (i < 0)
                    return {};
                const std::unique_ptr<juce::InputStream> in(zip.createStreamForEntry(i));
                return in != nullptr ? in->readEntireStreamAsString().toStdString() : std::string();
            };
            const juce::var m = juce::JSON::parse(juce::String(entry(px::kBundleManifest)));
            bool listed = m["projects"].size() == static_cast<int>(names.size());
            for (int k = 0; listed && k < m["projects"].size(); ++k)
                listed = m["projects"][k]["file"].toString().toStdString() == files[static_cast<std::size_t>(k)]
                      && zip.getIndexOfFileName(m["projects"][k]["file"].toString()) >= 0;
            P.eq("bundle.manifest", m["format"].toString() == px::kBundleFormat && static_cast<int>(m["version"]) == 1
                                        && m["kind"].toString() == (kInstrument ? "instrument" : "effect")
                                        && m["plugin"].toString() == pg::product::kName && listed ? 1 : 0, 1);
            P.eq("bundle.entries", zip.getNumEntries(), static_cast<int>(names.size()) + 1);
            if (!factoryOne.empty())
            {
                P.eq("bundle.factory_own_name", files[2] == factoryOwn + ".fmpack" && m["projects"][2]["name"].toString().toStdString() == factoryOwn
                                                    ? 1 : 0, 1);
                P.eq("bundle.case_unique", files[3] == caseTwin + " 2.fmpack" ? 1 : 0, 1);
            }
            else
                probe::skip(P, "bundle.factory_own_name", "this product has no factory project");
            // Unzipped by hand: a member is an ordinary package.
            const juce::File member = out.getChildFile("Member.fmpack");
            juce::MemoryBlock body;
            if (const int mi = zip.getIndexOfFileName("Glass Bloom.fmpack"); mi >= 0)
                if (const std::unique_ptr<juce::InputStream> in(zip.createStreamForEntry(mi)); in != nullptr)
                    in->readIntoMemoryBlock(body);
            member.replaceWithData(body.getData(), body.getSize());
            const std::optional<ps::Project> alone = px::read(member, &why);
            P.eq("bundle.member_alone", alone && original && sameVersions(*alone, *original) && body.getSize() > 4
                                             && std::memcmp(body.getData(), "FMPK", 4) == 0 ? 1 : 0, 1);
            P.eq("bundle.no_id", alone && alone->id.empty() ? 1 : 0, 1);
        }
        why.clear();
        P.eq("bundle.read_refuses", !px::read(bundle, &why) && why.find("bundle") != std::string::npos ? 1 : 0, 1);
        // In again: every project, each as it went.
        {
            pg::Imported in;
            const bool imported = pa.importProjects(bundle.getFullPathName().toStdString(), in, why);
            std::printf("bundle imported: %zu projects, %zu refused\n", in.names.size(), in.refused.size());
            P.eq("bundle.imported", imported && in.names.size() == names.size() && in.refused.empty() ? 1 : 0, 1);
            const std::optional<ps::Project> glass = in.names.empty() ? std::nullopt : ps::load(in.names[0]);
            P.eq("bundle.same_project", glass && original && sameVersions(*glass, *original) && glass->presets.size() == 2
                                            && glass->info == original->info && glass->createdMs == original->createdMs ? 1 : 0, 1);
            const std::optional<ps::Project> sampled = in.names.size() < 2 ? std::nullopt : ps::load(in.names[1]);
            P.eq("bundle.same_samples", sampled && sampled->samples.size() == 1 && sampled->samples[0].bytes == sampleBytes
                                            && sampled->latest().samples.size() == 1 && sampled->latest().samples[0].name == "kick.wav"
                                            && sampled->latest().samples[0].hash == sampleHash ? 1 : 0, 1);
            if (!factoryOne.empty())
                P.eq("bundle.factory_in_as_own", in.names.size() >= 3 && !pg::isFactoryName(in.names[2])
                                                     && ps::sameName(in.names[2].substr(0, factoryOwn.size()), factoryOwn) ? 1 : 0, 1);
            std::string one;
            P.eq("bundle.import_one_name", pa.importProject(bundle.getFullPathName().toStdString(), one, why) && !one.empty() ? 1 : 0, 1);
        }
        // A bundle with one of the other kind: this kind's taken, the other refused by name.
        {
            ps::Project mine = *original;
            mine.name = "Kind Mine";
            std::string other = ps::toJson(*original);
            const std::string kind = std::string("\"kind\": \"") + (kInstrument ? "instrument" : "effect") + "\"";
            if (const std::size_t at = other.find(kind); at != std::string::npos)
                other.replace(at, kind.size(), std::string("\"kind\": \"") + (kInstrument ? "effect" : "instrument") + "\"");
            const std::vector<uint8_t> a1 = packageOf(ps::toJson(mine), px::Method::stored);
            const std::vector<uint8_t> a2 = packageOf(other, px::Method::stored);
            const std::string manifest = "{\"format\": \"funk-playground-bundle\", \"version\": 1, \"projects\": ["
                                         "{\"name\": \"Kind Mine\", \"file\": \"Kind Mine.fmpack\"}, "
                                         "{\"name\": \"Kind Other\", \"file\": \"Kind Other.fmpack\"}]}";
            juce::ZipFile::Builder zb;
            zb.addEntry(new juce::MemoryInputStream(manifest.data(), manifest.size(), true), 9, "bundle.json", juce::Time::getCurrentTime());
            zb.addEntry(new juce::MemoryInputStream(a1.data(), a1.size(), true), 0, "Kind Mine.fmpack", juce::Time::getCurrentTime());
            zb.addEntry(new juce::MemoryInputStream(a2.data(), a2.size(), true), 0, "Kind Other.fmpack", juce::Time::getCurrentTime());
            const juce::File mixed = out.getChildFile("Mixed.zip");
            {
                juce::FileOutputStream os(mixed);
                zb.writeToStream(os, nullptr);
            }
            pg::Imported in;
            const bool ok = pa.importProjects(mixed.getFullPathName().toStdString(), in, why);
            std::printf("mixed: %s\n", in.refused.empty() ? "nothing refused" : in.refused.front().c_str());
            P.eq("bundle.other_kind_refused", ok && in.names == std::vector<std::string>{ "Kind Mine" } && in.refused.size() == 1
                                                  && in.refused[0].rfind("Kind Other:", 0) == 0
                                                  && in.refused[0].find(kInstrument ? "effect" : "instrument") != std::string::npos
                                                  ? 1 : 0, 1);
        }
        const auto temps = [&] {
            int n = 0;
            for (const juce::File& f : out.findChildFiles(juce::File::findFiles, false, "*.writing"))
                n += f.getFileName().startsWithChar('.') ? 1 : 0;
            return n;
        };
        // A cancel: nothing left.
        {
            const juce::File cancelled = out.getChildFile("Cancelled.zip");
            a.setExportGate(true);
            P.eq("cancel.started", pa.startExport(names, false, true, cancelled.getFullPathName().toStdString(), why) ? 1 : 0, 1);
            pa.cancelExport();
            a.setExportGate(false);
            P.eq("cancel.ended", waitExport(a) ? 1 : 0, 1);
            const pg::ExportState st = pa.exporting();
            P.eq("cancel.no_file", !st.ok && st.cancelled && !cancelled.exists() && temps() == 0 ? 1 : 0, 1);
        }
        // An exception with the temporary written (fminus/Failure.h's seam): the export fails in words, the folder
        // holds nothing new (no file, no temporary), and the next export is taken as any (one project, then a bundle).
        for (const bool single : { true, false })
        {
            const juce::File target = out.getChildFile(single ? "Thrown.fmpack" : "Thrown.zip");
            const int filesBefore = out.getNumberOfChildFiles(juce::File::findFiles | juce::File::ignoreHiddenFiles);
            pg::failure::plant("export", pg::failure::Kind::badAlloc);
            const std::vector<std::string> which = single ? std::vector<std::string>{ "Glass Bloom" } : names;
            const bool go = pa.startExport(which, true, true, target.getFullPathName().toStdString(), why);
            const bool ended = waitExport(a);
            const int fired = pg::failure::fired();
            pg::failure::unplant();
            const pg::ExportState st = pa.exporting();
            std::printf("thrown (%s): fired %d, %s\n", single ? "one" : "bundle", fired, st.why.c_str());
            P.eq(single ? "thrown.single_in_words" : "thrown.bundle_in_words",
                 go && ended && fired == 1 && !st.ok && !st.cancelled
                     && st.why == "the plugin itself failed while exporting: out of memory; this is not a fault in your program" ? 1 : 0, 1);
            P.eq(single ? "thrown.single_nothing_left" : "thrown.bundle_nothing_left",
                 !target.exists() && temps() == 0
                     && out.getNumberOfChildFiles(juce::File::findFiles | juce::File::ignoreHiddenFiles) == filesBefore ? 1 : 0, 1);
            const bool again = pa.startExport(which, true, true, target.getFullPathName().toStdString(), why) && waitExport(a);
            P.eq(single ? "thrown.single_next" : "thrown.bundle_next", again && pa.exporting().ok && target.existsAsFile() ? 1 : 0, 1);
            target.deleteFile();
        }
        // A file made at the target meanwhile: never replaced (a bundle, then one project).
        for (const bool single : { false, true })
        {
            const juce::File target = out.getChildFile(single ? "Taken.fmpack" : "Taken.zip");
            target.deleteFile();
            a.setExportGate(true);
            const std::vector<std::string> which = single ? std::vector<std::string>{ "Glass Bloom" } : names;
            const bool go = pa.startExport(which, true, true, target.getFullPathName().toStdString(), why);
            target.replaceWithText("the user's own file");
            a.setExportGate(false);
            (void)waitExport(a);
            const pg::ExportState st = pa.exporting();
            std::printf("taken (%s): %s\n", single ? "one" : "bundle", st.why.c_str());
            P.eq(single ? "replace.single_kept" : "replace.bundle_kept",
                 go && !st.ok && !st.cancelled && target.loadFileAsString() == "the user's own file" && temps() == 0
                     && st.why.find("there already") != std::string::npos ? 1 : 0, 1);
        }
        // One project through the job: the bytes exportProject wrote.
        {
            const juce::File one = out.getChildFile("One.fmpack");
            P.eq("single.started", pa.startExport({ "Glass Bloom" }, true, true, one.getFullPathName().toStdString(), why) ? 1 : 0, 1);
            P.eq("single.ended", waitExport(a) ? 1 : 0, 1);
            const pg::ExportState st = pa.exporting();
            P.eq("single.same_bytes", st.ok && st.done == 1 && st.out.versions == 30 && bytesOf(one) == pb ? 1 : 0, 1);
            // A file there already: refused at once, for one project and for several, the file as it was.
            const std::vector<uint8_t> was = bytesOf(one);
            std::string w;
            P.eq("replace.single_refused_at_once", !pa.startExport({ "Glass Bloom" }, true, false, one.getFullPathName().toStdString(), w)
                                                       && w.find("there already") != std::string::npos && !pa.exporting().busy
                                                       && bytesOf(one) == was ? 1 : 0, 1);
            P.eq("replace.bundle_refused_at_once", !pa.startExport(names, false, true, bundle.getFullPathName().toStdString(), w)
                                                       && w.find("there already") != std::string::npos && !pa.exporting().busy
                                                       && bundle.existsAsFile() ? 1 : 0, 1);
        }
        // The limits.
        {
            std::vector<std::string> many(static_cast<std::size_t>(px::kMaxBundleProjects) + 1, "Glass Bloom");
            std::string w;
            P.eq("limit.count", !pa.startExport(many, true, true, out.getChildFile("Many.zip").getFullPathName().toStdString(), w)
                                    && w.find("256") != std::string::npos ? 1 : 0, 1);
            P.eq("limit.full_path", pa.startExport({ "Glass Bloom" }, true, true, "relative.zip", w) ? 0 : 1, 1);
            const juce::File huge = dir.getChildFile("projects").getChildFile("Huge.fmproject");
            std::error_code ec;
            {
                juce::FileOutputStream h(huge);
            }
            std::filesystem::resize_file(std::filesystem::path(huge.getFullPathName().toStdString()),
                                         static_cast<std::uintmax_t>(px::kMaxBundleBytes) + 1, ec);
            const juce::File big = out.getChildFile("Big.zip");
            const bool go = !ec && pa.startExport({ "Huge", "Glass Bloom" }, true, true, big.getFullPathName().toStdString(), w);
            (void)waitExport(a);
            const pg::ExportState st = pa.exporting();
            std::printf("too large: %s\n", st.why.c_str());
            P.eq("limit.bytes", go && !st.ok && st.why.find("GB") != std::string::npos && st.done == 0 && !big.exists() ? 1 : 0, 1);
            huge.deleteFile();
        }
        // A processor that goes with an export held: cancelled and waited for, no file.
        {
            const juce::File gone = out.getChildFile("Gone.zip");
            {
                pg::Processor c;
                c.setExportGate(true);
                P.eq("goes.started", c.editorPort().startExport(names, true, true, gone.getFullPathName().toStdString(), why) ? 1 : 0, 1);
            }
            P.eq("goes.no_file", !gone.exists() && temps() == 0 ? 1 : 0, 1);
        }
    }

    ps::setDirectoryForTests({});
    dir.deleteRecursively();
    return P.finish();
}
