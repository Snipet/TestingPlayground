// Source/fminus/Circuits.cpp: see Circuits.h.
#include "fminus/Circuits.h"

#include "fminus/CirDoc.h"
#include "fminus/Circuit.h"

#include <algorithm>
#include <cstdlib>

namespace playground::circuits
{
    namespace
    {
        // Circuits.h's probe numbers and names are FMinus's (fminus/Circuit.h, which only this file includes).
        constexpr bool sameName(const char* a, const char* b)
        {
            for (; *a != '\0' || *b != '\0'; ++a, ++b)
                if (*a != *b)
                    return false;
            return true;
        }
        constexpr bool sameProbeFields()
        {
            constexpr std::size_t n = sizeof kProbeFields / sizeof kProbeFields[0];
            if (n != sizeof fminus::circuit::kProbeFields / sizeof fminus::circuit::kProbeFields[0])
                return false;
            for (std::size_t k = 0; k < n; ++k)
                if (!sameName(kProbeFields[k], fminus::circuit::kProbeFields[k]))
                    return false;
            return true;
        }
        static_assert(kProbeSlots == fminus::circuit::kProbeSlots && kProbeRing == fminus::circuit::kProbeRing,
                      "Circuits.h's probe numbers are FMinus's");
        static_assert(sameProbeFields(), "Circuits.h's kProbeFields are FMinus's");

        std::atomic<uint64_t> gGenerations{ 0 }, gPlans{ 0 };

        // What is remembered of the netlists (Circuits.h, "Remembered"), oldest first; a hit makes an entry the newest. A
        // key goes by the netlist without its drawing (its *@ lines, comments to FMinus), a module by the whole text.
        class Memory
        {
        public:
            using Module = std::shared_ptr<const fminus::circuit::Result>;

            std::optional<std::string> key(std::string_view name, std::string_view netlist)
            {
                const std::string text = cir::stripLayout(netlist);
                const std::lock_guard<std::mutex> lock(mutex_);
                const auto k = std::find_if(keys_.begin(), keys_.end(), [&](const Key& e) { return e.name == name && e.text == text; });
                if (k == keys_.end())
                    return std::nullopt;
                std::rotate(k, k + 1, keys_.end());
                return keys_.back().key;
            }

            void keep(std::string_view name, std::string_view netlist, const std::string& key)
            {
                Key e{ std::string(name), cir::stripLayout(netlist), key };
                const std::lock_guard<std::mutex> lock(mutex_);
                if (std::any_of(keys_.begin(), keys_.end(), [&](const Key& k) { return k.name == e.name && k.text == e.text; }))
                    return;                              // another thread's, the same
                keys_.push_back(std::move(e));
                if (keys_.size() > kKeysKept)
                    keys_.erase(keys_.begin());
            }

            Module module(std::string_view name, std::string_view text, std::string_view answer)
            {
                const std::lock_guard<std::mutex> lock(mutex_);
                const auto m = std::find_if(made_.begin(), made_.end(), [&](const Made& e) {
                    return e.answer == answer && e.name == name && e.text == text;
                });
                if (m == made_.end())
                    return nullptr;
                std::rotate(m, m + 1, made_.end());
                return made_.back().module;
            }

            void keep(std::string_view name, std::string_view text, std::string_view answer, Module module)
            {
                Made e{ std::string(name), std::string(text), std::string(answer), std::move(module) };
                const std::lock_guard<std::mutex> lock(mutex_);
                if (std::any_of(made_.begin(), made_.end(), [&](const Made& k) {
                        return k.answer == answer && k.name == name && k.text == text;
                    }))
                    return;
                bytes_ += e.bytes();
                made_.push_back(std::move(e));
                while (made_.size() > 1 && (made_.size() > kModulesKept || bytes_ > kModuleBytesKept))
                {
                    bytes_ -= made_.front().bytes();
                    made_.erase(made_.begin());
                }
            }

            void clear()
            {
                const std::lock_guard<std::mutex> lock(mutex_);
                keys_.clear();
                made_.clear();
                bytes_ = 0;
            }

