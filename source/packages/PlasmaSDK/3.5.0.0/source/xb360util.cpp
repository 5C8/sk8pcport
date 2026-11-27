// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::XbLocale: maps the Xbox 360 language codes to the locale strings Plasma uses.

#include "fesl/internal/xb360util.h"

#include "fesl/internal/theaterservice.h"

enum { kXblLanguageCount = 9 }; // the Xbox 360 language codes (XGetLanguage) and their locales:
static const Fesl::XblLanguageMap XB_LANG_MAP[kXblLanguageCount] = { { 1, "en-us" }, { 2, "ja-jp" }, { 3, "de-de" }, { 4, "fr-fr" }, { 5, "es-es" }, { 6, "it-it" }, { 7, "ko-kr" }, { 8, "zh-tw" }, { 9, "pt-br" } };

namespace Fesl {
/// The locale of an Xbox 360 language code; an unknown code fails a verify and gives "".
// 0x83252088
const char *XbLocale::GetLocale(unsigned int language)
{
    for (int i = 0; i < kXblLanguageCount; ++i)
    {
        if (language == XB_LANG_MAP[i].xbLanguageCode)
        {
            return XB_LANG_MAP[i].xbLocale;
        }
    }

    FESL_VERIFY(false && "FAILED to map language");
    return "";
}

} // namespace Fesl
