// Source/fminus/LangFormat.cpp: lang::format() and lang::mapFormatted() (Lang.h): the house style of the examples and
// the library.
//
// One pass over the lines, keeping a stack of the brackets open (a block, an initialiser list, a parenthesis, an index,
// an attribute's [[ ]]), the if/for/while/switch/else heads whose single statement is still to come (a level deeper; an
// else takes the indent of the if it closes, as C binds it: the nearest), and whether a statement goes on over the
// line's end (a continuation line: a level deeper, or under its open parenthesis). Each line is cut where a `{` that
// opens a block ends it after code (each of several, `if (x) { {`), and after a `}` that more code follows (`} else {`);
// then indented and spaced. A long list's line is broken after its commas, and each piece of it is then a line as any
// other, formatted from the state the one before it left. Lines inside a block comment are kept as they are; a directive
// starts its line. The result is checked against the text: the same tokens, in order, with the same spelling (comments
// and directives the same text), or the text is returned as it was.
//
// The rules of the newer constructs, all of them as the house style already treats blocks and lists:
//   switch       its head as an if's (the block under it, Allman); in its block the case and default labels a level
//                inside the braces, the statements after a label a level deeper than the label (a line that starts
//                with a label at the label's level, the rest of it as written); a label's `:` tight to its value (a ?:
//                inside the value keeps its spaced `:`), a block after a label (`case 1:` then `{`) under the label
//   enum         its braces Allman's, as a module's (`enum Wave` then `{` on a line of its own; C23's `enum Wave : int`
//                too), its constants a level inside them, one a line or several on one, as written; `enum { N = 16 };`
//                stays on its line, and so do the names after a list (`enum Mode { A, B } mode;`)
//   a table      an initialiser's list (a const table's, the top level's or a block's) a level inside its braces, and a
//                line of one longer than kWidth columns broken after its commas so that each line fits (a piece that
//                cannot fit, one element longer than that, on a line of its own)
//   bits         & | ^ << >> and the compound &= |= ^= <<= >>= spaced as the other binary operators; ~ tight to its
//                operand as ! is; `(enum Wave)x` a cast
#include "fminus/Lang.h"

#include <algorithm>
#include <cstring>
#include <optional>
#include <utility>

namespace playground::lang
{
    namespace
    {
        bool blank(std::string_view s)
        {
            for (const char c : s)
                if (c != ' ' && c != '\t' && c != '\r' && c != '\f' && c != '\v')
                    return false;
            return true;
        }

        std::string rtrim(std::string_view s)
        {
            std::size_t b = s.size();
            while (b > 0 && (s[b - 1] == ' ' || s[b - 1] == '\t' || s[b - 1] == '\r' || s[b - 1] == '\f' || s[b - 1] == '\v'))
                --b;
            return std::string(s.substr(0, b));
        }

        int leadingBlanks(std::string_view s, int tabWidth = 4)
        {
            int col = 0;
            for (const char c : s)
            {
                if (c == ' ')
                    ++col;
                else if (c == '\t')
                    col = (col / tabWidth + 1) * tabWidth;
                else
                    break;
            }
            return col;
        }

        bool isCode(const Token& t) { return t.kind != Tok::comment && t.kind != Tok::directive; }

        // Two characters that would lex as one token (or open a comment) if nothing stood between them.
        bool glue(char a, char b)
        {
            if (isIdentChar(a) && isIdentChar(b))
                return true;
            static constexpr const char* kPairs[] = { "++", "--", "+=", "-=", "*=", "/=", "%=", "&=", "|=", "^=", "<<",
                                                      ">>", "->", "<=", ">=", "==", "!=", "&&", "||", "::", "//", "/*",
                                                      "*/" };
            for (const char* p : kPairs)
                if (p[0] == a && p[1] == b)
                    return true;
            return false;
        }

        struct Frame
        {
            char kind = '{';                     // '{' a block, 'i' a list, '(' a parenthesis, '[' an index, 'a' [[ ]]
            int indent = 0;                      // a block's or a list's line indent (its contents a level deeper)
            int align = 0;                       // a bracket's: where its continuation lines start
            int openIndent = 0;                  // the indent of the line it opened on
            bool head = false;                   // the parenthesis of an if, for, while or switch
            bool isIf = false;
            bool switchHead = false;             // the parenthesis of a switch
            bool isSwitch = false;               // a block that is a switch's body: its labels a level in, the rest two
            bool castable = false;               // may be a cast's: not after a name or sizeof
            bool types = true;                   // only type words inside so far
            int count = 0;                       // tokens inside
            bool ownsHead = false;               // a block that is a pending head's statement
        };

        struct Head
        {
            int indent = 0;                      // the head's line indent (its statement a level deeper)
            std::size_t depth = 0;               // the brackets open around it
            bool isIf = false;
            bool isSwitch = false;
        };

