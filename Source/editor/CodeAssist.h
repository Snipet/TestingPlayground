// Source/editor/CodeAssist.h: what makes the program's tabs (a funkgui::TextEditor each, Panel.cpp's FilesItem) a code
// editor, as a modern one is: FMinus's language service (fminus/Lang.h) over the tabs' files, and FunkGui's code-editor
// hooks (TextEditor.h, v0.22.0) in the plugin's look. The chat's message box is a TextEditor too, and none of this.
//
//   the look       line numbers, a column for the problems' marks, the caret's line, indent guides, the bracket pair at
//                  the caret, a minimap; FMinus highlighted by its own lexer (keywords, types and the program's module
//                  names, functions, members, numbers, comments, directives, attributes) in inks of the theme; a
//                  netlist (a .cir tab, SPICE's: fminus/Circuits.h) by lang::lexCirLine in the same inks (its
//                  elements' names as keywords, directives, values as numbers, an expression's operators, comments)
//   keys           ( [ { and the quotes close themselves, Return after an opener indents and a closer outdents; and
//                    Ctrl-Space          completion (it also opens on a typed name, after `.` and `->`); Up, Down,
//                                        Page Up/Down choose, Return or Tab accept, Escape closes
//                    Shift-Cmd-Space     signature help (it also opens on `(` and `,` in a call)
//                    Shift-Alt-F         Format Document (fminus/Lang.h's format; the Format on Run switch in the
//                                        status line formats every FMinus tab before RUN)
//                    Cmd-F, Cmd-Alt-F    find, find and replace (the bar at the editor's top right: Return the next,
//                                        Shift-Return the one before, Tab the other field, in the replace field Return
//                                        replaces one and Alt-Return all, Escape closes); Cmd-G and Shift-Cmd-G the
//                                        next and the one before from the text too, the bar open or closed (closed:
//                                        nothing marked); Ctrl-H off the Mac (Windows' and Linux's key) find and
//                                        replace, Cmd-H staying the Mac's Hide; the status line's magnifier opens it
//                                        with the replace row
//                    Shift-Cmd-F         find in all files: the bar's third toggle (All files) on. Every file's tab as
//                                        text (the program's files, a .gui, a netlist), never the IR tab and never a
//                                        netlist's *@ lines (its drawing); "12 of 37 in 5 files"; the next and the one
//                                        before walk every match in the tabs' order, showing its tab (a netlist shown as
//                                        a schematic in its Netlist view); a list of the matches under the bar (a row a
//                                        match, file:line and the line, the match marked; a click goes there, Up and
//                                        Down walk it; it scrolls as the code does); All replaces in every file as one
//                                        undo step across the tabs (Tabs::editAcross: Cmd-Z in any of them undoes all)
//                    Cmd-/               the lines' // comments on or off
//                    Alt-Up, Alt-Down    the lines moved; with Shift, copied
//                    Shift-Cmd-K         the lines deleted;  Cmd-L the line selected;  Cmd-D the word, then its next
//                    Cmd-] and Cmd-[     the lines indented, outdented
//                    Cmd-B, Cmd-click    go to the definition (another tab's too); F12 does not reach a plugin
//                                        (FunkGui delivers no function keys)
//                    Ctrl-G              go to a line (and a column: 12:5), in a bar where the find bar sits; a click
//                                        on the status line's place opens it too. Off the Mac, where a host's Ctrl-G
//                                        is Cmd-G, while the find bar is closed; open, it is the next match
//   pointer        the word under the pointer, still for half a second: a card of what it is (its declaration, its
//                  documentation) and of the problems there
//   problems       squiggles and marks from the compiler's messages: RUN's (the files it compiled, as long as a tab
//                  still holds what was compiled), and a check while typing: 0.6 s after the last edit, the files go to
//                  the compiler's thread (EditorPort::check: FMinus's pass over the text and the main module's
//                  methods, without the code, the instances or a swap of what plays), and its messages replace them
//                  (RUN's again when the files are what RUN compiled: they say more; RUN itself cancels a check due)
//   the status     under the editor: a magnifier at its left (find and replace, the bar with its replace row), the
//   line           problems' count (a click jumps to the next), Checking..., the caret's line and
//                  column, the indent, the language, the Format on Run switch (a machine-wide preference) and, at its
//                  right end, the Panel switch: the program's panel under the code shown or hidden (the Panel's,
//                  setPanelSwitch; its icon alone where its word would crowd the problems' count)
//
// The completion list, the signature and the hover card are drawn over everything (drawOverlays, after the Panel's
// items); the find bar and the status line with the editor. Message thread only.
//
// A netlist's tab (.cir) has its highlighter, the problems (RUN's and the check's: the check generates every netlist,
// one the program does not include too) and the editing keys, and no language feature (completion, signature help,
// hover, occurrences, go to the definition, Format, Format on Run, Cmd-/): its status line says SPICE.
//
// A view (the IR tab, IrView.h: the one past the files, Tabs::active() == Tabs::count()) is none of the program's files:
// no language feature reaches it (completion, signature help, hover, occurrences, the problems, Format, go to the
// definition) and it is read only (TextEditorOptions::readOnly): a key that would edit it (typing, Return, Backspace,
// Delete, cut, paste, undo, the line commands) changes nothing, is taken (never the host's) and says so in the status;
// it moves, selects, copies, finds (no replace) and goes to a line. Its status line says it is read only and LLVM IR.
//
// The text size (codesize below): one preference of this machine's, never the session's, as the zoom is: every file
// tab and the IR view draw in it, and the overlays drawn from the text (the completion list's rows, the signature's
// and the hover card's code, the find and go-to bars' fields) are sized from it, their widths too (capped by the
// editor's). Cmd-= (or Cmd-+) larger, Cmd-- smaller, Cmd-0 back to 12 px, in a text tab or the IR view (the Schematic
// view keeps those keys for its zoom); Cmd-wheel (Ctrl-wheel off the Mac) over the text a step a notch; the status
// line says the size while it is not 12 px, and a click there puts it back. The chat, the status line and the tabs
// keep their sizes: the zoom is the whole editor's.
#pragma once

