// Source/plugin/ChatChats.cpp: the chats on this Mac, the agent's side (ChatAgent.h, "The chats"; ChatStore.h the
// files). Which chat shows, whose it is, when it is written, and the list the chat card shows.
#include "plugin/ChatAgent.h"

#include "plugin/ChatStore.h"

#include <juce_core/juce_core.h>

#include <algorithm>
#include <cstdio>
#include <optional>
#include <string_view>
#include <utility>

namespace playground
{
    namespace
    {
        constexpr std::size_t kAutoTitle = 48;             // a title made from the first message, at most

        uint64_t fnv(std::string_view t)
        {
            uint64_t h = 1469598103934665603ull;
            for (const char c : t)
            {
                h ^= static_cast<uint8_t>(c);
                h *= 1099511628211ull;
            }
            return h;
        }

        // What a chat's file and .meta hold that changes with its conversation (its state, its title and whether the user
        // named it; never the time): a redraw that changed none of them (a pill, the model, an MCP call's activity)
        // writes nothing. Never 0 (0: none known, written at the next keep).
        uint64_t keptDigest(const std::string& json, const std::string& title, bool named)
        {
            const uint64_t h = fnv(json + '\x1f' + title + (named ? "\x1f" "1" : "\x1f" "0"));
            return h == 0 ? 1 : h;
        }
    }

    // A session's conversation from before the chats were kept here: its chat's id, made from its text, so the same
    // session loaded again finds the chat it became.
    std::string ChatAgent::sessionChatId(const std::string& json)
    {
        char buf[40];
        std::snprintf(buf, sizeof buf, "%016llx%016llx", static_cast<unsigned long long>(fnv(json)),
                      static_cast<unsigned long long>(fnv("adopted|" + json)));
        return buf;
    }

    namespace
    {
        // The first line of the user's first message, cut at a word near kAutoTitle characters.
        std::string autoTitle(const std::string& text)
        {
            std::string line;
            std::size_t at = 0;
            while (at <= text.size() && line.empty())
            {
                const std::size_t end = std::min(text.find('\n', at), text.size());
                line = chatstore::tidyTitle(std::string_view(text).substr(at, end - at));
                at = end + 1;
            }
            if (line.size() <= kAutoTitle)
                return line;
            std::size_t cut = line.rfind(' ', kAutoTitle);
            if (cut == std::string::npos || cut < kAutoTitle / 2)
                cut = kAutoTitle;
            while (cut > 0 && (static_cast<unsigned char>(line[cut]) & 0xC0) == 0x80)
                --cut;                                     // never inside a character
            return line.substr(0, cut) + "...";
        }

        // When a chat last changed, as the list says it: the time today, the day this year, else the date.
        std::string whenText(int64_t ms)
        {
            if (ms <= 0)
                return {};
            static constexpr const char* kMonths[] = { "Jan", "Feb", "Mar", "Apr", "May", "Jun",
                                                       "Jul", "Aug", "Sep", "Oct", "Nov", "Dec" };
            const juce::Time t(static_cast<juce::int64>(ms)), now = juce::Time::getCurrentTime();
            char buf[32];
            if (t.getYear() == now.getYear() && t.getMonth() == now.getMonth() && t.getDayOfMonth() == now.getDayOfMonth())
                std::snprintf(buf, sizeof buf, "%02d:%02d", t.getHours(), t.getMinutes());
            else if (t.getYear() == now.getYear())
                std::snprintf(buf, sizeof buf, "%s %d", kMonths[std::clamp(t.getMonth(), 0, 11)], t.getDayOfMonth());
            else
                std::snprintf(buf, sizeof buf, "%04d-%02d-%02d", t.getYear(), t.getMonth() + 1, t.getDayOfMonth());
            return buf;
        }

        bool instanceOwned(const std::string& owner)
        {
            return owner.empty() || owner.rfind(chatstore::kInstancePrefix, 0) == 0;
        }
    }

    // ---- what the chat shown is (mutex held) --------------------------------------------------------------------------
    bool ChatAgent::worthKeeping() const
    {
        if (!messages_.isEmpty() || !checks_.empty())
            return true;
        for (const ChatEntry& e : entries_)
            if (e.kind != ChatEntry::Kind::note && e.kind != ChatEntry::Kind::error)
                return true;
        return false;                                  // the chat's own notes alone (a key saved): nothing to keep
    }

