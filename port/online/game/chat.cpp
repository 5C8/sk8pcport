// port/online/game/chat.cpp - the lobby chat (PC; docs/online/README.md, "Lobby chat"), as the Skate 2 PC port has it.
//
// T opens a prompt; Enter sends its line to the server, which relays it to every member of the game, the sender too,
// once the player's skater is in the game's world (SK1NET_EVENT_CHAT_ENABLED). Every member's online event log (the
// online HUD's top-left list of players joining and leaving, Sk8::FE::OnlineEventLog) shows it as "[name]: line", broken
// at spaces into lines of at most kLineCharacters. The open prompt is the log's newest line: the log's overlay reads the
// log through EventLogCmdTranslator, which asks ChatLogCount and ChatLogEntry.
//
// The prompt (Skate 2's ChatPrompt): printable ASCII and spaces up to kChatCharacters, Backspace, Delete, the arrows,
// Home and End; Ctrl+A selects the whole line (a key typed then replaces it, Backspace or Delete clears it, Esc lets it
// go, an arrow, Home or End puts the cursor at that end of it); Ctrl+V or Shift+Insert pastes; Enter sends the line
// trimmed (an empty one only closes the prompt); Esc closes it. While it is open the game gets no key: the platform's
// keyboard taker (sk8pc/input.h) hands every key and typed character to it first. T opens it only where it shows: in an
// online game whose chat the server enabled, with the online HUD shown and the game's own on-screen keyboard not up.
//
// The keys arrive on the window thread; the prompt is shown and its lines are sent on the main thread (the hub's idle):
// the prompt is under a lock.

#include "online_hooks.h"
#include "chat.h"

#include "hub/hub_internal.h"

#include "be/bestates/bestate_manager.h"
#include "fe/apt/aptvariableintegration.h"
#include "fe/fe.h"
#include "fe/hud/hudmanager.h"
#include "fe/hud/onlineeventlog.h"
#include "sk1net.h"
#include "sk8pc/input.h"
#include "sk8pc/log.h"

#include <atomic>
#include <deque>
#include <mutex>
#include <string>
#include <vector>

