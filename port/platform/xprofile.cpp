// xprofile.cpp - profile settings of the local user (XUserReadProfileSettings /
// XUserWriteProfileSettings).  Owner: save lane.  Declared in port/xdk_shim/xcontent.h.
//
// The game reads one setting, XPROFILE_OPTION_CONTROLLER_VIBRATION (XenonSystemHudMonitor::
// GetSetting, BE profile rumble option).  Settings live in <saves>\profile.ini, one line
// per setting written by a title: "<id hex>=<type>:<value bytes hex>"; a setting never written
// reads its dashboard default (XSOURCE_DEFAULT): vibration on, everything else 0 / empty.  Only
// the settings titles may write (vibration, TITLE_SPECIFIC1..3) are accepted, as on the console.
// Without a saves directory the defaults are read and writes are kept in memory.
#include <xtl.h>

#include "sk8pc/saves.h"

#include <stdio.h>
#include <string.h>

#include <map>
#include <mutex>
#include <string>
#include <vector>

namespace {

struct Stored
{
    BYTE type;
    std::vector<unsigned char> bytes;
};

std::mutex gLock;
std::map<DWORD, Stored> gSettings;      // the local user's written settings
bool gLoaded = false;

bool ProfilePath(wchar_t* out, size_t n)
{
    if (!sk8pc::SavesUserDirectory(0, out, n) || wcslen(out) + 13 >= n)
        return false;
    wcscat(out, L"\\profile.ini");
    return true;
}

void Load()
{
    if (gLoaded)
        return;
    gLoaded = true;
    wchar_t path[1024];
    if (!ProfilePath(path, 1024))
        return;
    FILE* f = _wfopen(path, L"rb");
    if (!f)
        return;
    char line[4200];
    while (fgets(line, sizeof(line), f))
    {
        unsigned id = 0, type = 0;
        int used = 0;
        if (sscanf(line, "%x=%u:%n", &id, &type, &used) < 2 || used == 0)
            continue;
        Stored s;
        s.type = (BYTE)type;
        for (const char* p = line + used; p[0] && p[1] && p[0] != '\r' && p[0] != '\n'; p += 2)
        {
            unsigned v = 0;
            if (sscanf(p, "%2x", &v) != 1)
                break;
            s.bytes.push_back((unsigned char)v);
        }
        gSettings[id] = s;
    }
    fclose(f);
}

bool Save()
{
    wchar_t path[1024];
    if (!ProfilePath(path, 1024))
        return true;    // no device: kept in memory
    std::string text = "; Skate PC profile settings (XUserWriteProfileSettings): id=type:value bytes\r\n";
    for (const auto& kv : gSettings)
    {
        char head[32];
        snprintf(head, sizeof(head), "%08X=%u:", (unsigned)kv.first, (unsigned)kv.second.type);
        text += head;
        for (unsigned char b : kv.second.bytes)
        {
            char hex[3];
            snprintf(hex, sizeof(hex), "%02X", b);
            text += hex;
        }
        text += "\r\n";
    }
    return sk8pc::SavesWriteFileAtomic(path, text.data(), text.size());
}

bool Writable(DWORD id)
{
    return id == XPROFILE_OPTION_CONTROLLER_VIBRATION || id == XPROFILE_TITLE_SPECIFIC1 ||
           id == XPROFILE_TITLE_SPECIFIC2 || id == XPROFILE_TITLE_SPECIFIC3;
}

// Dashboard defaults of the readable settings.
LONG DefaultInt(DWORD id)
{
    switch (id)
    {
        case XPROFILE_OPTION_CONTROLLER_VIBRATION: return 1;    // on
        case XPROFILE_OPTION_VOICE_VOLUME:         return 5;
        default:                                   return 0;
    }
}

DWORD Finish(PXOVERLAPPED o, DWORD result)
{
    if (!o)
        return result;
    o->InternalHigh = 0;
    o->dwExtendedError = result;
    o->InternalLow = result;
    if (o->hEvent)
        SetEvent(o->hEvent);
    if (o->pCompletionRoutine)
        o->pCompletionRoutine(result, 0, o);
    return ERROR_IO_PENDING;
}

DWORD ReadSettings(DWORD userIndex, DWORD count, const DWORD* ids, DWORD* pcbResults,
                   PXUSER_READ_PROFILE_SETTING_RESULT pResults, PXOVERLAPPED o)
{
    if (!ids || !count || !pcbResults)
        return Finish(o, ERROR_INVALID_PARAMETER);
    // The console sizes the buffer with each setting's maximum size.
    DWORD need = (DWORD)sizeof(XUSER_READ_PROFILE_SETTING_RESULT) + count * (DWORD)sizeof(XUSER_PROFILE_SETTING);
    for (DWORD i = 0; i < count; ++i)
    {
        const BYTE t = XUserGetProfileSettingType(ids[i]);
        if (t == XUSER_DATA_TYPE_BINARY || t == XUSER_DATA_TYPE_UNICODE)
            need += (XUserGetProfileSettingMaxSize(ids[i]) + 3) & ~3u;
    }
    if (*pcbResults < need || !pResults)
    {
        *pcbResults = need;
        return Finish(o, ERROR_INSUFFICIENT_BUFFER);
    }
    std::lock_guard<std::mutex> g(gLock);
    Load();
    memset(pResults, 0, need);
    pResults->dwSettingsLen = count;
    pResults->pSettings = (XUSER_PROFILE_SETTING*)(pResults + 1);
    unsigned char* payload = (unsigned char*)(pResults->pSettings + count);
    for (DWORD i = 0; i < count; ++i)
    {
        XUSER_PROFILE_SETTING& s = pResults->pSettings[i];
        const DWORD id = ids[i];
        const BYTE type = XUserGetProfileSettingType(id);
        const DWORD max = XUserGetProfileSettingMaxSize(id);
        s.user.dwUserIndex = userIndex;
        s.dwSettingId = id;
        s.data.type = type;
        auto it = gSettings.find(id);
        const bool stored = it != gSettings.end() && it->second.type == type;
        s.source = stored ? XSOURCE_TITLE : XSOURCE_DEFAULT;
        const std::vector<unsigned char> empty;
        const std::vector<unsigned char>& b = stored ? it->second.bytes : empty;
        switch (type)
        {
            case XUSER_DATA_TYPE_INT32:
                s.data.nData = DefaultInt(id);
                if (b.size() == 4) memcpy(&s.data.nData, &b[0], 4);
                break;
            case XUSER_DATA_TYPE_FLOAT:
                if (b.size() == 4) memcpy(&s.data.fData, &b[0], 4);
                break;
            case XUSER_DATA_TYPE_INT64:
                if (b.size() == 8) memcpy(&s.data.i64Data, &b[0], 8);
                break;
            case XUSER_DATA_TYPE_DOUBLE:
                if (b.size() == 8) memcpy(&s.data.dblData, &b[0], 8);
                break;
            case XUSER_DATA_TYPE_DATETIME:
                if (b.size() == 8) memcpy(&s.data.ftData, &b[0], 8);
                break;
            case XUSER_DATA_TYPE_BINARY:
            {
                const DWORD n = (DWORD)(b.size() < max ? b.size() : max);
                s.data.binary.cbData = n;
                s.data.binary.pbData = payload;
                if (n) memcpy(payload, &b[0], n);
                payload += (max + 3) & ~3u;
                break;
            }
            case XUSER_DATA_TYPE_UNICODE:
            {
                // stored without the terminator; cbData includes it
                DWORD n = (DWORD)(b.size() < max ? b.size() : max) & ~1u;
                if (n + 2 > max) n = max >= 2 ? (max - 2) & ~1u : 0;
                if (n) memcpy(payload, &b[0], n);
                s.data.string.cbData = n + 2;
                s.data.string.pwszData = (LPWSTR)payload;
                payload += (max + 3) & ~3u;
                break;
            }
            default:
                s.source = XSOURCE_NO_VALUE;
                s.data.type = XUSER_DATA_TYPE_NULL;
                break;
        }
    }
    *pcbResults = need;
    return Finish(o, ERROR_SUCCESS);
}

} // namespace