    std::string ChatAgent::titleNow() const
    {
        if (chatNamed_ && !chatTitle_.empty())
            return chatTitle_;
        for (const ChatEntry& e : entries_)
            if (e.kind == ChatEntry::Kind::user)
                if (std::string t = autoTitle(e.text); !t.empty())
                    return t;
        return "New chat";
    }

    bool ChatAgent::onTurnThread() const
    {
        const std::thread::id me = std::this_thread::get_id(), turn = turnThread_.load();
        return turn == me || (turn != std::thread::id{} && helperThread_.load() == me);
    }

    void ChatAgent::actForTurn(bool on) { helperThread_.store(on ? std::this_thread::get_id() : std::thread::id{}); }

    ChatAgent::ChatRef ChatAgent::chatRef() const
    {
        const std::lock_guard<std::mutex> lock(mutex_);
        return { chatOwner_, worthKeeping() ? chatId_ : std::string() };
    }

    std::string ChatAgent::chatOwner() const
    {
        const std::lock_guard<std::mutex> lock(mutex_);
        return chatOwner_;
    }

    // ---- writing it ---------------------------------------------------------------------------------------------------
    void ChatAgent::keep(chatstore::IfBusy busy)
    {
        {
            const std::lock_guard<std::mutex> lock(mutex_);
            if (choiceDue_ || providerDue_)            // a choice that could not be kept before (chat.json held)
                settleChoices();
        }
        const std::lock_guard<std::mutex> store(storeMutex_);
        keepLocked(busy);
    }

    void ChatAgent::keepIdle()
    {
        {
            const std::lock_guard<std::mutex> lock(mutex_);
            if (busy_)
                return;                                // a turn's end (or the next keep) writes it
        }
        keep();
    }

    void ChatAgent::keepLocked(chatstore::IfBusy busy)
    {
        std::string owner, wasId;
        chatstore::ChatMeta meta;
        chatstore::Stamp stamp;
        uint64_t revision = 0, digestWas = 0, digest = 0;
        {
            const std::lock_guard<std::mutex> lock(mutex_);
            if (chatOwner_.empty() || revision_ == storedRevision_ || !worthKeeping())
                return;
            owner = chatOwner_;
            revision = revision_;
            digestWas = storedDigest_;
            const int64_t now = juce::Time::currentTimeMillis();
            if (chatCreated_ <= 0)
                chatCreated_ = now;
            meta = { chatId_, titleNow(), chatNamed_, chatCreated_, now };
            wasId = chatId_;
            stamp = chatStamp_;
        }
        std::string why;
        chatstore::SaveResult r = chatstore::SaveResult::failed;
        if (!instanceOwned(owner) && !stamp.none() && !chatstore::hasOwner(owner))
        {
            // A project's chat kept here before, whose folder is gone: the project was deleted with its chats (another
            // instance's Projects card). It is not written back; saved as a project, it goes on with that one.
            why = "its project was deleted, with its chats; save the program as a project to keep this chat";
        }
        else
        {
            const std::string json = saveState(true);  // its pictures kept: opened again, it keeps its thinking
            digest = keptDigest(json, meta.title, meta.named);
            if (!stamp.none() && digest == digestWas)
            {
                // Redrawn, not changed: its file (and its time, the list's order and the project's newest) as it was.
                const std::lock_guard<std::mutex> lock(mutex_);
                if (chatOwner_ == owner && chatId_ == wasId)
                    storedRevision_ = revision;
                return;
            }
            r = chatstore::saveChat(owner, meta, json, stamp, &why, busy);
            if (r == chatstore::SaveResult::conflict)
            {
                // Another writer changed this chat's file since it was read here (the same chat open in another
                // instance): this one goes under an id of its own, and neither is lost.
                meta.id = chatstore::newId();
                stamp = {};
                r = chatstore::saveChat(owner, meta, json, stamp, &why);
            }
        }
        const std::lock_guard<std::mutex> lock(mutex_);
        if (chatOwner_ != owner || chatId_ != wasId)
            return;
        if (r != chatstore::SaveResult::ok)
        {
            // Tried again at the next keep (it is still changed); the chat says so once, as the session no longer
            // holds it: until it is kept, it goes when the plugin closes.
            if (!keepFailed_)
            {
                keepFailed_ = true;
                addEntry(ChatEntry::Kind::note, std::string("This chat could not be kept on ") + kThisMachine + " ("
                                                    + (why.empty() ? std::string("the write failed") : why)
                                                    + "). It is tried again after each answer and each save of the session; "
                                                      "until it is kept, closing the plugin may lose it.");
                touch();
            }
            return;
        }
        chatId_ = meta.id;
        chatStamp_ = stamp;
        storedRevision_ = revision;
        storedDigest_ = digest;
        if (keepFailed_)
        {
            keepFailed_ = false;
            addEntry(ChatEntry::Kind::note, std::string("This chat is kept on ") + kThisMachine + " again.");
            touch();                                   // written at the next keep
        }
    }

