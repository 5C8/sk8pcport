// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::FE::LanguageManager: picks the language from the console settings, loads and unloads its localizer string
/// files, and formats distances in the profile's units.

#include "languagemanager.h"

#include "be/be_profile.h"
#include "be/beMemoryCard/dev/include/memcardmanager.hpp"
#include "juice/juicehookmanager.h"
#include "xcore/impl/fileloader.h"
#include "xcore/impl/xallocator.h"

#include <xtl.h>

/// The xcore allocator singleton (the localizer's memory category).
typedef SingletonHolder<xcore::XAllocator, StaticMemorySingletonTypeTraits<xcore::XAllocator> > TheXAllocator;
/// The file loader singleton (string file loads).
typedef SingletonHolder<xcore::FileLoader, DynamicMemorySingletonTypeTraits<xcore::FileLoader> > TheFileLoader;
/// The Juice telemetry hook manager singleton (logs the loaded language).
typedef SingletonHolder<Juice::HookManager::JuiceHookManager, DynamicMemorySingletonTypeTraits<Juice::HookManager::JuiceHookManager> > TheJuiceHookManager;

namespace Sk8 {
namespace FE {

LanguageManager::LanguageInfo LanguageManager::mLanguageInfoTable[7] =
{
    { "ENGLISH", LanguageManager::eLANGUAGE_ENGLISH, EA::Localizer::eLANGUAGE_TYPE_LANGUAGE, "big\\english.big",
      { "english\\LANGUAGE_English_Global.BIN", "english\\LANGUAGE_English_FrontEnd.BIN", "english\\LANGUAGE_English_InGame.BIN", "english\\LANGUAGE_English_HISTOGRAM.BIN" }, { NULL } },
    { "FRENCH", LanguageManager::eLANGUAGE_FRENCH, EA::Localizer::eLANGUAGE_TYPE_LANGUAGE, "big\\french.big",
      { "french\\LANGUAGE_French_Global.BIN", "french\\LANGUAGE_French_FrontEnd.BIN", "french\\LANGUAGE_French_InGame.BIN", "french\\LANGUAGE_French_HISTOGRAM.BIN" }, { NULL } },
    { "GERMAN", LanguageManager::eLANGUAGE_GERMAN, EA::Localizer::eLANGUAGE_TYPE_LANGUAGE, "big\\german.big",
      { "german\\LANGUAGE_German_Global.BIN", "german\\LANGUAGE_German_FrontEnd.BIN", "german\\LANGUAGE_German_InGame.BIN", "german\\LANGUAGE_German_HISTOGRAM.BIN" }, { NULL } },
    { "ITALIAN", LanguageManager::eLANGUAGE_ITALIAN, EA::Localizer::eLANGUAGE_TYPE_LANGUAGE, "big\\italian.big",
      { "italian\\LANGUAGE_Italian_Global.BIN", "italian\\LANGUAGE_Italian_FrontEnd.BIN", "italian\\LANGUAGE_Italian_InGame.BIN", "italian\\LANGUAGE_Italian_HISTOGRAM.BIN" }, { NULL } },
    { "SPANISH", LanguageManager::eLANGUAGE_SPANISH, EA::Localizer::eLANGUAGE_TYPE_LANGUAGE, "big\\spanish.big",
      { "spanish\\LANGUAGE_Spanish_Global.BIN", "spanish\\LANGUAGE_Spanish_FrontEnd.BIN", "spanish\\LANGUAGE_Spanish_InGame.BIN", "spanish\\LANGUAGE_Spanish_HISTOGRAM.BIN" }, { NULL } },
    { "Largest", LanguageManager::eLANGUAGE_TOTAL, EA::Localizer::eLANGUAGE_TYPE_LARGEST, "big\\english.big",
      { "LANGUAGE_Largest_Global.BIN", "LANGUAGE_Largest_FrontEnd.BIN", "LANGUAGE_Largest_InGame.BIN", "LANGUAGE_Largest_HISTOGRAM.BIN" }, { NULL } },
    { "Labels", LanguageManager::eLANGUAGE_LABELS, EA::Localizer::eLANGUAGE_TYPE_LABELS, "big\\english.big",
      { "LANGUAGE_Labels_Global.BIN", "LANGUAGE_Labels_FrontEnd.BIN", "LANGUAGE_Labels_InGame.BIN", "LANGUAGE_Labels_HISTOGRAM.BIN" }, { NULL } }
};
bool LanguageManager::mPALRegion;
bool LanguageManager::mbNorthAmerican;

} // namespace FE

// 0x838178E0
/**
  \brief Allocation function given to the localizer: the localizer memory category.
  \param size        Size in bytes.
  \param debug_name  Debug name.
  \return            The block.
*/
void *UserLocalizerAlloc(unsigned int size, const char *debug_name)
{
    return TheXAllocator::Get().GetCoreAllocator(kMemCategory_Localizer).Alloc(size, debug_name, EA::Allocator::MEM_PERM);
}

// 0x83817950
/**
  \brief Free function given to the localizer.
  \param ptr  A block from UserLocalizerAlloc.
*/
void UserLocalizerFree(void *ptr)
{
    TheXAllocator::Get().GetCoreAllocator(kMemCategory_Localizer).Free(ptr, 0);
}

namespace FE {

// 0x838179B8
/**
  \brief Initializes the localizer in the console's language (no string files loaded yet; see LoadLanguage).
*/
void LanguageManager::Initialize()
{
    eLanguages language = DetectConsoleLanguage();

    EA::Localizer::LocalizerManager::Initialize(LOCALIZER_CATEGORIES_TOTAL);

    for (int i = 0; i < LOCALIZER_CATEGORIES_TOTAL; ++i)
    {
        mLanguageInfoTable[language].DataPtr[i] = NULL;
    }

    EA::Localizer::LocalizerManager::RegisterDefaultString("DEFAULT_STRING");
    EA::Localizer::LocalizerManager::RegisterDateString("ID_COMMON_DATE_FORMAT");
    EA::Localizer::LocalizerManager::RegisterTimeString("ID_COMMON_TIME_FORMAT");
    EA::Localizer::LocalizerManager::RegisterFormatPrefix("#");
    EA::Localizer::LocalizerManager::RegisterSortOrderString("ID_COMMON_SORTING_FORMAT");
    EA::Localizer::LocalizerManager::RegisterCurrencyString("ID_COMMON_CURRENCY_FORMAT");
    EA::Localizer::LocalizerManager::RegisterNumberString("ID_COMMON_NUMBER_FORMAT");

    EA::Localizer::LocalizerManager::SetCurrentLanguage(language, EA::Localizer::eLANGUAGE_TYPE_LANGUAGE);
}

// 0x83817A98
/**
  \brief Unloads the string files and shuts the localizer down.
*/
void LanguageManager::Shutdown()
{
    UnloadLanguage();
    EA::Localizer::LocalizerManager::Shutdown();
}

// 0x83817AC0
/**
  \brief Debug: switches to the next entry of the language table (including the Largest and Labels tables).
*/
void LanguageManager::CycleNextLanguage()
{
    static int languageIndex = 0;
    UnloadLanguage();

    languageIndex = (languageIndex + 1) % eLANGUAGE_MAX;
    EA::Localizer::LocalizerManager::SetCurrentLanguage(mLanguageInfoTable[languageIndex].Language, mLanguageInfoTable[languageIndex].Type);

    LoadLanguage();
}

// 0x83817B58
/**
  \brief Switches to a language: reloads the string files and, for a real language, the memory card messages.
  \param language  The language.
*/
void LanguageManager::SetLanguage(LanguageManager::eLanguages language)
{
    UnloadLanguage();

    for (int i = 0; i < eLANGUAGE_MAX; ++i)
    {
        if (language == mLanguageInfoTable[i].Language)
        {
            EA::Localizer::LocalizerManager::SetCurrentLanguage(language, mLanguageInfoTable[i].Type);
            break;
        }
    }

    LoadLanguage();

    if (EA::Memcard::MemcardManager::Get() != NULL &&
        language < eLANGUAGE_TOTAL)
    {
        EA::Memcard::MemcardManager::Get()->LoadRealmcMessages(language);
    }
}

// 0x83817C30
/**
  \brief The table name of a language ("ENGLISH", ...).
  \param language  The language.
*/
const char *LanguageManager::GetLanguageName(LanguageManager::eLanguages language)
{
    return mLanguageInfoTable[language].Name;
}

// 0x83817C50
/**
  \brief The language to use: English in North America and outside Europe, else the console's language when the
         game has it; falls back to the first language whose big file exists.
  \return  The language.
*/
LanguageManager::eLanguages LanguageManager::DetectConsoleLanguage()
{
    eLanguages language = eLANGUAGE_ENGLISH;
    mPALRegion = false;
    mbNorthAmerican = false;

    int region = XGetGameRegion();
    if (region == XC_GAME_REGION_NA_ALL)
    {
        mbNorthAmerican = true;
        language = eLANGUAGE_ENGLISH;
    }
    else if (region == XC_GAME_REGION_EUROPE_REST)
    {
        mPALRegion = true;

        switch (XTLGetLanguage())
        {
        case XC_LANGUAGE_FRENCH:    language = eLANGUAGE_FRENCH;    break;
        case XC_LANGUAGE_GERMAN:    language = eLANGUAGE_GERMAN;    break;
        case XC_LANGUAGE_ITALIAN:   language = eLANGUAGE_ITALIAN;   break;
        case XC_LANGUAGE_SPANISH:   language = eLANGUAGE_SPANISH;   break;
        default:                    language = eLANGUAGE_ENGLISH;   break;
        }
    }
    else
    {
        language = eLANGUAGE_ENGLISH;
    }

    {
        // The language's big file must be on the disc.
        char fileName[256];
        rw::core::stdc::Sprintf(fileName, "%s%s", "data\\", mLanguageInfoTable[language].LanguageBigFile);
        xcore::ConvertSlashes(fileName, fileName);

        if (!rw::core::filesys::Exists(fileName))
        {
            for (int i = 0; i < eLANGUAGE_TOTAL; ++i)
            {
                rw::core::stdc::Sprintf(fileName, "%s%s", "data\\", mLanguageInfoTable[i].LanguageBigFile);
                xcore::ConvertSlashes(fileName, fileName);
                if (rw::core::filesys::Exists(fileName))
                {
                    language = static_cast<eLanguages>(i);
                    break;
                }
            }
        }
    }

    return language;
}

// 0x83817E48
/**
  \brief The table index of the localizer's current language (eLANGUAGE_MAX if it is not in the table).
*/
int LanguageManager::GetLanguageIndex()
{
    eLanguages language = static_cast<eLanguages>(EA::Localizer::LocalizerManager::GetCurrentLanguage());
    int index = 0;
    for (index = 0; index < eLANGUAGE_MAX; ++index)
    {
        if (language == mLanguageInfoTable[index].Language)
        {
            break;
        }
    }

    return index;
}

// 0x83817EC8
/**
  \brief The table name of the localizer's current language.
*/
const char *LanguageManager::GetCurrentLanguageName()
{
    eLanguages language = static_cast<eLanguages>(EA::Localizer::LocalizerManager::GetCurrentLanguage());

    return GetLanguageName(language);
}

// 0x83817EF8
/**
  \brief The localizer's current language.
*/
LanguageManager::eLanguages LanguageManager::GetCurrentLanguage()
{
    return static_cast<eLanguages>(EA::Localizer::LocalizerManager::GetCurrentLanguage());
}

// 0x83817F18
/**
  \brief Loads the current language's string files (global, front end, in game, histogram) into the localizer.
*/
#line 299
void LanguageManager::LoadLanguage()
{
    char fullPath[512];
    int index = GetLanguageIndex();
    for (int i = 0; i < LOCALIZER_CATEGORIES_TOTAL; ++i)
    {
        const char *fileName = mLanguageInfoTable[index].LanguageFiles[i];
        rw::core::stdc::Sprintf(fullPath, "data\\fe\\languages\\%s", fileName);
        xcore::ConvertSlashes(fullPath, fullPath);

        mLanguageInfoTable[index].DataPtr[i] = TheFileLoader::Get().SyncLoad(fullPath, NULL, EA::Allocator::MEM_PERM, 16, &TheXAllocator::Get().GetCoreAllocator(kMemCategory_Localizer));
        if (mLanguageInfoTable[index].DataPtr[i] != NULL)
        {
            int result = 0;
            if (i == LOCALIZER_HISTOGRAM)
            {
                result = EA::Localizer::LocalizerManager::LoadHistogram(mLanguageInfoTable[index].DataPtr[i]);
            }
            else
            {
                result = EA::Localizer::LocalizerManager::LoadLanguage(mLanguageInfoTable[index].DataPtr[i]);
            }
            XCORE_ASSERT_MSG(result != 0, "Could not load language file!!!");
        }
    }
#line 341
    rw::core::stdc::Sprintf(fullPath, "%s Language loaded", GetLanguageName(static_cast<eLanguages>(EA::Localizer::LocalizerManager::GetCurrentLanguage())));
    XCORE_PRINT("FE", "%s", fullPath);


    TheJuiceHookManager::Get().LogLanguage(GetLanguageName(static_cast<eLanguages>(EA::Localizer::LocalizerManager::GetCurrentLanguage())));

}

// 0x83818160
/**
  \brief Unloads the current language's string files from the localizer and frees them.
*/
void LanguageManager::UnloadLanguage()
{
    int index = GetLanguageIndex();
    for (int i = 0; i < LOCALIZER_CATEGORIES_TOTAL; ++i)
    {
        if (mLanguageInfoTable[index].DataPtr[i] != NULL)
        {
            if (i == LOCALIZER_HISTOGRAM)
            {
                EA::Localizer::LocalizerManager::UnloadHistogram(mLanguageInfoTable[index].DataPtr[i]);
            }
            else
            {
                EA::Localizer::LocalizerManager::UnloadLanguage(mLanguageInfoTable[index].DataPtr[i]);
            }

            TheXAllocator::Get().GetCoreAllocator(kMemCategory_Localizer).Free(mLanguageInfoTable[index].DataPtr[i], 0);
        }

        mLanguageInfoTable[index].DataPtr[i] = NULL;
    }
}

// 0x838182C8
/**
  \brief Formats a distance in the profile's units ("<n> m" or "<n> ft").
  \param buf               Output buffer.
  \param distanceInMeters  The distance in meters.
*/
void LanguageManager::FormatDistance(char *buf, float distanceInMeters)
{
    Sk8::BE::ProfileBackEnd *profileBackEnd = static_cast<Sk8::BE::ProfileBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PROFILE));
    Sk8::BE::eUnitsType unitType = profileBackEnd->GetUnits();

    if (unitType == Sk8::BE::eUnitsType_Metric)
    {
        unsigned int locId = 0x92099686;
        EA::Localizer::LocalizerManager::FormatString(buf, locId, static_cast<int>(distanceInMeters));
    }
    else if (unitType == Sk8::BE::eUnitsType_Imperial)
    {
        // Binary quirk, kept: meters become feet with a factor of 3 (not 3.28).
        unsigned int locId = 0x413C56DA;
        EA::Localizer::LocalizerManager::FormatString(buf, locId, static_cast<int>(distanceInMeters * 3.0f));
    }
}

} // namespace FE
} // namespace Sk8