        private:
            struct Key
            {
                std::string name, text, key;
            };
            struct Made
            {
                std::string name, text, answer;
                Module module;
                std::size_t bytes() const { return text.size() + module->source.size() + module->lines.size() * sizeof(int); }
            };
            std::mutex mutex_;
            std::vector<Key> keys_;
            std::vector<Made> made_;
            std::size_t bytes_ = 0;                      // made_'s
        };

        Memory& memory()
        {
            static Memory m;
            return m;
        }

        // An error FMinus gives for a failure of its own (out of memory), not for the netlist: another try may differ.
        bool internal(const std::string& errors)
        {
            return errors.find(": error: internal error: ") != std::string::npos;
        }

        // A netlist's selfTestKey ("" for one that does not parse and plan), worked out once.
        std::string keyOf(const SourceFile& netlist)
        {
            if (std::optional<std::string> known = memory().key(netlist.name, netlist.text))
                return std::move(*known);
            std::string key = fminus::circuit::selfTestKey(netlist.text, netlist.name, {});
            gPlans.fetch_add(1, std::memory_order_relaxed);
            // None is remembered once generate() has said why (Generator::generate): a failure of FMinus's own has none too.
            if (!key.empty())
                memory().keep(netlist.name, netlist.text, key);
            return key;
        }

        // The module of a netlist with the plugin's options and `answer` (a Choice's text that reads back; "" for none).
        Memory::Module moduleOf(const SourceFile& netlist, const std::string& answer)
        {
            if (Memory::Module known = memory().module(netlist.name, netlist.text, answer))
                return known;
            fminus::circuit::Options options;
            options.probes = true;                       // Circuits.h, "Probes": the same bits, messages and key, and the fields
            if (!answer.empty())
                options.chosen = fminus::circuit::Choice::parse(answer);
            auto r = std::make_shared<const fminus::circuit::Result>(fminus::circuit::generate(netlist.text, netlist.name, options));
            gGenerations.fetch_add(1, std::memory_order_relaxed);
            if (r->errors.empty())
                memory().keep(netlist.name, netlist.text, answer, r);
            return r;
        }

        std::vector<Node> nodesOf(const fminus::circuit::Result& r)
        {
            std::vector<Node> out;
            out.reserve(r.nodes.size());
            for (const fminus::circuit::Node& n : r.nodes)
                out.push_back({ n.name, n.line, n.column, n.rate, n.dc, n.readable, n.why });
            return out;
        }

        // The line of `notes` that says the configuration is provisional (generate()'s one such note), with its line
        // break; "" when there is none.
        std::string provisionalNote(const std::string& notes)
        {
            constexpr std::string_view kSays = ": note: the self-test chooses this circuit's configuration";
            const std::size_t at = notes.find(kSays);
            if (at == std::string::npos)
                return {};
            const std::size_t from = notes.rfind('\n', at);
            const std::size_t begin = from == std::string::npos ? 0 : from + 1;
            const std::size_t end = notes.find('\n', at);
            return notes.substr(begin, end == std::string::npos ? std::string::npos : end + 1 - begin)
                 + (end == std::string::npos ? "\n" : "");
        }

        // The digits at `at` in `s` as a number, and where they end (`at` itself when there are none).
        int digitsAt(const std::string& s, std::size_t at, std::size_t& end)
        {
            end = at;
            while (end < s.size() && s[end] >= '0' && s[end] <= '9')
                ++end;
            return end > at ? std::atoi(s.substr(at, end - at).c_str()) : 0;
        }
    }

    bool isProbeField(std::string_view name) noexcept
    {
        for (const char* f : kProbeFields)
            if (name == f)
                return true;
        return false;
    }

    // ---- the answers ------------------------------------------------------------------------------------------------
    Answers& answers()
    {
        static Answers store;
        return store;
    }

    std::optional<std::string> Answers::find(std::string_view key) const
    {
        const std::lock_guard<std::mutex> lock(mutex_);
        for (const auto& [k, text] : entries_)
            if (k == key)
                return text;
        return std::nullopt;
    }