    // ---- which chat shows (storeMutex_ held, no turn running) ---------------------------------------------------------
    void ChatAgent::showChat(const chatstore::Loaded& chat, const std::string& owner, const std::string& label)
    {
        readState(chat.state);
        const std::string json = saveState(true);
        const std::lock_guard<std::mutex> lock(mutex_);
        chatOwner_ = owner;
        ownerLabel_ = label;
        chatId_ = chat.meta.id;
        chatNamed_ = chat.meta.named;
        chatTitle_ = chat.meta.named ? chat.meta.title : std::string();
        chatCreated_ = chat.meta.createdMs;
        chatStamp_ = chat.stamp;
        keepFailed_ = false;
        touch();
        storedRevision_ = revision_;                   // as it is on disk
        storedDigest_ = keptDigest(json, titleNow(), chatNamed_);
    }

    void ChatAgent::showCopy(const chatstore::Loaded& chat, const std::string& owner, const std::string& label)
    {
        showChat(chat, owner, label);
        {
            const std::lock_guard<std::mutex> lock(mutex_);
            chatId_ = chatstore::newId();              // a chat of its own, with the words and the history it came with
            chatCreated_ = 0;
            chatStamp_ = {};
            storedRevision_ = 0;                       // written now
            storedDigest_ = 0;
        }
        keepLocked();
    }

    void ChatAgent::showNewest(const std::string& owner, const std::string& label)
    {
        if (!owner.empty())
            for (const chatstore::ChatMeta& m : chatstore::chatsOf(owner))
                if (const std::optional<chatstore::Loaded> l = chatstore::loadChat(owner, m.id))
                {
                    showChat(*l, owner, label);
                    return;
                }
        showFresh(owner, label);
    }

    void ChatAgent::showFresh(const std::string& owner, const std::string& label)
    {
        const std::lock_guard<std::mutex> lock(mutex_);
        clearChat();
        chatOwner_ = owner;
        ownerLabel_ = label;
        chatId_ = chatstore::newId();
        chatTitle_.clear();
        chatNamed_ = false;
        chatCreated_ = 0;
        chatStamp_ = {};
        keepFailed_ = false;
        touch();
        storedRevision_ = revision_;
        storedDigest_ = 0;
    }