        // A place where a line may be broken: after a comma of an initialiser's list, `at` the line's length then,
        // the indent the rest takes (the list's contents') and the token the rest starts with (its index on the line).
        struct Break
        {
            std::size_t at = 0;
            int indent = 0;
            std::size_t token = 0;
        };

        // What the lines so far leave to the next one.
        struct State
        {
            std::vector<Frame> frames_;
            std::vector<Head> heads_, popped_;
            std::optional<Head> inlineIf_;
            bool stmtOpen_ = false;
            int stmtIndent_ = 0;
            std::size_t stmtDepth_ = 0;
            Token prev_{}, prevPrev_{};
            bool hasPrev_ = false, hasPrevPrev_ = false, prevOperand_ = false, prevUnary_ = false, prevPointer_ = false,
                 prevAttrOpen_ = false, prevCastClose_ = false, prevSwitchParen_ = false, prevLabelColon_ = false;
            enum class EnumHead : uint8_t
            {
                none, keyword, tag, colon, type
            } enumHead_ = EnumHead::none;
            // A switch's label being read (from its case or default to its `:`), and the indent of the line it was on.
            bool labelOpen_ = false;
            int labelQuestions_ = 0;
            std::size_t labelDepth_ = 0;
            int labelLineIndent_ = 0, labelIndent_ = 0;
        };

        class Formatter : private State
        {
        public:
            Formatter(const std::vector<std::string>& types, const std::vector<std::string>& constants)
                : types_(types), constants_(constants)
            {
            }

            // A line of a group a conditional skips: as it is (its trailing blanks aside), nothing of it counted.
            void verbatim(std::string_view text)
            {
                flushBlank();
                out_.push_back(rtrim(text));
            }

            void line(std::string_view text, bool startsInComment, const std::vector<Token>& toks)
            {
                if (startsInComment)
                {
                    // Inside a block comment: as it is. Its code after the comment's end still counts.
                    flushBlank();
                    out_.push_back(rtrim(text));
                    std::vector<Token> code;
                    for (const Token& t : toks)
                        if (isCode(t))
                            code.push_back(t);
                    if (!code.empty())
                    {
                        std::string scratch;
                        segment(code, text, false, scratch);
                    }
                    return;
                }
                if (blank(text) || toks.empty())
                {
                    blankPending_ = !out_.empty();
                    return;
                }
                flushBlank();
                if (toks.front().kind == Tok::directive)
                {
                    out_.push_back(std::string(toks.front().text));
                    return;
                }
                put(toks, text);
            }

            std::string finish() const
            {
                std::string s;
                for (const std::string& l : out_)
                {
                    s += l;
                    s += '\n';
                }
                return s;
            }

        private:
            void flushBlank()
            {
                if (blankPending_ && !out_.empty())
                    out_.emplace_back();
                blankPending_ = false;
            }

            // ---- what a token is ------------------------------------------------------------------------------------
            bool isType(const Token& t) const
            {
                return t.kind == Tok::type || (t.kind == Tok::identifier && std::binary_search(types_.begin(), types_.end(), std::string(t.text)));
            }

            // Whether a `{` after these tokens (the line's code before it, and the code before the line) opens a list.
            bool initBrace(const std::vector<Token>& before) const
            {
                const Token* p = before.empty() ? (hasPrev_ ? &prev_ : nullptr) : &before.back();
                if (p == nullptr)
                    return false;
                const std::string_view x = p->text;
                if (x == "=" || x == "return" || x == "," || x == "(")
                    return true;
                if (!frames_.empty() && frames_.back().kind == 'i' && (before.empty() || x == "{"))
                    return true;
                if (x == ")" && !before.empty())
                {
                    // A vector literal's cast: ( type words ) {
                    int depth = 0;
                    for (int k = static_cast<int>(before.size()) - 1; k >= 0; --k)
                    {
                        const std::string_view y = before[static_cast<std::size_t>(k)].text;
                        if (y == ")")
                            ++depth;
                        else if (y == "(" && --depth == 0)
                        {
                            bool types = k + 1 < static_cast<int>(before.size()) - 1;
                            for (int j = k + 1; j < static_cast<int>(before.size()) - 1; ++j)
                                types = types && before[static_cast<std::size_t>(j)].kind == Tok::type;
                            const bool afterName = k > 0 && (before[static_cast<std::size_t>(k - 1)].kind == Tok::identifier
                                                             || before[static_cast<std::size_t>(k - 1)].text == "sizeof");
                            return types && !afterName;
                        }
                    }
                }
                return false;
            }

