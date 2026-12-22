// PROBE name=fminus.lang timeout=600
//
// fminus.lang: FMinus's language service (fminus/Lang.h), its formatter, and the editor's check while typing
// (Patch::check):
//   LEXER     a line of each kind of token: names, keywords, type words, C's numbers (.5f, 0x1Fp-3, 1e-3), operators
//             longest first (->, ++, &&, ::), punctuation, a // comment; a directive is one token; a block comment
//             carries over the line's end; a character FMinus does not read is `unknown`
//   NETLIST   a circuit netlist's tokens (lexCirLine, a .cir file's): a * line a comment, .title a directive, R1 (an
//             element's name) a keyword, 2.2k, 10u and -60dB numbers, 1N914 a name, {1 - tone} punctuation, a number,
//             an operator and a name, a ; comment, a continuation's +; every line of every library netlist lexes so
//             (nothing unknown, a * line one comment, a . line a directive first, an element's line its name first)
//   SUMMARY   a netlist as the module it generates, line by line (no FMinus): the library's screamer.cir is module
//             Screamer, its documentation its * header, with void init(float rate), void set(float drive, float tone,
//             float level), float tick(float u) and void clear(); otalp.cir's tick takes its law input, float tick(float
//             u, float iabc), and it has no set (no pot); a netlist without .title is named by its file; in a program
//             that does not include it, completion offers Screamer, adding its #include "screamer.cir"; one that does
//             gets its methods after `pedal.`, with the usage header's line for each, and goes to its .input line; a
//             netlist whose first lines are the schematic's *@ lines still has its * header as its documentation
//   INDEX     a program of three files (program.fm, tools.fm it includes, svf.fm the library's) and host.fm: the
//             modules (Effect, Host, Svf), a param with its range in its signature, fields with their types, methods
//             with their parameters, a function of another file, locals and arguments with the scope they are seen in
//   COMPLETE  a typed prefix offers what it names first (a field, `fi` -> filter), with its type; after `.` a module's
//             members (methods and fields), after `->` the Host's fields; after `[[` the attributes; in #include's
//             quotes the files (the program's, host.fm, the library's); a local in its scope (and not after it), the
//             loop's variable in the loop; a builtin with its signature (tanhf, and tanf, FMinus's builtin since
//             c75caab); a keyword; a library module the program does
//             not read, which adds its #include (lfo.fm); nothing in a comment, nor in a string literal (closed or
//             not, past an escaped quote or a comma in it), and the attributes again after it; a #pragma panel display's
//             source: in
//             and out, the main module's float, int and bool fields and Shared's through its pointer (shared->level),
//             after `shared->` Shared's own names, no array and no param; after `#pragma ` the synth's mono (the effect's
//             none), and after `#pragma mono ` its Voice's bool and int params
//   SIGNATURE in a call: a method's (receiver's type resolved), a builtin's, a function's of another file, a vector
//             literal's lanes; the parameter the place is in, and its place in the label
//   HOVER     a method (its declaration and the usage header's line for it), a Host field (host.fm's line), a module
//             (its file's header), a local (const float y), a param (its range), a keyword, a builtin (tanhf, tanf)
//   DEFINE    a function of another file, a field, a module of the library's file, an #include's file
//   OCCUR     a field's uses in its file (the declaration, the calls); a loop variable's, not another loop's
//   UNCLOSED  a module whose `{` has no partner (a closer missing in a method, the file cut short) holds the rest of
//             the file: its members are completed, hovered and found there
//   FORMAT    every example and library file is the house style already (format changes nothing; a netlist is no
//             FMinus and is left out: the editor never formats one), and so is a program of the newer constructs
//             (an enumeration a line a constant and one on a line, the top level's tables, one broken over lines, a
//             switch with a block after a label and a statement on a label's line, the bits); three scrambled
//             copies of each (no indent; tokens single-spaced, braces K&R; no space at all where none is needed) format
//             back to it (comment gaps aside), each result formatted again unchanged; a messy program formats to the
//             house style, a messy switch and enumeration too (a label typed without its `:` ending with its
//             statement), a `*` after a constant spaced as a product (TWO_PI * phase, a constant of the program's
//             Gain * x) where a capitalised type's is a pointer's (Svf* p), a table on one long line broken after its
//             commas within kWidth columns and stable (with a comment after it, the comment after the last line's
//             code), and so is a line of one broken with a bracket still open at its end (a call's, a nested list's, a
//             parenthesis that ends it) or with the block around it closed there, and one whose code ends in several
//             braces (`if (x) { {`: each on a line of its own); a block comment with a line of blanks formats (that line
//             empty), the caret after it mapped to its token; text with a character FMinus does not read is left as it
//             is, with why
//   RENDER    each example of this product (with the library files it includes), formatted, renders what it rendered
//             before, bit for bit (measure::Session:
//             an effect over noise, an instrument's chord); RANDOM programs with every file formatted (the program and
//             its library files) the same, until every library file this product's RANDOM uses has been through it;
//             the other library files formatted compile alone with the same modules, fields and methods; the newer
//             constructs' program, its scrambled copy and that copy formatted, the same bits
//   CHECK     Patch::check: every example is clean; a syntax error, an undeclared name, an #include of no file and a
//             missing method give compile()'s messages word for word; its time (FMinus's pass at -O0) against RUN's;
//             a call of tanf compiles clean, and a program's own tanf is FMinus's error, the check's as RUN's
//   NEWER     the language of FMinus b023685, over a program of two files (tools.fm: an enumeration, the top level's
//             tables and a scalar, a function with a switch; program.fm: their uses, a module's enumeration, a block's,
//             an enumeration constant folded from the other file's): the bitwise operators lexed longest first (<<=,
//             >>=, &=, |=, ^=, <<, >>, & | ^ ~), switch, case, default and enum keywords, fminus::default's default a
//             name; the highlighter's styles (keywords, operators, the constants of both files and their tags);
//             completion of the constants (each file's, the module's own, a block's in its scope and not after it),
//             the tags after `enum`, the new keywords and builtins (hash, randf) with their signatures; hover (a
//             constant's value and enumeration, a table's declaration and its file, a tag's list, switch's meaning,
//             randf's); signature help in hash( and randf(; go to definition of a constant, a table and a tag in the
//             other file; a constant's occurrences; a circuit field's extent of enumeration constants folded; a name
//             folded as the constant its place sees (a block's in its block alone, a module's own, the top level's: in
//             a constant's value and a circuit field's extent); another module's constant, the file's from that module
//             on, folded, a circuit field's extent, hovered and offered; a constant nested 2,000 parentheses deep
//             compiled on a thread of the default stack (as the Compiler's), with no value, and one 63 deep folded; and
//             Patch::check's messages as RUN's for a switch on a float and a write to a constant table, the program
//             itself clean
//   ENUMS     C's and C23's enumerations as FMinus 28b2e47 has them, after Init (Patch::check clean): `enum Shape :
//             int;` declared ahead of its list and the list after it (the tag's signature with its type, its doc; the
//             one ahead no body), a `: bool` one (its tag's type bool, its hover saying so), an anonymous `enum : int {
//             N = 2 }` folded; the names after a list: the top level's constants (`const enum Gate { ... } kGate =
//             OPEN, ...`), a module's fields (one an array sized by N), a block's locals with their scope; hover on a
//             field, a local and the bool tag; a tag's use hovering and going to its list, not the declaration ahead; a
//             field's occurrences; completion of the field, the local, the block's constant and the tags after `enum`
//             (the list's signature); the highlighter's constants; a circuit field's extent of the top level's
//             fixed-type constant, and of the module's own declared with a field after its list; the formatter
//             (FORMAT's corpus)
//   COND      FMinus's conditionals (lang::conditionals, on the plugin's DEBUG), over a program of two files (defs.fm
//             #defines LEVEL after an #ifndef; program.fm includes it, then reads #ifdef DEBUG, #ifndef DEBUG, #if 0,
//             an #elif chain on LEVEL and defined(), nested groups and a skipped group's inert conditional, prose and a
//             block comment hiding an #endif in a skipped group): each conditional directive's flags and each line's,
//             the macro an included file defines holding after its #include, a file nothing includes read alone, the
//             same without DEBUG (Options::defines); every example's and library file's directive lines as lexLine
//             reads them (directiveLines); the index without a skipped group's symbols (a function and a field under
//             #if 0 neither offered nor hovered, those of the group read both); the highlighter (Conditionals::of):
//             a skipped line one csInactive span, an inert directive dimmed, `#ifdef` a directive, DEBUG and LEVEL
//             constants, `defined` a keyword, a number a number, a comment a comment, and a stale snapshot choosing
//             nothing; hover on DEBUG (the plugin's), LEVEL (its #define, its file and line, the comment above it), a
//             name no macro is, `defined` and `#ifdef`; go to definition of LEVEL (defs.fm, its #define); completion
//             after `#` (the directives) and `#ifdef ` (DEBUG, LEVEL); the formatter keeps a skipped group as it is
//             (prose, the other branch's brace, its blank lines, one no #endif closes) and formats the rest, stable; a
//             comment's opener in a string literal opens none (the directives after it, a skipped group's prose);
//             Patch::check of the program clean, and of one whose skipped group holds an error clean too, while the same
//             error in a group read is FMinus's
//   DOUBLES   FMinus 3ed1ba6's double, 2-D arrays and field attributes, over a program of each kind that has them
//             (Patch::check clean): `double` a type word, a string literal one token with its escapes resolved (and
//             one cut short at the line's end); the index: a double field, a field's attributes in order (two in one
//             [[ ]], strings and signed numbers), an attribute before an array's size, a 2-D field, local and table
//             with both sizes; hover on the field (its attributes in its declaration), on an attribute's name (the
//             plugin's ui::unit), on `double` and on sqrt (a double's builtin); completion after `[[` (ui::unit); the
//             highlighter (`double` a type, "dB" a string in an attribute); the formatter leaves it as it is; an
//             attribute without a namespace is FMinus's warning in the check's messages, and in no symbol's list; the
//             field's hover, 76 columns, on two lines (its second attribute under the first)
//   ORDER     another module's enumerations and their constants are the file's from their place on, in the order the
//             compile reads the files (FMinus's error before it, its check clean without the uses before): a use before
//             module Tables (a function's, a constant's of the top level) neither folds, hovers, goes to nor is offered
//             (nor its tag after `enum `), one after it does all of these; its occurrences are its list's and the uses
//             after; a circuit field of the main module sized by a constant of a module after it is unknown; across
//             files, a function before the #include of the file that holds Tables does not see CH, one after it does
//   SHADOW    a local, an argument and a field named as a constant of the top level (Patch::check clean): the shadows'
//             names and each use's flag (Service::shadowed); hover says the local; the highlighter with those flags
//             colours the local, the argument and the field (their declarations and uses) plain and the constant's own
//             uses as constants, and a highlighter for a tab the flags are not for colours them all as constants; the
//             hover card's code: the local's, the argument's and the function's names plain (Hover::plain), the
//             constant's coloured; a program with no shadow has no flag
//   PASSES    the constants' folds bounded (lang::kFoldPasses): a chain of 301 constants each naming the one after it
//             (FMinus's error) folds kFoldPasses of them, a link a pass; 301 in the order the compile reads fold in one
//   HOVERS    a declaration wider than the card (lang::kHoverWidth): a function of eight parameters on two lines, the
//             second under its parenthesis, that join back to it; one of forty on kHoverLines lines, the last cut with
//             " ..."; an unfolded constant of a long expression one line cut with " ..."; a short one as it was; a cut
//             never splits a UTF-8 character (lang::headOf; a field's attribute of "µ" cut inside one)
//   MEMBER    a usage header's lines for a member (lang::memberDoc: its usage, then what it says, joined); an empty
//             member none, at once
//   GRID      an element of a 2-D array (Patch::compile clean): `bank[1][2].` completes, hovers and goes to its module's
//             members, a vector's lanes as a 1-D one's, a row bank[1] its module's as a pointer; a circuit program's
//             call of bank[0][1].set() leaves the netlist's pots their dials (lang::circuitDials)
//   TABS      a tab no #include reaches, before the included one of the same module: hover, definition and completion
//             take the included one's members and constants (the other's own in its own text), and so does completion
//             on the #pragma panel and mono lines (a main module's dials and fields, Shared's); an instrument's Shared
//             hooks and Voice's legato (lang::sharedHooks, legatoHook) are the program's, declared as the plugin calls
//             them or otherwise, and Patch's compile calls them so (sharedTicks); a stop's message names the program's
//             method (Patch::stopMessage)
//   LOOPS     a loop's variable is seen to its body's end and no further, whatever the body is: a loop, an if with its
//             elses, a switch, each with braces or without; after it the field of its name again
//   COST      a file's text walked in time linear in its length (the thread's CPU time): a table of braced rows on one
//             line formatted against the same rows a line each; a file of methods indexed against an eighth of it eight
//             times over, and so a text of openers and closers that never pair
#include "Probe.h"

#include "dsp/Measure.h"
#include "dsp/Sources.h"
#include "editor/CodeAssist.h"
#include "fminus/Lang.h"
#include "fminus/LibraryIncludes.h"
#include "fminus/Patch.h"
#include "fminus/Random.h"

#include "fminus/FMinus.h"

#include "Examples.h"
#include "Library.h"
#include "Product.h"

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <map>
#include <set>
#include <optional>
#include <string>
#include <thread>
#include <vector>

namespace pg = playground;
namespace lg = playground::lang;

namespace
{
    // The place of the n-th (0-based) `needle` in `text`, plus `extra` columns.
    lg::Pos posOf(const std::string& text, std::string_view needle, int extra = 0, int nth = 0)
    {
        std::size_t at = 0;
        for (int k = 0; k <= nth; ++k)
        {
            at = text.find(needle, k == 0 ? 0 : at + 1);
            if (at == std::string::npos)
                return { -1, -1 };
        }
        lg::Pos p;
        for (std::size_t i = 0; i < at; ++i)
        {
            if (text[i] == '\n')
            {
                ++p.line;
                p.col = 0;
            }
            else
                ++p.col;
        }
        p.col += extra;
        return p;
    }

    const lg::Completion* item(const lg::CompletionList& list, std::string_view label)
    {
        for (const lg::Completion& c : list.items)
            if (c.label == label)
                return &c;
        return nullptr;
    }

    std::string labels(const lg::CompletionList& list, std::size_t n = 8)
    {
        std::string s;
        for (std::size_t i = 0; i < list.items.size() && i < n; ++i)
            s += (s.empty() ? "" : " ") + list.items[i].label;
        return s;
    }

    std::string replaced(std::string text, const std::string& from, const std::string& to)
    {
        const std::size_t at = text.find(from);
        if (at != std::string::npos)
            text.replace(at, from.size(), to);
        return text;
    }

    const char* const kProgram =
        "// A probe's program.\n"
        "#include \"host.fm\"\n"
        "#include \"tools.fm\"\n"
        "module Effect\n"
        "{\n"
        "    param float cutoff [[fminus::range(20, 20000)]] [[fminus::default(1000)]];   // Hz\n"
        "    Svf filter;\n"
        "    Host* host;\n"
        "    float rate;\n"
        "\n"
        "    void init(float r)\n"
        "    {\n"
        "        rate = r;\n"
        "    }\n"
        "\n"
        "    void clear()\n"
        "    {\n"
        "        for (int i = 0; i < 2; ++i)\n"
        "            rate = 0;\n"
        "    }\n"
        "\n"
        "    void process(float* restrict left, float* restrict right, int n)\n"
        "    {\n"
        "        for (int i = 0; i < n; ++i)\n"
        "        {\n"
        "            filter.set(cutoff[i], 0.5f, rate);\n"
        "            const float y = twice(filter.tick(left[i]));\n"
        "            left[i] = y * host->bpm;\n"
        "            right[i] = y;\n"
        "        }\n"
        "    }\n"
        "};\n";

    const char* const kTools =
        "// tools.fm: helpers.\n"
        "#include \"svf.fm\"\n"
        "\n"
        "// Twice x: louder.\n"
        "float twice(float x)\n"
        "{\n"
        "    return 2 * x;\n"
        "}\n";

    // The newer constructs (FMinus b023685) in the house style: tools.fm's enumeration, tables and switch, and a
    // program of this product's kind that reads them (its own enumeration's and a block's too).
    const char* const kNewTools =
        "// tools.fm: an enumeration, the top level's constants and a switch.\n"
        "\n"
        "// The waves shape() draws.\n"
        "enum Wave\n"
        "{\n"
        "    SAW,\n"
        "    SQUARE = 4,                                 // a constant of its own value\n"
        "    TRIANGLE\n"
        "};\n"
        "enum { STEPS = 8, MASK = STEPS - 1 };          // a pattern's steps, and its index's mask\n"
        "\n"
        "// A pattern in semitones.\n"
        "const float kSteps[STEPS] = { 0, 3, 7, 12, 7, 3, 0, -5 };\n"
        "const float kRatios[32] = { 1.0f, 1.0625f, 1.125f, 1.1875f, 1.25f, 1.3125f, 1.375f, 1.4375f, 1.5f, 1.5625f, 1.625f,\n"
        "    1.6875f, 1.75f, 1.8125f, 1.875f, 1.9375f, 2.0f, 2.0625f, 2.125f, 2.1875f, 2.25f, 2.3125f, 2.375f, 2.4375f, 2.5f,\n"
        "    2.5625f, 2.625f, 2.6875f, 2.75f, 2.8125f, 2.875f, 2.9375f };\n"
        "const float kGain = 0.25f;\n"
        "\n"
        "float shape(enum Wave w, float phase)\n"
        "{\n"
        "    switch (w)\n"
        "    {\n"
        "        case SAW:\n"
        "            return 2 * phase - 1;\n"
        "        case SQUARE:\n"
        "        {\n"
        "            const float s = phase < 0.5f ? 1 : -1;\n"
        "            return s;\n"
        "        }\n"
        "        case TRIANGLE: return 1 - 4 * fabsf(phase - 0.5f);\n"
        "        default:\n"
        "            break;\n"
        "    }\n"
        "    return 0;\n"
        "}\n"
        "\n"
        "// A step of the pattern from a count of samples: its bits from 12 up, under the mask.\n"
        "int stepOf(int count)\n"
        "{\n"
        "    int s = (count >> 12) & MASK;\n"
        "    s ^= count >> 20 & 1;\n"
        "    s |= 0;\n"
        "    s &= ~8;\n"
        "    s <<= 1;\n"
        "    s >>= 1;\n"
        "    return s;\n"
        "}\n";

    std::string newProgram()
    {
        const std::string body =
            "        for (int i = 0; i < n; ++i)\n"
            "        {\n"
            "            enum { SPREAD = 3 };\n"
            "            const float noise = randf(hash(SPREAD) ^ count);\n"
            "            const int at = stepOf(count) % COLS;\n"
            "            phase += 0.002f * kRatios[at] * expf(0.0577622650f * kSteps[at & MASK]);\n"
            "            phase -= floorf(phase);\n"
            "            const float y = kGain * shape((enum Wave)wave[i], phase) + 0.05f * noise;\n";
        const std::string head = "#include \"tools.fm\"\n"
                                 "\n"
                                 "enum { COLS = STEPS * 2 };                      // folded from tools.fm's STEPS\n"
                                 "\n";
        if constexpr (pg::product::kIsInstrument)
            return head + "module Voice\n"
                          "{\n"
                          "    enum Stage { HELD, LET_GO };\n"
                          "    param int wave [[fminus::range(0, 5)]] [[fminus::default(4)]];\n"
                          "    int count;\n"
                          "    float phase, env;\n"
                          "    enum Stage stage;\n"
                          "\n"
                          "    void start(float note, float velocity)\n"
                          "    {\n"
                          "        env = velocity;\n"
                          "        stage = HELD;\n"
                          "        count = 0;\n"
                          "    }\n"
                          "\n"
                          "    void stop()\n"
                          "    {\n"
                          "        stage = LET_GO;\n"
                          "    }\n"
                          "\n"
                          "    bool process(float* restrict left, float* restrict right, int n)\n"
                          "    {\n"
                 + body +
                          "            if (stage == LET_GO)\n"
                          "                env *= 0.999f;\n"
                          "            left[i] += env * y;\n"
                          "            right[i] += env * y;\n"
                          "            count = (count + 1) & 0x3FFFFFFF;\n"
                          "        }\n"
                          "        return stage == HELD || env > 0.0001f;\n"
                          "    }\n"
                          "};\n";
        return head + "module Effect\n"
                      "{\n"
                      "    enum Stage { HELD, LET_GO };\n"
                      "    param int wave [[fminus::range(0, 5)]] [[fminus::default(4)]];\n"
                      "    int count;\n"
                      "    float phase;\n"
                      "    enum Stage stage;\n"
                      "\n"
                      "    void process(float* restrict left, float* restrict right, int n)\n"
                      "    {\n"
             + body +
                      "            left[i] = 0.5f * left[i] + y;\n"
                      "            right[i] = 0.5f * right[i] + y;\n"
                      "            count = (count + 1) & 0x3FFFFFFF;\n"
                      "        }\n"
                      "        stage = HELD;\n"
                      "    }\n"
                      "};\n";
    }