    // ---- the processor's side -----------------------------------------------------------------------------------------
    bool ChatAgent::setOwner(const std::string& owner, const std::string& label, OwnerChange how, const std::function<bool()>& still)
    {
        {
            const std::lock_guard<std::mutex> lock(mutex_);
            const bool shown = owner == chatOwner_ && !ownerMoving_;
            // Claude Desktop's call opened a project: its chat shows at the call's end. A save meanwhile is of that
            // project's program, not of the chat that still shows: the project saved's shows then in its place.
            if (!shown && (how == OwnerChange::open ? onTurnThread() : pendingOwner_.set))
            {
                pendingOwner_ = { true, owner, label };
                return false;
            }
            pendingOwner_ = {};                        // an owner asked since (the user's open meanwhile) stands
            if (shown)
            {
                if (ownerLabel_ != label)
                {
                    ownerLabel_ = label;               // the project renamed: its chats are the same
                    touch();
                }
                return false;
            }
        }
        if (how == OwnerChange::open)
        {
            const std::unique_lock<std::mutex> turns = endTurn();
            const std::lock_guard<std::mutex> store(storeMutex_);
            if (still && !still())
                return false;
            keepLocked(chatstore::IfBusy::write);      // the chat shown stays with its owner
            showNewest(owner, label);
            return true;
        }
        // carry: the conversation goes on, with the project it made.
        const std::lock_guard<std::mutex> store(storeMutex_);
        if (still && !still())
            return false;
        std::string from, id;
        bool stored = false, worth = false;
        {
            const std::lock_guard<std::mutex> lock(mutex_);
            if (owner == chatOwner_)
            {
                ownerLabel_ = label;                   // shown meanwhile (a call's open that was on its way, a session's
                touch();                               // chat): its own chat, which nothing is carried to
                return false;
            }
            from = chatOwner_;
            id = chatId_;
            stored = !chatStamp_.none();
            worth = worthKeeping();
            if (!worth)
            {
                chatOwner_ = owner;
                ownerLabel_ = label;
                touch();
                return false;
            }
        }
        if (how == OwnerChange::move || instanceOwned(from))
        {
            // A chat with no project moves to the project it was saved as (and one whose project's file is gone: nothing
            // is left with it).
            const bool moved = stored && chatstore::moveChat(from, owner, id);
            {
                const std::lock_guard<std::mutex> lock(mutex_);
                chatOwner_ = owner;
                ownerLabel_ = label;
                if (!moved)
                    chatStamp_ = {};
                touch();
            }
            keepLocked();
            return false;
        }
        // Another project's chat: it keeps its own, and a copy goes on with the new project.
        keepLocked(chatstore::IfBusy::write);
        {
            const std::lock_guard<std::mutex> lock(mutex_);
            chatOwner_ = owner;
            ownerLabel_ = label;
            chatId_ = chatstore::newId();
            chatCreated_ = 0;
            chatStamp_ = {};
            touch();
        }
        keepLocked();
        return false;
    }

    void ChatAgent::applyPendingOwner()
    {
        // Taken with the store's lock held, so an owner asked meanwhile either takes its place (setOwner, restoreChat and
        // adoptChat clear it) or shows after it.
        const std::lock_guard<std::mutex> store(storeMutex_);
        PendingOwner p;
        {
            const std::lock_guard<std::mutex> lock(mutex_);
            p = std::exchange(pendingOwner_, PendingOwner{});
            ownerMoving_ = p.set;
        }
        if (!p.set)
            return;
        keepLocked(chatstore::IfBusy::write);
        showNewest(p.owner, p.label);
        const std::lock_guard<std::mutex> lock(mutex_);
        ownerMoving_ = false;
    }

    void ChatAgent::restoreChat(const std::string& owner, const std::string& label, const std::string& id, const std::string& from)
    {
        const std::string source = from.empty() ? owner : from;
        {
            const std::lock_guard<std::mutex> lock(mutex_);
            pendingOwner_ = {};                        // the session's owner stands over one a call waits to show
            if (source == owner && owner == chatOwner_ && !ownerMoving_
                && ((!id.empty() && id == chatId_) || (id.empty() && !worthKeeping())))
            {
                ownerLabel_ = label;                   // the chat shown already (a host setting the state it got)
                return;
            }
        }
        const std::unique_lock<std::mutex> turns = endTurn();
        const std::lock_guard<std::mutex> store(storeMutex_);
        keepLocked(chatstore::IfBusy::write);
        if (chatstore::validId(id))
            if (const std::optional<chatstore::Loaded> l = chatstore::loadChat(source, id))
            {
                if (source == owner)
                    showChat(*l, owner, label);
                else
                    showCopy(*l, owner, label);        // another instance's (a copy of its state): a chat of this one's
                return;
            }
        // A project's newest; an instance's chat is the one its session names, never another of its chats (a state copied
        // into templates and default presets names an instance many others name too).
        if (instanceOwned(owner))
            showFresh(owner, label);
        else
            showNewest(owner, label);
    }