    void Answers::store(const std::string& key, const std::string& text)
    {
        if (key.empty())
            return;
        {
            const std::lock_guard<std::mutex> lock(mutex_);
            entries_.erase(std::remove_if(entries_.begin(), entries_.end(), [&](const auto& e) { return e.first == key; }),
                           entries_.end());
            entries_.emplace_back(key, text);
            while (entries_.size() > kCapacity)
                entries_.erase(entries_.begin());
        }
        landed_.fetch_add(1, std::memory_order_acq_rel);
    }

    std::vector<std::pair<std::string, std::string>> Answers::of(const std::vector<std::string>& keys) const
    {
        std::vector<std::pair<std::string, std::string>> out;
        const std::lock_guard<std::mutex> lock(mutex_);
        for (const std::string& key : keys)
        {
            if (std::any_of(out.begin(), out.end(), [&](const auto& o) { return o.first == key; }))
                continue;
            for (const auto& e : entries_)
                if (e.first == key)
                {
                    out.push_back(e);
                    break;
                }
        }
        return out;
    }

    bool Answers::claim(const std::string& key)
    {
        const std::lock_guard<std::mutex> lock(mutex_);
        if (key.empty() || flight_.count(key) != 0
            || std::any_of(entries_.begin(), entries_.end(), [&](const auto& e) { return e.first == key; })
            || std::any_of(outcomes_.begin(), outcomes_.end(),
                           [&](const auto& o) { return o.first == key && !o.second.answered; }))
            return false;
        flight_.insert(key);
        return true;
    }

    void Answers::erase(std::string_view key)
    {
        const std::lock_guard<std::mutex> lock(mutex_);
        entries_.erase(std::remove_if(entries_.begin(), entries_.end(), [&](const auto& e) { return e.first == key; }),
                       entries_.end());
    }

    void Answers::report(const std::string& key, Outcome outcome)
    {
        if (key.empty())
            return;
        {
            const std::lock_guard<std::mutex> lock(mutex_);
            outcomes_.erase(std::remove_if(outcomes_.begin(), outcomes_.end(), [&](const auto& o) { return o.first == key; }),
                            outcomes_.end());
            outcomes_.emplace_back(key, std::move(outcome));
            while (outcomes_.size() > kCapacity)
                outcomes_.erase(outcomes_.begin());
        }
        reported_.fetch_add(1, std::memory_order_acq_rel);
    }

    std::optional<Answers::Outcome> Answers::outcome(std::string_view key) const
    {
        const std::lock_guard<std::mutex> lock(mutex_);
        for (const auto& [k, o] : outcomes_)
            if (k == key)
                return o;
        return std::nullopt;
    }

    bool Answers::gaveUp(std::string_view key) const
    {
        const std::optional<Outcome> o = outcome(key);
        return o && !o->answered;
    }

    void Answers::release(const std::string& key)
    {
        const std::lock_guard<std::mutex> lock(mutex_);
        flight_.erase(key);
    }

    bool Answers::inFlight(std::string_view key) const
    {
        const std::lock_guard<std::mutex> lock(mutex_);
        return flight_.find(key) != flight_.end();
    }

    std::size_t Answers::size() const
    {
        const std::lock_guard<std::mutex> lock(mutex_);
        return entries_.size();
    }

    void Answers::clearForTests()
    {
        const std::lock_guard<std::mutex> lock(mutex_);
        entries_.clear();
        outcomes_.clear();
        flight_.clear();
    }

    bool restore(const std::string& key, const std::string& text)
    {
        if (key.size() != 16 || text.size() > 2000)
            return false;
        const std::optional<fminus::circuit::Choice> c = fminus::circuit::Choice::parse(text);
        if (!c || c->key != key)
            return false;
        answers().store(key, text);
        return true;
    }

    std::vector<std::string> keysOf(const Sources& files)
    {
        std::vector<std::string> out;
        for (const SourceFile& f : files)
            if (isCircuitFile(f.name))
            {
                std::string key = keyOf(f);
                if (!key.empty() && std::find(out.begin(), out.end(), key) == out.end())
                    out.push_back(std::move(key));
            }
        return out;
    }