#include "editor/Scroll.h"
#include "editor/Theme.h"
#include "fminus/Lang.h"

#include <funkgui/canvas/Canvas.h>
#include <funkgui/canvas/Tags.h>
#include <funkgui/core/Geometry.h>
#include <funkgui/core/Theme.h>
#include <funkgui/panel/Input.h>
#include <funkgui/text/Highlighter.h>
#include <funkgui/text/LineEdit.h>
#include <funkgui/widgets/TextEditor.h>

#include <cstdint>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace funkgui
{
    class HostServices;
}

namespace playground
{
    struct CheckStatus;                                  // dsp/Compiler.h
}

namespace playground::ui
{
    // The code's text size: FunkGui's UiPreferences int under kKey, in tenths of a px (its ints only), kLeast to kMost,
    // kDefault when unset. The keys and the wheel step through kSteps.
    namespace codesize
    {
        inline constexpr const char* kKey = "codeTextSize";
        inline constexpr int kDefault = 120, kLeast = 90, kMost = 240;
        inline constexpr int kSteps[] = { 90, 100, 110, 120, 130, 140, 160, 180, 200, 240 };
        int read();                                      // the preference, within kLeast..kMost
        void write(int tenths);                          // stored (every open editor follows its revision)
        // The step after `tenths` (dir > 0 larger, < 0 smaller; a size between steps goes to the next one that way),
        // kDefault for dir 0; the ends hold.
        int step(int tenths, int dir);
        funkgui::TextStyle style(int tenths);            // the code's font (editorFont(code)) at that size
        std::string label(int tenths);                   // "14 px", "10.5 px"
    }

    // The code editor's own primitives, for probes: the status line and the find bar; the completion list, the
    // signature and the hover card.
    inline constexpr funkgui::Tag kCodeTag = funkgui::tags::firstProduct + 20;
    inline constexpr funkgui::Tag kCodePopupTag = funkgui::tags::firstProduct + 21;

    // The FMinus highlighter's styles (the palette's indices).
    enum CodeStyle : uint16_t
    {
        csPlain = 0, csKeyword, csType, csComment, csNumber, csOperator, csDirective, csString, csFunction, csMember,
        csAttribute, csPunct, csConstant,
        csInactive,                              // a group a conditional skips (#if 0, an #ifndef DEBUG's): dimmed
        csCount
    };