    // C's and C23's enumerations as FMinus 28b2e47 reads them, in the house style, for after this product's Init: a tag
    // with a fixed type declared ahead of its list, a bool one whose constants of its type follow its list, an anonymous
    // one with a fixed type, and names after a list in a module (one an array sized by the top level's constant) and in
    // a block.
    const char* const kEnums =
        "\n"
        "// The shapes, declared ahead of their list.\n"
        "enum Shape : int;\n"
        "enum Shape : int\n"
        "{\n"
        "    SAW,\n"
        "    SQUARE,\n"
        "    NOISE = 4\n"
        "};\n"
        "// The gate's two states.\n"
        "const enum Gate : bool { SHUT, OPEN } kGate = OPEN, kIdle = SHUT;\n"
        "enum : int { N = 2 };\n"
        "\n"
        "module Picker\n"
        "{\n"
        "    enum Mode { UP, DOWN } mode, modes[N];\n"
        "    enum Shape shape;\n"
        "\n"
        "    float pick()\n"
        "    {\n"
        "        enum Step : int { ONE = 1, TWO } step = TWO, other;\n"
        "        other = ONE;\n"
        "        return (float)(step + other + mode + modes[1] + shape + kGate);\n"
        "    }\n"
        "};\n";

    std::string libraryText(std::string_view name)
    {
        const pg::LibraryFile* f = pg::findLibraryFile(name);
        return f != nullptr ? f->source : "";
    }

    pg::Sources programFiles(const std::string& program)
    {
        return { { "program.fm", program }, { "tools.fm", kTools }, { "svf.fm", libraryText("svf.fm") } };
    }

    // Every line's tokens joined by single spaces (or, `tight`, by nothing where two would not run together), no
    // indent; with `knr`, a `{` alone on its line joined to the line before.
    std::string scramble(const std::string& text, bool tight, bool knr)
    {
        std::string out;
        bool inComment = false;
        int ln = 0;
        for (const std::string_view l : lg::splitLines(text))
        {
            std::vector<lg::Token> toks;
            lg::lexLine(l, ln++, inComment, toks);
            std::string s;
            for (const lg::Token& t : toks)
            {
                const bool words = !s.empty() && lg::isIdentChar(s.back()) && lg::isIdentChar(t.text.front());
                const bool glue = !s.empty() && ((s.back() == '-' && t.text.front() == '-') || (s.back() == '+' && t.text.front() == '+')
                                                 || (s.back() == '/' && (t.text.front() == '/' || t.text.front() == '*'))
                                                 || (s.back() == '&' && t.text.front() == '&'));
                if (!s.empty() && (!tight || t.kind == lg::Tok::comment || words || glue))
                    s += ' ';
                s += t.text;
            }
            if (knr && s == "{" && !out.empty())
            {
                const std::size_t start = out.rfind('\n', out.size() - 2);
                const std::string prev = out.substr(start == std::string::npos ? 0 : start + 1);
                if (prev.find("//") == std::string::npos && prev.rfind('#', 0) != 0 && prev.find('=') == std::string::npos
                    && prev != "\n")
                {
                    out.pop_back();
                    out += " {\n";
                    continue;
                }
            }
            out += s + "\n";
        }
        while (out.size() >= 2 && out[out.size() - 1] == '\n' && out[out.size() - 2] == '\n')
            out.pop_back();
        return out;
    }

    // Every line's indent taken away.
    std::string dedent(const std::string& text)
    {
        std::string out;
        for (const std::string_view l : lg::splitLines(text))
        {
            const std::size_t first = l.find_first_not_of(' ');
            out += std::string(first == std::string_view::npos ? std::string_view{} : l.substr(first)) + "\n";
        }
        out.pop_back();
        return out;
    }

    // The text with every comment after code one space from it (what the scrambles lose).
    std::string commentGaps(const std::string& text)
    {
        std::string out;
        for (const std::string_view l : lg::splitLines(text))
        {
            std::string s(l);
            const std::size_t c = s.find("//");
            const std::size_t first = s.find_first_not_of(' ');
            if (c != std::string::npos && first != std::string::npos && first < c && s[first] != '#')
            {
                std::size_t e = c;
                while (e > 0 && s[e - 1] == ' ')
                    --e;
                s = s.substr(0, e) + " " + s.substr(c);
            }
            out += s + "\n";
        }
        return out;
    }

    // One render of the files: an effect over a second of noise, an instrument's chord held half a second and released.
    bool render(const pg::Sources& files, pg::measure::Session::Render& out, std::string& errors)
    {
        pg::measure::Session session(files, 48000.0);
        if (!session.compiled())
        {
            errors = session.errors();
            return false;
        }
        pg::measure::Request req;
        req.holdSeconds = 0.5f;
        req.tailSeconds = 0.5f;
        req.notes = { 48, 52, 55 };
        const std::size_t n = 48000;
        if constexpr (pg::product::kIsInstrument)
            out = session.render(req, nullptr, nullptr, n);
        else
        {
            std::vector<float> l(n), r(n);
            uint32_t x = 12345;
            for (std::size_t i = 0; i < n; ++i)
            {
                x = x * 1664525u + 1013904223u;
                l[i] = 0.25f * (static_cast<float>(x >> 8) / 8388608.0f - 1.0f);
                x = x * 1664525u + 1013904223u;
                r[i] = 0.25f * (static_cast<float>(x >> 8) / 8388608.0f - 1.0f);
            }
            out = session.render(req, &l, &r, n);
        }
        return true;
    }

    bool sameBits(const pg::measure::Session::Render& a, const pg::measure::Session::Render& b)
    {
        return a.l.size() == b.l.size() && a.r.size() == b.r.size() && !a.l.empty()
            && std::memcmp(a.l.data(), b.l.data(), a.l.size() * sizeof(float)) == 0
            && std::memcmp(a.r.data(), b.r.data(), a.r.size() * sizeof(float)) == 0;
    }

    double rms(const std::vector<float>& x)
    {
        double s = 0.0;
        for (const float v : x)
            s += static_cast<double>(v) * static_cast<double>(v);
        return x.empty() ? 0.0 : std::sqrt(s / static_cast<double>(x.size()));
    }

    // Every file of `files` formatted, with the program's module names.
    pg::Sources formatAll(const pg::Sources& files, bool& ok)
    {
        lg::Service s;
        s.setFiles(files);
        pg::Sources out;
        ok = true;
        for (const pg::SourceFile& f : files)
        {
            if (pg::isCircuitFile(f.name))
            {
                out.push_back(f);                      // a netlist: never formatted (the editor's Format is FMinus's)
                continue;
            }
            const lg::Formatted r = lg::format(f.text, s.typeNames());
            ok = ok && r.ok;
            out.push_back({ f.name, r.text });
        }
        return out;
    }

    // A module's shape as FMinus compiles it: its fields (name, type, offset) and methods.
    std::string shapeOf(const std::string& source, std::string& errors)
    {
        fminus::Program::Options o;
        o.optimisation = 0;
        o.fileName = "harness.fm";
        auto program = fminus::Program::compile(source, errors, o);
        if (!program)
            return {};
        std::string s;
        for (const fminus::Program::Module& m : program->modules())
        {
            s += m.name + " " + std::to_string(m.size) + ":";
            for (const auto& f : m.fields)
                s += " " + f.name + "/" + f.type + "@" + std::to_string(f.offset);
            for (const std::string& x : m.methods)
                s += " " + x;
            s += "\n";
        }
        return s;
    }
}

