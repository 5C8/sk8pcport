// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::FE::LanguageManager: the game's text language (detection, loading of the localizer files, region).

#ifndef FE_LOCALIZE_LANGUAGEMANAGER_H
#define FE_LOCALIZE_LANGUAGEMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "Localizer/localizer.hpp"

namespace Sk8 {
namespace FE {

/// Static manager of the game's language: detects the console language and region, loads and unloads the
/// EA::Localizer string files of the current language, and formats distances for it.
class LanguageManager
{
public:
    enum eLanguages
    {
        eLANGUAGE_ENGLISH = 0,
        eLANGUAGE_FRENCH = 1,
        eLANGUAGE_GERMAN = 2,
        eLANGUAGE_ITALIAN = 3,
        eLANGUAGE_SPANISH = 4,
        eLANGUAGE_TOTAL = 5,
        eLANGUAGE_LARGEST = 5,
        eLANGUAGE_LABELS = 6,
        eLANGUAGE_MAX = 7,
    };

    enum eLOCALIZER_CATEGORY
    {
        LOCALIZER_GLOBAL = 0,
        LOCALIZER_FE = 1,
        LOCALIZER_INGAME = 2,
        LOCALIZER_HISTOGRAM = 3,
        LOCALIZER_CATEGORIES_TOTAL = 4,
    };

    /// One supported language: its name, localizer language, big file and string files per category.
    struct LanguageInfo
    {
        const char *Name;
        LanguageManager::eLanguages Language;
        EA::Localizer::eLanguageType Type;
        const char *LanguageBigFile;
        const char *LanguageFiles[4];
        void *DataPtr[4];
    };

private:
    static bool mPALRegion;
    static bool mbNorthAmerican;
    static LanguageManager::LanguageInfo mLanguageInfoTable[7];

public:
    static void Initialize();

    static void Shutdown();

    static void CycleNextLanguage();

    static void SetLanguage(LanguageManager::eLanguages language);

    static const char *GetLanguageName(LanguageManager::eLanguages language);

    static const char *GetCurrentLanguageName();

    static LanguageManager::eLanguages GetCurrentLanguage();

    // 0x838349B0
    static bool IsPALRegion()
    {
        return mPALRegion;
    }

    // 0x82BEA008
    static bool IsNorthAmerica()
    {
        return mbNorthAmerican;
    }

    static LanguageManager::eLanguages DetectConsoleLanguage();

    static void FormatDistance(char *buf, float distanceInMeters);

    static void LoadLanguage();

private:
    LanguageManager();

    ~LanguageManager();

    static int GetLanguageIndex();

    static void UnloadLanguage();
};

} // namespace FE

void *UserLocalizerAlloc(unsigned int size, const char *debug_name);

void UserLocalizerFree(void *ptr);

} // namespace Sk8

#endif // FE_LOCALIZE_LANGUAGEMANAGER_H