    std::string chosenNote(std::string_view file, std::string_view text, std::string_view key)
    {
        const std::optional<fminus::circuit::Choice> c = fminus::circuit::Choice::parse(text);
        if (!c)
            return {};
        std::string words = std::to_string(c->oversample) + "x";
        if (c->adaa)
            words += ", ADAA";
        words += c->solver.guess == fminus::circuit::Solver::Guess::Omega ? ", omega(" : ", newton(";
        words += std::to_string(c->solver.steps) + ")";
        if (c->method == fminus::circuit::Method::Bdf2)
            words += ", BDF2";
        std::string out = std::string(file) + ": note: the self-test chose this circuit's configuration: " + words + "\n";
        if (!key.empty())
            if (const std::optional<Answers::Outcome> o = answers().outcome(key); o && o->answered)
                out += o->warnings;
        return out;
    }

    std::string gaveUpNote(std::string_view provisional, const Answers::Outcome& outcome)
    {
        // "pedal.cir: note: the self-test chooses this circuit's configuration; provisional: 8x IIR, omega(2)"
        constexpr std::string_view kSays = ": note: the self-test chooses this circuit's configuration; provisional: ";
        const std::size_t at = provisional.find(kSays);
        if (at == std::string_view::npos)
            return std::string(provisional);
        std::string_view configuration = provisional.substr(at + kSays.size());
        while (!configuration.empty() && (configuration.back() == '\n' || configuration.back() == '\r'))
            configuration.remove_suffix(1);
        const std::string why = outcome.why.empty() ? std::string() : " (" + outcome.why + ")";
        return std::string(provisional.substr(0, at)) + ": note: the self-test found no configuration for this circuit"
             + why + ", so the provisional one plays on: " + std::string(configuration) + "\n" + outcome.warnings;
    }

    std::string withOutcomes(const std::string& notes, const std::vector<Job>& jobs)
    {
        std::string out = notes;
        // Where a line of the notes begins with `words`, or npos: one netlist's name may end another's (amp.cir, preamp.cir).
        const auto lineOf = [&out](const std::string& words) {
            std::size_t at = out.find(words);
            while (at != std::string::npos && at != 0 && out[at - 1] != '\n')
                at = out.find(words, at + 1);
            return at;
        };
        for (const Job& job : jobs)
        {
            const std::optional<Answers::Outcome> o = answers().outcome(job.key);
            if (!o || o->answered)
                continue;
            // the job's provisional note, in its file's words: what a compile of it said
            const std::string says = job.file + ": note: the self-test chooses this circuit's configuration; provisional: ";
            if (const std::size_t at = lineOf(says); at != std::string::npos)
            {
                const std::size_t end = out.find('\n', at);
                const std::size_t stop = end == std::string::npos ? out.size() : end + 1;
                out.replace(at, stop - at, gaveUpNote(std::string_view(out).substr(at, stop - at), *o));
                continue;
            }
            const std::string gave = job.file + ": note: the self-test found no configuration for this circuit";
            if (lineOf(gave) != std::string::npos)
                continue;                                    // said already (the compile read the outcome)
            if (!out.empty() && out.back() != '\n')
                out += '\n';
            out += gaveUpNote(o->provisional, *o);
        }
        return out;
    }

    Answers::Outcome outcomeOf(const Job& job, bool answered, const std::string& warnings, const std::string& notes,
                               const std::string& errors)
    {
        Answers::Outcome o;
        o.answered = answered;
        const fminus::circuit::Result own = fminus::circuit::generate(job.netlist, job.file);
        o.provisional = provisionalNote(own.notes);
        // the self-test's own warnings: its warnings less the netlist's
        std::size_t at = 0;
        while (at < warnings.size())
        {
            const std::size_t end = std::min(warnings.find('\n', at), warnings.size());
            const std::string line = warnings.substr(at, end - at);
            at = end + 1;
            if (!line.empty() && own.warnings.find(line) == std::string::npos)
                o.warnings += line + "\n";
        }
        if (answered)
            return o;
        // why: the last note that says "no answer" ("x.cir: note: self-test: no candidate under ...; no answer"), else
        // the first error's words
        auto words = [](std::string line, std::string_view after) {
            const std::size_t from = line.find(after);
            line = from == std::string::npos ? line : line.substr(from + after.size());
            constexpr std::string_view kSelfTest = "self-test: ";
            if (line.rfind(kSelfTest, 0) == 0)
                line = line.substr(kSelfTest.size());
            constexpr std::string_view kNone = "; no answer";
            if (line.size() >= kNone.size() && line.compare(line.size() - kNone.size(), kNone.size(), kNone) == 0)
                line.resize(line.size() - kNone.size());
            return line;
        };
        const std::size_t last = notes.rfind("no answer");
        if (last != std::string::npos)
        {
            const std::size_t from = notes.rfind('\n', last);
            const std::size_t begin = from == std::string::npos ? 0 : from + 1;
            const std::size_t end = notes.find('\n', last);
            o.why = words(notes.substr(begin, (end == std::string::npos ? notes.size() : end) - begin), ": note: ");
        }
        else if (!errors.empty())
            o.why = words(errors.substr(0, errors.find('\n')), ": error: ");
        else
            o.why = "it gave no answer";
        return o;
    }