            // The line's tokens cut into the lines they become: before a `{` that opens a block and ends the line after
            // code (each `{` of a run of them that ends it), and after a `}` that begins it with more code after it (not
            // `};` or `},`).
            std::vector<std::vector<Token>> split(const std::vector<Token>& toks) const
            {
                std::vector<std::vector<Token>> out;
                std::vector<Token> cur;
                std::vector<Token> codeSoFar;            // the current piece's code
                int lastBraces = static_cast<int>(toks.size());   // where the run of `{` that ends the line's code starts
                for (int i = lastBraces - 1; i >= 0; --i)
                    if (isCode(toks[static_cast<std::size_t>(i)]))
                    {
                        if (toks[static_cast<std::size_t>(i)].text != "{")
                            break;
                        lastBraces = i;
                    }
                int balance = 0;                         // the line's own braces open before this token
                int outerCloses = 0;                     // its closers of braces opened before the line
                for (int i = 0; i < static_cast<int>(toks.size()); ++i)
                {
                    const Token& t = toks[static_cast<std::size_t>(i)];
                    if (isCode(t))
                    {
                        if (t.text == "}" && balance == 0 && !codeSoFar.empty())
                        {
                            // A closer of a block opened on a line before, after code: on a line of its own.
                            int k = outerCloses;
                            const Frame* closes = nullptr;
                            for (auto it = frames_.rbegin(); it != frames_.rend() && closes == nullptr; ++it)
                                if (it->kind == '{' || it->kind == 'i')
                                {
                                    if (k == 0)
                                        closes = &*it;
                                    else
                                        --k;
                                }
                            if (closes != nullptr && closes->kind == '{')
                            {
                                out.push_back(std::move(cur));
                                cur.clear();
                                codeSoFar.clear();
                            }
                        }
                        if (t.text == "{")
                            ++balance;
                        else if (t.text == "}")
                        {
                            if (balance > 0)
                                --balance;
                            else
                                ++outerCloses;
                        }
                        if (t.text == "{" && i >= lastBraces && !codeSoFar.empty() && !initBrace(codeSoFar))
                        {
                            out.push_back(std::move(cur));
                            cur.clear();
                            codeSoFar.clear();
                        }
                        cur.push_back(t);
                        codeSoFar.push_back(t);
                        if (t.text == "}" && codeSoFar.size() == 1)
                        {
                            // More code after it on the line, other than ; or , ?
                            int next = -1;
                            for (int k = i + 1; k < static_cast<int>(toks.size()) && next < 0; ++k)
                                if (isCode(toks[static_cast<std::size_t>(k)]))
                                    next = k;
                            if (next >= 0)
                            {
                                const std::string_view x = toks[static_cast<std::size_t>(next)].text;
                                if (x != ";" && x != "," && x != ")")
                                {
                                    // A comment between stays with the brace.
                                    for (int k = i + 1; k < next; ++k)
                                        cur.push_back(toks[static_cast<std::size_t>(k)]);
                                    out.push_back(std::move(cur));
                                    cur.clear();
                                    codeSoFar.clear();
                                    i = next - 1;
                                }
                            }
                        }
                        continue;
                    }
                    cur.push_back(t);
                }
                if (!cur.empty())
                    out.push_back(std::move(cur));
                return out;
            }

            // ---- indentation ---------------------------------------------------------------------------------------
            // The innermost block or list (null for none).
            const Frame* innerBlock() const
            {
                for (auto it = frames_.rbegin(); it != frames_.rend(); ++it)
                    if (it->kind == '{' || it->kind == 'i')
                        return &*it;
                return nullptr;
            }

            // The indent of a statement in the innermost block (a switch's: a level past its labels).
            int blockIndent() const
            {
                const Frame* b = innerBlock();
                return b == nullptr ? 0 : b->indent + (b->isSwitch ? 8 : 4);
            }

            int baseIndent() const
            {
                if (!frames_.empty())
                {
                    const Frame& top = frames_.back();
                    if (top.kind == '(' || top.kind == '[' || top.kind == 'a')
                        return top.align;
                }
                if (stmtOpen_ && stmtDepth_ == frames_.size())
                    return stmtIndent_ + 4;
                if (!heads_.empty() && heads_.back().depth == frames_.size())
                    return heads_.back().indent + 4;
                return blockIndent();
            }

            // An else at a line's start: the if it closes (the innermost still open) gives its indent; the heads that
            // were waiting around that if wait again.
            int bindElse()
            {
                for (int k = static_cast<int>(popped_.size()) - 1; k >= 0; --k)
                    if (popped_[static_cast<std::size_t>(k)].isIf)
                    {
                        const int indent = popped_[static_cast<std::size_t>(k)].indent;
                        heads_.insert(heads_.end(), popped_.begin(), popped_.begin() + k);
                        popped_.clear();
                        return indent;
                    }
                popped_.clear();
                return baseIndent();
            }