    // The module names the highlighter shows as types, and the constants' (enumeration constants, the top level's
    // consts) it shows as constants, shared with it (the language service's, kept up to date). A constant's name a
    // local, an argument, a field or a param has too (lang::Service::shadowNames) is a constant only where the service
    // says so: each use of one in a tab, in order, has its flag there (lang::Service::shadowed: 1, not a constant), which
    // the highlighter counts its way to as it does a file's conditionals (CodeHighlighter's state). A tab with no flags,
    // or a use past them, shows the name as a constant; while the index is due after an edit (until the check's sync,
    // CodeAssist::sync), a use after a use typed or deleted may show its neighbour's flag.
    struct TypeNames
    {
        std::vector<std::string> names;          // sorted
        std::vector<std::string> constants;      // sorted
        std::vector<std::string> shadows;        // sorted: the constants' names something else has too
        std::map<std::string, std::vector<uint8_t>, std::less<>> shadowed;   // by the tab's name
    };

    // The conditionals the highlighter dims by: each FMinus tab's conditional directives (#if ... #endif), in order, as
    // the compile reads them on the plugin's macros (lang::conditionals over the tabs, lang::kDefines), by the tab's
    // name. A snapshot, never changed: CodeAssist makes a new one when the files' change, and gives the tabs whose
    // directives read otherwise a highlighter of it (the editor keeps each line's start state).
    struct Conditionals
    {
        static constexpr uint8_t kInert = 1;     // the directive is in a skipped group: dimmed itself
        static constexpr uint8_t kSkipping = 2;  // the lines after it, to the next conditional, are skipped: dimmed
        std::map<std::string, std::vector<uint8_t>, std::less<>> files;

        static Conditionals of(const Sources& files);
    };

    // FMinus by lang::lexLine, a line at a time. The state: bit 0, inside a block comment; bits 1 to 16, the
    // conditional directives met so far in the file, which index `file`'s flags in `conditionals` (a directive met
    // past them, as while a snapshot is due after an edit, chooses nothing); bits 17 to 31, the uses of the names in
    // `types`' shadows met so far, which index `file`'s flags there (TypeNames). A group a conditional skips is one span
    // of csInactive; a conditional's, a #define's and an #undef's line its parts (the macros as constants). Its output
    // depends on `types` too: when they change, every editor it highlights is rehighlighted (CodeAssist::sync; FunkGui's
    // TextEditor keeps each line's spans). One editor's: its token buffer is scratch, kept with its capacity.
    class CodeHighlighter final : public funkgui::text::Highlighter
    {
    public:
        explicit CodeHighlighter(std::shared_ptr<const TypeNames> types, std::shared_ptr<const Conditionals> conditionals = {},
                                 std::string_view file = {});
        uint32_t line(std::string_view line, uint32_t stateIn, std::vector<funkgui::text::Span>& out) const override;

        // The tab's name it was made for: its flags are found by it, so a tab renamed gets a highlighter of its new name
        // (CodeAssist::sync).
        const std::string& file() const noexcept { return file_; }
        // Names never drawn as constants (a card's code: the names its declaration declares, lang::Hover::plain).
        void setPlain(std::vector<std::string> names) { plain_ = std::move(names); }

        static constexpr uint32_t kMetMax = 0xFFFFu;     // the state's counts, each held at its most
        static constexpr uint32_t kSeenMax = 0x7FFFu;

    private:
        std::shared_ptr<const TypeNames> types_;
        std::shared_ptr<const Conditionals> conditionals_;
        const std::vector<uint8_t>* flags_ = nullptr;    // this file's, in conditionals_
        std::string file_;                               // its name: its flags in types_->shadowed
        std::vector<std::string> plain_;
        mutable std::vector<lang::Token> toks_;
    };

    // A netlist (a .cir file) by lang::lexCirLine, a line at a time (no state: a SPICE line stands alone), in the code's
    // palette: an element's name a keyword, a directive, a value a number, a key (scale=) a member, a model's or a
    // solver's parentheses (D(...), omega(2)) a function, opamp and OTA types.
    class CircuitHighlighter final : public funkgui::text::Highlighter
    {
    public:
        uint32_t line(std::string_view line, uint32_t stateIn, std::vector<funkgui::text::Span>& out) const override;

