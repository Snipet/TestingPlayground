// Source/editor/ExportCard.cpp: see ExportCard.h.
#include "editor/ExportCard.h"

#include "editor/ChatItems.h"
#include "editor/ChatStyle.h"
#include "editor/Items.h"
#include "fminus/Numbers.h"

#include "Product.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <utility>

namespace playground::ui
{
    namespace
    {
        constexpr float kBoxW = 760.0f, kBoxH = 620.0f;
        constexpr float kBulkH = 330.0f;                 // the bulk card's: no info fields
        constexpr float kPad = 24.0f;
        constexpr float kCaption = 18.0f;                // a caption over its field
        constexpr float kGap = 14.0f;                    // between the parts
        constexpr float kPillH = 26.0f;
        constexpr float kButtonH = 32.0f;
        constexpr float kLineH = 18.0f;                  // the description's lines
        constexpr uint32_t kBoxId = ExportCard::kA11yBase, kDescriptionId = kBoxId + 1, kAuthorId = kBoxId + 2,
                           kTagsId = kBoxId + 3, kVersionsId = kBoxId + 4, kDoneId = kBoxId + 5, kSourceId = kBoxId + 6,
                           kPackageId = kBoxId + 7, kNamesId = kBoxId + 8, kCategoryId = kBoxId + 0x100, kGenreId = kBoxId + 0x200;

        float pillW(const std::string& label) { return std::round(7.2f * static_cast<float>(label.size()) + 26.0f); }

        bool sameCategory(const std::string& a, const std::string& b)   // case aside
        {
            return a.size() == b.size() && std::equal(a.begin(), a.end(), b.begin(), [](char x, char y) {
                       return std::tolower(static_cast<unsigned char>(x)) == std::tolower(static_cast<unsigned char>(y));
                   });
        }

        std::string joined(const std::vector<std::string>& v)
        {
            std::string out;
            for (const std::string& s : v)
                out += (out.empty() ? "" : ", ") + s;
            return out;
        }

        // "warm, analog,, slow attack" as words (the store tidies them further).
        std::vector<std::string> split(const std::string& s)
        {
            std::vector<std::string> out;
            std::size_t at = 0;
            while (at <= s.size())
            {
                const std::size_t end = std::min(s.find(',', at), s.size());
                std::string w = s.substr(at, end - at);
                while (!w.empty() && w.front() == ' ')
                    w.erase(w.begin());
                while (!w.empty() && w.back() == ' ')
                    w.pop_back();
                if (!w.empty())
                    out.push_back(std::move(w));
                at = end + 1;
            }
            return out;
        }

        bool has(const std::vector<std::string>& v, const std::string& s) { return std::find(v.begin(), v.end(), s) != v.end(); }

        std::string sizeText(int64_t b)
        {
            const auto one = [](double v, const char* unit) {
                char buf[32];
                numbers::format(buf, sizeof buf, v < 10.0 ? "%.1f %s" : "%.0f %s", v, unit);
                return std::string(buf);
            };
            if (b < 1024)
                return std::to_string(b) + " bytes";
            if (b < 1024 * 1024)
                return one(static_cast<double>(b) / 1024.0, "KB");
            if (b < int64_t{ 1024 } * 1024 * 1024)
                return one(static_cast<double>(b) / (1024.0 * 1024.0), "MB");
            return one(static_cast<double>(b) / (1024.0 * 1024.0 * 1024.0), "GB");
        }

        // The bulk card's names: as many as fit in `lines` lines of `maxW`, then "and 8 more".
        std::vector<std::string> nameLines(const funkgui::Canvas& c, const std::vector<std::string>& names, const funkgui::TextStyle& st,
                                           float maxW, int lines)
        {
            std::vector<std::string> out(1);
            for (std::size_t i = 0; i < names.size(); ++i)
            {
                const std::string name = asciiText(ownName(names[i])) + (i + 1 < names.size() ? "," : "");
                const std::size_t left = names.size() - i - 1;
                const std::string more = left > 0 ? " and " + std::to_string(left) + " more" : std::string();
                std::string& line = out.back();
                const std::string tried = line.empty() ? name : line + " " + name;
                // The last line keeps room for "and N more" after it.
                const bool last = static_cast<int>(out.size()) == lines;
                if (c.textWidth((tried + (last ? more : std::string())).c_str(), st) <= maxW || line.empty())
                {
                    line = tried;
                    continue;
                }
                if (!last)
                {
                    out.push_back(name);
                    continue;
                }
                std::string cut = line;
                if (!cut.empty() && cut.back() == ',')
                    cut.pop_back();
                line = cut + " and " + std::to_string(names.size() - i) + " more";
                return out;
            }
            return out;
        }