            // The heads waiting at this depth have their statement: done (kept for an else).
            void completeHeads()
            {
                popped_.clear();
                while (!heads_.empty() && heads_.back().depth == frames_.size())
                {
                    popped_.insert(popped_.begin(), heads_.back());
                    heads_.pop_back();
                }
                if (inlineIf_ && inlineIf_->depth == frames_.size())
                {
                    popped_.push_back(*inlineIf_);
                    inlineIf_.reset();
                }
            }

            // ---- one line ------------------------------------------------------------------------------------------
            // A line's tokens onto out_, as the lines they become: cut at its braces (split()), and a list's longer than
            // kWidth after its commas (cuts_). Each of those is then a line as any other, cut and written from the state
            // the one before it left, as when the text is read again: formatting it again changes nothing.
            void put(const std::vector<Token>& toks, std::string_view original)
            {
                struct Piece
                {
                    std::vector<Token> toks;
                    bool broken = false;                 // of a list's line, and not its first
                };
                std::vector<Piece> todo{ { toks, false } };   // the next one last
                while (!todo.empty())
                {
                    const Piece p = std::move(todo.back());
                    todo.pop_back();
                    if (std::vector<std::vector<Token>> lines = split(p.toks); lines.size() > 1)
                    {
                        for (auto l = lines.rbegin(); l != lines.rend(); ++l)
                            todo.push_back({ std::move(*l), p.broken });
                        continue;
                    }
                    const State before = *this;
                    std::string l;
                    segment(p.toks, original, p.broken, l);
                    if (cuts_.empty())
                    {
                        out_.push_back(std::move(l));
                        continue;
                    }
                    static_cast<State&>(*this) = before;
                    auto to = p.toks.end();
                    for (auto c = cuts_.rbegin(); c != cuts_.rend(); ++c)
                    {
                        const auto from = p.toks.begin() + static_cast<std::ptrdiff_t>(*c);
                        todo.push_back({ { from, to }, true });
                        to = from;
                    }
                    todo.push_back({ { p.toks.begin(), to }, p.broken });
                }
            }

            // One line written to l (`broken`: a list's line was broken before it); or, when it is to be broken itself,
            // cuts_ says where and l is to be left.
            void segment(const std::vector<Token>& seg, std::string_view original, bool broken, std::string& l)
            {
                cuts_.clear();
                breaks_.clear();
                lineCode_.clear();
                int firstCode = -1, lastCode = -1;
                for (int i = 0; i < static_cast<int>(seg.size()); ++i)
                    if (isCode(seg[static_cast<std::size_t>(i)]))
                    {
                        if (firstCode < 0)
                            firstCode = i;
                        lastCode = i;
                    }
                int indent = 0;
                if (firstCode < 0)
                    indent = baseIndent();
                else
                {
                    const Token& f = seg[static_cast<std::size_t>(firstCode)];
                    if (f.kind == Tok::keyword && f.text == "else")
                        indent = bindElse();
                    else
                    {
                        popped_.clear();
                        const Frame* block = innerBlock();
                        if (f.text == "}")
                            indent = block != nullptr ? block->indent : 0;
                        else if (f.kind == Tok::keyword && (f.text == "case" || f.text == "default") && block != nullptr
                                 && block->isSwitch && !stmtOpen_)
                            indent = block->indent + 4;      // a switch's label: a level inside its braces
                        else if (f.text == "{")
                        {
                            if (!heads_.empty() && heads_.back().depth == frames_.size() && !initBrace({}))
                                indent = heads_.back().indent;
                            else if (prevLabelColon_)
                                indent = labelIndent_;       // a block after a label: under it
                            else if (stmtOpen_ && stmtDepth_ == frames_.size())
                                indent = stmtIndent_;
                            else
                                indent = baseIndent();
                        }
                        else if ((f.text == ")" || f.text == "]") && !frames_.empty()
                                 && (frames_.back().kind == '(' || frames_.back().kind == '[' || frames_.back().kind == 'a'))
                            indent = frames_.back().openIndent;
                        else
                            indent = baseIndent();
                    }
                }
                indent = std::max(0, indent);
                l.assign(static_cast<std::size_t>(indent), ' ');
                const int origIndent = leadingBlanks(original);
                bool onLine = false;                     // a token is on the line already
                int lastEnd = -1;                        // the original column after the token before
                for (int i = 0; i < static_cast<int>(seg.size()); ++i)
                {
                    const Token& t = seg[static_cast<std::size_t>(i)];
                    if (!isCode(t))
                    {
                        if (i > lastCode && lastCode >= 0)
                        {
                            // A comment after the code: at its column, moved with the line's indent, where it fits. On
                            // a long list's line that was broken, the column was the unbroken line's: the comment
                            // follows the code of the last line, with its gap.
                            const int want = t.col + (indent - origIndent);
                            const int end = static_cast<int>(l.size());
                            const int gap = lastEnd >= 0 ? std::max(1, t.col - lastEnd) : 1;
                            const int col = !broken && want >= end + 1 ? want : end + gap;
                            l.append(static_cast<std::size_t>(col - end), ' ');
                        }
                        else if (onLine)
                            l += ' ';
                        l += rtrim(t.text);
                        onLine = true;
                        lastEnd = t.col + t.len;
                        continue;
                    }
                    const Token* next = nullptr;
                    for (int k = i + 1; k < static_cast<int>(seg.size()) && next == nullptr; ++k)
                        if (isCode(seg[static_cast<std::size_t>(k)]))
                            next = &seg[static_cast<std::size_t>(k)];
                    i = code(seg, i, next, i == lastCode || (next != nullptr && next == &seg[static_cast<std::size_t>(lastCode)]
                                                             && isAttrPair(t, *next)),
                             indent, onLine, l);
                    onLine = true;
                    lastEnd = seg[static_cast<std::size_t>(i)].col + seg[static_cast<std::size_t>(i)].len;
                    if (i == lastCode)
                    {
                        cut(l);
                        if (!cuts_.empty())
                            return;
                    }
                }
            }