    private:
        mutable std::vector<lang::Token> toks_;
    };

    // The highlighter's palette for a theme (GRAPHITE or PAPER): the theme's inks, and a few colours of its own.
    std::vector<funkgui::text::HighlightStyle> codePalette(const funkgui::Theme& th);
    // The code editor's ground (a shade off the theme's): what a netlist's Schematic view draws on too.
    funkgui::Col codeGround(const funkgui::Theme& th);

    // A compiler message, as the problems list parses it (Panel.h's Problem, without the editor's types).
    struct Diagnostic
    {
        enum class Severity : uint8_t { error, warning, info };
        std::string file;
        int line = 0, column = 0;                // 1-based; 0: no place
        Severity severity = Severity::error;
        std::string text;
    };

    class CodeAssist
    {
    public:
        // The tabs, as the assistant reaches them (FilesItem's).
        struct Tabs
        {
            std::function<int()> count;
            std::function<int()> active;
            std::function<funkgui::TextEditor&(int)> editor;
            std::function<std::string(int)> name;
            std::function<void(int)> show;                                        // shows a tab
            std::function<bool(const std::string&, const std::string&)> addQuiet; // a file as a tab, not shown
            std::function<void(const std::string&)> notice;                       // a word in the status
            // Find in all files: tab i shown as text (a netlist shown as a schematic switched to its Netlist view first,
            // so the find bar stays); edits in several tabs as one undo step across them (FilesItem's undo groups), a
            // read-only one never written: false when nothing changed.
            std::function<void(int)> showText;
            std::function<bool(std::vector<std::pair<int, std::vector<funkgui::TextEdit>>>)> editAcross;
        };

        explicit CodeAssist(Tabs tabs);
        ~CodeAssist();
        CodeAssist(const CodeAssist&) = delete;
        CodeAssist& operator=(const CodeAssist&) = delete;

        // A tab's editor made a code editor for this file (an FMinus file, a .gui file or a netlist: its highlighter,
        // options; Items.h's FileKind).
        void configure(funkgui::TextEditor& ed, std::string_view fileName);
        void setTheme(const funkgui::Theme& th);         // every tab's palette follows it
        void setLibrary(const Sources& library);         // the library's files (completion offers their modules)
        void setInstrument(bool on);                     // the product's kind (the contract's snippets)
        void attach(funkgui::HostServices* host);        // the find bar's paste
        // The text size (codesize) the tabs draw in, which the overlays follow; the hook sets it on every editor (the
        // FilesItem's), called by the keys, the wheel and the status line's click after the preference is written.
        void setCodeSize(int tenths) noexcept { size_ = tenths; }
        int codeSize() const noexcept { return size_; }
        void setSizeHook(std::function<void(int)> hook) { sizeHook_ = std::move(hook); }
        bool stepSize(int dir);                          // codesize::step's, written and applied; false at an end

        // The tabs' editors share `area`: the editor, and the status line under it.
        void setArea(const funkgui::Rect& area);
        funkgui::Rect editorRect() const;
        funkgui::Rect statusRect() const;

        // Input before the editor's: true when the assistant used it.
        bool key(const funkgui::KeyEvent&);
        bool pointerDown(const funkgui::PointerEvent&);
        void pointerDrag(funkgui::Point p);              // the results list's bar, while pointerDown pressed it
        void pointerUp();
        bool wheel(const funkgui::WheelEvent&);
        bool over(funkgui::Point) const;                 // over an overlay or the status line (not the text)
        std::optional<funkgui::Cursor> cursorAt(funkgui::Point) const;
        bool takesKeys() const noexcept { return findFocus_ || gotoOpen_; }   // the find or go-to bar has the keys

        void tick(float dt, funkgui::Point pointer, bool focused);
        bool settled() const;
        // What its drawing (the status line, the find and go-to bars, the overlays) shows now, mixed (Item::drawKey):
        // the Panel draws again when it moves.
        uint64_t drawKey() const;
        void tabShown();                                 // another tab: the overlays close
        void focusChanged(bool focused);