        // The description's lines at `maxW`: each line's first byte (words kept whole while they fit).
        std::vector<std::size_t> wrap(const funkgui::Canvas& c, const std::string& s, const funkgui::TextStyle& st, float maxW)
        {
            std::vector<std::size_t> starts{ 0 };
            std::size_t start = 0;
            while (start < s.size())
            {
                std::size_t end = start, lastSpace = std::string::npos;
                while (end < s.size() && c.textWidth(s.substr(start, end - start + 1).c_str(), st) <= maxW)
                {
                    if (s[end] == ' ')
                        lastSpace = end;
                    ++end;
                }
                if (end >= s.size())
                    break;
                const std::size_t next = lastSpace != std::string::npos && lastSpace > start ? lastSpace + 1 : std::max(end, start + 1);
                starts.push_back(next);
                start = next;
            }
            return starts;
        }
    }

    std::vector<std::string> ExportCard::categories()
    {
        std::vector<std::string> out;
        if constexpr (product::kIsInstrument)
            for (const char* c : kInstrumentCategories)
                out.emplace_back(c);
        else
            for (const char* c : kEffectCategories)
                out.emplace_back(c);
        return out;
    }

    // This kind's categories, and the project's own when it is none of them (one typed in PROJECTS), last.
    std::vector<std::string> ExportCard::choices() const
    {
        std::vector<std::string> out = categories();
        if (!saved_.category.empty() && std::none_of(out.begin(), out.end(), [&](const std::string& c) { return sameCategory(c, saved_.category); }))
            out.push_back(saved_.category);
        return out;
    }

    void ExportCard::open(const std::vector<std::string>& projects)
    {
        if (projects.size() <= 1)
        {
            if (!projects.empty())
                open(projects.front());
            return;
        }
        open(projects.front());
        projects_ = projects;
        readOnly_ = false;
        reading_ = false;
        bytes_ = 0;
        std::vector<ProjectEntry> all = port_.projectsPolled();
        const std::vector<ProjectEntry> factory = port_.factoryProjects();
        all.insert(all.end(), factory.begin(), factory.end());
        for (const ProjectEntry& e : all)
            if (has(projects_, e.name))
                bytes_ += e.bytes;
        ++revision_;
    }

    void ExportCard::open(const std::string& project)
    {
        open_ = true;
        project_ = project;
        projects_ = { project };
        running_ = false;
        cancel_ = false;
        done_ = total_ = 0;
        readOnly_ = isFactoryName(project);
        allVersions_ = true;
        focus_ = Field::description;
        want_ = Want::none;
        why_.clear();
        failed_ = false;
        unkept_.reset();
        read();
        ++revision_;
    }

    // Its info and counts from the store's cache (projectPolled, projectsPolled): never a project's file read whole here.
    // One the cache lacks is read on the store's Reader; until then the fields are empty and take nothing (reading_),
    // and poll() fills them once it has read it.
    void ExportCard::read()
    {
        readSeen_ = port_.projectsRead();
        const ProjectDetail d = port_.projectPolled(project_);
        reading_ = d.exists && !d.read;
        saved_ = d.info;
        // One of the kind's in another case ("pad", kept so elsewhere) is that one, its pill lit: the file keeps its
        // spelling until the info changes.
        for (const std::string& c : categories())
            if (sameCategory(c, saved_.category))
                saved_.category = c;
        description_.set(saved_.description, kDescriptionLength);
        author_.set(saved_.author, kAuthorLength);
        tags_.set(joined(saved_.tags), kTagsLength);
        for (funkgui::text::LineEdit* f : { &description_, &author_, &tags_ })
            f->allSelected = false;
        category_ = saved_.category;
        genres_ = saved_.genres;
        shown_ = info();
        versions_ = latest_ = presets_ = 0;
        const std::vector<ProjectEntry> all = readOnly_ ? port_.factoryProjects() : port_.projectsPolled();
        for (const ProjectEntry& e : all)
            if (e.name == project_)
            {
                versions_ = e.versions;
                latest_ = e.latest;
                presets_ = e.presets;
            }
    }

    bool ExportCard::poll()
    {
        if (!open_ || bulk() || port_.projectsRead() == readSeen_)
            return false;
        if (!reading_ && !(info() == shown_))
        {
            readSeen_ = port_.projectsRead();            // the fields being edited stay as typed
            return false;
        }
        read();
        ++revision_;
        return true;
    }