            // Where a line of an initialiser's list longer than kWidth (its code, `l`) is broken after its list's commas
            // (breaks_), into cuts_: each line as long as fits, the rest at the list's contents' indent; a piece that
            // cannot fit (an element longer than the line) on a line of its own. A comma that ends the line is no break.
            // All of a line's cuts in one pass, so that a table on one line takes time linear in its length.
            void cut(const std::string& l)
            {
                std::size_t from = 0, next = 0;
                int lead = 0;                            // the piece's indent (the first's is in l)
                while (lead + static_cast<int>(l.size() - from) > kWidth)
                {
                    const auto width = [&](std::size_t to) { return lead + static_cast<int>(to - from); };
                    while (next < breaks_.size() && breaks_[next].at <= from)
                        ++next;
                    std::size_t pick = breaks_.size();
                    for (std::size_t k = next; k < breaks_.size() && breaks_[k].at < l.size(); ++k)
                    {
                        if (width(breaks_[k].at) > kWidth)
                        {
                            if (pick == breaks_.size())
                                pick = k;
                            break;
                        }
                        pick = k;
                    }
                    if (pick == breaks_.size())
                        break;
                    const Break& b = breaks_[pick];
                    cuts_.push_back(b.token);
                    from = b.at;
                    while (from < l.size() && l[from] == ' ')
                        ++from;
                    lead = b.indent;
                    next = pick + 1;
                }
            }

            static bool isAttrPair(const Token& a, const Token& b)
            {
                return (a.text == "[" && b.text == "[") || (a.text == "]" && b.text == "]");
            }