    uint64_t generations() noexcept { return gGenerations.load(std::memory_order_relaxed); }
    uint64_t plans() noexcept { return gPlans.load(std::memory_order_relaxed); }
    void forgetForTests() { memory().clear(); }

    // ---- one compile's generator --------------------------------------------------------------------------------------
    Generator::Generator(const Sources& files, const CircuitPins* pins) : files_(files), pins_(pins) {}

    Generator::Generator(const Sources& files, const Sources& generated) : files_(files), replay_(true)
    {
        for (const SourceFile& g : generated)
            modules_.push_back(std::make_unique<Module>(Module{ g.name, g.text, {}, {} }));
    }

    Generator::Module* Generator::find(std::string_view name)
    {
        for (const std::unique_ptr<Module>& m : modules_)
            if (m->name == name)
                return m.get();
        return nullptr;
    }

    Generator::Module& Generator::generate(const SourceFile& netlist, bool job)
    {
        // The store's answer, when it holds one for this netlist (its key, from a parse and a plan), or the pin's when the
        // pins name its key (an empty one: none); one that does not read back is left out, and the provisional
        // configuration plays.
        const std::string key = keyOf(netlist);
        std::string answer;                      // the one it is generated with, "" for none
        if (!key.empty())
        {
            const auto pin = pins_ == nullptr ? CircuitPins::const_iterator{}
                                              : std::find_if(pins_->begin(), pins_->end(), [&](const CircuitPin& p) { return p.key == key; });
            if (pins_ != nullptr && pin != pins_->end())
                answer = pin->answer;
            else
                answer = answers().find(key).value_or(std::string());
        }
        if (!answer.empty() && !fminus::circuit::Choice::parse(answer))
            answer.clear();
        Memory::Module made = moduleOf(netlist, answer);
        if (!answer.empty() && (!made->errors.empty() || made->provisional))
        {
            // An answer its netlist cannot take (a damaged session's or project's): generate() refused it, or ignored
            // it (its note says why) and plays the provisional configuration. Generated without it; the store's is
            // erased (a pin's is a recording's: kept), so the self-test answers the key again.
            if (Memory::Module again = moduleOf(netlist, {}); again->errors.empty())
            {
                if (pins_ == nullptr || std::none_of(pins_->begin(), pins_->end(), [&](const CircuitPin& p) { return p.key == key; }))
                    answers().erase(key);
                made = std::move(again);
                answer.clear();
            }
        }
        const fminus::circuit::Result& r = *made;
        if (key.empty() && !r.errors.empty() && !internal(r.errors))
            memory().keep(netlist.name, netlist.text, key);
        errors_ += r.errors;
        warnings_ += r.warnings;
        if (r.errors.empty())
        {
            if (r.provisional)
            {
                // A key whose test gave no answer is not tested again: why, in place of the provisional note, and no
                // job (Answers::Outcome).
                const std::optional<Answers::Outcome> o = r.selfTestKey.empty() ? std::nullopt : answers().outcome(r.selfTestKey);
                if (o && !o->answered)
                    notes_ += gaveUpNote(provisionalNote(r.notes), *o);
                else
                {
                    notes_ += provisionalNote(r.notes);
                    if (job && !r.selfTestKey.empty())
                        jobs_.push_back({ r.selfTestKey, netlist.name, netlist.text });
                }
            }
            if (!r.selfTestKey.empty() && std::find(keys_.begin(), keys_.end(), r.selfTestKey) == keys_.end())
            {
                keys_.push_back(r.selfTestKey);
                used_.push_back({ r.selfTestKey, answer });
            }
        }
        modules_.push_back(std::make_unique<Module>(Module{ netlist.name, r.source, r.lines,
                                                            Shape{ r.module, r.pots, r.switches, nodesOf(r) } }));
        return *modules_.back();
    }