        void drawGround(funkgui::Canvas&, const funkgui::Theme&) const;     // under the text: the editor's ground
        void drawInEditor(funkgui::Canvas&, const funkgui::Theme&) const;   // the find bar and the status line
        void drawOverlays(funkgui::Canvas&, const funkgui::Theme&, float panelW, float panelH) const;
        bool specLine(char* out, std::size_t n, funkgui::Point pointer) const;   // the footer's, over the status line

        // ---- problems ---------------------------------------------------------------------------------------------
        // Messages for `compiled`: squiggles and marks in each tab whose text was compiled, or, a netlist, whose text is
        // the compiled one but for its drawing's *@ lines (each message on the line it was on: cir::lineMap). RUN's are
        // kept: a check of the same files (cir::sameProgram: a netlist's *@ lines aside) shows them again instead of
        // its own, which are fewer (no notes, nothing only RUN's second pass finds), but for a netlist RUN said
        // nothing of (one no #include reaches, which RUN does not generate): the last check's on it stay, after RUN
        // too, while its netlist is the one that check saw.
        void setRunDiagnostics(const std::vector<Diagnostic>& messages, const Sources& compiled);
        void setCheckDiagnostics(const std::vector<Diagnostic>& messages, const Sources& compiled);
        // A check is due: the files changed and have rested (true once for each such rest), unless they differ from
        // those the last check asked for or RUN compiled only in a netlist's *@ lines (cir::sameProgram: a change to
        // its drawing alone asks for none). The same bytes again ask for one, so that a squiggle lost to an edit and
        // its undo comes back; so do any files once messages could not land on a tab (its text had moved on).
        bool takeCheckRequest();
        void cancelCheck();                              // RUN: the files as they are need no check
        // A check of `files` sent, its number as EditorPort::check gave it (0: none was made): checking() until its
        // outcome is taken.
        void checkSent(uint64_t number, Sources files);
        bool checking() const noexcept { return checking_; }
        uint64_t checkNumber() const noexcept { return checkNumber_; }
        // `c`, what there is for that number (EditorPort::checkStatus): true when it says what the check would, its own
        // outcome or a later check's of the same files, whose messages the caller then shows (setCheckDiagnostics). An
        // earlier check's is not looked at. A later one's of other files (another window's: Compiler.h, "Whose check
        // it was"): this check never ran, or its outcome is gone, so one is due again.
        bool takeCheck(const CheckStatus& c);
        int errorCount() const;                          // the squiggles in every tab, by severity
        int warningCount() const;
        // A tab's messages where its squiggles are now (they follow edits as the decorations do): its file, the line
        // and column (1-based) of each squiggle's start, its severity and its text. A netlist's Schematic view marks
        // its parts with them (SchematicView.h).
        std::vector<Diagnostic> diagnosticsOf(int tab) const;
        // The status line's words in place of the caret's place and the indent while they are not empty (a netlist's
        // Schematic view: "Schematic   12 parts   9 nets   2 problems   80%").
        void setStatusWords(std::function<std::string()> words) { statusWords_ = std::move(words); }
        // While those words show, a click on the status line's problems calls this (true: Shift, the one before)
        // instead of moving the text's caret.
        void setStatusProblems(std::function<void(bool back)> step) { statusProblems_ = std::move(step); }
        // The Panel switch at the status line's right end (Panel.h, "the panel under the code"): whether the CODE view
        // shows the program's panel under the editor for the tab shown, and what a click on it does. Unset: no switch.
        void setPanelSwitch(std::function<bool()> shown, std::function<void()> toggle)
        {
            panelShown_ = std::move(shown);
            panelToggle_ = std::move(toggle);
        }
        bool hasPanelSwitch() const noexcept
        {
            return static_cast<bool>(panelShown_) && static_cast<bool>(panelToggle_);
        }
        bool panelSwitchOn() const { return hasPanelSwitch() && panelShown_(); }
        void togglePanelSwitch() const
        {
            if (hasPanelSwitch())
                panelToggle_();
        }
        funkgui::Rect panelSwitchRect() const;           // where it is (empty without one)
        bool panelSwitchLabelled() const;                // its word beside its icon (else the icon alone: a narrow line)
        bool sizeShown() const;                          // the text size in the line (not 12 px, and room for it)

