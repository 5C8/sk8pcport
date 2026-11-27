// PC port.
/// \file
/// Sk8::FE::PCPrompts: the button prompts follow the controller used last (pc_prompts.h).

#include "fe/pc_prompts.h"

#include "fe/fe.h"
#include "fe/localize/languagemanager.h"
#include "Localizer/localizer.hpp"
#include "apt.h"
#include "sk8pc/embedded.h"
#include "sk8pc/input.h"
#include "sk8pc/log.h"
#include "sk8pc/options.h"

#include <atomic>
#include <mutex>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

namespace Sk8 {
namespace FE {

namespace {

/// One text of strings.txt: the label's hash, the language it is for (-1: every language) and the text. A plain
/// ASCII text is its own packed form (bytes < 128 are the characters); another one (the skate. logo, U+00AB) is
/// packed with the loaded language's histogram when it is first asked for in that language.
struct PCPromptText
{
    unsigned int hash;
    int language;
    bool xbox;               ///< An Xbox row ("xbox:" language prefix): installed while the Xbox style is on.
    unsigned short *wide;    ///< The text in UCS-2.
    char *packed;            ///< The packed text (ASCII texts: from the start).
    int packedLanguage;      ///< The language `packed` was made for (-2: none yet; ASCII texts: -1, any).
};

enum { kMaxTexts = 256, kMaxPacked = 1024 };
PCPromptText gTexts[kMaxTexts];
int gTextCount = 0;
std::mutex gPackLock;
std::atomic<bool> gPlayStation{false};   ///< The style the texts and the movie show now.

const char *PackedText(PCPromptText &t, int language)
{
    if (t.packedLanguage == -1)
        return t.packed;
    std::lock_guard<std::mutex> lock(gPackLock);
    if (t.packedLanguage != language)
    {
        EA::Localizer::LocalizerManager::UCS2ToPacked(t.packed, kMaxPacked, t.wide);
        t.packed[kMaxPacked - 1] = 0;
        t.packedLanguage = language;
    }
    return t.packed;
}

/// The localizer's PC override (any thread): the text of a label for the style on now: the PlayStation rows while a
/// PlayStation pad is in use, else the Xbox rows. On Xbox data the Xbox rows are the data's own texts; on PS3 data
/// (whose English table names PS3 buttons) they bring back the Xbox wording (docs/DECISIONS.md 2026-11-21).
const char *OverrideText(unsigned int hash)
{
    const bool xbox = !gPlayStation.load(std::memory_order_relaxed);
    const int language = (int)LanguageManager::GetCurrentLanguage();
    PCPromptText *any = NULL;
    for (int i = 0; i < gTextCount; ++i)
    {
        if (gTexts[i].hash != hash || gTexts[i].xbox != xbox)
            continue;
        if (gTexts[i].language == language)
            return PackedText(gTexts[i], language);
        if (gTexts[i].language < 0)
            any = &gTexts[i];
    }
    return any ? PackedText(*any, language) : NULL;
}

int LanguageByName(const char *name)
{
    if (!strcmp(name, "*"))
        return -1;
    static const struct { const char *name; LanguageManager::eLanguages language; } kNames[] = {
        {"english", LanguageManager::eLANGUAGE_ENGLISH}, {"french", LanguageManager::eLANGUAGE_FRENCH},
        {"german", LanguageManager::eLANGUAGE_GERMAN},   {"italian", LanguageManager::eLANGUAGE_ITALIAN},
        {"spanish", LanguageManager::eLANGUAGE_SPANISH},
    };
    for (unsigned i = 0; i < sizeof(kNames) / sizeof(kNames[0]); ++i)
        if (!strcmp(name, kNames[i].name))
            return (int)kNames[i].language;
    return -2;
}

/// UTF-8 -> UCS-2 (characters up to U+FFFF); false on a bad sequence.
bool Utf8ToUcs2(const char *s, unsigned short *out, int outSize, bool *ascii)
{
    int n = 0;
    *ascii = true;
    const unsigned char *p = (const unsigned char *)s;
    while (*p)
    {
        unsigned int c = *p++;
        if (c >= 0x80)
        {
            *ascii = false;
            int more = c >= 0xE0 ? 2 : (c >= 0xC0 ? 1 : -1);
            if (more < 0 || c >= 0xF0)
                return false;
            c &= more == 2 ? 0x0F : 0x1F;
            while (more--)
            {
                if ((*p & 0xC0) != 0x80)
                    return false;
                c = (c << 6) | (*p++ & 0x3F);
            }
        }
        if (n + 1 >= outSize)
            return false;
        out[n++] = (unsigned short)c;
    }
    out[n] = 0;
    return true;
}

/// The texts (UTF-8, built into the executable from port/sk8pc/res/prompts_ps_strings.txt, sk8pc/embedded.h):
/// "<language|*> TAB <category> TAB 0x<label hash> TAB <text>" lines; '#' comments.
void LoadTexts()
{
    size_t size = 0;
    const char *text = sk8pc::EmbeddedPromptStringsPS(&size);
    const char *const end = text + size;
    char line[2048];
    unsigned short wide[kMaxPacked];
    int bad = 0;
    while (text < end)
    {
        const char *eol = (const char *)memchr(text, '\n', (size_t)(end - text));
        const char *next = eol ? eol + 1 : end;
        size_t n = (size_t)(next - text);
        if (n >= sizeof(line))
            n = sizeof(line) - 1;
        memcpy(line, text, n);
        line[n] = 0;
        text = next;
        while (n && (line[n - 1] == '\n' || line[n - 1] == '\r'))
            line[--n] = 0;
        if (!n || line[0] == '#')
            continue;
        char *fields[4];
        int nf = 0;
        char *p = line;
        fields[nf++] = p;
        while (nf < 4 && (p = strchr(p, '\t')) != NULL)
        {
            *p++ = 0;
            fields[nf++] = p;
        }
        bool ascii = true;
        const bool xboxRow = nf == 4 && !strncmp(fields[0], "xbox:", 5);
        const int language = nf == 4 ? LanguageByName(fields[0] + (xboxRow ? 5 : 0)) : -2;
        if (nf != 4 || language < -1 || gTextCount >= kMaxTexts || !Utf8ToUcs2(fields[3], wide, kMaxPacked, &ascii))
        {
            ++bad;
            continue;
        }
        PCPromptText &t = gTexts[gTextCount++];
        t.hash = (unsigned int)strtoul(fields[2], NULL, 16);
        t.language = language;
        t.xbox = xboxRow;
        size_t len = 0;
        while (wide[len])
            ++len;
        t.wide = (unsigned short *)malloc((len + 1) * sizeof(unsigned short));
        memcpy(t.wide, wide, (len + 1) * sizeof(unsigned short));
        if (ascii)
        {
            t.packed = (char *)malloc(strlen(fields[3]) + 1);
            strcpy(t.packed, fields[3]);
            t.packedLanguage = -1;
        }
        else
        {
            t.packed = (char *)malloc(kMaxPacked);
            t.packed[0] = 0;
            t.packedLanguage = -2;
        }
    }
    int xboxTexts = 0;
    for (int i = 0; i < gTextCount; ++i)
        xboxTexts += gTexts[i].xbox ? 1 : 0;
    sk8pc::Logf("[sk8pc] prompts: %d PlayStation and %d Xbox texts (built in)%s\n", gTextCount - xboxTexts, xboxTexts,
                bad ? " (bad lines skipped)" : "");
}

} // namespace

void PCPromptsInit()
{
    LoadTexts();
    gPlayStation = sk8pc::GetPromptStyle() == sk8pc::kPromptStylePlayStation;
    EA::Localizer::LocalizerManager::mPCOverrideCallback = OverrideText;
    sk8pc::Logf("[sk8pc] prompts: %s\n", gPlayStation.load() ? "PlayStation" : "Xbox");
}

int PCPromptsPlatformId()
{
    return gPlayStation.load() ? 1 : 0;
}

void PCPromptsUpdate(FrontEndManager &fe)
{
    const bool playStation = sk8pc::GetPromptStyle() == sk8pc::kPromptStylePlayStation;
    if (playStation == gPlayStation.load() || !fe.AreTemplatesRegistered())
        return;
    gPlayStation = playStation;
    fe.SetPlatform(playStation ? 1 : 0);
    // Every button_item attaches its art again: SetButtonType(this.mButtonImage).
    const int buttons = AptPCCallMethodWithMember("SetButtonType", "mButtonImage");
    sk8pc::Logf("[sk8pc] prompts: %s (%d buttons on screen)\n", playStation ? "PlayStation" : "Xbox", buttons);
}

} // namespace FE
} // namespace Sk8
