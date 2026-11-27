// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::FE::AptStringIntegration: the Apt string callbacks, which make Apt's strings SkateAptStrings drawn with game fonts.
#include "aptstringintegration.h"
#include "apt.h"
#include "fe/sk8aptstring.h"
#include "render/font/fontmanager.h"
#include "render/renderman.h"
#include "scaffold/core/memory/memcategories.h"
#include "xcore/impl/assert.h"

namespace Sk8 {
namespace FE {

// 0x837BC228
AptStringIntegration::AptStringIntegration()
{
}

// 0x837BC248
AptStringIntegration::~AptStringIntegration()
{
}

/** \brief Installs AllocateString and DeallocateString as the string callbacks in Apt's user function table pUserFunctions. */
// 0x837BC260
void AptStringIntegration::ApplyStringCallbacks(AptUserFunctions *pUserFunctions)
{
    pUserFunctions->pfnAllocateString = AptStringIntegration::AllocateString;
    pUserFunctions->pfnDeallocateString = AptStringIntegration::DeallocateString;
}

/**
  \brief Apt's string allocation callback: makes a SkateAptString drawn with the game font Apt names.
  \param pASP  Apt's parameters for the new string (font name, ...); returns the string, NULL when out of memory.
*/
// 0x837BC290
void *AptStringIntegration::AllocateString(AptAllocateStringParameters *pASP)
{
    Sk8::Render::cFont *pFont = NULL;
    if (pASP->szFontName == NULL)
    {
        XCORE_ASSERT(0);
    }
    else
    {
        pFont = Sk8::Render::GfxMan->fontMan->GetFontByAptName(pASP->szFontName);
    }

    XCORE_ASSERT(pFont);

    // The font's file mapping gives the line offsets and the line height scale the string is laid out with.
    Sk8::Render::tFontFileMapping *pFileMapping = Sk8::Render::GfxMan->fontMan->GetFontFileMapping(pFont);
    SkateAptString *pString = new (kMemCategory_FE, "SkateAptString", EA::Allocator::MEM_PERM)
        SkateAptString(pASP, pFont, pFileMapping->offsetX, pFileMapping->offsetY, pFileMapping->scaleLineHeight);
    return pString;
}

/**
  \brief Apt's string release callback: deletes a string AllocateString made.
  \param asset  The SkateAptString (may be NULL).
  \param flags  Apt's release flags (unused).
*/
// 0x837BC3D0
void AptStringIntegration::DeallocateString(void *asset, unsigned int flags)
{
    SkateAptString *pString = (SkateAptString *)asset;
    delete pString;
}

/**
  \brief Has Apt release all its strings, so that they are made again (with the current fonts).
*/
// 0x837BC438
void AptStringIntegration::ReallocateAllStrings()
{
    AptDeallocateAllStrings();
}

/**
  \brief Called when the front end changes screen (nothing to do).
  \param screenName  The new screen's name.
*/
// 0x837BC458
void AptStringIntegration::ChangeScreen(const char *screenName)
{
}

} // namespace FE
} // namespace Sk8