        // ---- commands ---------------------------------------------------------------------------------------------
        bool formatFile();                               // the tab shown (an FMinus file); false with a notice when not
        int formatAll();                                 // every FMinus tab; how many changed
        static bool formatOnRun();                       // UiPreferences' codeFormatOnRun (the settings' Editor page too)
        static void setFormatOnRun(bool on);
        void openCompletion(bool explicitly);
        void openSignature();
        // The bar, with its replace row (when the text is not read only); allFiles set the All files toggle (Cmd-F and
        // Cmd-Alt-F off, Shift-Cmd-F on), unset left as it was (the status line's magnifier).
        void openFind(bool replace, std::optional<bool> allFiles = std::nullopt);
        void closeFind();
        void setFindText(const std::string& text);       // probes: as typed in the find field
        void setReplaceText(const std::string& text);
        bool findNext(bool forward);
        bool replaceOne();
        int replaceAll();
        bool toggleComment();
        bool moveLines(bool down);
        bool copyLines(bool down);
        bool deleteLines();
        bool goToDefinition();                           // the word at the caret
        bool goToDefinitionAt(funkgui::Point p);
        void openGoTo();                                 // Ctrl-G: the go-to-line bar, its field empty
        void closeGoTo();
        bool goToLine(const std::string& typed);         // "12" or "12:5" (1-based): the caret there; false for none

        // ---- probes -----------------------------------------------------------------------------------------------
        bool completionOpen() const noexcept { return completion_.has_value(); }
        const lang::CompletionList& completion() const;
        int completionChoice() const noexcept { return choice_; }
        bool signatureOpen() const noexcept { return signature_.has_value(); }
        const lang::Signature& signature() const;
        bool hoverOpen() const noexcept { return hover_.has_value(); }
        std::string hoverText() const;                   // its code and documentation, and the problems there
        bool findOpen() const noexcept { return findOpen_; }
        bool replaceOpen() const noexcept { return replaceOpen_; }   // the find bar's replace row
        bool allFiles() const noexcept { return allFiles_; }          // the bar's All files toggle
        void setAllFiles(bool on);
        int findFiles() const noexcept { return matchFiles_; }        // all files: the files with a match
        std::string findCountText() const;               // the bar's counter: "12 of 37 in 5 files", "No results"
        // All files: match k's tab and range (in the tabs' order); the results list, its row height, row k's place
        // (empty when scrolled out of it) and its scroll; the status line's magnifier.
        int findMatchTab(int k) const;
        funkgui::TextRange findMatchRange(int k) const;
        funkgui::Rect findListBox() const { return listShown() ? listRect() : funkgui::Rect{}; }
        float findListRowH() const { return rowH(); }
        funkgui::Rect findListRow(int k) const;
        float findListScroll() const noexcept { return list_.offset; }
        funkgui::Rect findButtonRect() const { return statusParts().find; }
        bool goToOpen() const noexcept { return gotoOpen_; }
        int findCount() const noexcept { return static_cast<int>(allFiles_ ? all_.size() : matches_.size()); }
        // Where the overlays are (the completion list's box, the hover card as last drawn, the find bar), a completion
        // row's height, and the status line's size (empty at 12 px): the text size's rows.
        funkgui::Rect completionBox() const { return popupGeometry(panelW_, panelH_).box; }
        funkgui::Rect hoverBox() const noexcept { return hover_ ? hoverDrawn_ : funkgui::Rect{}; }
        funkgui::Rect findBox() const { return findOpen_ ? findBarRect() : funkgui::Rect{}; }
        funkgui::Rect findToggleRect() const { return findParts().toggle; }   // the bar's chevron: the replace row
        funkgui::Rect findNextRect() const { return findParts().next; }
        float completionRowHeight() const { return rowH(); }
        funkgui::Rect sizeRect() const { return statusParts().size; }
        int findCurrent() const noexcept { return current_; }
        const char* language(int tab) const;             // the status line's: FMinus, SPICE, GUI (LLVM IR: a view)
        lang::Service& service();                        // the index, brought up to date
        // Bumps each time the index's module names or constants change and the FMinus tabs are highlighted again with
        // them (their texts and revisions unchanged): the Panel draws again (Panel::needsDraw).
        uint32_t highlights() const noexcept { return highlights_; }