    void ChatAgent::adoptChat(const std::string& json, const std::string& owner, const std::string& label)
    {
        if (!adoptable(json))
        {
            restoreChat(owner, label, {});             // nothing but notes, or nothing: no chat to keep
            return;
        }
        const std::string id = sessionChatId(json);
        {
            const std::lock_guard<std::mutex> lock(mutex_);
            pendingOwner_ = {};                        // the session's owner stands over one a call waits to show
            if (owner == chatOwner_ && id == chatId_ && !ownerMoving_)
            {
                ownerLabel_ = label;
                return;
            }
        }
        const std::unique_lock<std::mutex> turns = endTurn();
        const std::lock_guard<std::mutex> store(storeMutex_);
        keepLocked(chatstore::IfBusy::write);
        if (const std::optional<chatstore::Loaded> l = chatstore::loadChat(owner, id))
        {
            showChat(*l, owner, label);                // kept before (and what was said since)
            return;
        }
        readState(json);
        {
            const std::lock_guard<std::mutex> lock(mutex_);
            chatOwner_ = owner;
            ownerLabel_ = label;
            chatId_ = id;
            chatTitle_.clear();
            chatNamed_ = false;
            chatCreated_ = 0;
            chatStamp_ = {};
            keepFailed_ = false;
            touch();
            storedRevision_ = 0;                       // written now
            storedDigest_ = 0;
        }
        keepLocked();
    }

    // ---- ChatPort: the chat list --------------------------------------------------------------------------------------
    ChatList ChatAgent::chatList() const
    {
        std::string owner, id, title;
        ChatList out;
        {
            const std::lock_guard<std::mutex> lock(mutex_);
            owner = chatOwner_;
            id = chatId_;
            title = titleNow();
            out.owner = ownerLabel_;
        }
        bool listed = false;
        if (!owner.empty())
            for (const chatstore::ChatMeta& m : chatstore::chatsOf(owner))
            {
                const bool current = m.id == id;
                listed = listed || current;
                out.chats.push_back({ m.id, current ? title : m.title, whenText(m.updatedMs), current });
            }
        if (!listed)
            out.chats.insert(out.chats.begin(), ChatListEntry{ id, title, {}, true });   // not written yet
        return out;
    }

    bool ChatAgent::openChat(const std::string& id)
    {
        std::string owner, label;
        {
            const std::lock_guard<std::mutex> lock(mutex_);
            if (id == chatId_)
                return true;
            owner = chatOwner_;
            label = ownerLabel_;
        }
        if (!chatstore::validId(id) || !chatstore::hasChat(owner, id))
            return false;
        // Read before anything stops (the file is replaced whole, never written in place): a chat that cannot be opened
        // leaves the turn and the chat shown as they are, and the chat shown says why.
        std::string why;
        const std::optional<chatstore::Loaded> l = chatstore::loadChat(owner, id, &why);
        if (!l)
        {
            const std::lock_guard<std::mutex> lock(mutex_);
            addEntry(ChatEntry::Kind::note, "That chat could not be opened: " + (why.empty() ? std::string("it cannot be read") : why) + ".");
            touch();
            return false;
        }
        const std::unique_lock<std::mutex> turns = endTurn();
        const std::lock_guard<std::mutex> store(storeMutex_);
        {
            const std::lock_guard<std::mutex> lock(mutex_);
            if (id == chatId_)
                return true;                       // shown meanwhile (a session loaded): as it is now
            if (owner != chatOwner_)
                return false;                      // the call that ended, or that session, changed the chat's owner
        }
        keepLocked(chatstore::IfBusy::write);
        showChat(*l, owner, label);
        return true;
    }

    bool ChatAgent::renameChat(const std::string& title, const std::string& id)
    {
        {
            const std::lock_guard<std::mutex> lock(mutex_);
            if (!id.empty() && id != chatId_)
                return false;
            chatTitle_ = chatstore::tidyTitle(title);
            chatNamed_ = !chatTitle_.empty();
            touch();
        }
        keep();                                        // its name in the list at once (an empty chat's when it has more)
        return true;
    }

    bool ChatAgent::deleteChat(const std::string& id)
    {
        const auto another = [&] {
            const std::lock_guard<std::mutex> lock(mutex_);
            return !id.empty() && id != chatId_;
        };
        if (another())
            return false;                              // before its turn is stopped
        const std::unique_lock<std::mutex> turns = endTurn();
        const std::lock_guard<std::mutex> store(storeMutex_);
        if (another())
            return false;                              // the call that ended (or a session loaded) changed the chat
        std::string owner, label, shown;
        {
            const std::lock_guard<std::mutex> lock(mutex_);
            owner = chatOwner_;
            label = ownerLabel_;
            shown = chatId_;
        }
        chatstore::removeChat(owner, shown);
        showNewest(owner, label);
        return true;
    }
}