            // One code token (two for [[ and ]]) onto the line; returns the index of the last token it used.
            int code(const std::vector<Token>& seg, int i, const Token* next, bool last, int indent, bool onLine,
                     std::string& l)
            {
                const Token& t = seg[static_cast<std::size_t>(i)];
                const std::string_view x = t.text;
                // What it is here.
                const bool attrOpen = x == "[" && next != nullptr && next->text == "[" && (frames_.empty() || frames_.back().kind != 'a');
                const bool attrClose = x == "]" && next != nullptr && next->text == "]" && !frames_.empty() && frames_.back().kind == 'a';
                bool unary = false, postfix = false, pointer = false;
                // A switch's label: `case` or `default` to its `:` (the first at its depth that closes no ?).
                bool labelColon = false;
                if (t.kind == Tok::keyword && (x == "case" || x == "default"))
                {
                    labelOpen_ = true;
                    labelQuestions_ = 0;
                    labelDepth_ = frames_.size();
                    labelLineIndent_ = indent;
                }
                else if (labelOpen_ && (x == ";" || x == "{" || x == "}"))
                    labelOpen_ = false;                      // no label's value holds one: a label without its `:`
                else if (labelOpen_ && frames_.size() == labelDepth_ && x == "?")
                    ++labelQuestions_;
                else if (labelOpen_ && frames_.size() == labelDepth_ && x == ":")
                {
                    if (labelQuestions_ > 0)
                        --labelQuestions_;
                    else
                        labelColon = true;
                }
                if (t.kind == Tok::op)
                {
                    if (x == "!" || x == "~")
                        unary = true;
                    else if (x == "++" || x == "--")
                        (prevOperand_ ? postfix : unary) = true;
                    else if (x == "*" && hasPrev_
                             && (isType(prev_)
                                 || (prev_.kind == Tok::identifier
                                     && (maybeTypeName(next) || (hasPrevPrev_ && prevPrev_.kind == Tok::keyword && prevPrev_.text == "enum")))))
                        pointer = true;
                    else if ((x == "-" || x == "+" || x == "*" || x == "&") && !prevOperand_)
                        unary = true;
                }
                // The space before it.
                std::string sep;
                if (onLine)
                {
                    const std::string_view p = hasPrev_ ? prev_.text : std::string_view{};
                    bool tight = false;
                    if (prevUnary_ || p == "(" || p == "[" || prevAttrOpen_ || p == "." || p == "->" || p == "::")
                        tight = true;
                    else if (prevPointer_)
                        tight = !(t.kind == Tok::identifier || t.kind == Tok::keyword || t.kind == Tok::type);
                    else if (x == ")" || x == "]" || x == "," || x == ";" || attrClose || x == "." || x == "->" || x == "::"
                             || postfix || pointer || labelColon)
                        tight = !attrOpen;
                    else if (x == "(")
                        tight = prev_.kind == Tok::identifier || p == "sizeof" || prev_.kind == Tok::type
                             || (p == ")" && prevCastClose_);
                    else if (x == "[")
                        tight = !attrOpen;
                    else if (p == ")" && prevCastClose_)
                        tight = true;
                    else if (p == "{" && x == "}")
                        tight = true;
                    if (attrOpen)
                        tight = p == "(" || p == "[";
                    if (!tight || (!l.empty() && glue(l.back(), x.front())))
                        sep = " ";
                }
                l += sep;
                const std::size_t before = frames_.size();
                // A statement begins with the first token after the last one ended.
                if (!stmtOpen_ && !(x == ";" || x == "{" || x == "}"))
                {
                    stmtOpen_ = true;
                    stmtIndent_ = indent;
                    stmtDepth_ = before;
                }
                if (!frames_.empty() && frames_.back().kind == '(' && x != ")")
                {
                    Frame& fr = frames_.back();
                    ++fr.count;
                    // a cast's: type words, const, and an enumeration's `enum Tag`
                    if (!(t.kind == Tok::type || x == "const" || x == "enum"
                          || (t.kind == Tok::identifier && hasPrev_ && prev_.kind == Tok::keyword && prev_.text == "enum")))
                        fr.types = false;
                }
                int used = i;
                bool castClose = false, switchParen = false;
                if (attrOpen)
                {
                    l += "[[";
                    used = i + 1;
                    Frame fr;
                    fr.kind = 'a';
                    fr.align = static_cast<int>(l.size());
                    fr.openIndent = indent;
                    frames_.push_back(fr);
                }
                else if (attrClose)
                {
                    l += "]]";
                    used = i + 1;
                    frames_.pop_back();
                }
                else
                {
                    l += x;
                    if (t.kind == Tok::punct)
                    {
                        if (x == "(")
                        {
                            Frame fr;
                            fr.kind = '(';
                            fr.align = last ? indent + 4 : static_cast<int>(l.size());
                            fr.openIndent = indent;
                            fr.head = hasPrev_ && prev_.kind == Tok::keyword
                                   && (prev_.text == "if" || prev_.text == "for" || prev_.text == "while" || prev_.text == "switch");
                            fr.isIf = fr.head && prev_.text == "if";
                            fr.switchHead = fr.head && prev_.text == "switch";
                            fr.castable = !(hasPrev_ && (prev_.kind == Tok::identifier || prev_.text == "sizeof" || prev_.kind == Tok::type
                                                         || prev_.text == ")" || prev_.text == "]"));
                            frames_.push_back(fr);
                        }
                        else if (x == ")")
                        {
                            while (!frames_.empty() && frames_.back().kind != '(' && frames_.back().kind != '{' && frames_.back().kind != 'i')
                                frames_.pop_back();
                            if (!frames_.empty() && frames_.back().kind == '(')
                            {
                                const Frame fr = frames_.back();
                                frames_.pop_back();
                                castClose = fr.castable && fr.types && fr.count > 0;
                                switchParen = fr.switchHead;
                                if (fr.head)
                                {
                                    if (last)
                                    {
                                        heads_.push_back({ indent, frames_.size(), fr.isIf, fr.switchHead });
                                        stmtOpen_ = false;
                                    }
                                    else if (fr.isIf)
                                        inlineIf_ = Head{ indent, frames_.size(), true };
                                }
                            }
                        }
                        else if (x == "[")
                        {
                            Frame fr;
                            fr.kind = '[';
                            fr.align = last ? indent + 4 : static_cast<int>(l.size());
                            fr.openIndent = indent;
                            frames_.push_back(fr);
                        }
                        else if (x == "]")
                        {
                            if (!frames_.empty() && frames_.back().kind == '[')
                                frames_.pop_back();
                        }
                        else if (x == "{")
                        {
                            Frame fr;
                            fr.kind = initBrace(lineCode_) || enumBrace() ? 'i' : '{';
                            fr.indent = indent;
                            fr.openIndent = indent;
                            if (fr.kind == '{')
                            {
                                fr.ownsHead = !heads_.empty() && heads_.back().depth == frames_.size();
                                fr.isSwitch = (fr.ownsHead && heads_.back().isSwitch) || prevSwitchParen_;
                                stmtOpen_ = false;
                            }
                            frames_.push_back(fr);
                        }
                        else if (x == "}")
                        {
                            Frame closed;
                            bool found = false;
                            while (!frames_.empty() && !found)
                            {
                                closed = frames_.back();
                                frames_.pop_back();
                                found = closed.kind == '{' || closed.kind == 'i';
                            }
                            if (!found || closed.kind == '{')
                            {
                                stmtOpen_ = false;
                                if (closed.ownsHead)
                                    completeHeads();
                                else if (inlineIf_ && inlineIf_->depth == frames_.size())
                                {
                                    popped_.clear();
                                    popped_.push_back(*inlineIf_);
                                    inlineIf_.reset();
                                }
                            }
                        }
                        else if (x == ";")
                        {
                            if (frames_.empty() || frames_.back().kind == '{')
                            {
                                stmtOpen_ = false;
                                completeHeads();
                            }
                        }
                        else if (x == "," && !frames_.empty() && frames_.back().kind == 'i')
                            breaks_.push_back({ l.size(), frames_.back().indent + 4, static_cast<std::size_t>(i) + 1 });
                    }
                    else if (labelColon)
                    {
                        // the label ends: what follows it starts a statement
                        labelOpen_ = false;
                        stmtOpen_ = false;
                        labelIndent_ = labelLineIndent_;
                    }
                    else if (t.kind == Tok::keyword && (x == "else" || x == "parallel") && last)
                    {
                        heads_.push_back({ indent, frames_.size(), false });
                        stmtOpen_ = false;
                    }
                }
                // What the next token sees.
                for (int k = i; k <= used; ++k)
                    lineCode_.push_back(seg[static_cast<std::size_t>(k)]);
                prevPrev_ = prev_;
                hasPrevPrev_ = hasPrev_;
                prev_ = seg[static_cast<std::size_t>(used)];
                hasPrev_ = true;
                prevUnary_ = unary;
                prevPointer_ = pointer;
                prevAttrOpen_ = attrOpen;
                prevCastClose_ = castClose;
                prevSwitchParen_ = switchParen;
                prevLabelColon_ = labelColon;
                // An enumeration's head so far: `enum`, its tag, C23's `:` and its fixed type.
                if (t.kind == Tok::keyword && x == "enum")
                    enumHead_ = EnumHead::keyword;
                else if (enumHead_ == EnumHead::keyword && t.kind == Tok::identifier)
                    enumHead_ = EnumHead::tag;
                else if ((enumHead_ == EnumHead::keyword || enumHead_ == EnumHead::tag) && x == ":")
                    enumHead_ = EnumHead::colon;
                else if (enumHead_ == EnumHead::colon && t.kind == Tok::type)
                    enumHead_ = EnumHead::type;
                else if (!(enumHead_ == EnumHead::colon && x == "const"))
                    enumHead_ = EnumHead::none;
                if (attrClose)
                    prevOperand_ = false;
                else if (t.kind == Tok::identifier || t.kind == Tok::number || t.kind == Tok::string)
                    prevOperand_ = true;
                else if (t.kind == Tok::keyword)
                    prevOperand_ = x == "this" || x == "true" || x == "false";
                else if (x == ")")
                    prevOperand_ = !castClose;
                else if (x == "]")
                    prevOperand_ = true;
                else if (x == "++" || x == "--")
                    prevOperand_ = postfix;
                else
                    prevOperand_ = false;
                return used;
            }