    private:
        struct Diag
        {
            funkgui::TextRange range;
            funkgui::DecorationKind kind = funkgui::DecorationKind::error;
            std::string text;
        };
        struct DiagSet
        {
            uint32_t revision = 0;                       // the editor's when they were set
            std::vector<Diag> list;
        };

        funkgui::TextEditor& ed() const;
        int activeTab() const;
        bool fmFile(int tab) const;                      // one of the program's FMinus files (not a .gui, not a
                                                         // netlist, not a view)
        bool viewShown() const;                          // the tab shown is a view (the IR): no file of the program
        bool goToKey(const funkgui::KeyEvent& e);
        void sync();                                     // the service follows the tabs
        uint64_t filesRevision() const;
        lang::Pos pos(funkgui::TextPos p) const noexcept { return { p.line, p.col }; }
        void afterEdit(const funkgui::KeyEvent& e, uint32_t before, funkgui::TextPos caretBefore);
        void refreshCompletion();
        void dropStaleCompletion();                      // closes the list when its tab, text or caret is another, or
                                                         // something is selected
        void accept();
        void closeOverlays();
        void updateOccurrences();
        void updateMatches();
        void freshMatches();                             // updateMatches when the text, the tab or the needle moved
        void showMatch(int k);
        void showFileMatch(int k);                       // all files: match k shown in its tab, its row in the list
        bool currentRange(funkgui::TextRange& out) const;   // the current match, when it is in the tab shown
        bool listShown() const;                          // the results list under the bar
        funkgui::Rect listRect() const;
        void layoutList() const;                         // its scroll's content and view, for the list as it is
        bool findKey(const funkgui::KeyEvent& e);
        std::vector<int> selectedLines(int& first, int& last) const;
        void setDiagnostics(const std::vector<Diagnostic>& messages, const Sources& compiled);
        std::vector<std::string> diagnosticsAt(int tab, funkgui::TextPos p) const;

        // overlay geometry
        struct Popup
        {
            funkgui::Rect box, list, detail;
            int rows = 0;
        };
        Popup popupGeometry(float panelW, float panelH) const;
        funkgui::Rect findBarRect() const;
        funkgui::Rect goToBarRect() const;
        struct FindParts
        {
            funkgui::Rect bar, toggle, field, caseBtn, wordBtn, filesBtn, count, prev, next, close, replaceField, replaceBtn,
                allBtn;
        };
        FindParts findParts() const;
        struct StatusParts
        {
            funkgui::Rect find, problems, position, indent, language, formatOnRun, panel, size;   // size: empty at 12 px
        };
        StatusParts statusParts() const;
        float widestParts() const;                       // the line's parts at their widest, but the switch and the size

        // The overlays' measures at the text size (size_): 1 at 12 px.
        float sizeScale() const noexcept { return static_cast<float>(size_) / static_cast<float>(codesize::kDefault); }
        funkgui::TextStyle codeStyle() const;            // the fields' and the completion list's
        funkgui::TextStyle cardCodeStyle() const;        // the signature's and the hover card's code
        float rowH() const;                              // a completion row
        float codeLineH() const;                         // a card's line of code
        float findRowH() const;                          // a find or go-to bar's row
        float popupW() const;                            // the completion list's width
        float cardMaxW() const;                          // a card's width, at most