extern "C" {

DWORD WINAPI XUserReadProfileSettings(DWORD /*dwTitleId*/, DWORD dwUserIndex, DWORD dwNumSettingIds,
                                      const DWORD* pdwSettingIds, DWORD* pcbResults,
                                      PXUSER_READ_PROFILE_SETTING_RESULT pResults, PXOVERLAPPED pXOverlapped)
{
    if (XUserGetSigninState(dwUserIndex) == eXUserSigninState_NotSignedIn)
        return Finish(pXOverlapped, ERROR_NO_SUCH_USER);
    return ReadSettings(dwUserIndex, dwNumSettingIds, pdwSettingIds, pcbResults, pResults, pXOverlapped);
}

DWORD WINAPI XUserReadProfileSettingsByXuid(DWORD /*dwTitleId*/, DWORD dwUserIndexRequester, DWORD dwNumFor,
                                            const XUID* pxuidFor, DWORD dwNumSettingIds,
                                            const DWORD* pdwSettingIds, DWORD* pcbResults,
                                            PXUSER_READ_PROFILE_SETTING_RESULT pResults,
                                            PXOVERLAPPED pXOverlapped)
{
    // Only the local profile's settings exist without Xbox LIVE.
    XUID self = INVALID_XUID;
    if (dwNumFor != 1 || !pxuidFor || XUserGetXUID(0, &self) != ERROR_SUCCESS || pxuidFor[0] != self)
        return Finish(pXOverlapped, ERROR_FUNCTION_FAILED);
    (void)dwUserIndexRequester;
    return ReadSettings(0, dwNumSettingIds, pdwSettingIds, pcbResults, pResults, pXOverlapped);
}

DWORD WINAPI XUserWriteProfileSettings(DWORD dwUserIndex, DWORD dwNumSettings,
                                       const PXUSER_PROFILE_SETTING pSettings, PXOVERLAPPED pXOverlapped)
{
    if (!pSettings || !dwNumSettings)
        return Finish(pXOverlapped, ERROR_INVALID_PARAMETER);
    if (XUserGetSigninState(dwUserIndex) == eXUserSigninState_NotSignedIn || dwUserIndex != 0)
        return Finish(pXOverlapped, ERROR_NO_SUCH_USER);
    for (DWORD i = 0; i < dwNumSettings; ++i)
        if (!Writable(pSettings[i].dwSettingId) || pSettings[i].data.type != XUserGetProfileSettingType(pSettings[i].dwSettingId))
            return Finish(pXOverlapped, ERROR_ACCESS_DENIED);
    std::lock_guard<std::mutex> g(gLock);
    Load();
    for (DWORD i = 0; i < dwNumSettings; ++i)
    {
        const XUSER_PROFILE_SETTING& s = pSettings[i];
        const DWORD max = XUserGetProfileSettingMaxSize(s.dwSettingId);
        Stored st;
        st.type = s.data.type;
        const unsigned char* p = NULL;
        size_t n = 0;
        switch (s.data.type)
        {
            case XUSER_DATA_TYPE_INT32: p = (const unsigned char*)&s.data.nData; n = 4; break;
            case XUSER_DATA_TYPE_FLOAT: p = (const unsigned char*)&s.data.fData; n = 4; break;
            case XUSER_DATA_TYPE_INT64: p = (const unsigned char*)&s.data.i64Data; n = 8; break;
            case XUSER_DATA_TYPE_DOUBLE: p = (const unsigned char*)&s.data.dblData; n = 8; break;
            case XUSER_DATA_TYPE_DATETIME: p = (const unsigned char*)&s.data.ftData; n = 8; break;
            case XUSER_DATA_TYPE_BINARY:
                if (s.data.binary.cbData > max) return Finish(pXOverlapped, ERROR_INVALID_PARAMETER);
                p = s.data.binary.pbData; n = s.data.binary.cbData; break;
            case XUSER_DATA_TYPE_UNICODE:
                if (s.data.string.cbData > max) return Finish(pXOverlapped, ERROR_INVALID_PARAMETER);
                p = (const unsigned char*)s.data.string.pwszData;
                n = s.data.string.cbData >= 2 ? s.data.string.cbData - 2 : 0;
                break;
            default:
                return Finish(pXOverlapped, ERROR_INVALID_PARAMETER);
        }
        if (n && p)
            st.bytes.assign(p, p + n);
        gSettings[s.dwSettingId] = st;
    }
    return Finish(pXOverlapped, Save() ? ERROR_SUCCESS : ERROR_FUNCTION_FAILED);
}

} // extern "C"