            // A `{` after `enum` or `enum Tag`, or C23's `enum Tag : int` (`enum : bool`): an enumeration's list (its
            // braces split as a block's, Allman).
            bool enumBrace() const
            {
                return enumHead_ == EnumHead::keyword || enumHead_ == EnumHead::tag || enumHead_ == EnumHead::type;
            }

            // A name before `*` that is a type's though no module of that name is known: capitalised and no constant's
            // (the program's, or a name with no lowercase letter: `sinf(TWO_PI * phase)` multiplies), at a statement's
            // or a parameter's start, and a name after the `*` (`Svf* f;`, `(Svf* p, int n)`).
            bool maybeTypeName(const Token* next) const
            {
                if (prev_.text.empty() || !(prev_.text[0] >= 'A' && prev_.text[0] <= 'Z'))
                    return false;
                if (std::none_of(prev_.text.begin(), prev_.text.end(), [](char c) { return c >= 'a' && c <= 'z'; })
                    || std::binary_search(constants_.begin(), constants_.end(), std::string(prev_.text)))
                    return false;
                const std::string_view b = hasPrevPrev_ ? prevPrev_.text : std::string_view{};
                const bool start = !hasPrevPrev_ || b == ";" || b == "{" || b == "}" || b == "(" || b == "," || b == "const";
                return start && next != nullptr && (next->kind == Tok::identifier || next->text == "const" || next->text == "restrict");
            }