        Tabs tabs_;
        int size_ = codesize::kDefault;                  // the text size, tenths of a px
        std::function<void(int)> sizeHook_;
        float wheelSize_ = 0.0f;                         // a smooth wheel's deltas toward the next size step
        std::function<std::string()> statusWords_;
        std::function<void(bool back)> statusProblems_;
        std::function<bool()> panelShown_;               // the Panel switch (setPanelSwitch)
        std::function<void()> panelToggle_;
        lang::Service service_;
        uint64_t synced_ = ~uint64_t{ 0 };
        std::shared_ptr<TypeNames> types_ = std::make_shared<TypeNames>();
        std::shared_ptr<const Conditionals> conditionals_ = std::make_shared<Conditionals>();
        void updateConditionals();                       // a new snapshot when the files' conditionals change
        uint64_t conditionalsRevision_ = 0;              // the files' revision the snapshot is of
        uint32_t highlights_ = 0;
        funkgui::HostServices* host_ = nullptr;
        funkgui::Rect area_{};
        bool themeDark_ = true;
        bool hasTheme_ = false;
        std::vector<funkgui::text::HighlightStyle> palette_;
        funkgui::Col note_ = codeSecond(funkgui::Theme::graphite());   // a note's ink, the theme's (setTheme)
        bool focused_ = false;
        mutable float panelW_ = 0.0f, panelH_ = 0.0f;    // the last overlays' bounds (drawOverlays keeps them)
        mutable funkgui::Rect hoverDrawn_{};             // the hover card as drawOverlays last drew it (probes)
        Sources library_;

        // diagnostics, by file name
        std::map<std::string, DiagSet> diags_;
        std::vector<Diagnostic> runMessages_;            // the last RUN's, and the files it compiled
        Sources runSources_;
        std::vector<Diagnostic> checkMessages_;          // the last check's, and the files it checked
        Sources checkSources_;
        Sources asked_;                                  // the files the last check asked for, RUN compiled, or a
                                                         // drawing-only change left (empty: messages missed a tab)
        bool checking_ = false;                          // a check sent, its outcome not taken: its number, its files
        uint64_t checkNumber_ = 0;
        Sources checkFiles_;
        uint64_t editedRevision_ = 0;                    // the files' revision at the last edit seen
        float sinceEdit_ = 0.0f;
        bool checkDue_ = false;

        // completion, signature, hover, occurrences
        std::optional<lang::CompletionList> completion_;
        bool explicit_ = false;
        int choice_ = 0;
        mutable int scrollRow_ = 0;                      // the list's first row shown (drawing brings a new choice in)
        mutable int revealed_ = -1;                      // the choice drawing last brought into it
        float wheelRows_ = 0.0f;                         // the wheel's part of a row, toward the next
        // where the list was made: the editor, its revision and its caret (dropStaleCompletion)
        const funkgui::TextEditor* completionIn_ = nullptr;
        uint32_t completionRev_ = 0;
        funkgui::TextPos completionCaret_{};
        std::optional<lang::Signature> signature_;
        funkgui::TextPos signatureAt_{};
        std::optional<lang::Hover> hover_;
        std::vector<std::string> hoverProblems_;
        funkgui::Point hoverPoint_{};
        funkgui::Point lastPointer_{ -1.0e4f, -1.0e4f };
        float still_ = 0.0f;
        funkgui::TextPos occurrencesAt_{ -1, -1 };
        uint32_t occurrencesRev_ = 0;
        float caretStill_ = 0.0f;
        funkgui::TextPos lastCaret_{ -1, -1 };

        // find and replace
        bool findOpen_ = false, replaceOpen_ = false, findFocus_ = false;
        int findField_ = 0;                              // 0 find, 1 replace
        funkgui::text::LineEdit findEdit_, replaceEdit_;
        bool matchCase_ = false, wholeWord_ = false;
        std::vector<funkgui::TextRange> matches_;
        int current_ = -1;
        uint32_t matchesRev_ = 0;
        int matchesTab_ = -1;
        std::string matchesNeedle_;
        // all files: every file tab's matches in the tabs' order (current_ indexes them), the files they are in, and
        // whether the cap cut them; the files' revision they are of (filesRevision)
        struct FileMatch
        {
            int tab = 0;
            funkgui::TextRange range;
        };
        bool allFiles_ = false;
        std::vector<FileMatch> all_;
        int matchFiles_ = 0;
        bool capped_ = false;
        uint64_t allRev_ = 0;
        mutable Scroll list_;                            // the results list's (its content and view: layoutList)
        bool listDrag_ = false;                          // its bar pressed

        // go to a line
        bool gotoOpen_ = false;
        funkgui::text::LineEdit gotoEdit_;
        bool gotoBad_ = false;                           // the line typed is none of the text's
    };
}