PROBE(fminus, lang)
{
    // ---- LEXER ------------------------------------------------------------------------------------------------------
    {
        std::vector<lg::Token> t;
        bool inComment = false;
        lg::lexLine("x = .5f + 0x1Fp-3 * a->b[1e-3]; ++i && q::r // c", 0, inComment, t);
        const auto kindAt = [&](std::size_t i) { return i < t.size() ? static_cast<int>(t[i].kind) : -1; };
        const auto textAt = [&](std::size_t i) { return i < t.size() ? std::string(t[i].text) : std::string(); };
        P.eq("lexer.count", static_cast<int64_t>(t.size()), 20);
        P.eq("lexer.number_dot", textAt(2) == ".5f" && kindAt(2) == static_cast<int>(lg::Tok::number) ? 1 : 0, 1);
        P.eq("lexer.number_hex", textAt(4) == "0x1Fp-3" ? 1 : 0, 1);
        P.eq("lexer.arrow", textAt(7) == "->" && kindAt(7) == static_cast<int>(lg::Tok::op) ? 1 : 0, 1);
        P.eq("lexer.exponent", textAt(10) == "1e-3" ? 1 : 0, 1);
        P.eq("lexer.increment", textAt(13) == "++" ? 1 : 0, 1);
        P.eq("lexer.and", textAt(15) == "&&" ? 1 : 0, 1);
        P.eq("lexer.scope", textAt(17) == "::" && kindAt(16) == static_cast<int>(lg::Tok::identifier) ? 1 : 0, 1);
        P.eq("lexer.comment", !t.empty() && t.back().kind == lg::Tok::comment && t.back().text == "// c" ? 1 : 0, 1);
        t.clear();
        lg::lexLine("param float4 v; module this parallel restrict", 0, inComment, t);
        P.eq("lexer.keywords", t.size() == 8 && t[0].kind == lg::Tok::keyword && t[1].kind == lg::Tok::type
                                   && t[2].kind == lg::Tok::identifier && t[4].kind == lg::Tok::keyword
                                   && t[5].kind == lg::Tok::keyword && t[6].kind == lg::Tok::keyword && t[7].kind == lg::Tok::keyword
                                   ? 1 : 0, 1);
        t.clear();
        lg::lexLine("  #include \"a.fm\" // why", 0, inComment, t);
        P.eq("lexer.directive", t.size() == 1 && t[0].kind == lg::Tok::directive && t[0].col == 2 ? 1 : 0, 1);
        t.clear();
        lg::lexLine("a /* open", 0, inComment, t);
        const bool opened = inComment;
        lg::lexLine("still */ b", 1, inComment, t);
        P.eq("lexer.block_comment", opened && !inComment && t.size() == 4 && t[1].open && t[3].text == "b" ? 1 : 0, 1);
        t.clear();
        lg::lexLine("x @ 'c'", 0, inComment, t);
        P.eq("lexer.unknown", t.size() >= 2 && t[1].kind == lg::Tok::unknown ? 1 : 0, 1);
    }

    // ---- NETLIST ----------------------------------------------------------------------------------------------------
    {
        const auto lexed = [](std::string_view line) {
            std::vector<lg::Token> t;
            lg::lexCirLine(line, 0, t);
            return t;
        };
        // The kinds of a line's tokens, a letter each: c comment, d directive, k keyword, n number, p punct, o op,
        // i identifier, ? anything else.
        const auto kinds = [&](std::string_view line) {
            std::string out;
            for (const lg::Token& t : lexed(line))
                out += t.kind == lg::Tok::comment     ? 'c'
                     : t.kind == lg::Tok::directive   ? 'd'
                     : t.kind == lg::Tok::keyword     ? 'k'
                     : t.kind == lg::Tok::number      ? 'n'
                     : t.kind == lg::Tok::punct       ? 'p'
                     : t.kind == lg::Tok::op          ? 'o'
                     : t.kind == lg::Tok::identifier  ? 'i'
                                                      : '?';
            return out;
        };
        // A library netlist's line that starts with `start`, as it is there.
        const auto lineOf = [](const char* file, std::string_view start) {
            const std::string text = libraryText(file);
            for (const std::string_view l : lg::splitLines(text))
                if (l.rfind(start, 0) == 0)
                    return std::string(l);
            return std::string();
        };
        const std::string pot = lineOf("diodetone.cir", "Ptone");
        std::printf("netlist: '%s' -> %s\n", pot.c_str(), kinds(pot).c_str());
        P.eq("netlist.comment_line", kinds(lineOf("diodetone.cir", "* diodetone.cir")) == "c" ? 1 : 0, 1);
        P.eq("netlist.directive", kinds(lineOf("diodetone.cir", ".title")) == "di" && kinds(".title X") == "di" ? 1 : 0, 1);
        const std::string r1Line = lineOf("diodetone.cir", "R1");
        const std::vector<lg::Token> r1 = lexed(r1Line);   // its tokens' texts are views of r1Line
        P.eq("netlist.element_keyword", kinds(r1Line) == "kiin" && r1.size() == 4 && r1[0].text == "R1" && r1[3].text == "2.2k" ? 1 : 0, 1);
        P.eq("netlist.expression", kinds(pot) == "kiinpnoipc" ? 1 : 0, 1);
        const std::vector<lg::Token> pt = lexed(pot);
        P.eq("netlist.expression_text", pt.size() == 10 && pt[4].text == "{" && pt[5].text == "1" && pt[6].text == "-"
                                            && pt[7].text == "tone" && pt[8].text == "}" && pt[9].text == "; a rheostat" ? 1 : 0, 1);
        P.eq("netlist.model_card", kinds(".model 1N914 D(IS=2.52n N=1.752)") == "diipipnipnp" ? 1 : 0, 1);
        P.eq("netlist.model_name", lexed("D1 a 0 1N914")[3].kind == lg::Tok::identifier ? 1 : 0, 1);
        P.eq("netlist.law_input", kinds(lineOf("otalp.cir", ".input  iabc")) == "diiipiipnpn" ? 1 : 0, 1);
        P.eq("netlist.negative_value", kinds(".target solver=-60dB level=4.5V") == "dipnipn" ? 1 : 0, 1);
        P.eq("netlist.continuation", kinds("+ scale=1") == "pipn" && kinds("  + R2 a b 1k") == "piiin" ? 1 : 0, 1);
        int lines = 0, good = 0;
        for (const pg::LibraryFile& f : pg::kLibrary)
        {
            if (!pg::isCircuitFile(f.name))
                continue;
            for (const std::string_view l : lg::splitLines(f.source))
            {
                std::size_t a = 0;
                while (a < l.size() && l[a] == ' ')
                    ++a;
                if (a == l.size())
                    continue;
                ++lines;
                const std::string k = kinds(l);
                const bool ok = k.find('?') == std::string::npos
                             && (l[a] == '*'   ? k == "c"
                                 : l[a] == '.' ? k[0] == 'd'
                                 : l[a] == '+' ? k[0] == 'p'
                                               : k[0] == 'k');
                good += ok ? 1 : 0;
                if (!ok)
                    std::printf("netlist %s: '%s' -> %s\n", f.name, std::string(l).c_str(), k.c_str());
            }
        }
        std::printf("netlist: %d library netlist lines lexed\n", lines);
        P.ge("netlist.library_lines", static_cast<double>(lines), 60.0);
        P.eq("netlist.library_lexes", good, lines);
    }

    // ---- SUMMARY ----------------------------------------------------------------------------------------------------
    {
        pg::Sources library;
        for (const pg::LibraryFile& f : pg::kLibrary)
            library.push_back({ f.name, f.source });
        const std::string uses = std::string(pg::product::kIsInstrument ? "module Voice\n" : "module Effect\n")
                               + "{\n    Screamer pedal;\n    float x;\n    void init(float rate)\n    {\n        pedal.\n    }\n};\n";
        lg::Service c;
        c.setLibrary(library);
        c.setFiles({ { "program.fm", "#include \"screamer.cir\"\n" + uses }, { "screamer.cir", libraryText("screamer.cir") },
                     { "otalp.cir", libraryText("otalp.cir") }, { "bare.cir", ".input u in\n.output y y\nR1 in y 1k\nC1 y 0 1n\n" },
                     { "drawn.cir", "*@ schematic 1 (the playground's drawing; SPICE reads *@ lines as comments)\n*@ part R1 0,0\n"
                                    "* drawn.cir: a netlist whose drawing comes first\n*@ net y 2,0 4,0\n* its usage\n"
                                    ".input u in\n.output y y\nR1 in y 1k\nC1 y 0 1n\n" } });
        const auto method = [&](std::string_view module, std::string_view name) -> const lg::Symbol* {
            for (const lg::Symbol& x : c.symbols())
                if (x.kind == lg::Kind::method && x.container == module && x.name == name)
                    return &x;
            return nullptr;
        };
        const auto signature = [&](std::string_view module, std::string_view name) {
            const lg::Symbol* m = method(module, name);
            return m != nullptr ? m->signature : std::string("(none)");
        };
        const lg::Symbol* screamer = nullptr;
        for (const lg::Symbol& x : c.symbols())
            if (x.kind == lg::Kind::module && x.name == "Screamer")
                screamer = &x;
        std::printf("summary: Screamer's %s; %s; %s; %s\n", signature("Screamer", "init").c_str(), signature("Screamer", "set").c_str(),
                    signature("Screamer", "tick").c_str(), signature("Screamer", "clear").c_str());
        P.eq("summary.module", screamer != nullptr && screamer->file == c.fileIndex("screamer.cir")
                                   && screamer->doc.rfind("screamer.cir: the Tube Screamer's", 0) == 0 ? 1 : 0, 1);
        P.eq("summary.init", signature("Screamer", "init") == "void init(float rate)" ? 1 : 0, 1);
        P.eq("summary.set", signature("Screamer", "set") == "void set(float drive, float tone, float level)" ? 1 : 0, 1);
        P.eq("summary.tick", signature("Screamer", "tick") == "float tick(float u)" ? 1 : 0, 1);
        P.eq("summary.clear", signature("Screamer", "clear") == "void clear()" ? 1 : 0, 1);
        P.eq("summary.no_step", method("Screamer", "step") == nullptr ? 1 : 0, 1);
        P.eq("summary.law_input", signature("OtaLp", "tick") == "float tick(float u, float iabc)" && method("OtaLp", "set") == nullptr ? 1 : 0, 1);
        P.eq("summary.named_by_file", signature("Bare", "tick") == "float tick(float u)" ? 1 : 0, 1);
        // The schematic's *@ lines (fminus/CirDoc.h) are no part of the header, even before it.
        const lg::Symbol* drawn = nullptr;
        for (const lg::Symbol& x : c.symbols())
            if (x.kind == lg::Kind::module && x.name == "Drawn")
                drawn = &x;
        P.eq("summary.layout_lines_no_header", drawn != nullptr && drawn->doc == "drawn.cir: a netlist whose drawing comes first\nits usage" ? 1 : 0, 1);
        const std::vector<std::string>& types = c.typeNames();
        P.eq("summary.a_type", std::find(types.begin(), types.end(), "Screamer") != types.end() ? 1 : 0, 1);
        // Its methods after `pedal.`, with the usage header's line.
        const std::string program = "#include \"screamer.cir\"\n" + uses;
        const lg::CompletionList m = c.complete(0, posOf(program, "pedal.\n", 6));
        std::printf("summary: pedal. -> %s\n", labels(m).c_str());
        bool tick = false;
        for (const lg::Completion& k : m.items)
            tick = tick || (k.label == "tick" && k.detail == "float tick(float u)" && k.doc.find("one sample") != std::string::npos);
        P.eq("summary.members", m.member && tick && m.items.size() == 4 ? 1 : 0, 1);
        const std::optional<lg::Location> d = c.definition(0, posOf(program, "Screamer pedal", 2));
        P.eq("summary.definition", d && d->fileName == "screamer.cir" && d->at == posOf(libraryText("screamer.cir"), ".title Screamer", 7) ? 1 : 0, 1);
        // A program that does not include it: the library's module, which adds its #include.
        lg::Service lib;
        lib.setLibrary(library);
        const std::string none = std::string(pg::product::kIsInstrument ? "module Voice\n" : "module Effect\n") + "{\n    Scr\n};\n";
        lib.setFiles({ { "program.fm", none } });
        const lg::CompletionList offered = lib.complete(0, posOf(none, "    Scr\n", 7));
        std::printf("summary: Scr -> %s\n", labels(offered).c_str());
        bool adds = false;
        for (const lg::Completion& k : offered.items)
            adds = adds || (k.label == "Screamer" && k.kind == lg::Kind::module && k.include == "screamer.cir");
        P.eq("summary.library_module_adds_include", adds ? 1 : 0, 1);
    }

    // ---- INDEX ------------------------------------------------------------------------------------------------------
    const std::string program = kProgram;
    lg::Service s;
    s.setFiles(programFiles(program));
    {
        lg::Service lib;
        pg::Sources library;
        for (const pg::LibraryFile& f : pg::kLibrary)
            library.push_back({ f.name, f.source });
        s.setLibrary(library);
    }
    {
        const auto find = [&](std::string_view name, lg::Kind kind) -> const lg::Symbol* {
            for (const lg::Symbol& x : s.symbols())
                if (x.name == name && x.kind == kind)
                    return &x;
            return nullptr;
        };
        const std::vector<std::string>& types = s.typeNames();
        P.eq("index.types", std::find(types.begin(), types.end(), "Effect") != types.end()
                                && std::find(types.begin(), types.end(), "Host") != types.end()
                                && std::find(types.begin(), types.end(), "Svf") != types.end() ? 1 : 0, 1);
        const lg::Symbol* cutoff = find("cutoff", lg::Kind::param);
        P.eq("index.param", cutoff != nullptr && cutoff->container == "Effect" && cutoff->type == "float"
                                && cutoff->signature.find("fminus::range(20, 20000)") != std::string::npos && cutoff->doc == "Hz" ? 1 : 0, 1);
        const lg::Symbol* filter = find("filter", lg::Kind::field);
        P.eq("index.field", filter != nullptr && filter->type == "Svf" && filter->at.line == 6 ? 1 : 0, 1);
        const lg::Symbol* host = find("host", lg::Kind::field);
        P.eq("index.pointer_field", host != nullptr && host->type == "Host*" ? 1 : 0, 1);
        const lg::Symbol* process = find("process", lg::Kind::method);
        P.eq("index.method", process != nullptr && process->params.size() == 3 && process->params[0] == "float* restrict left" ? 1 : 0, 1);
        const lg::Symbol* twice = find("twice", lg::Kind::function);
        P.eq("index.function", twice != nullptr && twice->file == s.fileIndex("tools.fm") && twice->doc == "Twice x: louder." ? 1 : 0, 1);
        const lg::Symbol* y = find("y", lg::Kind::local);
        P.eq("index.local", y != nullptr && y->type == "const float" && y->scope.to.line == 29 ? 1 : 0, 1);
        const lg::Symbol* bpm = find("bpm", lg::Kind::field);
        P.eq("index.host", bpm != nullptr && s.files()[static_cast<std::size_t>(bpm->file)].name == "host.fm" ? 1 : 0, 1);
    }

    // ---- COMPLETE ---------------------------------------------------------------------------------------------------
    {
        const std::string fi = replaced(program, "            right[i] = y;\n", "            fi\n");
        s.setFiles(programFiles(fi));
        lg::CompletionList c = s.complete(0, posOf(fi, "            fi\n", 14));
        std::printf("complete fi: %s\n", labels(c).c_str());
        P.eq("complete.prefix_first", !c.items.empty() && c.items[0].label == "filter" && c.items[0].kind == lg::Kind::field
                                          && c.items[0].detail == "Svf" ? 1 : 0, 1);
        P.eq("complete.prefix_range", c.replace.from.col == 12 && c.replace.to.col == 14 && c.prefix == "fi" ? 1 : 0, 1);

        const std::string dot = replaced(program, "            right[i] = y;\n", "            filter.\n");
        s.setFiles(programFiles(dot));
        c = s.complete(0, posOf(dot, "filter.\n", 7));
        std::printf("complete filter.: %s\n", labels(c, 20).c_str());
        const lg::Completion* tick = item(c, "tick");
        P.eq("complete.members", c.member && tick != nullptr && tick->kind == lg::Kind::method && item(c, "lp") != nullptr
                                     && item(c, "set") != nullptr && item(c, "cutoff") == nullptr ? 1 : 0, 1);
        P.eq("complete.method_inserts_call", tick != nullptr && tick->insert == "tick($0)" ? 1 : 0, 1);

        const std::string arrow = replaced(program, "            right[i] = y;\n", "            host->b\n");
        s.setFiles(programFiles(arrow));
        c = s.complete(0, posOf(arrow, "host->b\n", 7));
        std::printf("complete host->b: %s\n", labels(c).c_str());
        P.eq("complete.host_fields", c.member && item(c, "bpm") != nullptr && item(c, "beat") != nullptr && item(c, "beatsPerBar") != nullptr
                                         && item(c, "sustain") == nullptr ? 1 : 0, 1);

        s.setFiles(programFiles(program));
        c = s.complete(0, posOf(program, "[[fminus::default", 4));
        P.eq("complete.attributes", item(c, "fminus::range") != nullptr && item(c, "fminus::default") != nullptr ? 1 : 0, 1);
        c = s.complete(0, posOf(program, "#include \"tools.fm\"", 10));
        std::printf("complete include: %s\n", labels(c, 20).c_str());
        P.eq("complete.include_files", item(c, "tools.fm") != nullptr && item(c, "host.fm") != nullptr && item(c, "lfo.fm") != nullptr
                                           && item(c, "program.fm") == nullptr ? 1 : 0, 1);

        // Locals in their scope: y after its declaration, the loop's i in the loop; not after it.
        const std::string inLoop = replaced(program, "            right[i] = y;\n", "            right[i] = y;\n            \n");
        s.setFiles(programFiles(inLoop));
        c = s.complete(0, { 29, 12 });                          // the blank line in the loop
        P.eq("complete.locals_in_scope", !c.items.empty() && item(c, "y") != nullptr && item(c, "i") != nullptr
                                             && item(c, "left") != nullptr && c.items[0].kind == lg::Kind::local ? 1 : 0, 1);
        const std::string afterLoop = replaced(program, "        }\n    }\n};\n", "        }\n        \n    }\n};\n");
        s.setFiles(programFiles(afterLoop));
        c = s.complete(0, { 30, 8 });                           // the blank line after the loop
        P.eq("complete.out_of_scope", item(c, "y") == nullptr && item(c, "i") == nullptr && item(c, "left") != nullptr ? 1 : 0, 1);

        const std::string tan = replaced(program, "            right[i] = y;\n", "            tan\n");
        s.setFiles(programFiles(tan));
        c = s.complete(0, posOf(tan, "tan\n", 3));
        const lg::Completion* tanh = item(c, "tanhf");
        P.eq("complete.builtin", tanh != nullptr && tanh->kind == lg::Kind::builtin && tanh->detail == "float tanhf(float x)" ? 1 : 0, 1);
        const lg::Completion* tanf = item(c, "tanf");
        P.eq("complete.builtin_tanf", tanf != nullptr && tanf->kind == lg::Kind::builtin && tanf->detail == "float tanf(float x)" ? 1 : 0, 1);

        const std::string lfo = replaced(program, "            right[i] = y;\n", "            Lf\n");
        s.setFiles(programFiles(lfo));
        c = s.complete(0, posOf(lfo, "Lf\n", 2));
        const lg::Completion* lfoItem = item(c, "Lfo");
        P.eq("complete.library_module", lfoItem != nullptr && lfoItem->include == "lfo.fm" ? 1 : 0, 1);

        const std::string kw = replaced(program, "    float rate;\n", "    float rate;\n    pa\n");
        s.setFiles(programFiles(kw));
        c = s.complete(0, posOf(kw, "    pa\n", 6));
        P.eq("complete.keywords", item(c, "param") != nullptr && item(c, "parallel") != nullptr ? 1 : 0, 1);

        s.setFiles(programFiles(program));
        c = s.complete(0, posOf(program, "A probe", 3));
        P.eq("complete.not_in_comments", c.items.empty() ? 1 : 0, 1);

        // In a string literal: nothing (dbToGain and Filter would match), closed or not; after it, the attributes.
        const auto inString = [&](const std::string& attribute, std::string_view upTo) {
            const std::string text = "module Filter\n{\n    float q;\n};\nfloat dbToGain(float x)\n{\n    return x;\n}\nmodule Effect\n{\n"
                                     "    float a " + attribute + "\n};\n";
            s.setFiles({ { "program.fm", text } });
            return s.complete(0, posOf(text, upTo, static_cast<int>(upTo.size())));
        };
        const char* const kEscaped = "[[ui::label(\"a \\\"Fil, Fil\")]];";
        P.eq("complete.not_in_strings", inString("[[ui::unit(\"dB\")]];", "(\"dB").items.empty()
                                            && inString("[[ui::label(\"Low Filter\")]];", "Low F").items.empty()
                                            && inString(kEscaped, "a \\\"Fil").items.empty()
                                            && inString(kEscaped, "Fil, Fil").items.empty() ? 1 : 0, 1);
        P.eq("complete.not_in_open_string", inString("[[ui::label(\"Fil", "(\"Fil").items.empty() ? 1 : 0, 1);
        P.eq("complete.after_string", item(inString("[[ui::unit(\"dB\"), ui::]];", ", ui::"), "ui::label") != nullptr ? 1 : 0, 1);

        // A #pragma panel display's source, Shared's fields through the main module's pointer among them.
        const std::string panel = "#pragma panel number \n#pragma panel number sh\n#pragma panel meter shared->l\n"
                                  "module Shared\n{\n    float level;\n    int keys;\n    float table[4];\n};\n\n"
                                  "module Effect\n{\n    param float gain;\n    Shared* shared;\n    float env;\n"
                                  "    void process(float* restrict left, float* restrict right, int n) {}\n};\n";
        s.setFiles({ { "program.fm", panel } });
        c = s.complete(0, { 0, 21 });
        std::printf("complete a display's source: %s\n", labels(c, 20).c_str());
        P.eq("complete.display_sources", item(c, "env") != nullptr && item(c, "shared->level") != nullptr && item(c, "shared->keys") != nullptr
                                             && item(c, "out") != nullptr && item(c, "gain") == nullptr && item(c, "shared->table") == nullptr
                                             && item(c, "shared") == nullptr ? 1 : 0, 1);
        c = s.complete(0, { 1, 23 });
        P.eq("complete.display_shared", !c.items.empty() && c.items[0].label.rfind("shared->", 0) == 0 && item(c, "env") == nullptr ? 1 : 0, 1);
        c = s.complete(0, { 2, 29 });
        std::printf("complete after shared->: %s\n", labels(c, 20).c_str());
        P.eq("complete.display_after_arrow", item(c, "level") != nullptr && item(c, "shared->level") == nullptr && c.prefix == "l" ? 1 : 0, 1);

        // #pragma mono (Patch.h, "Mono"): the synth's word after #pragma, then its Voice's bool and int params; the
        // effect's, none.
        const std::string mono = "#pragma \n#pragma mono \nmodule Voice\n{\n    param bool solo;\n    param int mode;\n"
                                 "    param float level;\n    void start(float note, float velocity) {}\n"
                                 "    bool process(float* restrict left, float* restrict right, int n) { return false; }\n};\n";
        lg::Options monoOpts;
        monoOpts.instrument = pg::product::kIsInstrument;
        lg::Service ms;
        ms.setOptions(monoOpts);
        ms.setFiles({ { "program.fm", mono } });
        c = ms.complete(0, { 0, 8 });
        P.eq("complete.pragma_mono", (item(c, "mono") != nullptr) == pg::product::kIsInstrument && item(c, "panel") != nullptr ? 1 : 0, 1);
        if constexpr (pg::product::kIsInstrument)
        {
            c = ms.complete(0, { 1, 13 });
            std::printf("complete #pragma mono's dial: %s\n", labels(c, 20).c_str());
            P.eq("complete.pragma_mono_dial", item(c, "solo") != nullptr && item(c, "mode") != nullptr && item(c, "level") == nullptr
                                                  ? 1 : 0, 1);
        }
    }

    // ---- SIGNATURE --------------------------------------------------------------------------------------------------
    {
        s.setFiles(programFiles(program));
        std::optional<lg::Signature> g = s.signature(0, posOf(program, "0.5f, rate", 0));
        std::printf("signature: %s active %d\n", g ? g->label.c_str() : "-", g ? g->active : -1);
        P.eq("signature.method", g && g->label == "void set(float fc, float res, float rate)" && g->active == 1 ? 1 : 0, 1);
        P.eq("signature.param_range", g && g->params.size() == 3
                                          && g->label.substr(static_cast<std::size_t>(g->params[1].first),
                                                             static_cast<std::size_t>(g->params[1].second - g->params[1].first)) == "float res"
                                          ? 1 : 0, 1);
        P.eq("signature.doc", g && g->doc.find("the cutoff in Hz") != std::string::npos ? 1 : 0, 1);
        g = s.signature(0, posOf(program, "filter.tick(left", 12));
        P.eq("signature.nested", g && g->label == "float tick(float x)" && g->active == 0 ? 1 : 0, 1);
        g = s.signature(0, posOf(program, "twice(filter", 6));
        P.eq("signature.other_file", g && g->label == "float twice(float x)" ? 1 : 0, 1);
        const std::string calls = replaced(program, "            right[i] = y;\n",
                                           "            right[i] = fminf(y, 1) + reduce_add((float4)(1, 2, 3, 4));\n");
        s.setFiles(programFiles(calls));
        g = s.signature(0, posOf(calls, "fminf(y, 1)", 9));
        P.eq("signature.builtin", g && g->label == "float fminf(float x, float y)" && g->active == 1 ? 1 : 0, 1);
        g = s.signature(0, posOf(calls, "3, 4))", 1));
        P.eq("signature.vector", g && g->label == "(float4)(float x, float y, float z, float w)" && g->active == 2 ? 1 : 0, 1);
    }

    // ---- HOVER ------------------------------------------------------------------------------------------------------
    {
        s.setFiles(programFiles(program));
        std::optional<lg::Hover> h = s.hover(0, posOf(program, "tick(left", 1));
        std::printf("hover tick: [%s] %s\n", h ? h->code.c_str() : "-", h ? h->doc.c_str() : "");
        P.eq("hover.method", h && h->code == "float tick(float x)" && h->doc.find("a method of Svf") != std::string::npos
                                 && h->doc.find("one sample in") != std::string::npos ? 1 : 0, 1);
        h = s.hover(0, posOf(program, "host->bpm", 7));
        P.eq("hover.host_field", h && h->code == "float bpm" && h->doc.find("the tempo") != std::string::npos ? 1 : 0, 1);
        h = s.hover(0, posOf(program, "Svf filter", 1));
        P.eq("hover.module", h && h->code == "module Svf" && h->doc.find("state-variable") != std::string::npos ? 1 : 0, 1);
        h = s.hover(0, posOf(program, "y * host", 0));
        P.eq("hover.local", h && h->code == "const float y" ? 1 : 0, 1);
        h = s.hover(0, posOf(program, "cutoff[i]", 2));
        P.eq("hover.param", h && h->code.find("[[fminus::range(20, 20000)]]") != std::string::npos ? 1 : 0, 1);
        h = s.hover(0, posOf(program, "param", 1));
        P.eq("hover.keyword", h && h->doc.find("dials") != std::string::npos ? 1 : 0, 1);
        const std::string calls = replaced(program, "            right[i] = y;\n", "            right[i] = tanhf(y);\n");
        s.setFiles(programFiles(calls));
        h = s.hover(0, posOf(calls, "tanhf", 2));
        P.eq("hover.builtin", h && h->code == "float tanhf(float x)" ? 1 : 0, 1);
        const std::string tangent = replaced(program, "            right[i] = y;\n", "            right[i] = tanf(y);\n");
        s.setFiles(programFiles(tangent));
        h = s.hover(0, posOf(tangent, "tanf", 2));
        P.eq("hover.builtin_tanf", h && h->code == "float tanf(float x)" && h->doc.find("prewarp") != std::string::npos ? 1 : 0, 1);
    }

    // ---- DEFINE and OCCUR -------------------------------------------------------------------------------------------
    {
        s.setFiles(programFiles(program));
        std::optional<lg::Location> d = s.definition(0, posOf(program, "twice(", 1));
        P.eq("define.other_file", d && d->fileName == "tools.fm" && d->at.line == 4 && d->at.col == 6 ? 1 : 0, 1);
        d = s.definition(0, posOf(program, "filter.set", 2));
        P.eq("define.field", d && d->file == 0 && d->at.line == 6 && d->at.col == 8 ? 1 : 0, 1);
        d = s.definition(0, posOf(program, "Svf filter", 0));
        P.eq("define.library_module", d && d->fileName == "svf.fm" && d->at == posOf(libraryText("svf.fm"), "module Svf", 7) ? 1 : 0, 1);
        d = s.definition(0, posOf(program, "tools.fm", 2));
        P.eq("define.include", d && d->fileName == "tools.fm" && d->at.line == 0 ? 1 : 0, 1);

        const std::vector<lg::Range> f = s.occurrences(0, posOf(program, "filter.tick", 0));
        P.eq("occur.field", static_cast<int64_t>(f.size()), 3);
        const std::vector<lg::Range> i = s.occurrences(0, posOf(program, "int i = 0; i < n", 4));
        bool inLoop = true;
        for (const lg::Range& r : i)
            inLoop = inLoop && r.from.line >= 23 && r.from.line <= 29;
        P.eq("occur.loop_variable", static_cast<int64_t>(i.size()), 7);
        P.eq("occur.not_other_loop", inLoop ? 1 : 0, 1);
    }

    // ---- UNCLOSED ---------------------------------------------------------------------------------------------------
    {
        // The loop's `}` gone: each closer pairs with an inner opener, and the module's `{` has none.
        const std::string open = replaced(program, "            right[i] = y;\n        }\n", "            fi\n");
        s.setFiles(programFiles(open));
        const lg::CompletionList c = s.complete(0, posOf(open, "            fi\n", 14));
        std::printf("complete fi (unclosed): %s\n", labels(c).c_str());
        P.eq("unclosed.complete", !c.items.empty() && c.items[0].label == "filter" && c.items[0].kind == lg::Kind::field ? 1 : 0, 1);
        const std::optional<lg::Hover> h = s.hover(0, posOf(open, "cutoff[i]", 2));
        P.eq("unclosed.hover", h && h->code.find("[[fminus::range(20, 20000)]]") != std::string::npos ? 1 : 0, 1);
        P.eq("unclosed.occurrences", static_cast<int64_t>(s.occurrences(0, posOf(open, "filter.tick", 0)).size()), 3);
        const std::string cut = open.substr(0, open.find("            fi\n") + 15);   // the file ends in the method
        s.setFiles(programFiles(cut));
        P.eq("unclosed.cut_short", item(s.complete(0, posOf(cut, "            fi\n", 14)), "filter") != nullptr ? 1 : 0, 1);
    }

    // ---- FORMAT -----------------------------------------------------------------------------------------------------
    std::vector<std::string> types;
    {
        lg::Service all;
        pg::Sources everything = { { "host.fm", std::string(pg::Patch::hostSource()) } };
        for (const pg::LibraryFile& f : pg::kLibrary)
            everything.push_back({ f.name, f.source });
        all.setFiles(everything);
        types = all.typeNames();
    }
    {
        std::vector<std::pair<std::string, std::string>> corpus;
        for (const pg::Example& e : pg::kExamples)
            corpus.push_back({ std::string("example ") + e.title, e.source });
        for (const pg::LibraryFile& f : pg::kLibrary)
            if (!pg::isCircuitFile(f.name))
                corpus.push_back({ f.name, f.source });
        corpus.push_back({ "the newer constructs' tools.fm", kNewTools });
        corpus.push_back({ "the newer constructs' program.fm", newProgram() });
        corpus.push_back({ "Init with C23's enumerations", std::string(pg::kExamples[0].source) + kEnums });
        int house = 0, back = 0, again = 0, refused = 0;
        for (const auto& [name, text] : corpus)
        {
            const lg::Formatted r = lg::format(text, types);
            house += r.ok && !r.changed ? 1 : 0;
            if (r.changed)
                std::printf("not the house style: %s\n", name.c_str());
            for (int mode = 0; mode < 3; ++mode)
            {
                const std::string scrambled = mode == 0 ? dedent(text) : scramble(text, mode == 2, true);
                const lg::Formatted f = lg::format(scrambled, types);
                const lg::Formatted g = lg::format(f.text, types);
                refused += f.ok ? 0 : 1;
                const bool same = mode == 0 ? f.text == text : commentGaps(f.text) == commentGaps(text);
                back += same ? 1 : 0;
                again += g.ok && !g.changed ? 1 : 0;
                if (!same)
                    std::printf("mode %d does not format back: %s\n", mode, name.c_str());
            }
        }
        const auto n = static_cast<int64_t>(corpus.size());
        P.eq("format.house_style", house, n);
        P.eq("format.scrambled_back", back, 3 * n);
        P.eq("format.idempotent", again, 3 * n);
        P.eq("format.none_refused", refused, 0);

        const std::string messy = "module Effect {\n"
                                  "param float g [[ fminus::range( 0,1 ) ]];\n"
                                  "Svf* f;float x;\n"
                                  "void process(float*restrict left,float*restrict right,int n){\n"
                                  "for(int i=0;i<n;++i){\n"
                                  "if(x>1) x=1;\n"
                                  "else if (x<-1)\n"
                                  "x=-1;\n"
                                  "else{\n"
                                  "x*=0.5f;}\n"
                                  "left[i]=x>0?x:-x*(float)n;\n"
                                  "}\n"
                                  "}\n"
                                  "};\n";
        const std::string want = "module Effect\n"
                                 "{\n"
                                 "    param float g [[fminus::range(0, 1)]];\n"
                                 "    Svf* f; float x;\n"
                                 "    void process(float* restrict left, float* restrict right, int n)\n"
                                 "    {\n"
                                 "        for (int i = 0; i < n; ++i)\n"
                                 "        {\n"
                                 "            if (x > 1) x = 1;\n"
                                 "            else if (x < -1)\n"
                                 "                x = -1;\n"
                                 "            else\n"
                                 "            {\n"
                                 "                x *= 0.5f;\n"
                                 "            }\n"
                                 "            left[i] = x > 0 ? x : -x * (float)n;\n"
                                 "        }\n"
                                 "    }\n"
                                 "};\n";
        const lg::Formatted m = lg::format(messy, {});
        if (m.text != want)
            std::printf("messy formatted:\n%s", m.text.c_str());
        P.eq("format.messy", m.ok && m.text == want ? 1 : 0, 1);
        const lg::Formatted bad = lg::format("float x = 1; @\n", {});
        P.eq("format.refuses_unknown", !bad.ok && bad.text == "float x = 1; @\n" && bad.why.find("'@'") != std::string::npos ? 1 : 0, 1);
        const lg::Pos mapped = lg::mapFormatted(messy, m.text, posOf(messy, "x*=0.5f", 3));
        P.eq("format.maps_caret", mapped == posOf(m.text, "x *= 0.5f", 5) ? 1 : 0, 1);

        // The newer constructs, messy: a switch's labels and bodies, a block after a label, an enumeration's braces,
        // the bits spaced and ~ tight, a cast to an enumeration.
        const std::string messySwitch = "enum Mode {A,B=1<<2,C};\n"
                                        "enum Wave{\n"
                                        "X,\n"
                                        "Y=X+3\n"
                                        "};\n"
                                        "int pick(int x){\n"
                                        "switch(x&~3){\n"
                                        "case A:return x<<1;\n"
                                        "case B:{\n"
                                        "int t=x^0x0F;\n"
                                        "return t|1;}\n"
                                        "case C:\n"
                                        "x>>=2;\n"
                                        "default:break;\n"
                                        "}\n"
                                        "return (enum Mode)x==A?1:0;\n"
                                        "}\n";
        const std::string wantSwitch = "enum Mode { A, B = 1 << 2, C };\n"
                                       "enum Wave\n"
                                       "{\n"
                                       "    X,\n"
                                       "    Y = X + 3\n"
                                       "};\n"
                                       "int pick(int x)\n"
                                       "{\n"
                                       "    switch (x & ~3)\n"
                                       "    {\n"
                                       "        case A: return x << 1;\n"
                                       "        case B:\n"
                                       "        {\n"
                                       "            int t = x ^ 0x0F;\n"
                                       "            return t | 1;\n"
                                       "        }\n"
                                       "        case C:\n"
                                       "            x >>= 2;\n"
                                       "        default: break;\n"
                                       "    }\n"
                                       "    return (enum Mode)x == A ? 1 : 0;\n"
                                       "}\n";
        const lg::Formatted ms = lg::format(messySwitch, {});
        if (ms.text != wantSwitch)
            std::printf("messy switch formatted:\n%s", ms.text.c_str());
        P.eq("format.messy_switch_enum", ms.ok && ms.text == wantSwitch ? 1 : 0, 1);
        P.eq("format.messy_switch_stable", lg::format(ms.text, {}).changed ? 0 : 1, 1);
        // A label typed without its `:` ends with its statement: a later `:` (an error too) is no label's, spaced.
        const lg::Formatted half = lg::format("int f(int x)\n{\n    switch (x)\n    {\n        case 1 x = 2;\n        x = 1:2;\n    }\n}\n", {});
        P.eq("format.label_without_colon", half.ok && half.text.find("        x = 1 : 2;\n") != std::string::npos ? 1 : 0, 1);

        // A `*` after a constant multiplies, at an argument's or an element's start too: a name with no lowercase
        // letter (TWO_PI, N) and one of the program's constants (Gain, from constantNames); a capitalised name the
        // program knows as neither is still a type's (Svf* p).
        {
            const std::string text = "float g(Svf*p, float phase, float x)\n{\n    const int t[2] = { N*M, 1 };\n"
                                     "    return sinf(TWO_PI*phase) + fminf(Gain*x, 1.0f);\n}\n";
            const lg::Formatted c = lg::format(text, {}, { "Gain" });
            std::printf("constants before *:\n%s", c.text.c_str());
            P.eq("format.constant_times", c.ok && c.text.find("sinf(TWO_PI * phase) + fminf(Gain * x, 1.0f)") != std::string::npos
                                              && c.text.find("{ N * M, 1 }") != std::string::npos
                                              && c.text.find("float g(Svf* p, float phase") != std::string::npos
                                              && !lg::format(c.text, {}, { "Gain" }).changed ? 1 : 0, 1);
        }

        // A table on one long line: broken after its commas, every line within kWidth, its tokens the same, stable.
        std::string table = "const float kTable[48] = {";
        for (int k = 0; k < 48; ++k)
            table += (k == 0 ? " " : ", ") + std::to_string(k * 37 % 101) + ".25f";
        table += " };\n";
        const lg::Formatted tw = lg::format(table, {});
        int longest = 0, lines = 0;
        for (const std::string_view l : lg::splitLines(tw.text))
        {
            longest = std::max(longest, static_cast<int>(l.size()));
            lines += l.empty() ? 0 : 1;
        }
        std::printf("a table of %zu columns: %d lines, the longest %d\n%s", table.size() - 1, lines, longest, tw.text.c_str());
        P.eq("format.table_wrapped", tw.ok && tw.changed && lines >= 3 && longest <= lg::kWidth ? 1 : 0, 1);
        P.eq("format.table_continuation", tw.text.find("\n    ") != std::string::npos ? 1 : 0, 1);
        P.eq("format.table_stable", lg::format(tw.text, {}).changed ? 0 : 1, 1);
        // With a comment after it: the comment follows the last line's code, with its gap, every line within kWidth.
        const std::string commented = table.substr(0, table.size() - 1) + "  // one cycle\n";
        const lg::Formatted tc = lg::format(commented, {});
        int widest = 0;
        for (const std::string_view l : lg::splitLines(tc.text))
            widest = std::max(widest, static_cast<int>(l.size()));
        std::printf("the table with a comment: the longest line %d\n", widest);
        P.eq("format.table_comment", tc.ok && widest <= lg::kWidth && tc.text.find(" };  // one cycle\n") != std::string::npos
                                         && !lg::format(tc.text, {}).changed ? 1 : 0, 1);

        // A long list's line broken with a bracket open at its end: the next line stands by where the bracket ended up.
        const auto stable = [](const char* what, const std::string& text, const std::string& holds) {
            const lg::Formatted f = lg::format(text, {});
            const bool good = f.ok && f.text.find(holds) != std::string::npos && !lg::format(f.text, {}).changed;
            if (!good)
                std::printf("format %s (%s):\n%s", what, f.why.c_str(), f.text.c_str());
            return good ? 1 : 0;
        };
        std::string eight;
        for (int k = 1; k <= 8; ++k)
            eight += "0." + std::string(8, static_cast<char>('0' + k)) + "f, ";
        P.eq("format.broken_call_open", stable("a call open", "const float t[10] = { " + eight + "fmaxf(kGain,\n0.5f), 1 };\n",
                                               "\n    0.88888888f, fmaxf(kGain,\n                       0.5f), 1 };\n"), 1);
        P.eq("format.broken_list_open", stable("a list open", "const float t[2][12] = { { " + eight + "0.9f, 1.0f }, { 0.1f, 0.2f,\n"
                                                              "0.3f, 0.4f }, { 1, 2 } };\n", "{ 0.1f, 0.2f,\n        0.3f, 0.4f }"), 1);
        P.eq("format.broken_paren_last", stable("a parenthesis last", "const float t[10] = { " + eight + "fmaxf(\nkGain, 0.5f\n), 1 };\n",
                                                "fmaxf(\n        kGain, 0.5f\n    ), 1 };\n"), 1);
        P.eq("format.broken_block_closed", stable("a block closed after it", "void f()\n{\nif (x) { const float t[10] = { " + eight + "1, 2 }; }\n}\n",
                                                  " 0.88888888f, 1, 2 };\n    }\n}\n"), 1);
        // Several braces that end a line: each on a line of its own, at once.
        P.eq("format.braces_run", stable("a run of braces", "void f()\n{\nif (x) { {\ny();\n} }\nparallel { { {\nz();\n} } }\n}\n",
                                         "    if (x)\n    {\n        {\n            y();\n        }\n    }\n    parallel\n    {\n"
                                         "        {\n            {\n                z();\n"), 1);
        // A block comment's line of blanks: written empty, and no reason to refuse the file.
        const std::string blanks = "float f(float x)\n{\n/* one\n    \n\t\n  two */\nreturn x*2;\n}\n";
        P.eq("format.comment_blanks", stable("a comment's blanks", blanks, "/* one\n\n\n  two */\n    return x * 2;\n"), 1);
        P.eq("format.comment_blanks_caret", lg::mapFormatted(blanks, lg::format(blanks, {}).text, posOf(blanks, "x*2", 1))
                                                    == posOf(lg::format(blanks, {}).text, "x * 2", 2) ? 1 : 0, 1);
        P.eq("format.comment_unclosed", stable("a comment unclosed", "/* one\n  two\n", "/* one\n  two\n"), 1);
    }

    // ---- RENDER -----------------------------------------------------------------------------------------------------
    {
        int examples = 0, same = 0;
        for (const pg::Example& e : pg::kExamples)
        {
            ++examples;
            const pg::Sources files = pg::withLibraryIncludes(pg::singleFile(e.source));
            bool ok = false;
            const pg::Sources formatted = formatAll(files, ok);
            pg::measure::Session::Render a, b;
            std::string why;
            const bool ra = render(files, a, why), rb = ok && render(formatted, b, why);
            const bool bits = ra && rb && sameBits(a, b) && rms(a.l) > 1e-4;
            same += bits ? 1 : 0;
            std::printf("render %s: %s (rms %.4f)\n", e.title, bits ? "the same bits" : ("DIFFERS " + why).c_str(), rms(a.l));
        }
        P.eq("render.examples", same, examples);

        // RANDOM programs, every file formatted, until the library files they use have all been through.
        std::set<std::string> used, rendered;
        int programs = 0, programsSame = 0;
        for (uint32_t seed = 1; seed <= 48; ++seed)
        {
            const pg::random::Program r = pg::random::make(seed * 7919u);
            bool fresh = false;
            for (const std::string& l : r.library)
                fresh = fresh || rendered.count(l) == 0;
            for (const std::string& l : r.library)
                used.insert(l);
            if (!fresh && seed > 4)
                continue;
            pg::Sources files = pg::singleFile(r.text);
            for (const std::string& l : r.library)
                files.push_back({ l, libraryText(l) });
            bool ok = false;
            const pg::Sources formatted = formatAll(files, ok);
            pg::measure::Session::Render a, b;
            std::string why;
            const bool bits = render(files, a, why) && ok && render(formatted, b, why) && sameBits(a, b);
            ++programs;
            programsSame += bits ? 1 : 0;
            if (bits)
                for (const std::string& l : r.library)
                    rendered.insert(l);
            else
                std::printf("random %u differs: %s\n", seed * 7919u, why.c_str());
        }
        std::printf("random programs rendered: %d, library files through them: %zu of %zu\n", programs, rendered.size(), used.size());
        P.eq("render.random", programsSame, programs);
        P.eq("render.random_library_covered", static_cast<int64_t>(rendered.size()), static_cast<int64_t>(used.size()));
        // The other library files: alone, formatted, the same modules (fields, offsets, methods) as compiled before.
        int alone = 0, aloneSame = 0;
        for (const pg::LibraryFile& f : pg::kLibrary)
        {
            if (rendered.count(f.name) != 0 || pg::isCircuitFile(f.name))
                continue;                              // a netlist is never formatted
            ++alone;
            std::string e1, e2;
            const std::string before = shapeOf(f.source, e1);
            const std::string after = shapeOf(lg::format(f.source, types).text, e2);
            aloneSame += !before.empty() && before == after ? 1 : 0;
            std::printf("%s alone: %s\n", f.name, !before.empty() && before == after ? "the same modules" : (e1 + e2).c_str());
        }
        P.eq("render.library_alone", aloneSame, alone);

        // The newer constructs' program: as written, scrambled with no space where none is needed, and that copy
        // formatted, the same bits.
        {
            const pg::Sources files = { { "program.fm", newProgram() }, { "tools.fm", kNewTools } };
            pg::Sources tight;
            for (const pg::SourceFile& f : files)
                tight.push_back({ f.name, scramble(f.text, true, true) });
            bool ok = false;
            const pg::Sources formatted = formatAll(tight, ok);
            pg::measure::Session::Render a, b, c;
            std::string why;
            const bool bits = render(files, a, why) && render(tight, b, why) && ok && render(formatted, c, why) && sameBits(a, b)
                           && sameBits(a, c) && rms(a.l) > 1e-4;
            std::printf("render the newer constructs: %s (rms %.4f)\n", bits ? "the same bits" : ("DIFFERS " + why).c_str(), rms(a.l));
            P.eq("render.newer", bits ? 1 : 0, 1);
            P.eq("render.newer_formats_back", commentGaps(formatted[0].text) == commentGaps(files[0].text)
                                                  && commentGaps(formatted[1].text) == commentGaps(files[1].text) ? 1 : 0, 1);
        }
    }

    // ---- CHECK ------------------------------------------------------------------------------------------------------
    {
        int clean = 0;
        double checkMs = 0.0, compileMs = 0.0;
        for (const pg::Example& e : pg::kExamples)
        {
            const pg::Sources files = pg::withLibraryIncludes(pg::singleFile(e.source));
            const pg::Patch::Result c = pg::Patch::check(files);
            const pg::Patch::Result full = pg::Patch::compile(files, 48000.0f);
            clean += c.errors.empty() && c.patch == nullptr ? 1 : 0;
            checkMs += c.compileMs;
            compileMs += full.compileMs;
        }
        const double count = static_cast<double>(std::size(pg::kExamples));
        std::printf("check: %.1f ms an example; RUN's compile %.1f ms\n", checkMs / count, compileMs / count);
        P.eq("check.examples_clean", clean, static_cast<int64_t>(std::size(pg::kExamples)));
        P.le("check.ms", checkMs / count, 1000.0);
        P.le("check.faster_than_run", checkMs / count, compileMs / count);

        const std::string base = pg::kExamples[0].source;
        const char* const kMethod = pg::product::kIsInstrument ? "bool process(" : "void process(";
        const std::vector<std::pair<std::string, pg::Sources>> broken = {
            { "syntax", pg::singleFile(base + "module {\n") },
            { "undeclared", pg::singleFile(base + "float broken() { return nothing; }\n") },
            { "include", pg::singleFile("#include \"nofile.fm\"\n" + base) },
            { "method", pg::singleFile(replaced(base, kMethod, pg::product::kIsInstrument ? "bool proc(" : "void proc(")) },
        };
        for (const auto& [name, files] : broken)
        {
            const pg::Patch::Result c = pg::Patch::check(files);
            const pg::Patch::Result full = pg::Patch::compile(files, 48000.0f);
            std::printf("check %s: %s", name.c_str(), c.errors.c_str());
            P.eq("check." + name + "_as_compile", !c.errors.empty() && c.errors == full.errors ? 1 : 0, 1);
        }

        // tanf, FMinus's builtin since c75caab (Lang's table has it): a call compiles with no message; a program's own
        // function of that name is FMinus's error, the check's as RUN's.
        {
            const pg::Sources call = pg::singleFile(base + "float prewarp(float fc) { return tanf(3.14159265f * fc / 48000.0f); }\n");
            const pg::Patch::Result c = pg::Patch::compile(call, 48000.0f);
            P.eq("check.tanf_builtin", c.patch != nullptr && c.errors.empty() && pg::Patch::check(call).errors.empty() ? 1 : 0, 1);
            const pg::Sources own = pg::singleFile(base + "float tanf(float x) { return sinf(x) / cosf(x); }\n");
            const pg::Patch::Result o = pg::Patch::check(own), full = pg::Patch::compile(own, 48000.0f);
            std::printf("check own tanf: %s", o.errors.c_str());
            P.eq("check.tanf_own_refused", o.errors.find("'tanf' is a builtin") != std::string::npos && o.errors == full.errors ? 1 : 0, 1);
        }
    }

    // ---- NEWER ------------------------------------------------------------------------------------------------------
    {
        // the tokens
        {
            std::vector<lg::Token> t;
            bool inComment = false;
            lg::lexLine("a <<= b >>= c &= d |= e ^= f << g >> h & i | j ^ ~k <= l", 0, inComment, t);
            std::string ops;
            for (const lg::Token& x : t)
                ops += x.kind == lg::Tok::op ? std::string(x.text) + " " : std::string();
            std::printf("newer: operators %s\n", ops.c_str());
            P.eq("newer.bit_operators", ops == "<<= >>= &= |= ^= << >> & | ^ ~ <= " ? 1 : 0, 1);
            t.clear();
            lg::lexLine("switch case default enum [[fminus::default(3)]]", 0, inComment, t);
            P.eq("newer.keywords", t.size() == 14 && t[0].kind == lg::Tok::keyword && t[1].kind == lg::Tok::keyword
                                       && t[2].kind == lg::Tok::keyword && t[3].kind == lg::Tok::keyword ? 1 : 0, 1);
            P.eq("newer.attribute_default_a_name", t.size() == 14 && t[8].text == "default" && t[8].kind == lg::Tok::identifier ? 1 : 0, 1);
        }

        // the index of two files
        const std::string prog = newProgram();
        const char* const kMain = pg::product::kIsInstrument ? "Voice" : "Effect";
        lg::Options opts;
        opts.instrument = pg::product::kIsInstrument;
        lg::Service n;
        n.setOptions(opts);
        const auto files = [&](const std::string& text) { return pg::Sources{ { "program.fm", text }, { "tools.fm", kNewTools } }; };
        n.setFiles(files(prog));
        const auto sym = [&](std::string_view name, lg::Kind kind) -> const lg::Symbol* {
            for (const lg::Symbol& x : n.symbols())
                if (x.name == name && x.kind == kind)
                    return &x;
            return nullptr;
        };
        const lg::Symbol* square = sym("SQUARE", lg::Kind::constant);
        const lg::Symbol* triangle = sym("TRIANGLE", lg::Kind::constant);
        const lg::Symbol* mask = sym("MASK", lg::Kind::constant);
        const lg::Symbol* cols = sym("COLS", lg::Kind::constant);
        const lg::Symbol* wave = sym("Wave", lg::Kind::enumeration);
        const lg::Symbol* steps = sym("kSteps", lg::Kind::constant);
        const lg::Symbol* gain = sym("kGain", lg::Kind::constant);
        const lg::Symbol* held = sym("HELD", lg::Kind::constant);
        const lg::Symbol* spread = sym("SPREAD", lg::Kind::constant);
        const int tools = n.fileIndex("tools.fm");
        std::printf("newer: %s; %s; %s; %s; %s\n", square ? square->signature.c_str() : "-", mask ? mask->signature.c_str() : "-",
                    cols ? cols->signature.c_str() : "-", wave ? wave->signature.c_str() : "-", steps ? steps->signature.c_str() : "-");
        P.eq("newer.enum_values", square != nullptr && square->signature == "SQUARE = 4" && square->enumeration == "Wave"
                                      && square->doc == "a constant of its own value" && triangle != nullptr && triangle->value == 5
                                      && mask != nullptr && mask->value == 7 && mask->enumeration.empty() ? 1 : 0, 1);
        P.eq("newer.enum_other_file", cols != nullptr && cols->value == 16 && cols->file == 0 && cols->signature == "COLS = 16" ? 1 : 0, 1);
        P.eq("newer.enum_tag", wave != nullptr && wave->signature == "enum Wave { SAW, SQUARE = 4, TRIANGLE }" && wave->file == tools
                                   && wave->doc == "The waves shape() draws." ? 1 : 0, 1);
        P.eq("newer.table", steps != nullptr && steps->type == "const float[STEPS]" && steps->file == tools
                                && steps->signature == "const float kSteps[STEPS] = { 0, 3, 7, 12, 7, 3, 0, -5 }"
                                && steps->doc == "A pattern in semitones." ? 1 : 0, 1);
        P.eq("newer.scalar", gain != nullptr && gain->signature == "const float kGain = 0.25f" ? 1 : 0, 1);
        P.eq("newer.module_enum", held != nullptr && held->container == kMain && held->scope.from == held->scope.to ? 1 : 0, 1);
        P.eq("newer.block_enum", spread != nullptr && !(spread->scope.from == spread->scope.to) && spread->value == 3 ? 1 : 0, 1);
        const std::vector<std::string>& names = n.constantNames();
        const auto named = [&](const char* x) { return std::binary_search(names.begin(), names.end(), std::string(x)); };
        P.eq("newer.constant_names", named("SQUARE") && named("kSteps") && named("kGain") && named("COLS") && named("HELD")
                                         && named("SPREAD") && !named("Wave") && !named("shape") ? 1 : 0, 1);

        // the highlighter, with the service's names (the editor's TypeNames)
        {
            auto names2 = std::make_shared<pg::ui::TypeNames>();
            names2->names = n.typeNames();
            names2->constants = n.constantNames();
            const pg::ui::CodeHighlighter hl(names2);
            const auto styleOf = [&](const std::string& line, const std::string& word) -> int {
                const std::size_t at = line.find(word);
                std::vector<funkgui::text::Span> spans;
                hl.line(line, 0, spans);
                for (const funkgui::text::Span& sp : spans)
                    if (at != std::string::npos && sp.start == static_cast<int>(at) && sp.end == static_cast<int>(at + word.size()))
                        return sp.style;
                return -1;
            };
            const std::string use = "            const float y = kGain * shape((enum Wave)wave[i], phase) + 0.05f * noise;";
            P.eq("newer.highlight_table", styleOf("phase += 0.002f * kRatios[at] * expf(0.0577622650f * kSteps[at & MASK]);", "kSteps"),
                 pg::ui::csConstant);
            P.eq("newer.highlight_constant", styleOf(use, "kGain"), pg::ui::csConstant);
            P.eq("newer.highlight_other_file", styleOf("            const int at = stepOf(count) % COLS;", "COLS"), pg::ui::csConstant);
            P.eq("newer.highlight_tag", styleOf(use, "Wave"), pg::ui::csType);
            P.eq("newer.highlight_enum", styleOf(use, "enum"), pg::ui::csKeyword);
            P.eq("newer.highlight_case", styleOf("        case SQUARE:", "case") == pg::ui::csKeyword
                                             && styleOf("        case SQUARE:", "SQUARE") == pg::ui::csConstant ? 1 : 0, 1);
            P.eq("newer.highlight_switch", styleOf("    switch (w)", "switch"), pg::ui::csKeyword);
            P.eq("newer.highlight_bits", styleOf("    s &= ~8;", "&=") == pg::ui::csOperator && styleOf("    s &= ~8;", "~") == pg::ui::csOperator
                                             && styleOf("    s <<= 1;", "<<=") == pg::ui::csOperator ? 1 : 0, 1);
        }

        // completion
        {
            // The text with `from` replaced by `to` (a line, or more), completed at the end of `to`'s first line.
            const auto completeAt = [&](const std::string& from, const std::string& to) {
                const std::string text = replaced(prog, from, to);
                n.setFiles(files(text));
                return n.complete(0, posOf(text, to, static_cast<int>(to.find('\n'))));
            };
            const std::string line = "            phase -= floorf(phase);\n";
            lg::CompletionList c = completeAt(line, "            SQ\n");
            const lg::Completion* sq = item(c, "SQUARE");
            P.eq("newer.complete_constant", sq != nullptr && sq->kind == lg::Kind::constant && sq->detail == "SQUARE = 4" ? 1 : 0, 1);
            c = completeAt(line, "            kSt\n");
            const lg::Completion* ks = item(c, "kSteps");
            P.eq("newer.complete_table", ks != nullptr && !c.items.empty() && c.items[0].label == "kSteps"
                                             && ks->detail == "const float kSteps[STEPS] = { 0, 3, 7, 12, 7, 3, 0, -5 }" ? 1 : 0, 1);
            c = completeAt(line, "            HE\n");
            P.eq("newer.complete_module_constant", item(c, "HELD") != nullptr && item(c, "HELD")->kind == lg::Kind::constant ? 1 : 0, 1);
            c = completeAt(line, "            SP\n");
            P.eq("newer.complete_block_constant", item(c, "SPREAD") != nullptr ? 1 : 0, 1);
            c = completeAt("            enum { SPREAD = 3 };\n", "            SP\n            enum { SPREAD = 3 };\n");
            P.eq("newer.complete_block_constant_before", item(c, "SPREAD") == nullptr ? 1 : 0, 1);
            c = completeAt("    enum Stage stage;\n", "    enum \n");
            std::printf("newer: after enum: %s\n", labels(c).c_str());
            P.eq("newer.complete_tags", item(c, "Wave") != nullptr && item(c, "Stage") != nullptr && item(c, "SQUARE") == nullptr
                                            && item(c, "float") == nullptr ? 1 : 0, 1);
            c = completeAt(line, "            sw\n");
            const lg::Completion* sw = item(c, "switch");
            P.eq("newer.complete_keywords", sw != nullptr && sw->kind == lg::Kind::keyword
                                                && item(completeAt(line, "            ca\n"), "case") != nullptr
                                                && item(completeAt(line, "            de\n"), "default") != nullptr
                                                && item(completeAt(line, "            en\n"), "enum") != nullptr ? 1 : 0, 1);
            c = completeAt(line, "            ran\n");
            const lg::Completion* rf = item(c, "randf");
            const lg::CompletionList hs = completeAt(line, "            has\n");
            P.eq("newer.complete_builtins", rf != nullptr && rf->kind == lg::Kind::builtin && rf->detail == "float randf(int n)"
                                                && item(hs, "hash") != nullptr && item(hs, "hash")->detail == "int hash(int n)" ? 1 : 0, 1);
            n.setFiles(files(prog));
        }

        // hover, signature help, definitions, occurrences
        {
            std::optional<lg::Hover> h = n.hover(tools, posOf(kNewTools, "case SQUARE", 6));
            std::printf("newer: hover SQUARE [%s] %s\n", h ? h->code.c_str() : "-", h ? h->doc.c_str() : "");
            P.eq("newer.hover_constant", h && h->code == "SQUARE = 4" && h->doc.find("a constant of enum Wave") != std::string::npos ? 1 : 0, 1);
            h = n.hover(0, posOf(prog, "kSteps[at", 2));
            std::printf("newer: hover kSteps [%s] %s\n", h ? h->code.c_str() : "-", h ? h->doc.c_str() : "");
            P.eq("newer.hover_table", h && h->code == "const float kSteps[STEPS] = { 0, 3, 7, 12, 7, 3, 0, -5 }"
                                          && h->doc.find("a constant of the program") != std::string::npos
                                          && h->doc.find("(in tools.fm)") != std::string::npos ? 1 : 0, 1);
            h = n.hover(0, posOf(prog, "Wave)wave", 1));
            P.eq("newer.hover_tag", h && h->code == "enum Wave { SAW, SQUARE = 4, TRIANGLE }" && h->doc.find("an enumeration") != std::string::npos ? 1 : 0, 1);
            h = n.hover(0, posOf(prog, "COLS = STEPS", 1));
            P.eq("newer.hover_folded", h && h->code == "COLS = 16" ? 1 : 0, 1);
            h = n.hover(tools, posOf(kNewTools, "switch (w)", 2));
            P.eq("newer.hover_switch", h && h->doc.find("integer constant") != std::string::npos ? 1 : 0, 1);
            h = n.hover(0, posOf(prog, "randf(hash", 2));
            P.eq("newer.hover_randf", h && h->code == "float randf(int n)" && h->doc.find("white noise") != std::string::npos ? 1 : 0, 1);
            std::optional<lg::Signature> g = n.signature(0, posOf(prog, "hash(SPREAD", 5));
            P.eq("newer.signature_hash", g && g->label == "int hash(int n)" && g->active == 0 ? 1 : 0, 1);
            g = n.signature(0, posOf(prog, "^ count);", 0));
            P.eq("newer.signature_randf", g && g->label == "float randf(int n)" ? 1 : 0, 1);
            std::optional<lg::Location> d = n.definition(0, posOf(prog, "MASK]", 1));
            P.eq("newer.define_constant", d && d->fileName == "tools.fm" && d->at == posOf(kNewTools, "MASK = STEPS") ? 1 : 0, 1);
            d = n.definition(0, posOf(prog, "kSteps[at", 1));
            P.eq("newer.define_table", d && d->fileName == "tools.fm" && d->at == posOf(kNewTools, "kSteps[STEPS]") ? 1 : 0, 1);
            d = n.definition(0, posOf(prog, "Wave)wave", 1));
            P.eq("newer.define_tag", d && d->fileName == "tools.fm" && d->at == posOf(kNewTools, "Wave\n{") ? 1 : 0, 1);
            d = n.definition(0, posOf(prog, "HELD;", 1));
            P.eq("newer.define_module_constant", d && d->file == 0 && d->at == posOf(prog, "HELD, LET_GO") ? 1 : 0, 1);
            P.eq("newer.occur_constant", static_cast<int64_t>(n.occurrences(tools, posOf(kNewTools, "MASK = STEPS")).size()), 2);
            P.eq("newer.occur_steps", static_cast<int64_t>(n.occurrences(tools, posOf(kNewTools, "STEPS = 8")).size()), 3);
        }

        // a circuit field whose extent is an enumeration constant: Lang folds it
        {
            const std::string circuit = std::string("#include \"screamer.cir\"\nenum { CHANNELS = 2 };\nmodule ") + kMain
                                      + "\n{\n    Screamer amp[CHANNELS];\n};\n";
            lg::Service cs;
            cs.setFiles({ { "program.fm", circuit }, { "screamer.cir", libraryText("screamer.cir") } });
            const lg::CircuitDials dials = lg::circuitDials(cs, pg::product::kIsInstrument);
            P.eq("newer.circuit_extent", dials.bindings.size() == 1 && dials.bindings[0].dims == std::vector<int>{ 2 }
                                             && dials.bindings[0].count() == 2 && dials.bindings[0].names.size() == 3 ? 1 : 0, 1);
        }

        // A name is the constant its place sees, as C's scopes choose it: a function's block declares TAPS and CHANNELS
        // before the top level does; they hold in that block alone (HALF folds from the block's TAPS, SIZE from the top
        // level's), a module's own TAPS holds in the module (ONE), and a circuit field's extent is the top level's
        // CHANNELS, not the block's.
        {
            const std::string text = std::string("#include \"screamer.cir\"\n")
                                   + "int early()\n{\n    enum { TAPS = 4, CHANNELS = 3 };\n    enum { HALF = TAPS / 2 };\n"
                                     "    return HALF + CHANNELS;\n}\n"
                                     "enum { TAPS = 8, CHANNELS = 2 };\nenum { SIZE = TAPS * 2 };\nmodule "
                                   + kMain + "\n{\n    enum { TAPS = 1 };\n    enum { ONE = TAPS };\n    Screamer amp[CHANNELS];\n};\n";
            lg::Service ss;
            ss.setFiles({ { "program.fm", text }, { "screamer.cir", libraryText("screamer.cir") } });
            const auto signatureOf = [&](std::string_view name) {
                for (const lg::Symbol& x : ss.symbols())
                    if (x.name == name && x.kind == lg::Kind::constant)
                        return x.signature;
                return std::string("-");
            };
            std::printf("newer: by scope: %s; %s; %s\n", signatureOf("SIZE").c_str(), signatureOf("HALF").c_str(),
                        signatureOf("ONE").c_str());
            P.eq("newer.fold_scoped", signatureOf("SIZE") == "SIZE = 16" && signatureOf("HALF") == "HALF = 2"
                                          && signatureOf("ONE") == "ONE = 1" ? 1 : 0, 1);
            const lg::CircuitDials dials = lg::circuitDials(ss, pg::product::kIsInstrument);
            P.eq("newer.circuit_extent_scoped", dials.bindings.size() == 1 && dials.bindings[0].dims == std::vector<int>{ 2 } ? 1 : 0, 1);
        }

        // A module's enumeration constants are the file's from that module on, as a C struct's are (and FMinus's): a
        // later top-level constant folds from one (TWICE), a circuit field of the main module takes one as its extent,
        // and in the main module's method the name hovers with its value and is offered.
        {
            const std::string text = std::string("#include \"screamer.cir\"\nmodule Tables\n{\n    enum { CH = 2 };\n"
                                                 "    float x;\n};\nenum { TWICE = CH * 2 };\nmodule ")
                                   + kMain + "\n{\n    Screamer amp[CH];\n    int count() { return CH + TWICE; }\n};\n";
            lg::Service os;
            os.setFiles({ { "program.fm", text }, { "screamer.cir", libraryText("screamer.cir") } });
            std::string twice = "-";
            for (const lg::Symbol& x : os.symbols())
                if (x.name == "TWICE" && x.kind == lg::Kind::constant)
                    twice = x.signature;
            const lg::CircuitDials dials = lg::circuitDials(os, pg::product::kIsInstrument);
            const std::optional<lg::Hover> h = os.hover(0, posOf(text, "CH + TWICE", 1));
            const lg::CompletionList c = os.complete(0, posOf(text, "CH + TWICE", 1));
            bool offered = false;
            for (const lg::Completion& item : c.items)
                offered = offered || (item.label == "CH" && item.kind == lg::Kind::constant);
            std::printf("newer: another module's: %s; dims %d; hover %s; offered %d\n", twice.c_str(),
                        dials.bindings.empty() || dials.bindings[0].dims.empty() ? -1 : dials.bindings[0].dims[0],
                        h ? h->code.c_str() : "-", offered ? 1 : 0);
            P.eq("newer.fold_other_module", twice == "TWICE = 4" ? 1 : 0, 1);
            P.eq("newer.circuit_extent_other_module", dials.bindings.size() == 1 && dials.bindings[0].dims == std::vector<int>{ 2 }
                                                          && dials.bindings[0].names.size() == 3 ? 1 : 0, 1);
            P.eq("newer.hover_other_module", h && h->code == "CH = 2" ? 1 : 0, 1);
            P.eq("newer.complete_other_module", offered ? 1 : 0, 1);
        }

        // An enumeration constant nested 2,000 parentheses deep, which FMinus folds: on a thread of the default stack
        // (as the Compiler's, which folds a program's constants for its circuits' dials), Patch::compile compiles it
        // and Lang gives it no value (past Folder's depth); one 63 deep still folds.
        {
            const auto nested = [](std::size_t levels) { return std::string(levels, '(') + "1" + std::string(levels, ')'); };
            const pg::Sources deep = pg::singleFile(std::string(pg::kExamples[0].source) + "enum { DEEP = " + nested(2000) + ", NEAR = "
                                                    + nested(63) + " * 2 };\n");
            bool compiled = false;
            std::optional<int64_t> deepValue, nearValue;
            std::thread([&] {
                const pg::Patch::Result r = pg::Patch::compile(deep, 48000.0f);
                compiled = r.patch != nullptr && r.errors.empty();
                lg::Service d;
                d.setFiles(deep);
                for (const lg::Symbol& x : d.symbols())
                {
                    if (x.name == "DEEP")
                        deepValue = x.value;
                    if (x.name == "NEAR")
                        nearValue = x.value;
                }
            }).join();
            std::printf("newer: 2,000 parentheses deep: %s, DEEP %s, NEAR %s\n", compiled ? "compiled" : "NOT COMPILED",
                        deepValue ? std::to_string(*deepValue).c_str() : "-", nearValue ? std::to_string(*nearValue).c_str() : "-");
            P.eq("newer.fold_deep", compiled && !deepValue && nearValue == 2 ? 1 : 0, 1);
        }

        // Patch::check: the program clean; a switch on a float and a write to a constant table as RUN says them
        {
            const pg::Patch::Result c = pg::Patch::check(files(prog)), full = pg::Patch::compile(files(prog), 48000.0f);
            std::printf("newer: check %s; compile %s\n", c.errors.c_str(), full.errors.c_str());
            P.eq("newer.check_clean", c.errors.empty() && full.errors.empty() && full.patch != nullptr ? 1 : 0, 1);
            const std::string base = pg::kExamples[0].source;
            const pg::Sources onFloat = pg::singleFile(base + "int pick(float x)\n{\n    switch (x)\n    {\n        case 0: return 1;\n"
                                                              "        default: return 0;\n    }\n}\n");
            const pg::Patch::Result s1 = pg::Patch::check(onFloat), f1 = pg::Patch::compile(onFloat, 48000.0f);
            std::printf("newer: check a switch on a float: %s", s1.errors.c_str());
            P.eq("newer.check_switch_float", s1.errors.find("error: statement requires expression of integer type ('float' invalid)")
                                                     != std::string::npos && s1.errors == f1.errors ? 1 : 0, 1);
            const pg::Sources write = pg::singleFile(base + "const float kTable[4] = { 1, 2, 3, 4 };\nvoid poke(int i)\n{\n"
                                                            "    kTable[i] = 0;\n}\n");
            const pg::Patch::Result s2 = pg::Patch::check(write), f2 = pg::Patch::compile(write, 48000.0f);
            std::printf("newer: check a write to a constant table: %s", s2.errors.c_str());
            P.eq("newer.check_table_write", s2.errors.find("error: cannot assign to variable 'kTable' with const-qualified type 'const float[4]'")
                                                    != std::string::npos && s2.errors == f2.errors ? 1 : 0, 1);
        }
    }

    // ---- ENUMS ------------------------------------------------------------------------------------------------------
    {
        const std::string text = std::string(pg::kExamples[0].source) + kEnums;
        const char* kMain = pg::product::kIsInstrument ? "Voice" : "Effect";
        lg::Options opts;
        opts.instrument = pg::product::kIsInstrument;
        lg::Service e;
        e.setOptions(opts);
        e.setFiles(pg::singleFile(text));
        const auto sym = [&](std::string_view name, lg::Kind kind, bool body = true) -> const lg::Symbol* {
            for (const lg::Symbol& x : e.symbols())
                if (x.name == name && x.kind == kind && (kind != lg::Kind::enumeration || x.body == body))
                    return &x;
            return nullptr;
        };
        const pg::Patch::Result check = pg::Patch::check(pg::singleFile(text));
        std::printf("enums: check %s\n", check.errors.empty() ? "clean" : check.errors.c_str());
        P.eq("enums.check_clean", check.errors.empty() ? 1 : 0, 1);

        // C23's fixed underlying type: the tag declared ahead of its list, then its list; the constants and their values
        const lg::Symbol* shape = sym("Shape", lg::Kind::enumeration);
        const lg::Symbol* ahead = sym("Shape", lg::Kind::enumeration, false);
        const lg::Symbol* gate = sym("Gate", lg::Kind::enumeration);
        const lg::Symbol* square = sym("SQUARE", lg::Kind::constant);
        const lg::Symbol* noise = sym("NOISE", lg::Kind::constant);
        const lg::Symbol* opened = sym("OPEN", lg::Kind::constant);
        const lg::Symbol* n2 = sym("N", lg::Kind::constant);
        const lg::Symbol* two = sym("TWO", lg::Kind::constant);
        std::printf("enums: %s; %s; %s; N %s\n", shape ? shape->signature.c_str() : "-", ahead ? ahead->signature.c_str() : "-",
                    gate ? gate->signature.c_str() : "-", n2 && n2->value ? std::to_string(*n2->value).c_str() : "-");
        P.eq("enums.fixed_tag", shape != nullptr && shape->signature == "enum Shape : int { SAW, SQUARE, NOISE = 4 }" && shape->type == "int"
                                    && shape->doc.empty() && ahead != nullptr && ahead->signature == "enum Shape : int"
                                    && ahead->doc == "The shapes, declared ahead of their list." ? 1 : 0, 1);
        P.eq("enums.fixed_constants", square != nullptr && square->value == 1 && square->enumeration == "Shape" && noise != nullptr
                                          && noise->value == 4 && opened != nullptr && opened->value == 1 && opened->enumeration == "Gate"
                                          && n2 != nullptr && n2->value == 2 && n2->enumeration.empty() && two != nullptr
                                          && two->value == 2 && !(two->scope.from == two->scope.to) ? 1 : 0, 1);
        P.eq("enums.bool_tag", gate != nullptr && gate->type == "bool" && gate->signature == "enum Gate : bool { SHUT, OPEN }" ? 1 : 0, 1);

        // the names declared after a list: the top level's constants, a module's fields, a block's locals
        const lg::Symbol* kGate = sym("kGate", lg::Kind::constant);
        const lg::Symbol* kIdle = sym("kIdle", lg::Kind::constant);
        const lg::Symbol* mode = sym("mode", lg::Kind::field);
        const lg::Symbol* modes = sym("modes", lg::Kind::field);
        const lg::Symbol* step = sym("step", lg::Kind::local);
        const lg::Symbol* other = sym("other", lg::Kind::local);
        std::printf("enums: after a list: %s; %s; %s %s; %s; %s\n", kGate ? kGate->signature.c_str() : "-",
                    kIdle ? kIdle->signature.c_str() : "-", mode ? mode->signature.c_str() : "-", modes ? modes->type.c_str() : "-",
                    step ? step->signature.c_str() : "-", other ? other->signature.c_str() : "-");
        P.eq("enums.after_list_constants", kGate != nullptr && kGate->signature == "const enum Gate kGate = OPEN"
                                               && kGate->doc == "The gate's two states." && kIdle != nullptr
                                               && kIdle->signature == "const enum Gate kIdle = SHUT" ? 1 : 0, 1);
        P.eq("enums.after_list_fields", mode != nullptr && mode->container == "Picker" && mode->type == "enum Mode" && modes != nullptr
                                            && modes->type == "enum Mode[N]" && sym("shape", lg::Kind::field) != nullptr ? 1 : 0, 1);
        P.eq("enums.after_list_locals", step != nullptr && step->container == "pick" && step->type == "enum Step" && other != nullptr
                                            && !(other->scope.from == other->scope.to) ? 1 : 0, 1);

        // the editor's services on them
        std::optional<lg::Hover> h = e.hover(0, posOf(text, "mode + modes", 1));
        const std::optional<lg::Hover> hs = e.hover(0, posOf(text, "step + other", 1));
        const std::optional<lg::Hover> hg = e.hover(0, posOf(text, "Gate : bool", 1));
        std::printf("enums: hover mode [%s], step [%s], Gate [%s] %s\n", h ? h->code.c_str() : "-", hs ? hs->code.c_str() : "-",
                    hg ? hg->code.c_str() : "-", hg ? hg->doc.c_str() : "");
        P.eq("enums.hover", h && h->code == "enum Mode mode" && hs && hs->code == "enum Step step" && hg
                                && hg->doc.rfind("an enumeration: enum Gate is a bool", 0) == 0 ? 1 : 0, 1);
        h = e.hover(0, posOf(text, "Shape shape", 1));
        const std::optional<lg::Location> d = e.definition(0, posOf(text, "Shape shape", 1));
        P.eq("enums.tag_its_list", h && h->code == "enum Shape : int { SAW, SQUARE, NOISE = 4 }" && d
                                       && d->at == posOf(text, "Shape : int\n{") ? 1 : 0, 1);
        P.eq("enums.occur_field", static_cast<int64_t>(e.occurrences(0, posOf(text, "mode, modes")).size()), 2);
        const auto completeAt = [&](const std::string& from, const std::string& to) {
            const std::string t = replaced(text, from, to);
            e.setFiles(pg::singleFile(t));
            return e.complete(0, posOf(t, to, static_cast<int>(to.find('\n'))));
        };
        const std::string line = "        other = ONE;\n";
        lg::CompletionList c = completeAt(line, "        mo\n");
        const bool field = item(c, "mode") != nullptr && item(c, "mode")->kind == lg::Kind::field;
        c = completeAt(line, "        st\n");
        const bool local = item(c, "step") != nullptr && item(c, "step")->kind == lg::Kind::local;
        c = completeAt(line, "        TW\n");
        const bool constant = item(c, "TWO") != nullptr && item(c, "TWO")->kind == lg::Kind::constant;
        c = completeAt(line, "        enum \n");
        const lg::Completion* tag = item(c, "Shape");
        std::printf("enums: completion: field %d, local %d, constant %d; after enum: %s (%s)\n", field ? 1 : 0, local ? 1 : 0,
                    constant ? 1 : 0, labels(c).c_str(), tag ? tag->detail.c_str() : "-");
        P.eq("enums.complete", field && local && constant && tag != nullptr && tag->detail == "enum Shape : int { SAW, SQUARE, NOISE = 4 }"
                                   && item(c, "Step") != nullptr ? 1 : 0, 1);
        e.setFiles(pg::singleFile(text));
        const std::vector<std::string>& names = e.constantNames();
        const auto named = [&](const char* x) { return std::binary_search(names.begin(), names.end(), std::string(x)); };
        P.eq("enums.constant_names", named("SQUARE") && named("OPEN") && named("N") && named("TWO") && named("kGate") && !named("mode")
                                         ? 1 : 0, 1);

        // a circuit field's extent: the top level's constant of a fixed type, and the module's own declared with a field
        // after its list
        for (const bool own : { false, true })
        {
            const std::string circuit = std::string("#include \"screamer.cir\"\n")
                                      + (own ? std::string() : "enum : int { N = 2 };\n") + "module " + kMain + "\n{\n"
                                      + (own ? "    enum : int { N = 2 } count;\n" : "") + "    Screamer amp[N];\n};\n";
            lg::Service cs;
            cs.setFiles({ { "program.fm", circuit }, { "screamer.cir", libraryText("screamer.cir") } });
            const lg::CircuitDials dials = lg::circuitDials(cs, pg::product::kIsInstrument);
            bool counted = false;
            for (const lg::Symbol& x : cs.symbols())
                counted = counted || (x.name == "count" && x.kind == lg::Kind::field && x.container == kMain);
            std::printf("enums: a circuit's extent (%s): %d binding(s), dims %d\n", own ? "the module's own" : "the top level's",
                        static_cast<int>(dials.bindings.size()),
                        dials.bindings.empty() || dials.bindings[0].dims.empty() ? -1 : dials.bindings[0].dims[0]);
            P.eq(own ? "enums.circuit_extent_own" : "enums.circuit_extent_fixed",
                 dials.bindings.size() == 1 && dials.bindings[0].dims == std::vector<int>{ 2 } && dials.bindings[0].names.size() == 3
                         && (counted || !own) ? 1 : 0, 1);
        }
    }

    // ---- COND -------------------------------------------------------------------------------------------------------
    {
        const auto has = [](const std::string& text, const char* what) { return text.find(what) != std::string::npos; };
        const char* kMain = pg::product::kIsInstrument ? "Voice" : "Effect";
        const std::string defs = "// defs.fm: the program's levels.\n"
                                 "#ifndef LEVEL\n"
                                 "// How much the debug build measures.\n"
                                 "#define LEVEL 2\n"
                                 "#endif\n";
        const std::string body =
            pg::product::kIsInstrument
                ? "    void start(float note, float velocity) { }\n"
                  "    bool process(float* restrict left, float* restrict right, int n)\n    {\n"
                  "        for (int i = 0; i < n; ++i)\n            left[i] += 0.0f;\n        return true;\n    }\n"
                : "    void process(float* restrict left, float* restrict right, int n)\n    {\n"
                  "        for (int i = 0; i < n; ++i)\n            left[i] *= 0.5f;\n    }\n";
        const std::string prog = "#include \"defs.fm\"\n"                       // 0
                                 "#ifdef DEBUG\n"                                // 1
                                 "float debugGain(float x) { return x; }\n"      // 2
                                 "#else\n"                                       // 3
                                 "float plainGain(float x) { return x; }\n"      // 4
                                 "#endif\n"                                      // 5
                                 "#if 0\n"                                       // 6
                                 "this is prose, not FMinus: it's never read\n"  // 7
                                 "#ifdef DEBUG\n"                                // 8  inert
                                 "float asideGain(float x) { return x; }\n"      // 9
                                 "#endif\n"                                      // 10 inert
                                 "/* a comment hides\n"                          // 11
                                 "#endif\n"                                      // 12 in the comment
                                 "*/\n"                                          // 13
                                 "#elif defined(DEBUG) && LEVEL >= 2\n"          // 14
                                 "float levelTwo(float x) { return x; }   // read\n"   // 15
                                 "#else\n"                                       // 16
                                 "float levelOne(float x) { return x; }\n"       // 17
                                 "#endif\n"                                      // 18
                                 "module " + std::string(kMain) + "\n{\n"       // 19, 20
                                 "#if LEVEL > 5\n"                               // 21
                                 "    float hidden;\n"                           // 22
                                 "#endif\n"                                      // 23
                                 "    float shown;\n"                            // 24
                                 + body + "};\n";
        const auto sources = [&](const std::string& p) {
            return pg::Sources{ { "program.fm", p }, { "defs.fm", defs }, { "alone.fm", "#ifdef LEVEL\nfloat x;\n#endif\n" } };
        };
        const std::vector<lg::FileConditionals> c = lg::conditionals(sources(prog), lg::hostDefines());
        const auto flags = [&](std::size_t f) {
            std::string out;
            for (const lg::Conditional& d : c[f].directives)
                out += std::to_string(d.line) + (d.inert ? "i" : "") + (d.skipping ? "s" : "") + " ";
            return out;
        };
        const auto lines = [&](std::size_t f) {
            std::string out;
            for (const uint8_t k : c[f].skipped)
                out += k != 0 ? '1' : '0';
            return out;
        };
        std::printf("cond: program directives %s; lines %s; defs %s; alone %s (read %d)\n", flags(0).c_str(), lines(0).c_str(),
                    flags(1).c_str(), flags(2).c_str(), c[2].read ? 1 : 0);
        P.eq("cond.directives", flags(0) == "1 3s 5 6s 8is 10is 14 16s 18 21s 23 " ? 1 : 0, 1);
        P.eq("cond.lines", lines(0).substr(0, 25) == "0000100111111100010000100" ? 1 : 0, 1);
        P.eq("cond.include_defines", flags(1) == "1 4 " && c[1].read ? 1 : 0, 1);
        P.eq("cond.unread_alone", flags(2) == "0s 2 " && !c[2].read ? 1 : 0, 1);
        const std::vector<lg::FileConditionals> without = lg::conditionals(sources(prog), {});
        std::string w0;
        for (const lg::Conditional& d : without[0].directives)
            w0 += std::to_string(d.line) + (d.inert ? "i" : "") + (d.skipping ? "s" : "") + " ";
        std::printf("cond: without DEBUG %s\n", w0.c_str());
        P.eq("cond.without_debug", w0 == "1s 3 5 6s 8is 10is 14s 16 18 21s 23 " ? 1 : 0, 1);

        // directiveLines reads what lexLine reads as directives, in every example and library file.
        int disagree = 0, lexed = 0;
        const auto agree = [&](const std::string& text) {
            std::vector<std::pair<int, std::string_view>> mine;
            lg::directiveLines(text, mine);
            std::vector<int> theirs;
            for (const lg::Token& t : lg::lex(text))
                if (t.kind == lg::Tok::directive)
                    theirs.push_back(t.line);
            std::vector<int> ours;
            for (const auto& [l, d] : mine)
                ours.push_back(l);
            disagree += ours == theirs ? 0 : 1;
            ++lexed;
        };
        for (const pg::Example& e : pg::kExamples)
            agree(e.source);
        for (const pg::LibraryFile& f : pg::kLibrary)
            if (!pg::isCircuitFile(f.name))
                agree(f.source);
        agree(prog);
        agree("x /* a\n#if 0 */ y\n#endif\n  # define A 1\n");
        const std::string quoted = "float a [[ui::label(\"in/*out\")]]; // \"\nfloat b [[ui::label(\"\\\"/*\", \"//\")]]; /* \"\n#if 1 */\n"
                                   "#if 0\nit's prose, isn't it\n#endif\nfloat c [[ui::label(\"/*\n#include \"osc.fm\"\n";
        agree(quoted);
        P.eq("cond.directive_lines_as_lexed", lexed > 10 && disagree == 0 ? 1 : 0, 1);
        {
            const std::vector<lg::FileConditionals> q = lg::conditionals({ { "program.fm", quoted }, { "osc.fm", "" } }, {});
            P.eq("cond.comment_in_a_string", q[0].directives.size() == 2 && q[0].skipped[4] == 1 && q[0].skipped[6] == 0 && q[1].read ? 1 : 0, 1);
        }

        // The index: a skipped group's symbols are none.
        lg::Service n;
        n.setFiles(sources(prog));
        const auto named = [&](const char* x) {
            for (const lg::Symbol& sy : n.symbols())
                if (sy.name == x)
                    return true;
            return false;
        };
        P.eq("cond.index_read", named("debugGain") && named("levelTwo") && named("shown") ? 1 : 0, 1);
        P.eq("cond.index_skipped", !named("plainGain") && !named("asideGain") && !named("levelOne") && !named("hidden") ? 1 : 0, 1);
        P.eq("cond.service_flags", n.fileConditionals(0).directives.size() == c[0].directives.size() ? 1 : 0, 1);
        const lg::CompletionList inModule = n.complete(0, posOf(prog, "    float shown;", 4));
        P.eq("cond.complete_skips", item(inModule, "levelTwo") != nullptr && item(inModule, "levelOne") == nullptr
                                        && item(inModule, "plainGain") == nullptr ? 1 : 0, 1);

        // The highlighter.
        {
            const pg::Sources files = sources(prog);
            auto snap = std::make_shared<pg::ui::Conditionals>(pg::ui::Conditionals::of(files));
            const pg::ui::CodeHighlighter hl(std::make_shared<pg::ui::TypeNames>(), snap, "program.fm");
            const std::vector<std::string_view> ls = lg::splitLines(prog);
            std::vector<std::vector<funkgui::text::Span>> spans(ls.size());
            uint32_t st = 0;
            for (std::size_t k = 0; k < ls.size(); ++k)
                st = hl.line(ls[k], st, spans[k]);
            const auto dim = [&](int l) {
                const auto& sp = spans[static_cast<std::size_t>(l)];
                return sp.size() == 1 && sp[0].style == pg::ui::csInactive && sp[0].start == 0
                    && sp[0].end == static_cast<int>(ls[static_cast<std::size_t>(l)].size());
            };
            const auto styleAt = [&](int l, std::string_view word) -> int {
                const std::size_t at = ls[static_cast<std::size_t>(l)].find(word);
                for (const funkgui::text::Span& sp : spans[static_cast<std::size_t>(l)])
                    if (at != std::string_view::npos && sp.start == static_cast<int>(at) && sp.end == static_cast<int>(at + word.size()))
                        return sp.style;
                return -1;
            };
            P.eq("cond.hl_skipped_dim", dim(4) && dim(7) && dim(9) && dim(17) && dim(22) ? 1 : 0, 1);
            P.eq("cond.hl_inert_dim", dim(8) && dim(10) ? 1 : 0, 1);
            P.eq("cond.hl_read_not_dim", !dim(2) && !dim(15) && !dim(24) && !dim(1) && !dim(6) ? 1 : 0, 1);
            P.eq("cond.hl_comment_hides_endif", dim(12) && dim(13) ? 1 : 0, 1);
            P.eq("cond.hl_directive", styleAt(1, "#ifdef") == pg::ui::csDirective && styleAt(1, "DEBUG") == pg::ui::csConstant ? 1 : 0, 1);
            P.eq("cond.hl_condition", styleAt(14, "defined") == pg::ui::csKeyword && styleAt(14, "LEVEL") == pg::ui::csConstant
                                          && styleAt(14, "&&") == pg::ui::csOperator && styleAt(14, "2") == pg::ui::csNumber ? 1 : 0, 1);
            P.eq("cond.hl_comment", styleAt(15, "// read") == pg::ui::csComment ? 1 : 0, 1);
            // A snapshot without this file (stale, as just after an edit): nothing dimmed.
            const pg::ui::CodeHighlighter none(std::make_shared<pg::ui::TypeNames>(), snap, "other.fm");
            std::vector<funkgui::text::Span> sp;
            uint32_t s2 = 0;
            bool anyDim = false;
            for (const std::string_view l : ls)
            {
                sp.clear();
                s2 = none.line(l, s2, sp);
                for (const funkgui::text::Span& x : sp)
                    anyDim = anyDim || x.style == pg::ui::csInactive;
            }
            P.eq("cond.hl_stale_nothing", anyDim ? 0 : 1, 1);
        }

        // Hover, go to definition, completion.
        {
            const auto hov = [&](std::string_view needle, int extra, int nth = 0) {
                return n.hover(0, posOf(prog, needle, extra, nth));
            };
            const std::optional<lg::Hover> debug = hov("#ifdef DEBUG", 8);
            const std::optional<lg::Hover> level = hov("LEVEL >= 2", 1);
            const std::optional<lg::Hover> none = hov("LEVEL > 5", 1);
            const std::optional<lg::Hover> defined = hov("defined(DEBUG)", 2);
            const std::optional<lg::Hover> directive = hov("#ifdef DEBUG", 3);
            std::printf("cond: hover DEBUG %s | %s\n", debug ? debug->code.c_str() : "-", debug ? debug->doc.c_str() : "-");
            std::printf("cond: hover LEVEL %s | %s\n", level ? level->code.c_str() : "-", level ? level->doc.c_str() : "-");
            P.eq("cond.hover_plugin_macro", debug && debug->code == "#define DEBUG 1" && has(debug->doc, "Defined by the plugin") ? 1 : 0, 1);
            P.eq("cond.hover_program_macro", level && level->code == "#define LEVEL 2" && has(level->doc, "defs.fm:4")
                                                 && has(level->doc, "How much the debug build measures.") ? 1 : 0, 1);
            P.eq("cond.hover_macro_value", none && none->code == "#define LEVEL 2" ? 1 : 0, 1);
            P.eq("cond.hover_defined", defined && defined->code == "defined(NAME)" ? 1 : 0, 1);
            P.eq("cond.hover_directive", directive && directive->code == "#ifdef NAME" ? 1 : 0, 1);
            const std::optional<lg::Hover> unknown = n.hover(2, { 0, 8 });
            P.eq("cond.hover_no_macro", unknown && unknown->code == "LEVEL" && has(unknown->doc, "No macro here") ? 1 : 0, 1);
            const std::optional<lg::Location> def = n.definition(0, posOf(prog, "LEVEL >= 2", 1));
            P.eq("cond.definition", def && def->fileName == "defs.fm" && def->at.line == 3 && def->at.col == 8 ? 1 : 0, 1);
            P.eq("cond.definition_plugin_none", n.definition(0, posOf(prog, "#ifdef DEBUG", 8)) ? 0 : 1, 1);
            const std::string hashed = replaced(prog, "#if LEVEL > 5\n", "#\n");
            n.setFiles(sources(hashed));
            const lg::CompletionList afterHash = n.complete(0, posOf(hashed, "#\n    float hidden", 1));
            const std::string ifdef = replaced(prog, "#if LEVEL > 5\n", "#ifdef \n");
            n.setFiles(sources(ifdef));
            const lg::CompletionList macros = n.complete(0, posOf(ifdef, "#ifdef \n    float hidden", 7));
            std::printf("cond: after # %s; after #ifdef %s\n", labels(afterHash, 16).c_str(), labels(macros).c_str());
            P.eq("cond.complete_directives", item(afterHash, "ifdef") && item(afterHash, "endif") && item(afterHash, "define")
                                                 && item(afterHash, "include") ? 1 : 0, 1);
            P.eq("cond.complete_macros", item(macros, "DEBUG") && item(macros, "LEVEL") && !item(macros, "shown") ? 1 : 0, 1);
        }

        // The formatter: a skipped group kept as it is (prose, the other branch's brace), the rest the house style.
        {
            const std::string messy = "#ifdef DEBUG\nfloat f(float x) {\n#else\nfloat f(float x, float y)  {\n#endif\nreturn x;\n}\n"
                                      "#if 0\nprose , with   spaces: it's kept  \n#endif\n";
            const lg::Formatted fm = lg::format(messy);
            std::printf("cond: formatted (%s) %s", fm.ok ? "ok" : fm.why.c_str(), fm.text.c_str());
            P.eq("cond.format_keeps_skipped", fm.ok && fm.text == "#ifdef DEBUG\nfloat f(float x)\n{\n#else\nfloat f(float x, float y)  {\n"
                                                                 "#endif\n    return x;\n}\n#if 0\nprose , with   spaces: it's kept\n#endif\n"
                                                  ? 1 : 0, 1);
            P.eq("cond.format_stable", fm.ok && !lg::format(fm.text).changed ? 1 : 0, 1);
            // Its runs of blank lines kept (a comment's of its too, blanks on a line taken off), and those of a group no
            // #endif closes, each Format the same.
            const std::string gaps = "#if 0\na\n\n\n\nb /* c\n  \n\n d */\n\n\n#endif\n";
            const std::string open = "#if 0\na\n\n\nb\n\n\n";
            const lg::Formatted g = lg::format(gaps), u = lg::format(open);
            std::printf("cond: a skipped group's blank lines (%s)\n%s", g.ok ? "ok" : g.why.c_str(), g.text.c_str());
            P.eq("cond.format_keeps_blank_lines", g.ok && g.text == replaced(gaps, "  \n", "\n") && !lg::format(g.text).changed ? 1 : 0, 1);
            P.eq("cond.format_unclosed_group", u.ok && u.text == open ? 1 : 0, 1);
        }

        // Patch::check: the program clean; an error in a skipped group is none, in a group read FMinus's.
        {
            const pg::Patch::Result clean = pg::Patch::check(sources(prog));
            const pg::Patch::Result aside = pg::Patch::check(sources(replaced(prog, "float levelOne(float x) { return x; }",
                                                                              "float levelOne(float x) { return y; }")));
            const pg::Patch::Result read = pg::Patch::check(sources(replaced(prog, "float levelTwo(float x) { return x; }",
                                                                             "float levelTwo(float x) { return y; }")));
            std::printf("cond: check %s|%s|%s", clean.errors.c_str(), aside.errors.c_str(), read.errors.c_str());
            P.eq("cond.check_clean", clean.errors.empty() && aside.errors.empty() ? 1 : 0, 1);
            P.eq("cond.check_read_error", has(read.errors, "program.fm:16:") && has(read.errors, "undeclared identifier 'y'") ? 1 : 0, 1);
        }
    }
    // ---- DOUBLES -----------------------------------------------------------------------------------------------------
    {
        std::vector<lg::Token> t;
        bool inComment = false;
        lg::lexLine("double d;", 0, inComment, t);
        P.eq("doubles.lex_double", !t.empty() && t[0].kind == lg::Tok::type ? 1 : 0, 1);
        t.clear();
        lg::lexLine("float x [[ui::unit(\"dB \\\"s\\\"\")]];", 0, inComment, t);
        const auto str = std::find_if(t.begin(), t.end(), [](const lg::Token& k) { return k.kind == lg::Tok::string; });
        P.eq("doubles.lex_string", str != t.end() && str->text == "\"dB \\\"s\\\"\"" && str + 1 != t.end() && (str + 1)->text == ")" ? 1 : 0, 1);
        P.eq("doubles.string_value", str != t.end() && lg::stringValue(str->text) == "dB \"s\"" ? 1 : 0, 1);
        P.eq("doubles.string_escapes", lg::stringValue("\"a\\x41\\u00b5\\101\\n\"") == "aA\xc2\xb5" "A\n" ? 1 : 0, 1);
        t.clear();
        lg::lexLine("x [[ui::unit(\"dB", 0, inComment, t);
        P.eq("doubles.string_cut_short", !t.empty() && t.back().kind == lg::Tok::string && t.back().text == "\"dB" ? 1 : 0, 1);

        constexpr bool kInstrument = pg::product::kIsInstrument;
        const std::string mainModule = kInstrument ? "Voice" : "Effect";
        const std::string text = std::string("const float kGrid[2][3] = { { 1, 2, 3 }, { 4, 5, 6 } };\n\nmodule ") + mainModule
                                  + "\n{\n"
                                    "    double clock [[ui::unit(\"s\")]];\n"
                                    "    float level [[ui::unit(\"dB\"), ui::label(\"LEVEL\")]] [[fminus::range(-60, 0)]];\n"
                                    "    float bank[4][16];\n"
                                    "    float taps [[app::hidden]][8];\n\n"
                                    "    void init(float rate)\n    {\n        clock = 0;\n    }\n\n"
                                  + (kInstrument ? "    void start(float note, float velocity)\n    {\n        clock = 0;\n    }\n\n"
                                                   "    bool process(float* restrict left, float* restrict right, int n)\n"
                                                 : "    void process(float* restrict left, float* restrict right, int n)\n")
                                  + "    {\n"
                                    "        double sum = 0;\n"
                                    "        float g[2][3];\n"
                                    "        for (int i = 0; i < n; ++i)\n"
                                    "        {\n"
                                    "            clock += 1.0 / 48000;\n"
                                    "            sum = fma(sum, 0.5, sqrt(fabs(clock)));\n"
                                    "            g[1][2] = kGrid[1][2];\n"
                                    "            bank[i & 3][i & 15] = g[1][2];\n"
                                    "            level = (float)sum;\n"
                                    "            left[i] *= 0.5f;\n"
                                    "            right[i] *= 0.5f;\n"
                                    "        }\n"
                                  + (kInstrument ? "        return true;\n" : "")
                                  + "    }\n};\n";
        lg::Service n;
        n.setFiles(pg::singleFile(text));
        const auto sym = [&](std::string_view name, lg::Kind kind) -> const lg::Symbol* {
            for (const lg::Symbol& x : n.symbols())
                if (x.name == name && x.kind == kind)
                    return &x;
            return nullptr;
        };
        const lg::Symbol* clock = sym("clock", lg::Kind::field);
        const lg::Symbol* level = sym("level", lg::Kind::field);
        const lg::Symbol* bank = sym("bank", lg::Kind::field);
        const lg::Symbol* taps = sym("taps", lg::Kind::field);
        const lg::Symbol* g = sym("g", lg::Kind::local);
        const lg::Symbol* table = sym("kGrid", lg::Kind::constant);
        std::printf("doubles: clock %s | level %s | bank %s | taps %s | g %s | kGrid %s\n",
                    clock != nullptr ? clock->signature.c_str() : "-", level != nullptr ? level->signature.c_str() : "-",
                    bank != nullptr ? bank->type.c_str() : "-", taps != nullptr ? taps->signature.c_str() : "-",
                    g != nullptr ? g->type.c_str() : "-", table != nullptr ? table->type.c_str() : "-");
        P.eq("doubles.double_field", clock != nullptr && clock->type == "double" && clock->attributes.size() == 1
                                         && clock->attributes[0] == lg::Attribute{ "ui::unit", { "s" } } ? 1 : 0, 1);
        P.eq("doubles.attributes", level != nullptr && level->type == "float"
                                       && level->attributes == std::vector<lg::Attribute>{ { "ui::unit", { "dB" } },
                                                                                          { "ui::label", { "LEVEL" } },
                                                                                          { "fminus::range", { "-60", "0" } } } ? 1 : 0, 1);
        P.eq("doubles.attribute_before_size", taps != nullptr && taps->type == "float[8]" && taps->attributes.size() == 1
                                                  && taps->attributes[0].name == "app::hidden" ? 1 : 0, 1);
        P.eq("doubles.field_2d", bank != nullptr && bank->type == "float[4][16]" ? 1 : 0, 1);
        P.eq("doubles.local_2d", g != nullptr && g->type == "float[2][3]" ? 1 : 0, 1);
        P.eq("doubles.table_2d", table != nullptr && table->type.find("float[2][3]") != std::string::npos ? 1 : 0, 1);
        const std::optional<lg::Hover> hf = n.hover(0, posOf(text, "level = (float)", 1));
        // (76 columns: past the card's kHoverWidth, broken before its second attribute, under the first's `[[`)
        P.eq("doubles.hover_field", hf && hf->code == "float level [[ui::unit(\"dB\"), ui::label(\"LEVEL\")]]\n"
                                                      "            [[fminus::range(-60, 0)]]" ? 1 : 0, 1);
        const std::optional<lg::Hover> ha = n.hover(0, posOf(text, "unit(\"dB", 1));
        P.eq("doubles.hover_attribute", ha && ha->code == "[[ui::unit]]" && ha->doc.find("unit") != std::string::npos
                                            && ha->doc.find("trace") != std::string::npos ? 1 : 0, 1);
        const std::optional<lg::Hover> hd = n.hover(0, posOf(text, "double sum", 1));
        P.eq("doubles.hover_double", hd && hd->code == "double" && hd->doc.find("double precision") != std::string::npos ? 1 : 0, 1);
        const std::optional<lg::Hover> hs = n.hover(0, posOf(text, "sqrt(fabs", 1));
        P.eq("doubles.hover_sqrt", hs && hs->code == "double sqrt(double x)" ? 1 : 0, 1);
        if (hf && ha && hd && hs)
            std::printf("doubles: hover %s | %s | %s | %s\n", hf->code.c_str(), ha->code.c_str(), hd->code.c_str(), hs->code.c_str());
        const lg::CompletionList c = n.complete(0, posOf(text, "[[ui::unit(\"dB", 2));
        std::printf("doubles: after [[ %s\n", labels(c, 12).c_str());
        P.eq("doubles.complete_attributes", item(c, "ui::unit") != nullptr && item(c, "ui::label") != nullptr
                                                && item(c, "fminus::range") != nullptr ? 1 : 0, 1);
        {
            auto names = std::make_shared<pg::ui::TypeNames>();
            const pg::ui::CodeHighlighter hl(names);
            const auto styleOf = [&](const std::string& line, const std::string& word) -> int {
                const std::size_t at = line.find(word);
                std::vector<funkgui::text::Span> spans;
                hl.line(line, 0, spans);
                for (const funkgui::text::Span& sp : spans)
                    if (at != std::string::npos && sp.start == static_cast<int>(at) && sp.end == static_cast<int>(at + word.size()))
                        return sp.style;
                return -1;
            };
            const std::string line = "    double clock [[ui::unit(\"s\")]];";
            P.eq("doubles.highlight_double", styleOf(line, "double"), pg::ui::csType);
            P.eq("doubles.highlight_string", styleOf(line, "\"s\""), pg::ui::csString);
            P.eq("doubles.highlight_attribute", styleOf(line, "unit"), pg::ui::csAttribute);
        }
        const lg::Formatted fm = lg::format(text);
        if (fm.text != text)
            std::printf("doubles: formatted (%s)\n%s", fm.ok ? "ok" : fm.why.c_str(), fm.text.c_str());
        P.eq("doubles.format_unchanged", fm.ok && !fm.changed && fm.text == text ? 1 : 0, 1);
        const pg::Patch::Result clean = pg::Patch::check(pg::singleFile(text));
        std::printf("doubles: check %s\n", clean.errors.empty() ? "clean" : clean.errors.c_str());
        P.eq("doubles.check_clean", clean.errors.empty() ? 1 : 0, 1);
        const std::string unknown = replaced(text, "float bank[4][16];", "float bank [[range(0, 1)]][4][16];");
        const pg::Patch::Result warned = pg::Patch::check(pg::singleFile(unknown));
        n.setFiles(pg::singleFile(unknown));
        const lg::Symbol* dropped = sym("bank", lg::Kind::field);
        std::printf("doubles: check %s", warned.errors.c_str());
        P.eq("doubles.unknown_warned", warned.errors.find("warning: unknown attribute 'range' ignored [-Wunknown-attributes]")
                                           != std::string::npos ? 1 : 0, 1);
        P.eq("doubles.unknown_dropped", dropped != nullptr && dropped->type == "float[4][16]" && dropped->attributes.empty() ? 1 : 0, 1);
    }

    // ---- ORDER: another module's enumerations and constants are the file's from their place on ------------------------
    {
        const std::string init = pg::kExamples[0].source;
        // Before module Tables: a function reads its CH and its enum Mode's MONO, and a constant of the top level names
        // CH; after it, the same again.
        const std::string early = "int early()\n{\n    enum Mode m = MONO;\n    return CH + (int)m;\n}\nenum { EARLY = CH + 1 };\n";
        const std::string tables = "module Tables\n{\n    enum Mode { MONO, STEREO };\n    enum { CH = 2 };\n    float x;\n};\n";
        const std::string late = "enum { LATE = CH + 1 };\nint late()\n{\n    enum Mode n = STEREO;\n    return CH - (int)n;\n}\n";
        const std::string text = init + early + tables + late;
        const pg::Patch::Result before = pg::Patch::check(pg::singleFile(text));
        const pg::Patch::Result after = pg::Patch::check(pg::singleFile(init + tables + late));
        std::printf("order: check with uses before Tables: %s", before.errors.c_str());
        std::printf("order: check without: %s\n", after.errors.empty() ? "clean" : after.errors.c_str());
        // (FMinus stops at its first: the tag Mode before its module, "forward references to 'enum' types"; CH alone
        // before it, below, an undeclared identifier.)
        P.eq("order.fminus_refuses_before", before.errors.find("program.fm:") != std::string::npos
                                                && before.errors.find("forward references to 'enum' types") != std::string::npos ? 1 : 0, 1);
        P.eq("order.fminus_after_clean", after.errors.empty() ? 1 : 0, 1);
        lg::Service o;
        o.setFiles(pg::singleFile(text));
        const auto valueOf = [&](const lg::Service& svc, std::string_view name) -> std::optional<int64_t> {
            for (const lg::Symbol& x : svc.symbols())
                if (x.name == name && x.kind == lg::Kind::constant)
                    return x.value;
            return std::nullopt;
        };
        P.eq("order.fold_before", !valueOf(o, "EARLY") && valueOf(o, "LATE") == 3 ? 1 : 0, 1);
        const std::optional<lg::Hover> hb = o.hover(0, posOf(text, "CH + (int)m", 1));
        const std::optional<lg::Hover> ha = o.hover(0, posOf(text, "CH - (int)n", 1));
        std::printf("order: hover CH before %s, after %s\n", hb ? hb->code.c_str() : "-", ha ? ha->code.c_str() : "-");
        P.eq("order.hover_before", !hb && ha && ha->code == "CH = 2" ? 1 : 0, 1);
        const std::optional<lg::Hover> mb = o.hover(0, posOf(text, "Mode m = MONO", 1));
        const std::optional<lg::Hover> ma = o.hover(0, posOf(text, "Mode n = STEREO", 1));
        const std::optional<lg::Hover> cb = o.hover(0, posOf(text, "MONO;", 1));
        P.eq("order.tag_before", !mb && !cb && ma && ma->code == "enum Mode { MONO, STEREO }" ? 1 : 0, 1);
        const std::optional<lg::Location> db = o.definition(0, posOf(text, "CH + (int)m", 1));
        const std::optional<lg::Location> da = o.definition(0, posOf(text, "CH - (int)n", 1));
        P.eq("order.define_before", !db && da && da->at == posOf(text, "CH = 2") ? 1 : 0, 1);
        const std::vector<lg::Range> uses = o.occurrences(0, posOf(text, "CH = 2", 1));
        P.eq("order.occurrences_after", static_cast<int64_t>(uses.size()), 3);   // its list's, LATE's, late()'s
        // Completion: in early() a prefix of CH finds no CH, nor MONO's tag after `enum `; in late() both.
        const auto completeAt = [&](const std::string& from, const std::string& to) {
            std::string t2 = text;
            const std::size_t at = t2.find(from);
            t2.replace(at, from.size(), to);
            lg::Pos p;                                   // the end of `to`
            for (std::size_t k = 0; k < at + to.size(); ++k)
                p = t2[k] == '\n' ? lg::Pos{ p.line + 1, 0 } : lg::Pos{ p.line, p.col + 1 };
            lg::Service c;
            c.setFiles(pg::singleFile(t2));
            return c.complete(0, p);
        };
        const lg::CompletionList c0 = completeAt("    return CH + (int)m;", "    return C");
        const lg::CompletionList c1 = completeAt("    return CH - (int)n;", "    return C");
        const lg::CompletionList t0 = completeAt("    enum Mode m = MONO;", "    enum ");
        const lg::CompletionList t1 = completeAt("    enum Mode n = STEREO;", "    enum ");
        std::printf("order: offered before %s; after %s; tags before %s; after %s\n", labels(c0).c_str(), labels(c1).c_str(),
                    labels(t0).c_str(), labels(t1).c_str());
        P.eq("order.complete_before", item(c0, "CH") == nullptr && item(c1, "CH") != nullptr ? 1 : 0, 1);
        P.eq("order.complete_tag_before", item(t0, "Mode") == nullptr && item(t1, "Mode") != nullptr ? 1 : 0, 1);
        // A circuit field of the main module sized by a constant of a module after it: unknown (FMinus refuses it).
        const char* const kMain = pg::product::kIsInstrument ? "Voice" : "Effect";
        const std::string circuit = std::string("#include \"screamer.cir\"\nmodule ") + kMain + "\n{\n    Screamer amp[CH];\n};\n" + tables;
        lg::Service cs;
        cs.setFiles({ { "program.fm", circuit }, { "screamer.cir", libraryText("screamer.cir") } });
        const lg::CircuitDials dials = lg::circuitDials(cs, pg::product::kIsInstrument);
        P.eq("order.circuit_extent_before", dials.bindings.size() == 1 && dials.bindings[0].dims == std::vector<int>{ 0 } ? 1 : 0, 1);
        // Across files, in the order the compile reads them: a file #included between two functions holds Tables.
        const std::string two = init + "int early()\n{\n    return CH;\n}\n#include \"tables.fm\"\nint late()\n{\n    return CH;\n}\n";
        const pg::Sources files{ { "program.fm", two }, { "tables.fm", tables } };
        lg::Service f;
        f.setFiles(files);
        const std::optional<lg::Hover> fb = f.hover(0, posOf(two, "CH;", 1));
        const std::optional<lg::Hover> fa = f.hover(0, posOf(two, "CH;", 1, 1));
        const pg::Patch::Result fc = pg::Patch::check(files);
        std::printf("order: across files: before %s, after %s; check %s", fb ? fb->code.c_str() : "-", fa ? fa->code.c_str() : "-",
                    fc.errors.c_str());
        P.eq("order.other_file", !fb && fa && fa->code == "CH = 2" && fc.errors.find("program.fm:") != std::string::npos
                                     && fc.errors.find("undeclared identifier 'CH'") != std::string::npos ? 1 : 0, 1);
    }

    // ---- SHADOW: a local, an argument or a field named as a constant is coloured as what it is -------------------------
    {
        const std::string text = std::string(pg::kExamples[0].source)
                               + "enum { GAIN = 2 };\n"
                                 "float scaled(float x)\n{\n    float GAIN = 0.5f;\n    return GAIN * x;\n}\n"
                                 "float louder(float x)\n{\n    return GAIN * x;\n}\n"
                                 "float twice(float GAIN)\n{\n    return GAIN * 2;\n}\n"
                                 "module Mix\n{\n    float GAIN;\n    float get()\n    {\n        return GAIN;\n    }\n};\n";
        const pg::Patch::Result check = pg::Patch::check(pg::singleFile(text));
        std::printf("shadow: check %s\n", check.errors.empty() ? "clean" : check.errors.c_str());
        P.eq("shadow.check_clean", check.errors.empty() ? 1 : 0, 1);
        lg::Service sh;
        sh.setFiles(pg::singleFile(text));
        const std::vector<uint8_t> flags = sh.shadowed(0);
        std::string seen;
        for (const uint8_t x : flags)
            seen += x != 0 ? '1' : '0';
        std::printf("shadow: names %zu, flags %s\n", sh.shadowNames().size(), seen.c_str());
        P.eq("shadow.names", sh.shadowNames() == std::vector<std::string>{ "GAIN" } ? 1 : 0, 1);
        // GAIN's declaration, scaled's local and its use, louder's use (the constant), twice's argument and its use, Mix's
        // field and its use in get().
        P.eq("shadow.flags", seen == "01101111" ? 1 : 0, 1);
        const std::optional<lg::Hover> hl = sh.hover(0, posOf(text, "GAIN * x", 1));
        const std::optional<lg::Hover> hc = sh.hover(0, posOf(text, "GAIN * x", 1, 1));
        P.eq("shadow.hover", hl && hl->doc.find("a local") == 0 && hc && hc->code == "GAIN = 2" ? 1 : 0, 1);
        // The highlighter, with the service's names and this file's flags (CodeAssist::sync's TypeNames), line by line.
        auto names = std::make_shared<pg::ui::TypeNames>();
        names->names = sh.typeNames();
        names->constants = sh.constantNames();
        names->shadows = sh.shadowNames();
        names->shadowed[pg::kProgramName] = flags;
        const std::vector<std::string_view> ls = lg::splitLines(text);
        const auto styles = [&](const pg::ui::CodeHighlighter& hl2) {
            std::vector<std::vector<funkgui::text::Span>> spans(ls.size());
            uint32_t st = 0;
            for (std::size_t k = 0; k < ls.size(); ++k)
                st = hl2.line(ls[k], st, spans[k]);
            return spans;
        };
        const auto styleAt = [&](const std::vector<std::vector<funkgui::text::Span>>& spans, lg::Pos p) -> int {
            if (p.line < 0)
                return -1;
            for (const funkgui::text::Span& sp : spans[static_cast<std::size_t>(p.line)])
                if (sp.start == p.col && sp.end == p.col + 4)
                    return sp.style;
            return pg::ui::csPlain;                      // no span: plain
        };
        const auto withFlags = styles(pg::ui::CodeHighlighter(names, {}, pg::kProgramName));
        const auto stale = styles(pg::ui::CodeHighlighter(names, {}, "other.fm"));
        P.eq("shadow.highlight_local", styleAt(withFlags, posOf(text, "GAIN = 0.5f")) == pg::ui::csPlain
                                           && styleAt(withFlags, posOf(text, "GAIN * x")) == pg::ui::csPlain ? 1 : 0, 1);
        P.eq("shadow.highlight_constant", styleAt(withFlags, posOf(text, "GAIN = 2")) == pg::ui::csConstant
                                              && styleAt(withFlags, posOf(text, "GAIN * x", 0, 1)) == pg::ui::csConstant ? 1 : 0, 1);
        P.eq("shadow.highlight_argument_field", styleAt(withFlags, posOf(text, "GAIN)")) == pg::ui::csPlain
                                                    && styleAt(withFlags, posOf(text, "GAIN * 2")) == pg::ui::csPlain
                                                    && styleAt(withFlags, posOf(text, "GAIN;\n    float get")) == pg::ui::csPlain
                                                    && styleAt(withFlags, posOf(text, "GAIN;\n    }")) == pg::ui::csPlain ? 1 : 0, 1);
        // A tab the flags are not for (as before the index has them): every GAIN a constant, as before shadows were known.
        P.eq("shadow.highlight_without_flags", styleAt(stale, posOf(text, "GAIN * x")) == pg::ui::csConstant
                                                   && styleAt(stale, posOf(text, "GAIN * 2")) == pg::ui::csConstant ? 1 : 0, 1);
        // The hover card's code (CodeAssist draws it with a highlighter of no tab): the names a declaration declares are
        // plain there (Hover::plain), the local's, the argument's and the function's parameter's; a constant's are not.
        const std::optional<lg::Hover> ha = sh.hover(0, posOf(text, "GAIN * 2", 1));
        const std::optional<lg::Hover> ht = sh.hover(0, posOf(text, "twice(", 1));
        const auto plainHas = [](const std::optional<lg::Hover>& h, std::string_view name) {
            return h && std::find(h->plain.begin(), h->plain.end(), name) != h->plain.end();
        };
        P.eq("shadow.hover_plain", plainHas(hl, "GAIN") && plainHas(ha, "GAIN") && plainHas(ht, "twice") && plainHas(ht, "GAIN")
                                       && hc && hc->plain.empty() ? 1 : 0, 1);
        const auto cardStyle = [&](const std::optional<lg::Hover>& h, bool withPlain) -> int {
            if (!h)
                return -1;
            pg::ui::CodeHighlighter card(names);
            if (withPlain)
                card.setPlain(h->plain);
            std::vector<funkgui::text::Span> spans;
            (void)card.line(h->code, 0, spans);
            const std::size_t at = h->code.rfind("GAIN");
            for (const funkgui::text::Span& sp : spans)
                if (at != std::string::npos && sp.start == static_cast<int>(at) && sp.end == static_cast<int>(at) + 4)
                    return sp.style;
            return pg::ui::csPlain;
        };
        std::printf("shadow: the local's card %s, the function's %s\n", hl ? hl->code.c_str() : "-", ht ? ht->code.c_str() : "-");
        P.eq("shadow.card_plain", cardStyle(hl, true) == pg::ui::csPlain && cardStyle(ht, true) == pg::ui::csPlain
                                      && cardStyle(hl, false) == pg::ui::csConstant && cardStyle(hc, true) == pg::ui::csConstant ? 1 : 0, 1);
        // No shadow: no flag, and a constant's use costs the highlighter's state nothing.
        lg::Service plain;
        plain.setFiles(pg::singleFile(std::string(pg::kExamples[0].source) + "enum { GAIN = 2 };\nfloat louder(float x)\n{\n    return GAIN * x;\n}\n"));
        P.eq("shadow.none", plain.shadowNames().empty() && plain.shadowed(0).empty() ? 1 : 0, 1);
    }

    // ---- PASSES: the constants' folds bounded --------------------------------------------------------------------------
    {
        // B0 = B1 + 1, ..., B299 = B300 + 1, B300 = 0: each names the one after it (FMinus's error), a pass a link; and
        // F0 = 0, F1 = F0 + 1, ..., F300 = F299 + 1, in the order the compile reads them: one pass.
        std::string back = "enum\n{\n", forward = "enum\n{\n    F0 = 0,\n";
        for (int k = 0; k < 300; ++k)
        {
            back += "    B" + std::to_string(k) + " = B" + std::to_string(k + 1) + " + 1,\n";
            forward += "    F" + std::to_string(k + 1) + " = F" + std::to_string(k) + " + 1" + (k + 1 < 300 ? ",\n" : "\n");
        }
        back += "    B300 = 0\n};\n";
        forward += "};\n";
        lg::Service ps;
        const auto t0 = std::chrono::steady_clock::now();
        ps.setFiles(pg::singleFile(std::string(pg::kExamples[0].source) + back + forward));
        const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
        int backFolded = 0, forwardFolded = 0;
        std::optional<int64_t> last;
        for (const lg::Symbol& x : ps.symbols())
            if (x.kind == lg::Kind::constant && x.value)
            {
                backFolded += x.name[0] == 'B' ? 1 : 0;
                forwardFolded += x.name[0] == 'F' ? 1 : 0;
                if (x.name == "F300")
                    last = x.value;
            }
        std::printf("passes: indexed in %.2f ms; the backward chain %d of 301 folded, the forward %d of 301 (F300 = %s)\n", ms,
                    backFolded, forwardFolded, last ? std::to_string(*last).c_str() : "-");
        P.eq("passes.backward_bounded", backFolded, lg::kFoldPasses);
        P.eq("passes.forward_whole", forwardFolded == 301 && last == 300 ? 1 : 0, 1);
    }

    // ---- LONG HOVERS: a declaration wider than the card in lines of its own ----------------------------------------------
    {
        std::string many = "float many(";
        for (int k = 0; k < 40; ++k)
            many += (k == 0 ? "" : ", ") + std::string("float a") + std::to_string(k);
        many += ")";
        std::string wide = "enum { WIDE = ";
        for (int k = 0; k < 60; ++k)
            wide += "1 + ";
        wide += "NOPE };\n";
        const std::string louder = "float louder(float x, float wet, float dry, float left, float right, float spread, float width, float depth)";
        const std::string text = std::string(pg::kExamples[0].source) + louder + "\n{\n    return x;\n}\n" + many + "\n{\n    return a0;\n}\n" + wide;
        lg::Service hs;
        hs.setFiles(pg::singleFile(text));
        const auto linesOf = [](const std::string& code) {
            std::vector<std::string> out;
            for (const std::string_view l : lg::splitLines(code))
                out.emplace_back(l);
            return out;
        };
        const auto fits = [&](const std::vector<std::string>& ls) {
            return std::all_of(ls.begin(), ls.end(), [](const std::string& l) { return l.size() <= static_cast<std::size_t>(lg::kHoverWidth); });
        };
        // The lines joined again (a break and the blanks after it one space): the declaration as written.
        const auto rejoined = [](const std::string& code) {
            std::string out;
            for (std::size_t k = 0; k < code.size(); ++k)
                if (code[k] == '\n')
                {
                    while (k + 1 < code.size() && code[k + 1] == ' ')
                        ++k;
                    out += ' ';
                }
                else
                    out += code[k];
            return out;
        };
        const std::optional<lg::Hover> hl = hs.hover(0, posOf(text, "louder(", 1));
        const std::vector<std::string> ll = hl ? linesOf(hl->code) : std::vector<std::string>{};
        std::printf("hovers: louder\n%s\n", hl ? hl->code.c_str() : "-");
        P.eq("hovers.wrapped", ll.size() == 2 && fits(ll) && ll[1].rfind(std::string(13, ' ') + "float", 0) == 0
                                   && rejoined(hl->code) == louder ? 1 : 0, 1);
        const std::optional<lg::Hover> hm = hs.hover(0, posOf(text, "many(", 1));
        const std::vector<std::string> lm = hm ? linesOf(hm->code) : std::vector<std::string>{};
        std::printf("hovers: many\n%s\n", hm ? hm->code.c_str() : "-");
        P.eq("hovers.lines_bounded", lm.size() == static_cast<std::size_t>(lg::kHoverLines) && fits(lm)
                                         && lm.back().size() > 4 && lm.back().compare(lm.back().size() - 4, 4, " ...") == 0 ? 1 : 0, 1);
        const std::optional<lg::Hover> hw = hs.hover(0, posOf(text, "WIDE", 1));
        std::printf("hovers: wide %s\n", hw ? hw->code.c_str() : "-");
        P.eq("hovers.cut", hw && hw->code.find('\n') == std::string::npos && hw->code.size() <= static_cast<std::size_t>(lg::kHoverWidth)
                               && hw->code.rfind("WIDE = 1 + 1", 0) == 0 && hw->code.compare(hw->code.size() - 4, 4, " ...") == 0 ? 1 : 0, 1);
        const std::optional<lg::Hover> hx = hs.hover(0, posOf(text, "x;\n}\nfloat many", 0));
        P.eq("hovers.short_kept", hx && hx->code == "float x" ? 1 : 0, 1);
        // A cut never splits a UTF-8 character (lang::headOf): a field whose attribute's string of forty "µ" (two bytes
        // each) the card cuts inside one, its line ending at the character before it.
        const std::string mu = "\xC2\xB5";
        const auto validUtf8 = [](std::string_view bytes) {
            for (std::size_t k = 0; k < bytes.size();)
            {
                const auto lead = static_cast<unsigned char>(bytes[k]);
                const std::size_t len = lead < 0x80 ? 1 : (lead & 0xE0) == 0xC0 ? 2 : (lead & 0xF0) == 0xE0 ? 3 : (lead & 0xF8) == 0xF0 ? 4 : 0;
                if (len == 0 || k + len > bytes.size())
                    return false;
                for (std::size_t j = 1; j < len; ++j)
                    if ((static_cast<unsigned char>(bytes[k + j]) & 0xC0) != 0x80)
                        return false;
                k += len;
            }
            return true;
        };
        P.eq("hovers.head_utf8", lg::headOf("a" + mu + "b", 2) == "a" && lg::headOf("a" + mu + "b", 3) == "a" + mu
                                     && lg::headOf("a" + mu + "b", 9) == "a" + mu + "b" && lg::headOf(mu, 1).empty() ? 1 : 0, 1);
        std::string label;
        for (int k = 0; k < 40; ++k)
            label += mu;
        const std::string units = std::string(pg::kExamples[0].source) + "module Units\n{\n    float spans [[ui::label(\"" + label + "\")]];\n};\n";
        lg::Service us;
        us.setFiles(pg::singleFile(units));
        const std::optional<lg::Hover> hu = us.hover(0, posOf(units, "spans [[", 1));
        const std::vector<std::string> lu = hu ? linesOf(hu->code) : std::vector<std::string>{};
        std::printf("hovers: units\n%s\n", hu ? hu->code.c_str() : "-");
        // (the second line under the attribute's `[[`, 25 bytes before the string: of the 68 the cut keeps, kHoverWidth
        // less " ...", 43 are the string's, 21 "µ" and a byte of the 22nd, which goes)
        std::string kept;
        for (int k = 0; k < 21; ++k)
            kept += mu;
        P.eq("hovers.cut_utf8", lu.size() == 2 && fits(lu) && validUtf8(hu->code) && lu[0] == "float spans"
                                    && lu[1] == std::string(12, ' ') + "[[ui::label(\"" + kept + " ..." ? 1 : 0, 1);
    }

    // ---- MEMBER --------------------------------------------------------------------------------------------------------
    {
        // A usage header's line for a member, and for an empty member none, at once (finding "" never moved on).
        const std::string doc = "Usage:\n  y = filter.tick(x);   one sample\n      through the filter\n  filter.lp   the low pass\n";
        P.eq("member.found", lg::memberDoc(doc, "tick") == "y = filter.tick(x);\none sample through the filter" ? 1 : 0, 1);
        P.eq("member.other", lg::memberDoc(doc, "lp") == "filter.lp\nthe low pass" ? 1 : 0, 1);
        P.eq("member.empty", lg::memberDoc(doc, "").empty() && lg::memberDoc("", "").empty() ? 1 : 0, 1);
    }

    constexpr bool kInstrument = pg::product::kIsInstrument;
    // This product's program around the lines of its process: its fields, and what it #includes.
    const auto programOf = [](const std::string& includes, const std::string& fields, const std::string& process) {
        return includes + (kInstrument ? "module Voice\n{\n" : "module Effect\n{\n") + fields
             + (kInstrument ? "    void start(float note, float velocity)\n    {\n    }\n"
                              "    bool process(float* restrict left, float* restrict right, int n)\n    {\n"
                            : "    void process(float* restrict left, float* restrict right, int n)\n    {\n")
             + process + (kInstrument ? "        return false;\n" : "") + "    }\n};\n";
    };

    // ---- GRID ----------------------------------------------------------------------------------------------------------
    {
        const std::string text = programOf("#include \"screamer.cir\"\n#include \"svf.fm\"\n",
                                           "    Screamer amp;\n    Svf bank[2][4];\n    float4 grid[2][3];\n",
                                           "        bank[0][1].set(1000, 0.5f, 48000);\n"
                                           "        left[0] += bank[1][2].lp + grid[1][2].y;\n");
        const pg::Sources files{ { "program.fm", text }, { "screamer.cir", libraryText("screamer.cir") }, { "svf.fm", libraryText("svf.fm") } };
        lg::Service g;
        lg::Options o;
        o.instrument = kInstrument;
        g.setOptions(o);
        g.setFiles(files);
        const std::optional<lg::Hover> lp = g.hover(0, posOf(text, "].lp", 2)), lane = g.hover(0, posOf(text, "].y", 2));
        std::printf("grid: hover %s, %s (%s)\n", lp ? lp->code.c_str() : "-", lane ? lane->code.c_str() : "-", lane ? lane->doc.c_str() : "-");
        P.eq("grid.hover", lp && lp->code.rfind("float ", 0) == 0 && lp->doc.find("a field of Svf") != std::string::npos ? 1 : 0, 1);
        P.eq("grid.hover_lane", lane && lane->code == "float y" && lane->doc == "lanes of a float4" ? 1 : 0, 1);
        const std::optional<lg::Location> def = g.definition(0, posOf(text, "].lp", 2));
        P.eq("grid.definition", def && def->fileName == "svf.fm" ? 1 : 0, 1);
        const lg::CompletionList members = g.complete(0, posOf(text, "].lp", 2)), lanes = g.complete(0, posOf(text, "].y", 2));
        std::printf("grid: complete %s; %s\n", labels(members).c_str(), labels(lanes).c_str());
        P.eq("grid.complete", members.member && item(members, "lp") != nullptr && item(members, "tick") != nullptr ? 1 : 0, 1);
        P.eq("grid.complete_lanes", item(lanes, "x") != nullptr && item(lanes, "s3") != nullptr ? 1 : 0, 1);
        const std::string row = replaced(text, "bank[1][2].lp", "bank[1]->lp");
        g.setFiles({ { "program.fm", row }, files[1], files[2] });
        P.eq("grid.row", g.hover(0, posOf(row, "]->lp", 3)) ? 1 : 0, 1);
        g.setFiles(files);
        const lg::CircuitDials d = lg::circuitDials(g, kInstrument);
        const pg::Patch::Result r = pg::Patch::compile(files, 48000.0f);
        int dials = 0;
        if (r.patch != nullptr)
            for (const pg::Control& c : r.patch->controls())
                dials += c.used ? 1 : 0;
        std::printf("grid: %zu bindings, own %d (%s); the program's dials %d %s\n", d.bindings.size(),
                    !d.bindings.empty() && d.bindings[0].own ? 1 : 0, d.bindings.empty() ? "" : d.bindings[0].why.c_str(), dials,
                    r.errors.c_str());
        P.eq("grid.set_leaves_the_circuits_dials", d.bindings.size() == 1 && !d.bindings[0].own && d.bindings[0].names.size() == 3 ? 1 : 0, 1);
        P.eq("grid.compiled_dials", dials, 3);
    }

    // ---- TABS ----------------------------------------------------------------------------------------------------------
    {
        const std::string old = "module Tone\n{\n    enum { SIZE = 1 };\n    int lp;                   // the old\n    int gone;\n"
                                "    int first()\n    {\n        return lp + SIZE;\n    }\n};\n";
        const std::string now = "module Tone\n{\n    enum { SIZE = 2 };\n    float lp;                 // the new\n"
                                "    float second()\n    {\n        return lp + SIZE;\n    }\n};\n";
        const std::string text = programOf("#include \"now.fm\"\n", "    Tone tone;\n", "        left[0] = tone.lp;\n");
        lg::Service t;
        t.setFiles({ { "program.fm", text }, { "old.fm", old }, { "now.fm", now } });
        const std::optional<lg::Hover> h = t.hover(0, posOf(text, "tone.lp", 5));
        const std::optional<lg::Location> d = t.definition(0, posOf(text, "tone.lp", 5));
        const lg::CompletionList c = t.complete(0, posOf(text, "tone.lp", 5));
        std::printf("tabs: hover %s (%s); definition %s; completed %s\n", h ? h->code.c_str() : "-", h ? h->doc.c_str() : "-",
                    d ? d->fileName.c_str() : "-", labels(c).c_str());
        P.eq("tabs.hover", h && h->code == "float lp" && h->doc.find("the new") != std::string::npos ? 1 : 0, 1);
        P.eq("tabs.definition", d && d->fileName == "now.fm" ? 1 : 0, 1);
        P.eq("tabs.complete", item(c, "second") != nullptr && item(c, "lp") != nullptr && item(c, "lp")->detail == "float"
                                  && item(c, "gone") == nullptr ? 1 : 0, 1);
        // Each file's own text means its own module: its members, and its constant.
        const std::optional<lg::Hover> own = t.hover(1, posOf(old, "lp + SIZE", 0)), size = t.hover(1, posOf(old, "lp + SIZE", 5));
        const std::optional<lg::Hover> read = t.hover(2, posOf(now, "lp + SIZE", 5));
        P.eq("tabs.own_text", own && own->code == "int lp" && size && size->code == "SIZE = 1" && read && read->code == "SIZE = 2" ? 1 : 0, 1);

        // The #pragma lines' names: the program's main module's and Shared's, in the files it reads.
        const std::string mainModule = kInstrument ? "Voice" : "Effect";
        const std::string stale = "module Shared\n{\n    float oldLevel;\n};\nmodule " + mainModule
                                + "\n{\n    param bool oldSolo;\n    Shared* old;\n    float oldEnv;\n};\n";
        const std::string lines = "#pragma mono \n#pragma panel label \n#pragma panel meter \n#include \"main.fm\"\n";
        const std::string held = "module Shared\n{\n    float level;\n};\nmodule " + mainModule
                               + "\n{\n    param bool solo;\n    Shared* shared;\n    float env;\n};\n";
        lg::Options kind;
        kind.instrument = kInstrument;
        lg::Service l;
        l.setOptions(kind);
        l.setFiles({ { "program.fm", lines }, { "old.fm", stale }, { "main.fm", held } });
        const lg::CompletionList mono = l.complete(0, { 0, 13 }), dials = l.complete(0, { 1, 20 }), sources = l.complete(0, { 2, 20 });
        const auto noneOld = [](const lg::CompletionList& list) {
            return std::none_of(list.items.begin(), list.items.end(), [](const lg::Completion& x) { return x.label.rfind("old", 0) == 0; });
        };
        std::printf("tabs: #pragma mono %s; panel label %s; panel meter %s\n", labels(mono, 20).c_str(), labels(dials, 20).c_str(),
                    labels(sources, 20).c_str());
        P.eq("tabs.pragma_mono", (item(mono, "solo") != nullptr) == kInstrument && noneOld(mono) ? 1 : 0, 1);
        P.eq("tabs.pragma_dials", item(dials, "solo") != nullptr && noneOld(dials) ? 1 : 0, 1);
        P.eq("tabs.pragma_sources", item(sources, "env") != nullptr && item(sources, "shared->level") != nullptr && noneOld(sources) ? 1 : 0, 1);

        // The methods the Engine calls: the program's, never the other tab's.
        const std::string plain = programOf("#include \"shared.fm\"\n", "    Shared* shared;\n", "");
        const std::string called = "module Shared\n{\n    int k;\n    void tick(int n)\n    {\n        k += n;\n    }\n};\n";
        const std::string mine = "module Shared\n{\n    float t;\n    void tick(float dt)\n    {\n        t += dt;\n    }\n};\n";
        const auto shared = [&](const std::string& other, const std::string& included) {
            return pg::Sources{ { "program.fm", plain }, { "old.fm", other }, { "shared.fm", included } };
        };
        lg::Service a, b;
        a.setFiles(shared(called, mine));
        b.setFiles(shared(mine, called));
        const lg::SharedHook ha = lg::sharedHooks(a)[0], hb = lg::sharedHooks(b)[0];
        std::printf("tabs: tick(float) included: declared %d otherwise %d file %d; tick(int): declared %d otherwise %d file %d\n",
                    ha.declared ? 1 : 0, ha.otherwise ? 1 : 0, ha.file, hb.declared ? 1 : 0, hb.otherwise ? 1 : 0, hb.file);
        P.eq("tabs.hook_own_not_called", !ha.declared && ha.otherwise && ha.file == 2 ? 1 : 0, 1);
        P.eq("tabs.hook_called", hb.declared && !hb.otherwise && hb.file == 2 ? 1 : 0, 1);
        if constexpr (kInstrument)
        {
            const pg::Patch::Result ra = pg::Patch::compile(shared(called, mine), 48000.0f);
            const pg::Patch::Result rb = pg::Patch::compile(shared(mine, called), 48000.0f);
            std::printf("tabs: notes %s|%s%s%s\n", ra.notes.c_str(), rb.notes.c_str(), ra.errors.c_str(), rb.errors.c_str());
            P.eq("tabs.patch_own_not_called", ra.patch != nullptr && !ra.patch->sharedTicks()
                                                  && ra.notes.find("shared.fm:4:10: note: Shared::tick") != std::string::npos ? 1 : 0, 1);
            P.eq("tabs.patch_called", rb.patch != nullptr && rb.patch->sharedTicks() && rb.notes.empty() ? 1 : 0, 1);
        }
        // Voice's legato: the tab's is no legato of a program that has none.
        lg::Service v;
        const std::string voice = "module Voice\n{\n    void legato(float note, float velocity)\n    {\n    }\n};\n";
        v.setFiles({ { "program.fm", plain }, { "shared.fm", called }, { "old.fm", voice } });
        const lg::SharedHook none = lg::legatoHook(v);
        v.setFiles({ { "program.fm", voice } });
        P.eq("tabs.legato", !none.declared && !none.otherwise && lg::legatoHook(v).declared ? 1 : 0, 1);
        // A stop's message is at the program's method, not at the first tab's.
        const std::string body = programOf("", "", "");
        const std::string message = pg::Patch::stopMessage({ { "program.fm", "#include \"main.fm\"\n" }, { "old.fm", "\n\n" + body },
                                                             { "main.fm", body } }, pg::Patch::Method::process, 48000.0f);
        std::printf("tabs: a stop's message %s", message.c_str());
        P.eq("tabs.stop_message", message.rfind("main.fm:", 0) == 0 ? 1 : 0, 1);
    }

    // ---- LOOPS ---------------------------------------------------------------------------------------------------------
    {
        // A loop whose variable has the name of the field `level`, over each body (its last `level` the variable), then
        // two lines that read the field.
        const std::vector<std::pair<const char*, const char*>> bodies = {
            { "plain", "a[level] = 1;" },
            { "block", "{ a[level] = 1; }" },
            { "loop", "for (int j = 0; j < 4; ++j) { a[j] = level; }" },
            { "loops", "for (int j = 0; j < 4; ++j) while (a[j] > 0) { a[j] -= level; }" },
            { "if", "if (n > 1) { a[0] = level; }" },
            { "if_else", "if (n > 1) { a[0] = 1; } else { a[1] = level; }" },
            { "if_else_if", "if (n > 1) a[0] = 1; else if (n > 2) { a[1] = 2; } else a[2] = level;" },
            { "ifs", "if (n > 1) if (n > 2) { a[1] = 2; } else a[2] = 1; else { a[3] = level; }" },
            { "switch", "switch (n) { case 1: a[0] = 1; default: a[1] = level; }" },
        };
        int inside = 0, after = 0;
        for (const auto& [name, body] : bodies)
        {
            const std::string text = programOf("", "    float a[4];\n    float level;\n",
                                               std::string("        for (int level = 0; level < n; ++level)\n            ") + body
                                                   + "\n        left[0] = level;\n        right[0] = level;\n");
            lg::Service l;
            l.setFiles(pg::singleFile(text));
            int uses = 0;                                // of the name in the body; the last is the variable's
            for (std::size_t at = std::string(body).find("level"); at != std::string::npos; at = std::string(body).find("level", at + 1))
                ++uses;
            const std::optional<lg::Hover> in = l.hover(0, posOf(text, "level", 0, 3 + uses));
            const std::optional<lg::Hover> next = l.hover(0, posOf(text, "left[0] = level", 11));
            const bool good = in && in->code == "int level", past = next && next->code == "float level"
                           && l.occurrences(0, posOf(text, "right[0] = level", 12)).size() == 3;
            inside += good ? 1 : 0;
            after += past ? 1 : 0;
            if (!good || !past)
                std::printf("loops: %s: in the body %s, after it %s\n", name, in ? in->code.c_str() : "-", next ? next->code.c_str() : "-");
        }
        P.eq("loops.seen_in_the_body", inside, static_cast<int64_t>(bodies.size()));
        P.eq("loops.not_after_it", after, static_cast<int64_t>(bodies.size()));
    }

    // ---- COST ----------------------------------------------------------------------------------------------------------
    {
        // The least of a few tries' CPU time, ms.
        const auto cost = [](int tries, const auto& work) {
            double best = 1e9;
            for (int k = 0; k < tries; ++k)
            {
                const double from = probe::threadMs();
                work();
                best = std::min(best, probe::threadMs() - from);
            }
            return best;
        };
        const auto table = [](const char* gap) {
            std::string t = "const float t[8192][2] = {";
            for (int k = 0; k < 8192; ++k)
                t += std::string(gap) + "{ 0.1f, 0.2f },";
            return t + " };\n";
        };
        const std::string rows = table("\n"), line = table(" ");
        bool same = true;
        const double rowsMs = cost(3, [&] { same = lg::format(rows, {}).ok && same; });
        const double lineMs = cost(3, [&] { same = lg::format(line, {}).ok && same; });
        std::printf("cost: a table of %zu bytes formatted a row a line in %.1f ms, on one line in %.1f ms\n", line.size(), rowsMs, lineMs);
        P.eq("cost.formatted", same ? 1 : 0, 1);
        P.le("cost.table_on_one_line", lineMs / rowsMs, 12.0);

        const auto methods = [](int count) {
            std::string t = "module Effect\n{\n";
            for (int k = 0; k < count; ++k)
            {
                const std::string n = std::to_string(k);
                t += "    float f" + n + ";   // a field\n    void m" + n + "(float x, int n)\n    {\n        const float a = x * 2;\n"
                     "        float b = a + f" + n + ";\n        for (int i = 0; i < n; ++i)\n            b += a * i;\n        f" + n
                   + " = b;\n    }\n";
            }
            return t + "};\n";
        };
        const auto unpaired = [](int count) { return std::string(static_cast<std::size_t>(count), '{') + std::string(static_cast<std::size_t>(count), ')') + "\n"; };
        const auto index = [&](const std::string& whole, const std::string& eighth) {
            const double all = cost(3, [&] { lg::Service x; x.setFiles(pg::singleFile(whole)); });
            const double parts = cost(3, [&] {
                for (int k = 0; k < 8; ++k)
                {
                    lg::Service x;
                    x.setFiles(pg::singleFile(eighth));
                }
            });
            std::printf("cost: %zu bytes indexed in %.1f ms, an eighth of it eight times in %.1f ms\n", whole.size(), all, parts);
            return all / parts;
        };
        P.le("cost.index_methods", index(methods(1600), methods(200)), 6.0);
        P.le("cost.index_unpaired", index(unpaired(40000), unpaired(5000)), 6.0);
    }
    return P.finish();
}