    const Generator::Shape* Generator::shape(std::string_view name) const
    {
        for (const std::unique_ptr<Module>& m : modules_)
            if (m->name == name && !m->text.empty())
                return &m->shape;
        return nullptr;
    }

    const Generator::Shape* Generator::shapeOfModule(std::string_view module, std::string* file) const
    {
        for (const std::unique_ptr<Module>& m : modules_)
            if (!m->text.empty() && !m->shape.module.empty() && m->shape.module == module)
            {
                if (file != nullptr)
                    *file = m->name;
                return &m->shape;
            }
        return nullptr;
    }

    const std::string* Generator::module(std::string_view name)
    {
        if (Module* m = find(name))
            return &m->text;
        if (replay_)
            return nullptr;
        const SourceFile* f = findFile(files_, name);
        if (f == nullptr || !isCircuitFile(f->name))
            return nullptr;
        return &generate(*f, true).text;
    }

    void Generator::generateRest()
    {
        if (replay_)
            return;
        for (const SourceFile& f : files_)
            if (isCircuitFile(f.name) && find(f.name) == nullptr)
                generate(f, false);
    }

    Sources Generator::generated() const
    {
        Sources out;
        for (const std::unique_ptr<Module>& m : modules_)
            out.push_back({ m->name, m->text });
        return out;
    }

    std::string Generator::recite(const std::string& messages) const
    {
        if (modules_.empty())
            return messages;
        std::string out;
        std::size_t at = 0;
        while (at < messages.size())
        {
            const std::size_t end = std::min(messages.find('\n', at), messages.size());
            std::string line = messages.substr(at, end - at);
            const bool broken = end < messages.size();
            at = end + 1;
            for (const std::unique_ptr<Module>& m : modules_)
            {
                const std::string generated = m->name + ".fm:";
                const auto from = [&](int number) {
                    return number >= 1 && static_cast<std::size_t>(number) <= m->lines.size()
                               ? m->lines[static_cast<std::size_t>(number) - 1]
                               : 0;
                };
                // "In file included from x.cir.fm:L:" (a generated module includes nothing, but say it right).
                constexpr std::string_view kIncluded = "In file included from ";
                if (line.rfind(std::string(kIncluded) + generated, 0) == 0)
                {
                    std::size_t numberEnd = 0;
                    const std::size_t first = kIncluded.size() + generated.size();
                    const int number = digitsAt(line, first, numberEnd);
                    if (numberEnd > first)
                    {
                        const int n = from(number);
                        line = std::string(kIncluded) + m->name + (n > 0 ? ":" + std::to_string(n) : std::string())
                             + line.substr(numberEnd);
                    }
                    break;
                }
                if (line.rfind(generated, 0) != 0)
                    continue;
                // "x.cir.fm:L:C: error: ..." -> "x.cir:N:1: error: ... (in the module generated from x.cir, line L)"
                std::size_t numberEnd = 0, columnEnd = 0;
                const int number = digitsAt(line, generated.size(), numberEnd);
                if (numberEnd == generated.size() || numberEnd >= line.size() || line[numberEnd] != ':')
                    break;
                digitsAt(line, numberEnd + 1, columnEnd);
                if (columnEnd == numberEnd + 1 || columnEnd >= line.size() || line[columnEnd] != ':')
                    break;
                const int n = from(number);
                line = m->name + (n > 0 ? ":" + std::to_string(n) + ":1" : std::string()) + line.substr(columnEnd)
                     + " (in the module generated from " + m->name + ", line " + std::to_string(number) + ")";
                break;
            }
            out += line;
            if (broken)
                out += '\n';
        }
        return out;
    }
}