namespace Sk8Online {

namespace {

typedef SingletonHolder<Sk8::FE::FrontEndManager, DynamicMemorySingletonTypeTraits<Sk8::FE::FrontEndManager> > TheFrontEndManager;

// The longest line, in characters: where the prompt stops (sk1net's CHAT_CHARACTERS, which the server checks).
const size_t kChatCharacters = 200;
// The widest event log line a chat line is broken into.
const size_t kLineCharacters = 50;
// The prompt line's widest view of the line typed, around the cursor.
const size_t kPromptView = 40;
// The event log's lines (OnlineEventLog::NUM_EVENTS).
const int kLogLines = 5;

// The prompt's keys (Windows VK_* codes, as every window layer reports them).
enum
{
    kVkBack = 0x08,
    kVkReturn = 0x0D,
    kVkEscape = 0x1B,
    kVkEnd = 0x23,
    kVkHome = 0x24,
    kVkLeft = 0x25,
    kVkRight = 0x27,
    kVkDelete = 0x2E,
    kVkA = 'A',
    kVkT = 'T'
};

struct Prompt
{
    bool open;
    std::string text;
    size_t cursor;
    bool selected;                  // Ctrl+A: the whole line
    bool skipCharacter;             // the typed character of the T that opened it, still to come
    bool changed;                   // to show again
    std::deque<std::string> sends;  // lines to send
};

std::mutex gLock;
Prompt gPrompt = { false, std::string(), 0, false, false, false, std::deque<std::string>() };
// T may open the prompt now: the main thread's answer, read where the keys arrive.
std::atomic<bool> gAvailable(false);

// The main thread's.
bool gChatEnabled = false;       // the server enabled this game's chat
bool gShown = false;             // the log shows the prompt
std::string gShownLine;          // the prompt as the log shows it
size_t gViewStart = 0;           // the first character of the line typed the prompt shows

bool Printable(unsigned int c)
{
    return c >= 0x20 && c <= 0x7E;
}

// A line the server takes (sk1net's valid_chat): 1 to kChatCharacters printable ASCII characters or spaces, none at
// either end.
bool Valid(const std::string &line)
{
    if (line.empty() || line.size() > kChatCharacters || line[0] == ' ' || line[line.size() - 1] == ' ')
        return false;
    for (size_t i = 0; i < line.size(); ++i)
    {
        if (!Printable(static_cast<unsigned char>(line[i])))
            return false;
    }
    return true;
}

std::string Trimmed(const std::string &text)
{
    const size_t first = text.find_first_not_of(' ');
    if (first == std::string::npos)
        return std::string();
    return text.substr(first, text.find_last_not_of(' ') - first + 1);
}

// Under gLock.
void Close(Prompt &prompt)
{
    prompt.open = false;
    prompt.text.clear();
    prompt.cursor = 0;
    prompt.selected = false;
    prompt.skipCharacter = false;
    prompt.changed = true;
}

// The keyboard taker's (sk8pc/input.h): a key, on the window thread.
bool OnKey(int virtualKey, bool down, bool repeat, bool ctrl)
{
    std::lock_guard<std::mutex> lock(gLock);
    Prompt &prompt = gPrompt;
    if (!prompt.open)
    {
        // T opens the prompt where it shows; the press that opens it types nothing.
        if (!down || repeat || ctrl || virtualKey != kVkT || !gAvailable.load())
            return false;
        prompt.open = true;
        prompt.text.clear();
        prompt.cursor = 0;
        prompt.selected = false;
        prompt.skipCharacter = true;
        prompt.changed = true;
        return true;
    }
    // Every key is the prompt's while it is open.
    if (!down)
        return true;
    prompt.skipCharacter = false;
    const bool selected = prompt.selected;
    switch (virtualKey)
    {
        case kVkReturn:
            if (!repeat)
            {
                const std::string line = Trimmed(prompt.text);
                if (Valid(line))
                    prompt.sends.push_back(line);
                Close(prompt);
            }
            return true;
        case kVkEscape:
            if (repeat)
                return true;
            if (selected)
                prompt.selected = false;
            else
                Close(prompt);
            prompt.changed = true;
            return true;
        case kVkBack:
        case kVkDelete:
            if (selected)
            {
                prompt.text.clear();
                prompt.cursor = 0;
            }
            else if (virtualKey == kVkBack && prompt.cursor > 0)
            {
                --prompt.cursor;
                prompt.text.erase(prompt.cursor, 1);
            }
            else if (virtualKey == kVkDelete && prompt.cursor < prompt.text.size())
            {
                prompt.text.erase(prompt.cursor, 1);
            }
            break;
        case kVkLeft:
            if (selected)
                prompt.cursor = 0;
            else if (prompt.cursor > 0)
                --prompt.cursor;
            break;
        case kVkRight:
            if (selected)
                prompt.cursor = prompt.text.size();
            else if (prompt.cursor < prompt.text.size())
                ++prompt.cursor;
            break;
        case kVkHome:
            prompt.cursor = 0;
            break;
        case kVkEnd:
            prompt.cursor = prompt.text.size();
            break;
        case kVkA:
            if (ctrl)
            {
                prompt.selected = selected || !prompt.text.empty();
                prompt.changed = true;
            }
            return true;
        default:
            return true;
    }
    prompt.selected = false;
    prompt.changed = true;
    return true;
}

// The keyboard taker's: a typed character, on the window thread.
bool OnCharacter(uint16_t character, bool)
{
    std::lock_guard<std::mutex> lock(gLock);
    Prompt &prompt = gPrompt;
    if (!prompt.open)
        return false;
    if (prompt.skipCharacter)
    {
        prompt.skipCharacter = false;
        return true;
    }
    // The line takes printable ASCII alone (what the server relays); another character replaces no selection.
    if (!Printable(character))
        return true;
    if (prompt.selected)
    {
        prompt.text.clear();
        prompt.cursor = 0;
        prompt.selected = false;
    }
    if (prompt.text.size() < kChatCharacters)
    {
        prompt.text.insert(prompt.cursor, 1, static_cast<char>(character));
        ++prompt.cursor;
    }
    prompt.changed = true;
    return true;
}

Sk8::FE::HudManager *Hud()
{
    return TheFrontEndManager::IsValid() ? &TheFrontEndManager::Instance().GetHudManager() : NULL;
}

// The online HUD shows, and the game's own on-screen keyboard (which the keys type into) is not up.
bool PromptCanShow()
{
    Sk8::FE::HudManager *hud = Hud();
    if (hud == NULL || !hud->IsOnlineHudEnabled() || !hud->IsOnlineHudVisible())
        return false;
    return !Sk8::TheBackEndStateManager::IsValid()
           || Sk8::TheBackEndStateManager::Instance().GetState() != Sk8::FE::eSk8HUDState_VirtualKeyboard;
}

// The prompt as the log's line: its view of the line typed (kPromptView characters around the cursor, "..." where it
// goes on), the cursor a '|'; the whole line selected, in brackets; while empty, its keys.
std::string PromptLine(const std::string &text, size_t cursor, bool selected)
{
    if (text.empty())
        return "#Chat: |   (Enter: Send, Esc: Cancel)";
    if (cursor < gViewStart)
        gViewStart = cursor;
    else if (cursor > gViewStart + kPromptView)
        gViewStart = cursor - kPromptView;
    if (text.size() <= kPromptView)
        gViewStart = 0;
    else if (gViewStart > text.size() - kPromptView)
        gViewStart = text.size() - kPromptView;
    const size_t end = gViewStart + kPromptView < text.size() ? gViewStart + kPromptView : text.size();
    std::string view = text.substr(gViewStart, end - gViewStart);
    if (selected)
        view = "[" + view + "]";
    else
        view.insert(cursor - gViewStart, 1, '|');
    return std::string("#Chat: ") + (gViewStart > 0 ? "..." : "") + view + (end < text.size() ? "..." : "");
}

// A member's line as the event log's lines (Skate 2's chat::lines): "[name]: line" (the text alone without a name),
// broken at spaces into lines of at most kLineCharacters; a word wider than a line fills the line it starts on and goes
// on in the next.
std::vector<std::string> Lines(const char *name, const std::string &text)
{
    std::vector<std::string> lines;
    std::string current;
    const std::string whole = name != NULL ? std::string("[") + name + "]: " + text : text;
    size_t at = 0;
    while (at < whole.size())
    {
        size_t end = whole.find(' ', at);
        if (end == std::string::npos)
            end = whole.size();
        std::string word = whole.substr(at, end - at);
        at = end + 1;
        if (word.empty())
            continue;
        const size_t gap = current.empty() ? 0 : 1;
        if (current.size() + gap + word.size() <= kLineCharacters)
        {
            if (gap != 0)
                current += ' ';
            current += word;
            continue;
        }
        if (word.size() > kLineCharacters && current.size() + gap < kLineCharacters)
        {
            const size_t room = kLineCharacters - (current.size() + gap);
            if (gap != 0)
                current += ' ';
            current += word.substr(0, room);
            word.erase(0, room);
        }
        if (!current.empty())
        {
            lines.push_back(current);
            current.clear();
        }
        while (word.size() > kLineCharacters)
        {
            lines.push_back(word.substr(0, kLineCharacters));
            word.erase(0, kLineCharacters);
        }
        current = word;
    }
    if (!current.empty())
        lines.push_back(current);
    return lines;
}

} // namespace

void ChatInit()
{
    sk8pc::InputSetKeyboardTaker(OnKey, OnCharacter);
}

void ChatUpdate()
{
    Hub *hub = TheHub();
    const bool inGame = hub != NULL && hub->Client() != NULL && hub->Game() != NULL && gChatEnabled;
    gAvailable = inGame && PromptCanShow();

    std::deque<std::string> sends;
    bool changed = false;
    bool open = false;
    std::string text;
    size_t cursor = 0;
    bool selected = false;
    {
        std::lock_guard<std::mutex> lock(gLock);
        if (gPrompt.open && !inGame)
            Close(gPrompt);
        sends.swap(gPrompt.sends);
        changed = gPrompt.changed;
        gPrompt.changed = false;
        open = gPrompt.open;
        text = gPrompt.text;
        cursor = gPrompt.cursor;
        selected = gPrompt.selected;
    }

    for (size_t i = 0; inGame && i < sends.size(); ++i)
    {
        sk8pc::Logf("[online] chat sent: %s\n", sends[i].c_str());
        sk1net_chat(hub->Client(), sends[i].c_str());
    }

    if (!changed)
        return;
    if (open && !gShown)
        gViewStart = 0;
    gShown = open;
    gShownLine = open ? PromptLine(text, cursor, selected) : std::string();
    Sk8::FE::HudManager *hud = Hud();
    if (hud != NULL && hud->IsOnlineHudEnabled())
        Sk8::FE::AptVariableIntegration::UpdateOnlineEventLog();
}

void ChatEnabled()
{
    if (!gChatEnabled)
        sk8pc::Logf("[online] chat on: T opens the prompt\n");
    gChatEnabled = true;
}

void ChatReceived(unsigned long long userId, const char *text)
{
    Hub *hub = TheHub();
    if (hub == NULL || hub->Game() == NULL || text == NULL)
        return;
    const PcPlayer *player = hub->Game()->Find(static_cast<__int64>(userId));
    const std::string line(text);
    if (player == NULL || !Valid(line))
        return;
    sk8pc::Logf("[online] chat: [%s]: %s\n", player->GetName(), text);
    Sk8::FE::HudManager *hud = Hud();
    if (hud == NULL)
        return;
    const std::vector<std::string> lines = Lines(player->GetName(), line);
    for (size_t i = 0; i < lines.size(); ++i)
        hud->AddEventLogMessage(("#" + lines[i]).c_str());
}

void ChatNotice(const char *text)
{
    if (text == NULL || text[0] == '\0')
        return;
    sk8pc::Logf("[online] notice: %s\n", text);
    Sk8::FE::HudManager *hud = Hud();
    if (hud == NULL)
        return;
    const std::vector<std::string> lines = Lines(NULL, text);
    for (size_t i = 0; i < lines.size(); ++i)
        hud->AddEventLogMessage(("#" + lines[i]).c_str());
}

void ChatReset()
{
    gChatEnabled = false;
    gAvailable = false;
    std::lock_guard<std::mutex> lock(gLock);
    gPrompt.sends.clear();
    if (gPrompt.open)
        Close(gPrompt);
}

int ChatLogCount(int count)
{
    return gShown && count < kLogLines ? count + 1 : count;
}

void ChatLogEntry(const Sk8::FE::OnlineEventLog &log, int index, const char *&text, int &state)
{
    if (!gShown)
        return;
    // The prompt follows the log's lines; with the log full, its oldest line makes room.
    const int count = log.GetCount();
    const int promptAt = count < kLogLines ? count : kLogLines - 1;
    if (index == promptAt)
    {
        text = gShownLine.c_str();
        state = Sk8::FE::eEventLogState_None;
    }
    else if (index < promptAt && count >= kLogLines)
    {
        text = log.GetEvent(index + 1);
        state = log.GetEventState(index + 1);
    }
}

} // namespace Sk8Online