            const std::vector<std::string>& types_;
            const std::vector<std::string>& constants_;   // sorted
            std::vector<std::string> out_;
            bool blankPending_ = false;
            std::vector<Token> lineCode_;            // the line's code tokens so far
            std::vector<Break> breaks_;              // the line's: where a long list's line may be broken
            std::vector<std::size_t> cuts_;          // the line's: the tokens it is broken before (none: it fits)
        };

        // A text's tokens as format() keeps them: every one but a block comment's lines of blanks, which it writes empty
        // (no token).
        std::vector<Token> tokensOf(std::string_view text)
        {
            std::vector<Token> out = lex(text);
            out.erase(std::remove_if(out.begin(), out.end(), [](const Token& t) { return t.kind == Tok::comment && blank(t.text); }),
                      out.end());
            return out;
        }

        // The same as format() compares them: kind and spelling, comments without trailing blanks.
        std::vector<std::pair<Tok, std::string>> signatureOf(std::string_view text)
        {
            std::vector<std::pair<Tok, std::string>> out;
            for (const Token& t : tokensOf(text))
                out.push_back({ t.kind, t.kind == Tok::comment ? rtrim(t.text) : std::string(t.text) });
            return out;
        }
    }

    Formatted format(std::string_view text, const std::vector<std::string>& typeNames, const std::vector<std::string>& constantNames,
                     const std::vector<uint8_t>* skipped)
    {
        Formatted r;
        r.text = std::string(text);
        const std::vector<std::string_view> lines = splitLines(text);
        // The groups a conditional skips: the caller's, else the text's own conditionals.
        std::vector<uint8_t> alone;
        if (skipped == nullptr)
        {
            const std::vector<FileConditionals> c = conditionals({ { "text.fm", std::string(text) } }, hostDefines());
            alone = c.empty() ? std::vector<uint8_t>{} : c.front().skipped;
            skipped = &alone;
        }
        const auto aside = [&](std::size_t i) { return i < skipped->size() && (*skipped)[i] != 0; };
        // The lines' tokens, and the block-comment state each starts in.
        std::vector<std::vector<Token>> toks(lines.size());
        std::vector<bool> inComment(lines.size(), false);
        bool state = false;
        for (std::size_t i = 0; i < lines.size(); ++i)
        {
            inComment[i] = state;
            lexLine(lines[i], static_cast<int>(i), state, toks[i]);
            for (const Token& t : toks[i])
                if (t.kind == Tok::unknown && !aside(i))
                {
                    r.ok = false;
                    r.why = "line " + std::to_string(i + 1) + " has '" + std::string(t.text) + "', which FMinus does not read";
                    return r;
                }
        }
        // The module names: the program's, and this text's own.
        std::vector<std::string> types = typeNames;
        for (const std::vector<Token>& l : toks)
            for (std::size_t k = 0; k + 1 < l.size(); ++k)
                if (l[k].kind == Tok::keyword && l[k].text == "module" && l[k + 1].kind == Tok::identifier)
                    types.emplace_back(l[k + 1].text);
        std::sort(types.begin(), types.end());
        types.erase(std::unique(types.begin(), types.end()), types.end());

        std::vector<std::string> constants = constantNames;
        std::sort(constants.begin(), constants.end());
        Formatter f(types, constants);
        for (std::size_t i = 0; i < lines.size(); ++i)
            if (i + 1 == lines.size() && blank(lines[i]))
                break;                                   // what follows the text's last line break is no line
            else if (aside(i))
                f.verbatim(lines[i]);
            else
                f.line(lines[i], inComment[i], toks[i]);
        std::string out = f.finish();
        if (signatureOf(out) != signatureOf(text))
        {
            r.ok = false;
            r.why = "formatting would have changed the program's tokens (a formatter bug): the text is left as it was";
            return r;
        }
        r.changed = out != text;
        r.text = std::move(out);
        return r;
    }

    Pos mapFormatted(std::string_view before, std::string_view after, Pos p)
    {
        // The token the place is in or after, by its index (format() keeps the tokens), and the offset into it.
        const std::vector<Token> a = tokensOf(before), b = tokensOf(after);
        if (a.size() != b.size())
            return p;
        int k = -1;
        for (std::size_t i = 0; i < a.size() && Pos{ a[i].line, a[i].col } <= p; ++i)
            k = static_cast<int>(i);
        if (k < 0)
            return b.empty() ? Pos{} : Pos{ b.front().line, 0 };
        const Token& from = a[static_cast<std::size_t>(k)];
        const Token& to = b[static_cast<std::size_t>(k)];
        const int offset = p.line == from.line ? std::clamp(p.col - from.col, 0, from.len) : from.len;
        return { to.line, to.col + std::min(offset, to.len) };
    }
}
