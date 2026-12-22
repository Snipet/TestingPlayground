// Source/editor/ChatItems.cpp: see ChatItems.h.
#include "editor/ChatItems.h"

#include "editor/Dropdown.h"

#include <funkgui/text/FontService.h>
#include <funkgui/text/TextFit.h>

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace playground::ui
{
    // ---- text ---------------------------------------------------------------------------------------------------------
    std::string transcriptText(const std::vector<ChatEntry>& entries)
    {
        std::string out;
        bool claudeHeader = false;                   // CLAUDE written for the turn under way
        ChatEntry::Kind previous = ChatEntry::Kind::note;
        bool first = true;
        for (const ChatEntry& e : entries)
        {
            const std::string text = asciiText(e.text);
            const bool fromClaude = e.kind == ChatEntry::Kind::assistant || e.kind == ChatEntry::Kind::thinking
                                 || e.kind == ChatEntry::Kind::tool || e.kind == ChatEntry::Kind::question
                                 || e.kind == ChatEntry::Kind::checks || e.kind == ChatEntry::Kind::plan;
            const bool tight = !first && e.kind == ChatEntry::Kind::tool && previous == ChatEntry::Kind::tool;
            if (!first)
                out += tight ? "" : "\n";
            first = false;
            if (e.kind == ChatEntry::Kind::user)
            {
                out += "YOU\n" + text + "\n";
                claudeHeader = false;
            }
            else if (fromClaude)
            {
                if (!claudeHeader)
                {
                    out += "CLAUDE\n";
                    claudeHeader = true;
                }
                std::string body = text;
                while (!body.empty() && body.back() == '\n')
                    body.pop_back();
                const char* prefix = e.kind == ChatEntry::Kind::thinking ? "  ~ "
                                   : e.kind == ChatEntry::Kind::tool     ? "  > "
                                   : e.kind == ChatEntry::Kind::question ? "  ? "
                                   : e.kind == ChatEntry::Kind::checks   ? "  # "
                                   : e.kind == ChatEntry::Kind::plan     ? "  % "
                                                                         : "";
                std::size_t start = 0;
                while (start <= body.size())
                {
                    const std::size_t end = body.find('\n', start);
                    out += prefix + body.substr(start, end == std::string::npos ? std::string::npos : end - start) + "\n";
                    if (end == std::string::npos)
                        break;
                    start = end + 1;
                }
                if (e.kind == ChatEntry::Kind::question && !e.open)
                {
                    std::string answers;
                    for (const std::string& ans : e.answers)
                        answers += (answers.empty() ? "" : " | ") + asciiText(ans);
                    out += "  = " + (e.typed ? std::string("(answered in a message)") : answers.empty() ? std::string("(not answered)") : answers) + "\n";
                }
            }
            else
            {
                out += std::string(e.kind == ChatEntry::Kind::error ? "! " : "- ") + text + "\n";
            }
            previous = e.kind;
        }
        return out;
    }

    // ---- the message box --------------------------------------------------------------------------------------------
    namespace
    {
        constexpr float kBoxPad = 6.0f;              // the editor's inset from the box (its frame is clipped away)
        constexpr float kEditorPadding = 4.0f;       // TextEditorOptions::padding
        constexpr float kBoxRadius = 14.0f;
        constexpr float kTile = 56.0f;               // an attached picture's square, above the text
        constexpr float kTileGap = 8.0f;
        constexpr float kStripGap = 10.0f;           // their rows' gap to the text (with the box's inset above)
        constexpr float kRemoveR = 9.0f;             // a tile's remove button (its corner)

        // The middle square of a w x h picture (in 0..1 of it): a tile shows the picture cropped to fill it.
        funkgui::Rect squareUv(int w, int h)
        {
            if (w <= 0 || h <= 0 || w == h)
                return { 0.0f, 0.0f, 1.0f, 1.0f };
            if (w > h)
            {
                const float u = static_cast<float>(h) / static_cast<float>(w);
                return { 0.5f * (1.0f - u), 0.0f, u, 1.0f };
            }
            const float v = static_cast<float>(w) / static_cast<float>(h);
            return { 0.0f, 0.5f * (1.0f - v), 1.0f, v };
        }
    }

    InputItem::InputItem(uint32_t id, std::function<void()> send, std::function<void(uint32_t)> detach)
        : id_(id), editor_(id), send_(std::move(send)), detach_(std::move(detach))
    {
        funkgui::TextEditorOptions o;
        o.style = chat::kBody;
        o.lineSpacing = 1.45f;
        o.wordWrap = true;
        o.lineNumbers = false;
        o.autoIndent = false;
        o.highlightLine = false;
        o.padding = kEditorPadding;
        o.a11yTitle = "Message to Claude";
        editor_.setOptions(o);
    }

    funkgui::Rect InputItem::editorBounds(funkgui::Rect box, float barH) const
    {
        const float strip = stripHeight();
        return { box.x + kBoxPad, box.y + kBoxPad + strip, box.w - 2.0f * kBoxPad,
                 std::max(10.0f, box.h - barH - 2.0f * kBoxPad - strip) };
    }

    // The tiles a row of the box's width holds (each 6 px clear of its right edge), and the rows they take: a message's
    // six wrap onto a second row at the least chat rather than go undrawn.
    int InputItem::tilesPerRow() const noexcept
    {
        return std::max(1, static_cast<int>(std::floor((box_.w - 16.0f - kTile) / (kTile + kTileGap))) + 1);
    }

    float InputItem::stripHeight() const noexcept
    {
        const int n = static_cast<int>(pictures_.size()) + pending_;
        if (n == 0)
            return 0.0f;
        const int rows = (n + tilesPerRow() - 1) / tilesPerRow();
        return static_cast<float>(rows) * (kTile + kTileGap) - kTileGap + kStripGap;
    }

    void InputItem::setPictures(std::vector<ChatPicturePtr> pictures, int pending)
    {
        pictures_ = std::move(pictures);
        pending_ = std::max(0, pending);
        editor_.setBounds(editorBounds(box_, barH_));
    }

    funkgui::Rect InputItem::pictureRect(int i) const
    {
        const int per = tilesPerRow();
        return { box_.x + 10.0f + static_cast<float>(i % per) * (kTile + kTileGap),
                 box_.y + 9.0f + static_cast<float>(i / per) * (kTile + kTileGap), kTile, kTile };
    }

    std::optional<funkgui::Point> InputItem::centreOfRemove(int i) const
    {
        if (i < 0 || i >= static_cast<int>(pictures_.size()))
            return std::nullopt;
        const funkgui::Rect r = pictureRect(i);
        return funkgui::Point{ r.right() - 5.0f, r.y + 5.0f };
    }

    int InputItem::removeAt(funkgui::Point p) const
    {
        for (int i = 0; i < static_cast<int>(pictures_.size()); ++i)
            if (const auto c = centreOfRemove(i); c && std::hypot(p.x - c->x, p.y - c->y) <= kRemoveR + 2.0f)
                return i;
        return -1;
    }

    funkgui::Cursor InputItem::cursorAt(funkgui::Point p) const
    {
        if (removeAt(p) >= 0)
            return funkgui::Cursor::pointingHand;
        return editor_.cursorAt(p);
    }

    void InputItem::pointerDown(const funkgui::PointerEvent& e, funkgui::GestureController&, funkgui::HostServices&)
    {
        if (const int i = removeAt({ e.x, e.y }); i >= 0)
        {
            // A double-click's second press removes nothing: the next tile came to the pointer.
            if (detach_ && e.clicks < 2)
                detach_(pictures_[static_cast<std::size_t>(i)]->id);
            return;
        }
        if (e.y < box_.y + kBoxPad + stripHeight())
            return;                                      // the row of pictures
        editor_.pointerDown(e);
    }

    bool InputItem::a11yAction(uint32_t id, funkgui::A11yAction a, double, funkgui::GestureController&)
    {
        // The remove buttons: id_ + 2 + 2 i.
        for (int i = 0; i < static_cast<int>(pictures_.size()); ++i)
            if (id == id_ + 2u + 2u * static_cast<uint32_t>(i))
            {
                if (detach_ && a != funkgui::A11yAction::focus)
                    detach_(pictures_[static_cast<std::size_t>(i)]->id);
                return true;
            }
        return id == editor_.a11yId();
    }

    void InputItem::setBounds(funkgui::Rect box, float barH)
    {
        box_ = box;
        barH_ = barH;
        editor_.setBounds(editorBounds(box, barH));
    }

    funkgui::Rect InputItem::bar() const noexcept { return { box_.x, box_.bottom() - barH_, box_.w, barH_ }; }

    float InputItem::desiredHeight(float width, float barH) const
    {
        // The rows the text takes at that width: the editor wraps at its own width, so measure there.
        const int rows = std::clamp(editor_.rowCount(), 1, kMaxRows);
        (void)width;
        return 2.0f * kBoxPad + static_cast<float>(rows) * editor_.rowHeight() + 2.0f * kEditorPadding + 2.0f + barH
             + stripHeight();
    }

    void InputItem::setPlaceholder(const std::string& text)
    {
        if (text == placeholder_)
            return;
        placeholder_ = text;
        funkgui::TextEditorOptions o = editor_.options();
        o.placeholder = text;
        editor_.setOptions(o);
    }

    bool InputItem::contains(funkgui::Point p) const
    {
        // The box above its bar: the bar's buttons are items of their own.
        return funkgui::Rect{ box_.x, box_.y, box_.w, box_.h - barH_ }.contains(p);
    }

    uint64_t InputItem::drawKey() const
    {
        DrawKey k;
        k.mix(editor_).mix(box_).mix(pictures_.size()).mix(pending_).mix(placeholder_).mix(pointer_).mix(hidden_);
        for (const ChatPicturePtr& pic : pictures_)
            k.mix(pic->id);
        return k.h;
    }

    void InputItem::draw(funkgui::Canvas& c, const funkgui::Theme& th, bool) const
    {
        const chat::Palette p = chat::palette(th);
        const bool focused = editor_.focused();
        c.rrect(box_.x, box_.y, box_.w, box_.h, kBoxRadius, p.composer, 1.0f,
                focused ? funkgui::mix(p.composerEdge, p.accent, 0.38f) : p.composerEdge);
        // The editor without its square frame: a clip just inside it.
        const funkgui::Rect e = editor_.bounds();
        c.pushClip({ e.x + 1.5f, e.y + 1.5f, e.w - 3.0f, e.h - 3.0f });
        editor_.draw(c, th, false);
        c.popClip();
        // The pictures for the next message: thumbnails cropped to their squares, a remove button each; then a
        // placeholder for each file still being read.
        const int count = static_cast<int>(pictures_.size());
        for (int i = 0; i < count + pending_; ++i)
        {
            const funkgui::Rect r = pictureRect(i);
            if (r.right() > box_.right() - 6.0f)
                break;                                   // a box narrower than one tile
            if (i >= count)
            {
                c.rrect(r.x, r.y, r.w, r.h, 10.0f, p.raised, 1.0f, p.cardEdge);
                for (int k = 0; k < 3; ++k)
                    c.disc(r.centreX() - 8.0f + 8.0f * static_cast<float>(k), r.centreY(), 2.2f, p.faint);
                continue;
            }
            const ChatPicture& pic = *pictures_[static_cast<std::size_t>(i)];
            c.rrect(r.x, r.y, r.w, r.h, 10.0f, p.raised);
            c.image(pic.id, r, 10.0f, 1.0f, squareUv(pic.thumbWidth, pic.thumbHeight));
            c.rrect(r.x, r.y, r.w, r.h, 10.0f, p.card.withAlpha(0.0f), 1.0f, p.cardEdge);
            const funkgui::Point x{ r.right() - 5.0f, r.y + 5.0f };
            const bool hover = std::hypot(pointer_.x - x.x, pointer_.y - x.y) <= kRemoveR + 2.0f;
            c.disc(x.x, x.y, kRemoveR, hover ? p.text : p.composer, 1.0f, p.composerEdge);
            chat::drawIcon(c, chat::Icon::cross, x.x, x.y, 8.0f, hover ? p.composer : p.soft);
        }
    }

    bool InputItem::key(const funkgui::KeyEvent& e, funkgui::GestureController&)
    {
        if (e.key == funkgui::Key::tab)
            return false;                                // the Panel moves the focus on
        if (e.key == funkgui::Key::enter && !e.mods.shift && !e.mods.cmd && !e.mods.ctrl && !e.mods.alt)
        {
            if (send_)
                send_();
            return true;
        }
        if (e.key == funkgui::Key::enter && e.mods.shift)
        {
            editor_.insert("\n");                    // TextEditor's own Return, without the modifier
            return true;
        }
        return editor_.key(e);
    }

    void InputItem::accessibility(std::vector<funkgui::A11yItem>& out) const
    {
        funkgui::A11yItem item;
        editor_.accessibility(item);
        out.push_back(std::move(item));
        for (int i = 0; i < static_cast<int>(pictures_.size()) && i < 24; ++i)
        {
            const ChatPicture& pic = *pictures_[static_cast<std::size_t>(i)];
            funkgui::A11yItem tile;
            tile.id = id_ + 1u + 2u * static_cast<uint32_t>(i);
            tile.role = funkgui::A11yRole::image;
            tile.bounds = pictureRect(i);
            tile.title = "Picture: " + asciiText(pic.name);
            tile.value = std::to_string(pic.width) + " x " + std::to_string(pic.height);
            tile.readOnly = true;
            out.push_back(std::move(tile));
            funkgui::A11yItem remove;
            remove.id = id_ + 2u + 2u * static_cast<uint32_t>(i);
            remove.role = funkgui::A11yRole::button;
            const funkgui::Point x = *centreOfRemove(i);
            remove.bounds = { x.x - kRemoveR, x.y - kRemoveR, 2.0f * kRemoveR, 2.0f * kRemoveR };
            remove.title = "Remove " + asciiText(pic.name);
            out.push_back(std::move(remove));
        }
    }

    void InputItem::specLine(char* out, std::size_t n) const
    {
        std::snprintf(out, n, "MESSAGE   RETURN SENDS IT   SHIFT-RETURN BREAKS THE LINE");
    }

    funkgui::Point InputItem::centre() const
    {
        const funkgui::Rect b = editor_.bounds();
        return { b.centreX(), b.centreY() };
    }

    // ---- buttons ------------------------------------------------------------------------------------------------------
    ButtonItem::ButtonItem(uint32_t id, Spec spec) : id_(id), spec_(std::move(spec)) {}

    float ButtonItem::preferredWidth() const
    {
        if (spec_.shape != Shape::pill)
            return bounds_.h;
        const std::string label = spec_.label ? spec_.label() : std::string();
        const float tw = funkgui::text::width(funkgui::FontService::get().atlas(), label.c_str(), chat::kSmall);
        const bool icon = spec_.icon && spec_.icon() != chat::Icon::none;
        float mark = 0.0f;                                // package 05: the git mark's room
        if (spec_.branch)
            if (const chat::BranchMark b = spec_.branch(); b.on)
            {
                const auto& atlas = funkgui::FontService::get().atlas();
                mark = 18.0f;
                for (const int n : { b.ahead, b.behind })
                    if (n > 0)
                        mark += 12.0f + funkgui::text::width(atlas, chat::branchCount(n).c_str(), chat::kSmall);
            }
        return std::ceil(12.0f + (icon ? 18.0f : 0.0f) + tw + mark + (spec_.chevron ? 16.0f : 0.0f) + 10.0f);
    }

    uint64_t ButtonItem::drawKey() const
    {
        DrawKey k;
        if (spec_.branch)                                 // package 05: the git mark
        {
            const chat::BranchMark b = spec_.branch();
            k.mix(b.on).mix(b.ahead).mix(b.behind);
        }
        k.mix(spec_.label ? spec_.label() : std::string())
            .mix(spec_.detail ? spec_.detail() : std::string())
            .mix(spec_.dot && spec_.dot())
            .mix(static_cast<int>(spec_.look ? spec_.look() : Look::ghost))
            .mix(static_cast<int>(spec_.icon ? spec_.icon() : chat::Icon::none))
            .mix(enabled())
            .mix(spec_.checked ? (spec_.checked() ? 2 : 1) : 0)
            .mix(bounds_.x).mix(bounds_.y).mix(bounds_.w).mix(bounds_.h)
            .mix(hovered_)
            .mix(focused_)
            .mix(compact_)
            .mix(open());
        return k.h;
    }

    void ButtonItem::draw(funkgui::Canvas& c, const funkgui::Theme& th, bool ring) const
    {
        const chat::Palette p = chat::palette(th);
        const bool on = enabled();
        const Look look = spec_.look ? spec_.look() : Look::ghost;
        const chat::Icon icon = spec_.icon ? spec_.icon() : chat::Icon::none;
        const funkgui::Rect& r = bounds_;
        if (spec_.chevron && spec_.shape == Shape::pill)
        {
            // A dropdown's trigger: the one look (Dropdown.h), its base from the button's look.
            const dropdown::Base base = look == Look::outlined ? dropdown::Base::outlined
                                      : look == Look::raised   ? dropdown::Base::field
                                                               : dropdown::Base::ghost;
            const dropdown::State state{ on, hovered_ && on, open(), ring && focused_ };
            const funkgui::Col labelInk = dropdown::drawTrigger(c, p, r, base, state);
            float lx = r.x + 12.0f;
            if (icon != chat::Icon::none)
            {
                chat::drawIcon(c, icon, lx + 6.0f, r.centreY(), 12.0f, labelInk);
                lx += 18.0f;
            }
            const std::string label = spec_.label ? spec_.label() : std::string();
            const std::string detail = spec_.detail ? spec_.detail() : std::string();
            const bool dot = spec_.dot && spec_.dot();
            const float detailW = detail.empty() ? 0.0f : c.textWidth(detail.c_str(), chat::kSmall) + 10.0f;
            const chat::BranchMark branch = spec_.branch ? spec_.branch() : chat::BranchMark{};   // package 05: the git mark
            const float markW = branch.on ? chat::branchMarkWidth(c, branch.ahead, branch.behind, chat::kSmall) + 6.0f : 0.0f;
            const std::string shown =
                fitText(c, label, chat::kSmall, dropdown::labelRoom(r, lx) - detailW - (dot ? 12.0f : 0.0f) - markW);
            c.text(shown.c_str(), lx, c.capCentreTop(r.centreY(), chat::kSmall), chat::kSmall, labelInk);
            if (branch.on)
                chat::drawBranchMark(c, lx + c.textWidth(shown.c_str(), chat::kSmall) + 6.0f, r.centreY(), branch.ahead,
                                     branch.behind, chat::kSmall, labelInk);
            if (dot)                                  // the modified dot
                c.disc(lx + c.textWidth(shown.c_str(), chat::kSmall) + 7.0f, r.centreY(), 3.0f, on ? p.accent : p.faint);
            if (!detail.empty())
                c.text(detail.c_str(), r.right() - dropdown::kChevronRoom - 2.0f, c.capCentreTop(r.centreY(), chat::kSmall),
                       chat::kSmall, p.faint, funkgui::Align::right);
            return;
        }
        const float radius = spec_.shape == Shape::square ? 8.0f : r.h * 0.5f;
        funkgui::Col fill = p.card.withAlpha(0.0f), edge = p.card.withAlpha(0.0f), ink = on ? p.soft : p.faint;
        if (look == Look::primary)
        {
            fill = on ? (hovered_ ? funkgui::mix(p.accent, p.text, 0.12f) : p.accent) : p.hover;
            ink = on ? p.onAccent : p.faint;
        }
        else if (look == Look::raised)
        {
            fill = p.composer;
            edge = p.composerEdge;
            ink = p.text;
        }
        else
        {
            if (look == Look::outlined)
                edge = p.composerEdge;
            if (hovered_ && on)
            {
                fill = p.hover;
                ink = p.text;
            }
        }
        if (spec_.shape == Shape::circle)
            c.disc(r.centreX(), r.centreY(), r.h * 0.5f, fill, look == Look::outlined ? 1.0f : 0.0f, edge);
        else
            c.rrect(r.x, r.y, r.w, r.h, radius, fill, look == Look::outlined || look == Look::raised ? 1.0f : 0.0f, edge);
        if (ring && focused_)
            c.rrect(r.x - 2.0f, r.y - 2.0f, r.w + 4.0f, r.h + 4.0f, radius + 2.0f, p.card.withAlpha(0.0f), 1.5f, p.accent);

        if (spec_.shape != Shape::pill || (compact_ && icon != chat::Icon::none))
        {
            const float size = spec_.shape == Shape::circle ? 13.0f : spec_.shape == Shape::pill ? 12.0f : 14.0f;
            chat::drawIcon(c, icon, r.centreX(), r.centreY(), size, ink);
            return;
        }
        float x = r.x + 12.0f;
        if (icon != chat::Icon::none)
        {
            chat::drawIcon(c, icon, x + 6.0f, r.centreY(), 12.0f, ink);
            x += 18.0f;
        }
        const std::string label = spec_.label ? spec_.label() : std::string();
        const float room = r.right() - x - (spec_.chevron ? 22.0f : 10.0f);
        c.text(fitText(c, label, chat::kSmall, room).c_str(), x, c.capCentreTop(r.centreY(), chat::kSmall), chat::kSmall, ink);
        if (spec_.chevron)
            chat::drawIcon(c, chat::Icon::chevronDown, r.right() - 14.0f, r.centreY() + 0.5f, 8.0f, ink);
    }

    void ButtonItem::pointerDown(const funkgui::PointerEvent& e, funkgui::GestureController&, funkgui::HostServices&)
    {
        if (e.popup && spec_.menu)
        {
            if (enabled())
                spec_.menu();
            return;
        }
        if (enabled() && spec_.act)
            spec_.act();
    }

    bool ButtonItem::key(const funkgui::KeyEvent& e, funkgui::GestureController&)
    {
        if (e.key != funkgui::Key::enter && e.key != funkgui::Key::space)
            return false;
        if (enabled() && spec_.act)
            spec_.act();
        return true;
    }

    void ButtonItem::accessibility(std::vector<funkgui::A11yItem>& out) const
    {
        funkgui::A11yItem item;
        item.id = id_;
        item.role = spec_.checked ? funkgui::A11yRole::toggleButton
                  : spec_.chevron ? funkgui::A11yRole::comboBox
                                  : funkgui::A11yRole::button;
        item.bounds = bounds_;
        item.title = spec_.a11yTitle;
        if (spec_.checked)
        {
            item.checkable = true;
            item.checked = spec_.checked();
        }
        else if (spec_.label)
        {
            item.value = spec_.label();
            if (spec_.detail && !spec_.detail().empty())
                item.value += ", " + spec_.detail();
            if (spec_.dot && spec_.dot())
                item.value += ", edited";
        }
        if (spec_.branch)                                 // package 05: the git mark
            if (const chat::BranchMark b = spec_.branch(); b.on)
                item.description = "linked to " + b.remote + (b.ahead > 0 ? ", " + std::to_string(b.ahead) + " to push" : "")
                                 + (b.behind > 0 ? ", " + std::to_string(b.behind) + " to pull" : "");
        item.enabled = enabled();
        out.push_back(std::move(item));
    }

    bool ButtonItem::a11yAction(uint32_t id, funkgui::A11yAction a, double, funkgui::GestureController&)
    {
        if (id != id_)
            return false;
        if (a == funkgui::A11yAction::showMenu && spec_.menu)
        {
            if (enabled())
                spec_.menu();
            return true;
        }
        if (enabled() && spec_.act && a != funkgui::A11yAction::focus)
            spec_.act();
        return true;
    }

    void ButtonItem::specLine(char* out, std::size_t n) const
    {
        std::snprintf(out, n, "%s", spec_.specNow ? spec_.specNow().c_str() : spec_.spec.c_str());
    }
}
