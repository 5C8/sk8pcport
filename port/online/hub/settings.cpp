// port/online/hub/settings.cpp - online-config.json (settings.h).

#include "settings.h"

#include "sk8pc/log.h"
#include "sk8pc/options.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <vector>

namespace Sk8Online {

const char *const kSettingNickname = "nickname";
const char *const kSettingServer = "server";

namespace {

// The longest file read: a settings file with a name and an address.
const size_t kMaxFile = 64 * 1024;

// A member of the file's object: its value as text (isText) or, of any other kind, as it is written.
struct Member
{
    std::string key;
    std::string value;
    bool isText;
};

std::vector<Member> gMembers;
bool gLoaded = false;

std::string ConfigPath()
{
    char path[sk8pc::kMaxPath];
    _snprintf(path, sizeof(path), "%s\\online-config.json", sk8pc::GetOptions().configDir);
    path[sizeof(path) - 1] = '\0';
    return path;
}

// Reads a JSON object's members out of text.
class Reader
{
public:
    explicit Reader(const std::string &text) : mText(text), mAt(0) {}

    bool Object(std::vector<Member> *members)
    {
        if (mText.compare(0, 3, "\xEF\xBB\xBF") == 0)
            mAt = 3;
        if (!Take('{'))
            return false;
        if (Take('}'))
            return true;
        do
        {
            Member member;
            if (!Text(&member.key) || !Take(':'))
                return false;
            member.isText = Peek() == '"';
            if (!(member.isText ? Text(&member.value) : Other(&member.value)))
                return false;
            members->push_back(member);
        } while (Take(','));
        return Take('}');
    }

private:
    char Peek()
    {
        while (mAt < mText.size() && strchr(" \t\r\n", mText[mAt]) != NULL)
            ++mAt;
        return mAt < mText.size() ? mText[mAt] : '\0';
    }

    bool Take(char c)
    {
        if (Peek() != c)
            return false;
        ++mAt;
        return true;
    }

    bool Text(std::string *out)
    {
        if (!Take('"'))
            return false;
        while (mAt < mText.size())
        {
            char c = mText[mAt++];
            if (c == '"')
                return true;
            if (c != '\\')
            {
                *out += c;
                continue;
            }
            if (mAt >= mText.size())
                return false;
            c = mText[mAt++];
            switch (c)
            {
                case 'b': *out += '\b'; break;
                case 'f': *out += '\f'; break;
                case 'n': *out += '\n'; break;
                case 'r': *out += '\r'; break;
                case 't': *out += '\t'; break;
                case 'u':
                    if (!Unit(out))
                        return false;
                    break;
                default: *out += c; break;
            }
        }
        return false;
    }

    // A \u escape's four digits, as UTF-8 (a surrogate, which neither a name nor an address holds, as '?').
    bool Unit(std::string *out)
    {
        if (mAt + 4 > mText.size())
            return false;
        const std::string digits = mText.substr(mAt, 4);
        if (digits.find_first_not_of("0123456789abcdefABCDEF") != std::string::npos)
            return false;
        mAt += 4;
        const unsigned long unit = strtoul(digits.c_str(), NULL, 16);
        if (unit < 0x80)
            *out += static_cast<char>(unit);
        else if (unit < 0x800)
        {
            *out += static_cast<char>(0xC0 | (unit >> 6));
            *out += static_cast<char>(0x80 | (unit & 0x3F));
        }
        else if (unit >= 0xD800 && unit < 0xE000)
            *out += '?';
        else
        {
            *out += static_cast<char>(0xE0 | (unit >> 12));
            *out += static_cast<char>(0x80 | ((unit >> 6) & 0x3F));
            *out += static_cast<char>(0x80 | (unit & 0x3F));
        }
        return true;
    }