    void ExportCard::close(bool again)
    {
        const ProjectInfo now = info();
        const bool changed = !(now == shown_);
        const bool kept = keepInfo("Not kept (close again to leave the edits): ");   // what to do first: a long reason is cut
        if (!kept && (unkept_ != now || !again))
        {
            unkept_ = now;                               // the card stays, once, with the edits still in it
            return;
        }
        if (changed)
            notice_ = (kept ? "INFO KEPT: " : "INFO NOT KEPT: ") + upper(project_);
        open_ = false;
        ++revision_;
    }

    ProjectInfo ExportCard::info() const
    {
        return { description_.buffer, author_.buffer, category_, split(tags_.buffer), genres_ };
    }

    bool ExportCard::keepInfo(const char* lead)
    {
        ProjectInfo now = info();
        if (locked() || now == shown_)                   // a factory project's info stays as it is (and one not read yet
            return true;                                 // has none to keep)
        if (now.tags == shown_.tags)
            now.tags = saved_.tags;                      // not edited: as the project has them
        std::string why;
        if (!port_.setProjectInfo(project_, now, why))
        {
            why_ = lead + why + ".";
            failed_ = true;
            ++revision_;
            return false;
        }
        saved_ = port_.projectPolled(project_).info;    // the store keeps what it wrote: no file read
        shown_ = info();
        return true;
    }

    void ExportCard::ask(Want w)
    {
        if (running_)
            return;                                      // one at a time: Cancel first
        if (!keepInfo())
            return;
        want_ = w;
        why_ = "Choose where it goes.";
        failed_ = false;
        ++revision_;
    }

    ExportCard::Want ExportCard::takeWant()
    {
        const Want w = want_;
        want_ = Want::none;
        return w;
    }

    void ExportCard::exported(bool ok, const std::string& line)
    {
        why_ = line;
        failed_ = !ok;
        running_ = false;
        cancel_ = false;
        ++revision_;
    }

    void ExportCard::started(const std::string& line)
    {
        why_ = line;
        failed_ = false;
        running_ = true;
        cancel_ = false;
        done_ = 0;
        total_ = static_cast<int>(projects_.size());
        ++revision_;
    }

    void ExportCard::progress(int done, int total)
    {
        if (done == done_ && total == total_)
            return;
        done_ = done;
        total_ = total;
        if (bulk())
            why_ = "Exporting " + std::to_string(std::min(done + 1, total)) + " of " + std::to_string(total) + "...";
        ++revision_;
    }

    bool ExportCard::takeCancel() { return std::exchange(cancel_, false); }

    std::string ExportCard::takeNotice()
    {
        std::string n;
        n.swap(notice_);
        return n;
    }

    funkgui::text::LineEdit& ExportCard::field(Field f)
    {
        return f == Field::description ? description_ : f == Field::author ? author_ : tags_;
    }

    const funkgui::text::LineEdit& ExportCard::field(Field f) const
    {
        return f == Field::description ? description_ : f == Field::author ? author_ : tags_;
    }

    void ExportCard::focusOn(Field f)
    {
        focus_ = f;
        funkgui::text::LineEdit& e = field(f);
        e.allSelected = false;
        e.caret = static_cast<int>(e.buffer.size());
        ++revision_;
    }

    ExportCard::Places ExportCard::places(float width, float height) const
    {
        const float w = std::min(kBoxW, width - 32.0f), h = std::min(bulk() ? kBulkH : kBoxH, height - 32.0f);
        const funkgui::Rect box{ std::round((width - w) * 0.5f), std::round((height - h) * 0.45f), w, h };
        const float x0 = box.x + kPad, inner = w - 2.0f * kPad;
        const auto flow = [&](const std::vector<std::string>& labels, float y, std::vector<funkgui::Rect>& out) {
            float x = x0, row = y;
            for (const std::string& l : labels)
            {
                const float pw = pillW(l);
                if (x + pw > x0 + inner && x > x0)
                {
                    x = x0;
                    row += kPillH + 6.0f;
                }
                out.push_back({ x, row, pw, kPillH });
                x += pw + 6.0f;
            }
            return row + kPillH;
        };
        std::vector<std::string> genres;
        for (const char* g : kGenres)
            genres.emplace_back(g);
        Places at;
        if (bulk())
        {
            // No info fields: the names, the versions' switch, the buttons.
            at.box = box;
            const float by = box.bottom() - kPad - kButtonH;
            at.names = { x0, box.y + 84.0f + kCaption, inner, 3.0f * kLineH + 16.0f };
            at.versions = { x0, at.names.bottom() + kGap, 260.0f, kPillH };
            const float packW = pillW("Export packages (.fmpack)"), sourceW = pillW("Export sources (.zip)");
            at.package = { box.right() - kPad - packW, by, packW, kButtonH };
            at.source = { at.package.x - 8.0f - sourceW, by, sourceW, kButtonH };
            at.done = { x0, by, 84.0f, kButtonH };
            return at;
        }
        for (int lines = 4; lines >= 1; --lines)
        {
            at = {};
            at.box = box;
            at.descriptionLines = lines;
            float y = box.y + 84.0f + kCaption;
            at.description = { x0, y, inner, static_cast<float>(lines) * kLineH + 16.0f };
            y = at.description.bottom() + kGap + kCaption;
            const float authorW = std::round(inner * 0.36f);
            at.author = { x0, y, authorW, 34.0f };
            at.tags = { x0 + authorW + 12.0f, y, inner - authorW - 12.0f, 34.0f };
            y = at.author.bottom() + kGap + kCaption;
            y = flow(choices(), y, at.categories) + kGap + kCaption;
            y = flow(genres, y, at.genres) + kGap;
            at.versions = { x0, y, 230.0f, kPillH };
            const float by = box.bottom() - kPad - kButtonH;
            const float packW = pillW("Export package (.fmpack)"), sourceW = pillW("Export source (.zip)");
            at.package = { box.right() - kPad - packW, by, packW, kButtonH };
            at.source = { at.package.x - 8.0f - sourceW, by, sourceW, kButtonH };
            at.done = { x0, by, 84.0f, kButtonH };
            if (at.versions.bottom() + 26.0f <= by || lines == 1)
                break;
        }
        return at;
    }

