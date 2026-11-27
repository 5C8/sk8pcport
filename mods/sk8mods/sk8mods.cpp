// sk8mods.cpp - the mods framework (sk8mods.h).

#include "sk8mods/sk8mods.h"

#include "sk8pc/log.h"
#include "sk8pc/options.h"
#include "sk8pc/paths.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

namespace sk8mods {

namespace {

struct Mod
{
    char name[32];
    char label[48];
    bool defaultOn;
    bool atBoot;
    bool on;
    bool dataLoaded;
    bool dataMissing;
    char note[40];
    Listener listener;
};

Mod gMods[kMaxMods];
int gModCount = 0;

char gCmdLine[512];   // "name=on\n..." from --mod

// Overlay: one sorted table of "lower-case/forward-slash path" -> mod index.
enum { kMaxOverlayFiles = 256 };
struct OverlayFile
{
    char path[96];
    int mod;
    bool logged;   // its first hit is logged
};
OverlayFile gOverlay[kMaxOverlayFiles];
int gOverlayCount = 0;

int Find(const char *name)
{
    for (int i = 0; i < gModCount; ++i)
        if (!_stricmp(gMods[i].name, name))
            return i;
    return -1;
}

void IniPath(char *out, size_t size)
{
    const sk8pc::Options &o = sk8pc::GetOptions();
    if (!o.configDir[0])
    {
        out[0] = 0;
        return;
    }
    snprintf(out, size, "%s\\mods.ini", o.configDir);
}

// Parses "on" / "off" / "1" / "0" / "true" / "false"; -1 if neither.
int ParseOnOff(const char *v)
{
    while (*v == ' ' || *v == '\t')
        ++v;
    if (!_strnicmp(v, "on", 2) || !_strnicmp(v, "true", 4) || *v == '1')
        return 1;
    if (!_strnicmp(v, "off", 3) || !_strnicmp(v, "false", 5) || *v == '0')
        return 0;
    return -1;
}

// The value of "key = value" in a text of lines; -1 when absent.
int LookupOnOff(const char *text, const char *key)
{
    const size_t n = strlen(key);
    const char *p = text;
    while (p && *p)
    {
        while (*p == ' ' || *p == '\t')
            ++p;
        if (!_strnicmp(p, key, n))
        {
            const char *q = p + n;
            while (*q == ' ' || *q == '\t')
                ++q;
            if (*q == '=')
                return ParseOnOff(q + 1);
        }
        p = strchr(p, '\n');
        if (p)
            ++p;
    }
    return -1;
}

int ReadIni(const char *name)
{
    char path[sk8pc::kMaxPath];
    IniPath(path, sizeof(path));
    if (!path[0])
        return -1;
    FILE *f = fopen(path, "rb");
    if (!f)
        return -1;
    char buf[4096];
    const size_t n = fread(buf, 1, sizeof(buf) - 1, f);
    fclose(f);
    buf[n] = 0;
    return LookupOnOff(buf, name);
}

void NormalisePath(const char *in, char *out, size_t size)
{
    size_t n = 0;
    while (*in == '\\' || *in == '/')
        ++in;
    char prev = '/';
    for (; *in && n + 1 < size; ++in)
    {
        char c = (*in == '\\') ? '/' : (char)tolower((unsigned char)*in);
        if (c == '/' && prev == '/')
            continue;
        out[n++] = c;
        prev = c;
    }
    out[n] = 0;
}

} // namespace

int Register(const char *name, const char *label, bool defaultOn)
{
    int i = Find(name);
    if (i >= 0)
        return i;
    if (gModCount >= kMaxMods)
        return -1;
    i = gModCount++;
    Mod &m = gMods[i];
    memset(&m, 0, sizeof(m));
    strncpy(m.name, name, sizeof(m.name) - 1);
    strncpy(m.label, label, sizeof(m.label) - 1);
    m.defaultOn = defaultOn;
    int v = ReadIni(name);
    const char *src = "mods.ini";
    if (v < 0)
    {
        v = defaultOn ? 1 : 0;
        src = "default";
    }
    const int c = LookupOnOff(gCmdLine, name);
    if (c >= 0)
    {
        v = c;
        src = "--mod";
    }
    m.atBoot = m.on = v != 0;
    sk8pc::Logf("[mods] %s: %s (%s)\n", name, m.on ? "on" : "off", src);
    return i;
}

bool EnabledAtBoot(const char *name)
{
    const int i = Find(name);
    return i >= 0 && gMods[i].atBoot;
}

bool Enabled(const char *name)
{
    const int i = Find(name);
    return i >= 0 && gMods[i].on;
}

void SetEnabled(const char *name, bool on)
{
    const int i = Find(name);
    if (i < 0 || gMods[i].on == on)
        return;
    gMods[i].on = on;
    char path[sk8pc::kMaxPath];
    IniPath(path, sizeof(path));
    if (path[0])
        sk8pc::WriteIniKey(path, gMods[i].name, on ? "on" : "off");
    sk8pc::Logf("[mods] %s switched %s\n", name, on ? "on" : "off");
    if (gMods[i].listener)
        gMods[i].listener(on);
}

void SetListener(const char *name, Listener listener)
{
    const int i = Find(name);
    if (i >= 0)
        gMods[i].listener = listener;
}

void SetDataLoaded(const char *name, bool loaded)
{
    const int i = Find(name);
    if (i >= 0)
        gMods[i].dataLoaded = loaded;
}

void SetDataMissing(const char *name, const char *note, const char *logHint)
{
    const int i = Find(name);
    if (i < 0)
        return;
    gMods[i].dataMissing = true;
    gMods[i].dataLoaded = false;
    strncpy(gMods[i].note, note ? note : "NO DATA", sizeof(gMods[i].note) - 1);
    sk8pc::Logf("[mods] %s: data not installed (%s): %s\n", name, gMods[i].note, logHint ? logHint : "");
}

bool HasOverlay(const char *name)
{
    char path[sk8pc::kMaxPath];
    snprintf(path, sizeof(path), "%s\\data\\mods\\%s\\%s.index", sk8pc::GetDataRoot(), name, name);
    FILE *f = fopen(path, "rb");
    if (!f)
        return false;
    fclose(f);
    return true;
}

const char *RowNote(int row)
{
    if (row < 0 || row >= gModCount || !gMods[row].dataMissing)
        return NULL;
    return gMods[row].note;
}

int RowCount()
{
    return gModCount;
}

const char *RowLabel(int row, Value *value)
{
    if (row < 0 || row >= gModCount)
    {
        if (value)
            *value = kValue_Off;
        return "";
    }
    const Mod &m = gMods[row];
    if (value)
        *value = m.dataMissing ? kValue_NeedsData : !m.on ? kValue_Off : (m.dataLoaded ? kValue_On : kValue_OnRestart);
    return m.label;
}

bool RowChange(int row, int dir)
{
    (void)dir;   // two values: every step flips
    if (row < 0 || row >= gModCount)
        return false;
    if (gMods[row].dataMissing)
    {
        sk8pc::Logf("[mods] %s: cannot be switched on: its data is not installed (%s)\n", gMods[row].name, gMods[row].note);
        return false;
    }
    SetEnabled(gMods[row].name, !gMods[row].on);
    return true;
}

int RegisterOverlay(const char *name)
{
    const int mi = Find(name);
    if (mi < 0)
        return 0;
    char path[sk8pc::kMaxPath];
    snprintf(path, sizeof(path), "%s\\data\\mods\\%s\\%s.index", sk8pc::GetDataRoot(), name, name);
    FILE *f = fopen(path, "rb");
    if (!f)
    {
        sk8pc::Logf("[mods] %s: no overlay index %s\n", name, path);
        return 0;
    }
    int count = 0;
    char line[256];
    while (fgets(line, sizeof(line), f))
    {
        char *e = line + strlen(line);
        while (e > line && (e[-1] == '\n' || e[-1] == '\r' || e[-1] == ' '))
            *--e = 0;
        if (!line[0] || line[0] == '#' || gOverlayCount >= kMaxOverlayFiles)
            continue;
        OverlayFile &o = gOverlay[gOverlayCount++];
        NormalisePath(line, o.path, sizeof(o.path));
        o.mod = mi;
        o.logged = false;
        ++count;
    }
    fclose(f);
    sk8pc::Logf("[mods] %s: overlay of %d files (%s)\n", name, count, path);
    return count;
}

bool OverlayLookup(const char *rest, char *out, size_t outSize)
{
    if (gOverlayCount == 0 || !rest)
        return false;
    char key[sk8pc::kMaxPath];
    NormalisePath(rest, key, sizeof(key));
    for (int i = 0; i < gOverlayCount; ++i)
    {
        if (strcmp(gOverlay[i].path, key) != 0)
            continue;
        char rel[sk8pc::kMaxPath];
        snprintf(rel, sizeof(rel), "data\\mods\\%s\\%s", gMods[gOverlay[i].mod].name, key);
        for (char *p = rel; *p; ++p)
            if (*p == '/')
                *p = '\\';
        const int n = snprintf(out, outSize, "%s\\%s", sk8pc::GetDataRoot(), rel);
        if (!gOverlay[i].logged)
        {
            gOverlay[i].logged = true;
            sk8pc::Logf("[mods] overlay: %s served by %s\n", key, gMods[gOverlay[i].mod].name);
        }
        return n > 0 && (size_t)n < outSize;
    }
    return false;
}

void AddCommandLine(const char *assignment)
{
    const size_t len = strlen(gCmdLine);
    snprintf(gCmdLine + len, sizeof(gCmdLine) - len, "%s\n", assignment);
}

} // namespace sk8mods