    // Any other value, kept as it is written: up to the comma or brace that ends the member.
    bool Other(std::string *out)
    {
        int depth = 0;
        Peek();
        const size_t start = mAt;
        for (; mAt < mText.size(); ++mAt)
        {
            const char c = mText[mAt];
            if (c == '"')
            {
                std::string ignored;
                if (!Text(&ignored))
                    return false;
                --mAt;
            }
            else if (c == '{' || c == '[')
                ++depth;
            else if (depth > 0 && (c == '}' || c == ']'))
                --depth;
            else if (depth == 0 && (c == ',' || c == '}'))
                break;
        }
        size_t end = mAt;
        while (end > start && strchr(" \t\r\n", mText[end - 1]) != NULL)
            --end;
        out->assign(mText, start, end - start);
        return !out->empty() && mAt < mText.size();
    }

    const std::string &mText;
    size_t mAt;
};

std::string Quoted(const std::string &text)
{
    std::string out = "\"";
    for (size_t i = 0; i < text.size(); ++i)
    {
        const unsigned char c = static_cast<unsigned char>(text[i]);
        if (c == '"' || c == '\\')
        {
            out += '\\';
            out += text[i];
        }
        else if (c < 0x20)
        {
            char escape[8];
            _snprintf(escape, sizeof(escape), "\\u%04x", c);
            out += escape;
        }
        else
            out += text[i];
    }
    return out + "\"";
}

Member *Find(const char *key)
{
    for (size_t i = 0; i < gMembers.size(); ++i)
    {
        if (gMembers[i].key == key)
            return &gMembers[i];
    }
    return NULL;
}

void SetMember(const char *key, const std::string &value)
{
    Member *member = Find(key);
    if (member == NULL)
    {
        gMembers.push_back(Member());
        member = &gMembers.back();
        member->key = key;
    }
    member->value = value;
    member->isText = true;
}

bool Save()
{
    FILE *file = fopen(ConfigPath().c_str(), "w");
    if (file == NULL)
        return false;
    fputs("{\n", file);
    for (size_t i = 0; i < gMembers.size(); ++i)
    {
        const Member &member = gMembers[i];
        fprintf(file, "  %s: %s%s\n", Quoted(member.key).c_str(), (member.isText ? Quoted(member.value) : member.value).c_str(),
                i + 1 < gMembers.size() ? "," : "");
    }
    fputs("}\n", file);
    const bool written = ferror(file) == 0;
    return fclose(file) == 0 && written;
}

void Load()
{
    if (gLoaded)
        return;
    gLoaded = true;
    FILE *file = fopen(ConfigPath().c_str(), "rb");
    if (file != NULL)
    {
        std::string text(kMaxFile, '\0');
        text.resize(fread(&text[0], 1, text.size(), file));
        fclose(file);
        if (Reader(text).Object(&gMembers))
            return;
        sk8pc::Logf("[online] online-config.json does not read as JSON: starting it again\n");
        gMembers.clear();
    }
    SetMember(kSettingNickname, "");
    SetMember(kSettingServer, "");
    Save();
}

bool LetterOrDigit(char c)
{
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9');
}

} // namespace

std::string OnlineSetting(const char *key)
{
    Load();
    const Member *member = Find(key);
    return member != NULL && member->isText ? member->value : std::string();
}

bool SetOnlineSetting(const char *key, const std::string &value)
{
    Load();
    SetMember(key, value);
    if (Save())
        return true;
    sk8pc::Logf("[online] online-config.json cannot be written: %s lasts for this run only\n", key);
    return false;
}

bool ValidName(const std::string &name)
{
    if (name.empty() || name.size() > kNameCharacters || name[0] == ' ' || name[name.size() - 1] == ' ')
        return false;
    bool alphanumeric = false;
    for (size_t i = 0; i < name.size(); ++i)
    {
        if (LetterOrDigit(name[i]))
            alphanumeric = true;
        else if (strchr(" -_'", name[i]) == NULL)
            return false;
    }
    return alphanumeric;
}

std::string TrimName(const char *text)
{
    const std::string typed = text != NULL ? text : "";
    const size_t first = typed.find_first_not_of(' ');
    if (first == std::string::npos)
        return std::string();
    return typed.substr(first, typed.find_last_not_of(' ') - first + 1);
}

std::string OnlineName()
{
    const std::string name = TrimName(OnlineSetting(kSettingNickname).c_str());
    return ValidName(name) ? name : std::string();
}

} // namespace Sk8Online