    void ExportCard::pointerDown(funkgui::Point p, float width, float height, int clicks)
    {
        const Places at = places(width, height);
        if (!at.box.contains(p))
        {
            close(clicks <= 1);                          // as Done: the Panel drops the press
            return;
        }
        if (!locked() && at.description.contains(p))
            focusOn(Field::description);
        else if (!locked() && at.author.contains(p))
            focusOn(Field::author);
        else if (!locked() && at.tags.contains(p))
            focusOn(Field::tags);
        else if (at.versions.contains(p))
            allVersions_ = !allVersions_;
        else if (at.done.contains(p))
        {
            if (running_)
                cancel_ = true;                          // Cancel: the Panel cancels the job, the card stays
            else
                close(clicks <= 1);
        }
        else if (at.source.contains(p))
            ask(Want::source);
        else if (at.package.contains(p))
            ask(Want::package);
        else if (!locked())
        {
            const std::vector<std::string> cats = choices();
            for (std::size_t i = 0; i < at.categories.size(); ++i)
                if (at.categories[i].contains(p))
                    category_ = category_ == cats[i] ? std::string() : cats[i];
            for (std::size_t i = 0; i < at.genres.size(); ++i)
                if (at.genres[i].contains(p))
                {
                    const std::string g = kGenres[i];
                    if (has(genres_, g))
                        genres_.erase(std::find(genres_.begin(), genres_.end(), g));
                    else
                        genres_.push_back(g);
                }
        }
        ++revision_;
    }

    void ExportCard::key(const funkgui::KeyEvent& e, funkgui::HostServices* host, float /*width*/, float /*height*/)
    {
        using funkgui::Key;
        const int most = focus_ == Field::description ? kDescriptionLength : focus_ == Field::author ? kAuthorLength : kTagsLength;
        funkgui::text::LineEdit& f = field(focus_);
        if (e.key == Key::escape)
        {
            // A key's event does not say it is a repeat: held, they come closer together than this (about half a second
            // before the first).
            constexpr double kHeld = 0.75;
            const double now = host != nullptr ? host->nowSeconds() : 0.0;
            const bool held = host != nullptr && now - escapeAt_ < kHeld;
            escapeAt_ = now;
            close(!held);
        }
        else if (locked())
            return;                                      // no field takes a key
        else if (e.key == Key::tab || e.key == Key::enter)
        {
            const int step = e.key == Key::tab && e.mods.shift ? 2 : 1;
            if (e.key == Key::enter && focus_ == Field::tags)
                return;
            focusOn(static_cast<Field>((static_cast<int>(focus_) + step) % 3));
        }
        else if (e.key == Key::character && e.mods.cmd && (e.ch == 'v' || e.ch == 'V'))
        {
            if (host != nullptr)
                f.paste(host->clipboardText(), most);
        }
        else if (e.key == Key::character && e.mods.cmd && (e.ch == 'a' || e.ch == 'A'))
            f.allSelected = !f.buffer.empty();
        else
            f.key(e, most);
        ++revision_;
    }

    funkgui::Cursor ExportCard::cursor(funkgui::Point p, float width, float height) const
    {
        const Places at = places(width, height);
        if (at.versions.contains(p) || at.done.contains(p) || at.source.contains(p) || at.package.contains(p))
            return funkgui::Cursor::pointingHand;
        if (locked())
            return funkgui::Cursor::normal;
        for (const auto* list : { &at.categories, &at.genres })
            for (const funkgui::Rect& r : *list)
                if (r.contains(p))
                    return funkgui::Cursor::pointingHand;
        return funkgui::Cursor::normal;
    }

    void ExportCard::draw(funkgui::Canvas& c, const funkgui::Theme& th, float width, float height, funkgui::Point pointer,
                          bool hasPointer) const
    {
        const chat::Palette p = chat::palette(th);
        const Places at = places(width, height);
        const funkgui::Rect& box = at.box;
        c.rrect(0.0f, 0.0f, width, height, 0.0f, th.ground.withAlpha(0.68f));
        constexpr funkgui::Col black{ 0, 0, 0, 255 };
        for (int k = 3; k >= 1; --k)
        {
            const float g = static_cast<float>(k) * 3.0f;
            c.rrect(box.x - g, box.y - g + 6.0f, box.w + 2.0f * g, box.h + 2.0f * g, 16.0f + g, black.withAlpha(0.07f));
        }
        c.rrect(box.x, box.y, box.w, box.h, 16.0f, p.card, 1.0f, p.cardEdge);

        // The title: the project, its versions and presets; what the card is for.
        const float x = box.x + kPad;
        c.rrect(x, box.y + 22.0f, 30.0f, 30.0f, 9.0f, p.accent.withAlpha(0.16f));
        chat::drawIcon(c, chat::Icon::arrowUp, x + 15.0f, box.y + 37.0f, 15.0f, p.accent);
        const std::string title = bulk() ? "Export " + countText(static_cast<int>(projects_.size())) : "Export " + asciiText(project_);
        c.text(fitText(c, title, chat::kH2, box.w * 0.6f).c_str(), x + 42.0f, c.capCentreTop(box.y + 37.0f, chat::kH2), chat::kH2, p.text);
        const std::string facts = bulk() ? sizeText(bytes_) + " of project files"
                                         : "v" + std::to_string(latest_) + "   " + std::to_string(versions_) + (versions_ == 1 ? " version   " : " versions   ")
                                               + std::to_string(presets_) + (presets_ == 1 ? " preset" : " presets");
        c.text(facts.c_str(), box.right() - kPad, c.capCentreTop(box.y + 37.0f, chat::kSmall), chat::kSmall, p.faint, funkgui::Align::right);
        c.text(fitText(c, bulk()      ? std::string("One .zip holding each project's own export; their chats with Claude never go (they stay on ")
                                              + kThisMachine + ")."
                          : readOnly_ ? std::string("A factory project, read-only: its info goes with it as it is. Your own copy's is yours to change.")
                                      : std::string("What it is goes with it; its chats with Claude never do (they stay on ") + kThisMachine + ").",
                       chat::kSmall, box.w - 2.0f * kPad).c_str(),
               x, c.capCentreTop(box.y + 62.0f, chat::kSmall), chat::kSmall, p.soft);
        // The buttons (Done is Cancel while an export runs; the exports wait for it).
        const auto button = [&](const funkgui::Rect& r, const char* label, bool primary) {
            const bool enabled = !running_ || &r == &at.done;
            const bool hover = enabled && hasPointer && r.contains(pointer);
            const funkgui::Col fill = primary ? (hover ? funkgui::mix(p.accent, p.text, 0.12f) : p.accent) : (hover ? p.hover : p.card.withAlpha(0.0f));
            c.rrect(r.x, r.y, r.w, r.h, r.h * 0.5f, enabled ? fill : fill.withAlpha(primary ? 0.35f : 0.0f), primary ? 0.0f : 1.0f, p.composerEdge);
            const funkgui::TextStyle& st = primary ? chat::kSmallStrong : chat::kSmall;
            c.text(label, r.centreX(), c.capCentreTop(r.centreY(), st), st,
                   !enabled ? p.faint : primary ? p.onAccent : (hover ? p.text : p.soft), funkgui::Align::centre);
        };
        const auto versionsPill = [&](const std::string& label) {
            const funkgui::Rect& r = at.versions;
            const bool hover = !running_ && hasPointer && r.contains(pointer);
            c.rrect(r.x, r.y, r.w, r.h, r.h * 0.5f, hover ? p.hover : p.composer, 1.0f, p.composerEdge);
            c.rrect(r.x + 8.0f, r.y + 6.0f, 14.0f, 14.0f, 4.0f, allVersions_ ? p.accent : p.card, 1.0f, allVersions_ ? p.accent : p.composerEdge);
            if (allVersions_)
                chat::drawIcon(c, chat::Icon::check, r.x + 15.0f, r.centreY(), 10.0f, p.onAccent);
            c.text(label.c_str(), r.x + 30.0f, c.capCentreTop(r.centreY(), chat::kSmall), chat::kSmall, p.soft);
        };
        // The line over the buttons (what it does, how it went), and, while it runs, how far it has come.
        const auto sayLine = [&] {
            const std::string said = why_.empty() && reading_ ? std::string(kReading) : why_;
            float lineY = at.done.y - 16.0f;
            if (running_ && total_ > 1)
            {
                const funkgui::Rect bar{ x, at.done.y - 14.0f, box.w - 2.0f * kPad, 4.0f };
                c.rrect(bar.x, bar.y, bar.w, bar.h, 2.0f, p.composer, 1.0f, p.composerEdge);
                const float f = std::clamp(static_cast<float>(done_) / static_cast<float>(total_), 0.0f, 1.0f);
                if (f > 0.0f)
                    c.rrect(bar.x, bar.y, std::max(4.0f, bar.w * f), bar.h, 2.0f, p.accent);
                lineY = bar.y - 12.0f;
            }
            if (!said.empty())
                c.text(fitText(c, said, chat::kSmall, box.w - 2.0f * kPad).c_str(), x + 2.0f, c.capCentreTop(lineY, chat::kSmall), chat::kSmall,
                       failed_ ? p.danger : p.soft);
        };
        if (bulk())
        {
            const funkgui::Rect& r = at.names;
            c.text("PROJECTS", r.x + 2.0f, c.capCentreTop(r.y - 10.0f, chat::kSmallStrong), chat::kSmallStrong, p.faint);
            c.rrect(r.x, r.y, r.w, r.h, 10.0f, p.composer, 1.0f, p.composerEdge);
            const std::vector<std::string> lines = nameLines(c, projects_, chat::kBody, r.w - 28.0f, 3);
            for (std::size_t i = 0; i < lines.size(); ++i)
            {
                const float ly = r.y + 8.0f + static_cast<float>(i) * kLineH;
                c.text(lines[i].c_str(), r.x + 14.0f, c.capCentreTop(ly + 0.5f * kLineH, chat::kBody), chat::kBody, p.text);
            }
            versionsPill(allVersions_ ? "Every version of each" : "The newest version of each");
            sayLine();
            button(at.done, running_ ? "Cancel" : "Done", false);
            button(at.source, "Export sources (.zip)", false);
            button(at.package, "Export packages (.fmpack)", true);
            return;
        }

        const auto caption = [&](const funkgui::Rect& r, const char* text) {
            c.text(text, r.x + 2.0f, c.capCentreTop(r.y - 10.0f, chat::kSmallStrong), chat::kSmallStrong, p.faint);
        };
        const auto focusedOn = [&](Field f) { return !readOnly_ && focus_ == f; };   // read-only: no field takes the caret
        const auto box3 = [&](const funkgui::Rect& r, bool focused) {
            c.rrect(r.x, r.y, r.w, r.h, 10.0f, p.composer, 1.0f, focused ? funkgui::mix(p.composerEdge, p.accent, 0.6f) : p.composerEdge);
        };

        // The description: its lines wrapped, the caret on its line.
        {
            const funkgui::Rect& r = at.description;
            caption(r, "DESCRIPTION");
            box3(r, focusedOn(Field::description));
            const funkgui::TextStyle& st = chat::kBody;
            const float maxW = r.w - 28.0f;
            const std::string& s = description_.buffer;
            const std::vector<std::size_t> starts = wrap(c, s, st, maxW);
            const std::size_t caret = static_cast<std::size_t>(std::clamp(description_.caret, 0, static_cast<int>(s.size())));
            std::size_t caretLine = 0;
            for (std::size_t i = 0; i < starts.size(); ++i)
                if (starts[i] <= caret)
                    caretLine = i;
            const std::size_t lines = static_cast<std::size_t>(at.descriptionLines);
            const std::size_t first = caretLine >= lines ? caretLine - lines + 1 : 0;   // the caret's line in view
            if (s.empty() && !readOnly_)
                c.text("What it is, how it sounds, how to play it", r.x + 14.0f, c.capCentreTop(r.y + 8.0f + 0.5f * kLineH, st), st, p.faint);
            for (std::size_t i = first; i < starts.size() && i < first + lines; ++i)
            {
                const std::size_t end = i + 1 < starts.size() ? starts[i + 1] : s.size();
                const float ly = r.y + 8.0f + static_cast<float>(i - first) * kLineH;
                c.text(s.substr(starts[i], end - starts[i]).c_str(), r.x + 14.0f, c.capCentreTop(ly + 0.5f * kLineH, st), st, p.text);
            }
            if (focusedOn(Field::description))
            {
                const float ly = r.y + 8.0f + static_cast<float>(caretLine - first) * kLineH;
                const float cx = r.x + 14.0f + c.textWidth(s.substr(starts[caretLine], caret - starts[caretLine]).c_str(), st);
                c.rrect(cx, ly + 2.0f, 1.5f, kLineH - 4.0f, 0.75f, p.accent);
            }
        }
        // Author and tags: one line each.
        const auto line = [&](const funkgui::Rect& r, const char* cap, const funkgui::text::LineEdit& e, bool focused, const char* hint) {
            caption(r, cap);
            box3(r, focused);
            const funkgui::TextStyle& st = chat::kBody;
            const float maxW = r.w - 28.0f;
            const float top = c.capCentreTop(r.centreY(), st);
            if (e.buffer.empty())
                c.text(readOnly_ ? "" : hint, r.x + 14.0f, top, st, p.faint);
            else
            {
                if (e.allSelected && focused)
                    c.rrect(r.x + 12.0f, r.y + 8.0f, std::min(c.textWidth(e.buffer.c_str(), st), maxW) + 4.0f, r.h - 16.0f, 3.0f, th.accentDim);
                c.text(fitText(c, e.buffer, st, maxW).c_str(), r.x + 14.0f, top, st, p.text);
            }
            if (focused)
            {
                const std::string before = e.buffer.substr(0, static_cast<std::size_t>(std::clamp(e.caret, 0, static_cast<int>(e.buffer.size()))));
                const float cx = r.x + 14.0f + std::min(c.textWidth(before.c_str(), st), maxW);
                c.rrect(cx, r.y + 9.0f, 1.5f, r.h - 18.0f, 0.75f, p.accent);
            }
        };
        line(at.author, "AUTHOR", author_, focusedOn(Field::author), "Your name");
        line(at.tags, "TAGS (COMMAS BETWEEN)", tags_, focusedOn(Field::tags), "warm, analog, slow attack");

        // The pills: the category (one), the genres (any), and the versions' switch.
        const auto pill = [&](const funkgui::Rect& r, const std::string& label, bool on) {
            const bool hover = !readOnly_ && hasPointer && r.contains(pointer);
            c.rrect(r.x, r.y, r.w, r.h, r.h * 0.5f, on ? p.accent : (hover ? p.hover : p.composer), 1.0f, on ? p.accent : p.composerEdge);
            c.text(label.c_str(), r.centreX(), c.capCentreTop(r.centreY(), chat::kSmall), chat::kSmall, on ? p.onAccent : p.soft,
                   funkgui::Align::centre);
        };
        const std::vector<std::string> cats = choices();
        if (!at.categories.empty())
            caption(at.categories.front(), "CATEGORY");
        for (std::size_t i = 0; i < at.categories.size(); ++i)
            pill(at.categories[i], cats[i], category_ == cats[i]);
        if (!at.genres.empty())
            caption(at.genres.front(), "GENRES");
        for (std::size_t i = 0; i < at.genres.size(); ++i)
            pill(at.genres[i], kGenres[i], has(genres_, kGenres[i]));
        versionsPill(allVersions_ ? "Every version (" + std::to_string(versions_) + ")" : "The newest only (v" + std::to_string(latest_) + ")");
        sayLine();
        button(at.done, running_ ? "Cancel" : "Done", false);
        button(at.source, "Export source (.zip)", false);
        button(at.package, "Export package (.fmpack)", true);
    }

    void ExportCard::accessibility(std::vector<funkgui::A11yItem>& out, float width, float height) const
    {
        const Places at = places(width, height);
        funkgui::A11yItem box;
        box.id = kBoxId;
        box.role = funkgui::a11yrole::group;
        box.bounds = at.box;
        box.title = bulk() ? "Export " + countText(static_cast<int>(projects_.size())) : "Export " + project_;
        box.description = !why_.empty() ? why_
                        : reading_      ? std::string(kReading)
                        : readOnly_     ? "A factory project, read-only: its info goes with it as it is"
                                        : std::string();
        box.help = bulk() ? std::string("One .zip holding each project's own export; their chats with Claude never go: they stay on ") + kThisMachine
                          : std::string("A description, tags and genres go with it; its chats with Claude never do: they stay on ") + kThisMachine;
        out.push_back(box);
        const auto button = [&](uint32_t id, const funkgui::Rect& r, const char* title) {
            funkgui::A11yItem b;
            b.id = id;
            b.parent = kBoxId;
            b.role = funkgui::A11yRole::button;
            b.bounds = r;
            b.title = title;
            b.enabled = !running_ || id == kDoneId;
            out.push_back(std::move(b));
        };
        if (bulk())
        {
            funkgui::A11yItem names;
            names.id = kNamesId;
            names.parent = kBoxId;
            names.role = funkgui::A11yRole::staticText;
            names.bounds = at.names;
            names.title = "Projects";
            for (const std::string& n : projects_)
                names.value += (names.value.empty() ? "" : ", ") + ownName(n);
            out.push_back(std::move(names));
            funkgui::A11yItem it;
            it.id = kVersionsId;
            it.parent = kBoxId;
            it.role = funkgui::A11yRole::toggleButton;
            it.bounds = at.versions;
            it.title = "Every version of each";
            it.checkable = true;
            it.checked = allVersions_;
            it.help = "Else the newest of each only";
            out.push_back(std::move(it));
            button(kDoneId, at.done, running_ ? "Cancel" : "Done");
            button(kSourceId, at.source, "Export sources (.zip)");
            button(kPackageId, at.package, "Export packages (.fmpack)");
            return;
        }
        const auto text = [&](uint32_t id, const funkgui::Rect& r, const char* title, const funkgui::text::LineEdit& e) {
            funkgui::A11yItem it;
            it.id = id;
            it.parent = kBoxId;
            it.role = funkgui::a11yrole::editableText;
            it.bounds = r;
            it.title = title;
            it.value = e.buffer;
            it.readOnly = readOnly_;
            out.push_back(std::move(it));
        };
        text(kDescriptionId, at.description, "Description", description_);
        text(kAuthorId, at.author, "Author", author_);
        text(kTagsId, at.tags, "Tags, commas between", tags_);
        const auto toggle = [&](uint32_t id, const funkgui::Rect& r, const std::string& title, bool on, const char* help,
                                bool enabled) {
            funkgui::A11yItem it;
            it.id = id;
            it.parent = kBoxId;
            it.role = funkgui::A11yRole::toggleButton;
            it.bounds = r;
            it.title = title;
            it.checkable = true;
            it.checked = on;
            it.enabled = enabled;
            it.help = help;
            out.push_back(std::move(it));
        };
        const std::vector<std::string> cats = choices();
        for (std::size_t i = 0; i < at.categories.size(); ++i)
            toggle(kCategoryId + static_cast<uint32_t>(i), at.categories[i], cats[i], category_ == cats[i], "Category", !readOnly_);
        for (std::size_t i = 0; i < at.genres.size(); ++i)
            toggle(kGenreId + static_cast<uint32_t>(i), at.genres[i], kGenres[i], has(genres_, kGenres[i]), "Genre", !readOnly_);
        toggle(kVersionsId, at.versions, "Every version", allVersions_, "Else the newest only", true);
        button(kDoneId, at.done, running_ ? "Cancel" : "Done");
        button(kSourceId, at.source, "Export source (.zip)");
        button(kPackageId, at.package, "Export package (.fmpack)");
    }

    bool ExportCard::a11yAction(uint32_t id, funkgui::A11yAction a, float width, float height)
    {
        const bool field = id == kDescriptionId || id == kAuthorId || id == kTagsId;
        // A tick (Every version, a category, a genre) gets the toggle alone, never a press. A focus takes a field and
        // presses nothing (Items.h).
        if (a != funkgui::A11yAction::press && a != funkgui::A11yAction::toggle && !(a == funkgui::A11yAction::focus && field))
            return false;
        const Places at = places(width, height);
        const auto at_ = [](const funkgui::Rect& r) { return funkgui::Point{ r.centreX(), r.centreY() }; };
        if (readOnly_ && field)
            return false;                                // a factory project's info takes no edit
        if (id == kDescriptionId)
            focusOn(Field::description);
        else if (id == kAuthorId)
            focusOn(Field::author);
        else if (id == kTagsId)
            focusOn(Field::tags);
        else if (id == kVersionsId || id == kDoneId || id == kSourceId || id == kPackageId)
            pointerDown(at_(id == kVersionsId ? at.versions : id == kDoneId ? at.done : id == kSourceId ? at.source : at.package), width, height);
        else if (id >= kCategoryId && id < kCategoryId + at.categories.size())
            pointerDown(at_(at.categories[id - kCategoryId]), width, height);
        else if (id >= kGenreId && id < kGenreId + at.genres.size())
            pointerDown(at_(at.genres[id - kGenreId]), width, height);
        else
            return false;
        return true;
    }
}
